/* alteruphono._native: the C engine behind the 1.x Python API.
 *
 * Handles are capsules: a context (owning a merkmal registry and an
 * ap_context) and rules (which keep their context alive). Sequences cross as
 * lists of segment ids; the Python layer (alteruphono/_core.py) maps ids to
 * the 1.x Sound and Boundary objects. Limited API, abi3, Python >= 3.12. */

#define PY_SSIZE_T_CLEAN
#include <Python.h>

#include "alteruphono.h"

#include <stdlib.h>
#include <string.h>

#define CTX_NAME "alteruphono._native.context"
#define RULE_NAME "alteruphono._native.rule"
#define CASCADE_NAME "alteruphono._native.cascade"

typedef struct native_ctx {
    mk_registry *registry;
    ap_context *ctx;
} native_ctx;

static void ctx_destroy(PyObject *capsule)
{
    native_ctx *n = (native_ctx *)PyCapsule_GetPointer(capsule, CTX_NAME);

    if (n != NULL) {
        ap_context_free(n->ctx);
        mk_registry_free(n->registry);
        free(n);
    }
}

static void rule_destroy(PyObject *capsule)
{
    ap_rule *r = (ap_rule *)PyCapsule_GetPointer(capsule, RULE_NAME);
    PyObject *ctx = (PyObject *)PyCapsule_GetContext(capsule);

    ap_rule_free(r);
    Py_XDECREF(ctx);
}

static native_ctx *get_ctx(PyObject *obj)
{
    return (native_ctx *)PyCapsule_GetPointer(obj, CTX_NAME);
}

static PyObject *raise_status(ap_status st, const ap_diagnosis *d, PyObject *rule_error)
{
    const char *msg = (d != NULL && d->message[0] != '\0') ? d->message : ap_status_string(st);

    switch (st) {
    case AP_ERR_PARSE:
    case AP_ERR_INVALID_ARGUMENT:
        PyErr_SetString(PyExc_ValueError, msg);
        break;
    case AP_ERR_RULE:
        PyErr_SetString(rule_error != NULL ? rule_error : PyExc_ValueError, msg);
        break;
    case AP_ERR_OOM:
        PyErr_NoMemory();
        break;
    case AP_ERR_LIMIT:
        PyErr_SetString(PyExc_OverflowError, msg);
        break;
    default:
        PyErr_SetString(PyExc_RuntimeError, msg);
        break;
    }
    return NULL;
}

static PyObject *new_context(PyObject *self, PyObject *args)
{
    const char *system = "descriptive";
    native_ctx *n;
    const mk_system *sys = NULL;
    ap_diagnosis d;
    ap_status st;
    PyObject *cap;

    (void)self;
    if (!PyArg_ParseTuple(args, "|s", &system)) {
        return NULL;
    }
    n = (native_ctx *)calloc(1, sizeof(native_ctx));
    if (n == NULL) {
        return PyErr_NoMemory();
    }
    if (mk_registry_new_builtin(&n->registry) != MK_OK) {
        free(n);
        PyErr_SetString(PyExc_RuntimeError, "cannot create a merkmal registry");
        return NULL;
    }
    if (mk_registry_get_system(n->registry, system, &sys) != MK_OK) {
        mk_registry_free(n->registry);
        free(n);
        PyErr_Format(PyExc_KeyError, "merkmal has no system %s", system);
        return NULL;
    }
    memset(&d, 0, sizeof(d));
    st = ap_context_new(sys, NULL, &n->ctx, &d);
    if (st != AP_OK) {
        mk_registry_free(n->registry);
        free(n);
        return raise_status(st, &d, NULL);
    }
    cap = PyCapsule_New(n, CTX_NAME, ctx_destroy);
    if (cap == NULL) {
        ap_context_free(n->ctx);
        mk_registry_free(n->registry);
        free(n);
    }
    return cap;
}

static PyObject *parse_rule(PyObject *self, PyObject *args)
{
    PyObject *cap;
    const char *text;
    native_ctx *n;
    ap_rule *rule = NULL;
    ap_diagnosis d;
    ap_status st;
    char *json = NULL;
    PyObject *rcap;
    PyObject *res;

    (void)self;
    if (!PyArg_ParseTuple(args, "Os", &cap, &text) || (n = get_ctx(cap)) == NULL) {
        return NULL;
    }
    memset(&d, 0, sizeof(d));
    st = ap_rule_parse(n->ctx, text, &rule, &d);
    if (st != AP_OK) {
        return raise_status(st, &d, NULL);
    }
    st = ap_rule_to_json(n->ctx, rule, &json);
    if (st != AP_OK) {
        ap_rule_free(rule);
        return raise_status(st, NULL, NULL);
    }
    rcap = PyCapsule_New(rule, RULE_NAME, rule_destroy);
    if (rcap == NULL) {
        ap_rule_free(rule);
        ap_free(json);
        return NULL;
    }
    Py_INCREF(cap);
    PyCapsule_SetContext(rcap, cap);
    res = Py_BuildValue("(Ns)", rcap, json);
    ap_free(json);
    return res;
}

static PyObject *ids_to_list(const ap_seg *ids, size_t n)
{
    PyObject *list = PyList_New((Py_ssize_t)n);
    size_t i;

    if (list == NULL) {
        return NULL;
    }
    for (i = 0; i < n; i++) {
        PyObject *v = PyLong_FromUnsignedLong((unsigned long)ids[i]);
        if (v == NULL) {
            Py_DECREF(list);
            return NULL;
        }
        PyList_SetItem(list, (Py_ssize_t)i, v);
    }
    return list;
}

/* A Python sequence of ints to a malloc'd id array. */
static ap_seg *list_to_ids(PyObject *seq, size_t *n)
{
    PyObject *fast = PySequence_Fast(seq, "expected a sequence of segment ids");
    Py_ssize_t len;
    Py_ssize_t i;
    ap_seg *ids;

    if (fast == NULL) {
        return NULL;
    }
    len = PySequence_Size(fast);
    ids = (ap_seg *)malloc(((size_t)len + 1) * sizeof(ap_seg));
    if (ids == NULL) {
        Py_DECREF(fast);
        PyErr_NoMemory();
        return NULL;
    }
    for (i = 0; i < len; i++) {
        PyObject *item = PySequence_GetItem(fast, i);
        unsigned long v;
        if (item == NULL) {
            free(ids);
            Py_DECREF(fast);
            return NULL;
        }
        v = PyLong_AsUnsignedLong(item);
        Py_DECREF(item);
        if (PyErr_Occurred()) {
            free(ids);
            Py_DECREF(fast);
            return NULL;
        }
        ids[i] = (ap_seg)v;
    }
    Py_DECREF(fast);
    *n = (size_t)len;
    return ids;
}

static PyObject *parse_sequence(PyObject *self, PyObject *args)
{
    PyObject *cap;
    const char *text;
    native_ctx *n;
    ap_seg stack[256];
    ap_seg *buf = stack;
    size_t len = 0;
    ap_status st;
    PyObject *res;

    (void)self;
    if (!PyArg_ParseTuple(args, "Os", &cap, &text) || (n = get_ctx(cap)) == NULL) {
        return NULL;
    }
    st = ap_parse_sequence(n->ctx, text, buf, 256, &len, NULL);
    if (st == AP_ERR_BUFFER_TOO_SMALL) {
        buf = (ap_seg *)malloc(len * sizeof(ap_seg));
        if (buf == NULL) {
            return PyErr_NoMemory();
        }
        st = ap_parse_sequence(n->ctx, text, buf, len, &len, NULL);
    }
    if (st != AP_OK) {
        if (buf != stack) {
            free(buf);
        }
        return raise_status(st, NULL, NULL);
    }
    res = ids_to_list(buf, len);
    if (buf != stack) {
        free(buf);
    }
    return res;
}

static PyObject *labels_tuple(char **labels, size_t n)
{
    PyObject *t = PyTuple_New((Py_ssize_t)n);
    size_t i;

    if (t == NULL) {
        return NULL;
    }
    for (i = 0; i < n; i++) {
        PyObject *s = PyUnicode_FromString(labels[i]);
        if (s == NULL) {
            Py_DECREF(t);
            return NULL;
        }
        PyTuple_SetItem(t, (Py_ssize_t)i, s);
    }
    return t;
}

static PyObject *seg_info(PyObject *self, PyObject *args)
{
    PyObject *cap;
    unsigned long id;
    native_ctx *n;
    const char *g = NULL;
    char **labels = NULL;
    size_t count = 0;
    int partial = 0;
    ap_status st;
    PyObject *t;

    (void)self;
    if (!PyArg_ParseTuple(args, "Ok", &cap, &id) || (n = get_ctx(cap)) == NULL) {
        return NULL;
    }
    st = ap_seg_grapheme(n->ctx, (ap_seg)id, &g);
    if (st == AP_OK) {
        st = ap_seg_is_partial(n->ctx, (ap_seg)id, &partial);
    }
    if (st == AP_OK) {
        st = ap_seg_labels(n->ctx, (ap_seg)id, &labels, &count);
    }
    if (st != AP_OK) {
        return raise_status(st, NULL, NULL);
    }
    t = labels_tuple(labels, count);
    ap_strings_free(labels, count);
    if (t == NULL) {
        return NULL;
    }
    return Py_BuildValue("(sNO)", g, t, partial ? Py_True : Py_False);
}

/* intern(ctx, grapheme) -> id (1.x features.sound), or
 * intern(ctx, grapheme, labels, partial) -> id (an explicit Sound) */
static PyObject *intern(PyObject *self, PyObject *args)
{
    PyObject *cap;
    const char *g;
    PyObject *labels = NULL;
    int partial = 0;
    native_ctx *n;
    ap_seg out = 0;
    ap_status st;

    (void)self;
    if (!PyArg_ParseTuple(args, "Os|Op", &cap, &g, &labels, &partial) || (n = get_ctx(cap)) == NULL) {
        return NULL;
    }
    if (labels == NULL || labels == Py_None) {
        st = ap_intern(n->ctx, g, &out);
    } else {
        PyObject *fast = PySequence_Fast(labels, "labels must be a sequence of str");
        Py_ssize_t len;
        Py_ssize_t i;
        const char **arr;
        if (fast == NULL) {
            return NULL;
        }
        len = PySequence_Size(fast);
        arr = (const char **)malloc(((size_t)len + 1) * sizeof(char *));
        if (arr == NULL) {
            Py_DECREF(fast);
            return PyErr_NoMemory();
        }
        for (i = 0; i < len; i++) {
            PyObject *item = PySequence_GetItem(fast, i); /* new ref; the list keeps it alive */
            arr[i] = item != NULL ? PyUnicode_AsUTF8AndSize(item, NULL) : NULL;
            Py_XDECREF(item);
            if (arr[i] == NULL) {
                free(arr);
                Py_DECREF(fast);
                return NULL;
            }
        }
        st = ap_intern_labels(n->ctx, g, arr, (size_t)len, partial, &out);
        free(arr);
        Py_DECREF(fast);
    }
    if (st != AP_OK) {
        return raise_status(st, NULL, NULL);
    }
    return PyLong_FromUnsignedLong((unsigned long)out);
}

static ap_rule *get_rule(PyObject *rcap, native_ctx *n)
{
    ap_rule *r = (ap_rule *)PyCapsule_GetPointer(rcap, RULE_NAME);

    if (r != NULL && get_ctx((PyObject *)PyCapsule_GetContext(rcap)) != n) {
        PyErr_SetString(PyExc_ValueError, "rule belongs to another context");
        return NULL;
    }
    return r;
}

static PyObject *do_forward(native_ctx *n, ap_rule *r, const ap_seg *in, size_t len)
{
    ap_seg stack[512];
    ap_seg *out = stack;
    size_t cap = 512;
    size_t w = 0;
    ap_status st = ap_forward(n->ctx, r, in, len, out, cap, &w);
    PyObject *res;

    if (st == AP_ERR_BUFFER_TOO_SMALL) {
        out = (ap_seg *)malloc(w * sizeof(ap_seg));
        if (out == NULL) {
            return PyErr_NoMemory();
        }
        cap = w;
        st = ap_forward(n->ctx, r, in, len, out, cap, &w);
    }
    if (st != AP_OK) {
        if (out != stack) {
            free(out);
        }
        return raise_status(st, NULL, PyExc_ValueError);
    }
    res = ids_to_list(out, w);
    if (out != stack) {
        free(out);
    }
    return res;
}

static PyObject *forward(PyObject *self, PyObject *args)
{
    PyObject *cap;
    PyObject *rcap;
    PyObject *seq;
    native_ctx *n;
    ap_rule *r;
    ap_seg *in;
    size_t len = 0;
    PyObject *res;

    (void)self;
    if (!PyArg_ParseTuple(args, "OOO", &cap, &rcap, &seq) || (n = get_ctx(cap)) == NULL
        || (r = get_rule(rcap, n)) == NULL) {
        return NULL;
    }
    if ((in = list_to_ids(seq, &len)) == NULL) {
        return NULL;
    }
    res = do_forward(n, r, in, len);
    free(in);
    return res;
}

/* forward_group(ctx, [rule, ...], [id]) -> [id]: the rules simultaneously */
static PyObject *forward_group(PyObject *self, PyObject *args)
{
    PyObject *cap, *rules, *seq, *fast, *res = NULL;
    native_ctx *n;
    const ap_rule **rs = NULL;
    ap_seg *in = NULL, *out = NULL;
    size_t len = 0, cap_out, w = 0;
    Py_ssize_t count, i;
    ap_status st;

    (void)self;
    if (!PyArg_ParseTuple(args, "OOO", &cap, &rules, &seq) || (n = get_ctx(cap)) == NULL) {
        return NULL;
    }
    fast = rules;
    if ((count = PySequence_Size(fast)) < 0) {
        return NULL;
    }
    Py_INCREF(fast);
    rs = (const ap_rule **)calloc((size_t)count + 1, sizeof(ap_rule *));
    if (rs == NULL) {
        Py_DECREF(fast);
        return PyErr_NoMemory();
    }
    for (i = 0; i < count; i++) {
        PyObject *item = PySequence_GetItem(fast, i);
        if (item == NULL) {
            goto done;
        }
        rs[i] = get_rule(item, n);
        Py_DECREF(item); /* the rule stays owned by the caller's list */
        if (rs[i] == NULL) {
            goto done;
        }
    }
    if ((in = list_to_ids(seq, &len)) == NULL) {
        goto done;
    }
    cap_out = len * 2 + 16;
    for (;;) {
        ap_seg *grown = (ap_seg *)realloc(out, cap_out * sizeof(ap_seg));
        if (grown == NULL) {
            PyErr_NoMemory();
            goto done;
        }
        out = grown;
        st = ap_forward_group(n->ctx, rs, (size_t)count, in, len, out, cap_out, &w);
        if (st == AP_ERR_BUFFER_TOO_SMALL) {
            cap_out = w;
            continue;
        }
        break;
    }
    if (st != AP_OK) {
        raise_status(st, NULL, PyExc_ValueError);
        goto done;
    }
    res = ids_to_list(out, w);
done:
    Py_DECREF(fast);
    free(rs);
    free(in);
    free(out);
    return res;
}

/* law_split(text) -> [rule text, ...] (see ap_law_split) */
static PyObject *law_split(PyObject *self, PyObject *args)
{
    const char *text;
    char **parts = NULL;
    size_t np = 0, i;
    PyObject *out;
    ap_status st;

    (void)self;
    if (!PyArg_ParseTuple(args, "s", &text)) {
        return NULL;
    }
    st = ap_law_split(text, &parts, &np);
    if (st != AP_OK) {
        PyErr_Format(PyExc_ValueError,
            "Cannot read law %s: sets of sequences must have the same number of alternatives, "
            "and a group no empty rule", text);
        return NULL;
    }
    out = PyList_New((Py_ssize_t)np);
    for (i = 0; out != NULL && i < np; i++) {
        PyObject *u = PyUnicode_FromString(parts[i]);
        if (u == NULL) {
            Py_CLEAR(out);
            break;
        }
        PyList_SetItem(out, (Py_ssize_t)i, u);
    }
    ap_strings_free(parts, np);
    return out;
}

static PyObject *forward_many(PyObject *self, PyObject *args)
{
    PyObject *cap;
    PyObject *rcap;
    PyObject *seqs;
    PyObject *fast;
    PyObject *out;
    native_ctx *n;
    ap_rule *r;
    Py_ssize_t count;
    Py_ssize_t i;

    (void)self;
    if (!PyArg_ParseTuple(args, "OOO", &cap, &rcap, &seqs) || (n = get_ctx(cap)) == NULL
        || (r = get_rule(rcap, n)) == NULL) {
        return NULL;
    }
    fast = PySequence_Fast(seqs, "expected a sequence of sequences");
    if (fast == NULL) {
        return NULL;
    }
    count = PySequence_Size(fast);
    out = PyList_New(count);
    if (out == NULL) {
        Py_DECREF(fast);
        return NULL;
    }
    for (i = 0; i < count; i++) {
        PyObject *item = PySequence_GetItem(fast, i);
        ap_seg *in;
        size_t len = 0;
        PyObject *res;
        if (item == NULL) {
            Py_DECREF(out);
            Py_DECREF(fast);
            return NULL;
        }
        in = list_to_ids(item, &len);
        Py_DECREF(item);
        if (in == NULL) {
            Py_DECREF(out);
            Py_DECREF(fast);
            return NULL;
        }
        res = do_forward(n, r, in, len);
        free(in);
        if (res == NULL) {
            Py_DECREF(out);
            Py_DECREF(fast);
            return NULL;
        }
        PyList_SetItem(out, i, res);
    }
    Py_DECREF(fast);
    return out;
}


/* ---- object fast paths ------------------------------------------------------
 * forward_objs/backward_objs take and return the 1.x Python objects directly:
 * a Sound's engine id is read from its `_ap_id` attribute and output ids are
 * mapped through the caller's id -> object list. Either returns None (no
 * exception) when an input has no id yet or an output id has no object yet;
 * the Python layer then interns or creates them and calls again. */

static PyObject *ap_id_name = NULL;

/* 1: ids filled; 0: some element has no id (no exception); -1: error */
static int objs_to_ids(PyObject *seq, PyObject *boundary_type, ap_seg **out, size_t *n)
{
    PyObject *fast = PySequence_Fast(seq, "expected a sequence");
    Py_ssize_t len;
    Py_ssize_t i;
    ap_seg *ids;

    if (fast == NULL) {
        return -1;
    }
    len = PySequence_Size(fast);
    ids = (ap_seg *)malloc(((size_t)len + 1) * sizeof(ap_seg));
    if (ids == NULL) {
        Py_DECREF(fast);
        PyErr_NoMemory();
        return -1;
    }
    for (i = 0; i < len; i++) {
        PyObject *item = PySequence_GetItem(fast, i);
        PyObject *v;
        int is_b;
        if (item == NULL) {
            free(ids);
            Py_DECREF(fast);
            return -1;
        }
        is_b = PyObject_IsInstance(item, boundary_type);
        if (is_b < 0) {
            Py_DECREF(item);
            free(ids);
            Py_DECREF(fast);
            return -1;
        }
        if (is_b) {
            ids[i] = AP_SEG_BOUNDARY;
            Py_DECREF(item);
            continue;
        }
        v = PyObject_GetAttr(item, ap_id_name);
        Py_DECREF(item);
        if (v == NULL) {
            PyErr_Clear();
            free(ids);
            Py_DECREF(fast);
            return 0;
        }
        ids[i] = (ap_seg)PyLong_AsUnsignedLong(v);
        Py_DECREF(v);
        if (PyErr_Occurred()) {
            free(ids);
            Py_DECREF(fast);
            return -1;
        }
    }
    Py_DECREF(fast);
    *out = ids;
    *n = (size_t)len;
    return 1;
}

/* A tuple of objects for ids, or NULL with no exception when one is missing. */
static PyObject *ids_to_objs(const ap_seg *ids, size_t n, PyObject *objects)
{
    PyObject *t = PyTuple_New((Py_ssize_t)n);
    Py_ssize_t have = PyList_Size(objects);
    size_t i;

    if (t == NULL) {
        return NULL;
    }
    for (i = 0; i < n; i++) {
        PyObject *o;
        if ((Py_ssize_t)ids[i] >= have || (o = PyList_GetItem(objects, (Py_ssize_t)ids[i])) == NULL
            || o == Py_None) {
            PyErr_Clear();
            Py_DECREF(t);
            return NULL;
        }
        Py_INCREF(o);
        PyTuple_SetItem(t, (Py_ssize_t)i, o);
    }
    return t;
}

static PyObject *forward_objs(PyObject *self, PyObject *args)
{
    PyObject *cap;
    PyObject *rcap;
    PyObject *seq;
    PyObject *objects;
    PyObject *btype;
    native_ctx *n;
    ap_rule *r;
    ap_seg *in = NULL;
    size_t len = 0;
    ap_seg stack[512];
    ap_seg *out = stack;
    size_t w = 0;
    ap_status st;
    int got;
    PyObject *res;

    (void)self;
    if (!PyArg_ParseTuple(args, "OOOOO", &cap, &rcap, &seq, &objects, &btype) || (n = get_ctx(cap)) == NULL
        || (r = get_rule(rcap, n)) == NULL) {
        return NULL;
    }
    got = objs_to_ids(seq, btype, &in, &len);
    if (got <= 0) {
        if (got < 0) {
            return NULL;
        }
        Py_RETURN_NONE;
    }
    st = ap_forward(n->ctx, r, in, len, out, 512, &w);
    if (st == AP_ERR_BUFFER_TOO_SMALL) {
        out = (ap_seg *)malloc(w * sizeof(ap_seg));
        if (out == NULL) {
            free(in);
            return PyErr_NoMemory();
        }
        st = ap_forward(n->ctx, r, in, len, out, w, &w);
    }
    free(in);
    if (st != AP_OK) {
        if (out != stack) {
            free(out);
        }
        return raise_status(st, NULL, PyExc_ValueError);
    }
    res = ids_to_objs(out, w, objects);
    if (res == NULL && !PyErr_Occurred()) {
        /* new segments: hand back the ids for the Python layer to map */
        res = ids_to_list(out, w);
    }
    if (out != stack) {
        free(out);
    }
    return res;
}

static PyObject *backward(PyObject *self, PyObject *args)
{
    PyObject *cap;
    PyObject *rcap;
    PyObject *seq;
    native_ctx *n;
    ap_rule *r;
    ap_seg *in;
    size_t len = 0;
    ap_candidates *c = NULL;
    ap_status st;
    PyObject *out;
    size_t i;

    (void)self;
    if (!PyArg_ParseTuple(args, "OOO", &cap, &rcap, &seq) || (n = get_ctx(cap)) == NULL
        || (r = get_rule(rcap, n)) == NULL) {
        return NULL;
    }
    if ((in = list_to_ids(seq, &len)) == NULL) {
        return NULL;
    }
    st = ap_backward(n->ctx, r, in, len, &c);
    free(in);
    if (st != AP_OK) {
        return raise_status(st, NULL, PyExc_IndexError);
    }
    out = PyList_New((Py_ssize_t)ap_candidates_count(c));
    if (out == NULL) {
        ap_candidates_free(c);
        return NULL;
    }
    for (i = 0; i < ap_candidates_count(c); i++) {
        const ap_seg *s;
        size_t sl;
        PyObject *l;
        ap_candidates_get(c, i, &s, &sl);
        l = ids_to_list(s, sl);
        if (l == NULL) {
            Py_DECREF(out);
            ap_candidates_free(c);
            return NULL;
        }
        PyList_SetItem(out, (Py_ssize_t)i, l);
    }
    ap_candidates_free(c);
    return out;
}


static PyObject *backward_objs(PyObject *self, PyObject *args)
{
    PyObject *cap;
    PyObject *rcap;
    PyObject *seq;
    PyObject *objects;
    PyObject *btype;
    native_ctx *n;
    ap_rule *r;
    ap_seg *in = NULL;
    size_t len = 0;
    ap_candidates *c = NULL;
    ap_status st;
    int got;
    PyObject *out;
    size_t i;
    int complete = 1;

    (void)self;
    if (!PyArg_ParseTuple(args, "OOOOO", &cap, &rcap, &seq, &objects, &btype) || (n = get_ctx(cap)) == NULL
        || (r = get_rule(rcap, n)) == NULL) {
        return NULL;
    }
    got = objs_to_ids(seq, btype, &in, &len);
    if (got <= 0) {
        if (got < 0) {
            return NULL;
        }
        Py_RETURN_NONE;
    }
    st = ap_backward(n->ctx, r, in, len, &c);
    free(in);
    if (st != AP_OK) {
        return raise_status(st, NULL, PyExc_IndexError);
    }
    out = PyList_New((Py_ssize_t)ap_candidates_count(c));
    if (out == NULL) {
        ap_candidates_free(c);
        return NULL;
    }
    for (i = 0; i < ap_candidates_count(c); i++) {
        const ap_seg *sq;
        size_t sl;
        PyObject *t = NULL;
        ap_candidates_get(c, i, &sq, &sl);
        if (complete) {
            t = ids_to_objs(sq, sl, objects);
            if (t == NULL && PyErr_Occurred()) {
                Py_DECREF(out);
                ap_candidates_free(c);
                return NULL;
            }
            if (t == NULL) {
                complete = 0;
            }
        }
        if (t == NULL) {
            t = ids_to_list(sq, sl); /* the Python layer maps new ids */
            if (t == NULL) {
                Py_DECREF(out);
                ap_candidates_free(c);
                return NULL;
            }
        }
        PyList_SetItem(out, (Py_ssize_t)i, t);
    }
    ap_candidates_free(c);
    return out;
}

static PyObject *grapheme_features(PyObject *self, PyObject *args)
{
    PyObject *cap;
    const char *g;
    native_ctx *n;
    char **labels = NULL;
    size_t count = 0;
    int found = 0;
    ap_status st;
    PyObject *t;

    (void)self;
    if (!PyArg_ParseTuple(args, "Os", &cap, &g) || (n = get_ctx(cap)) == NULL) {
        return NULL;
    }
    st = ap_grapheme_features(n->ctx, g, &labels, &count, &found);
    if (st != AP_OK) {
        return raise_status(st, NULL, NULL);
    }
    if (!found) {
        Py_RETURN_NONE;
    }
    t = labels_tuple(labels, count);
    ap_strings_free(labels, count);
    return t;
}

/* ---- derivations ---- */

static void cascade_destroy(PyObject *capsule)
{
    ap_cascade *c = (ap_cascade *)PyCapsule_GetPointer(capsule, CASCADE_NAME);
    PyObject *ctx = (PyObject *)PyCapsule_GetContext(capsule);

    ap_cascade_free(c);
    Py_XDECREF(ctx);
}

static ap_cascade *get_cascade(PyObject *ccap, native_ctx *n)
{
    ap_cascade *c = (ap_cascade *)PyCapsule_GetPointer(ccap, CASCADE_NAME);

    if (c != NULL && get_ctx((PyObject *)PyCapsule_GetContext(ccap)) != n) {
        PyErr_SetString(PyExc_ValueError, "cascade belongs to another context");
        return NULL;
    }
    return c;
}

static const char *opt_str(PyObject *t, Py_ssize_t i)
{
    PyObject *o = PyTuple_GetItem(t, i);
    return (o == NULL || o == Py_None) ? "" : PyUnicode_AsUTF8AndSize(o, NULL);
}

/* a sequence of str as a borrowed C array (the strings live while `seq` does);
 * NULL with an exception set on error; *n = 0 and a non-NULL dummy for None */
static const char **str_array(PyObject *seq, size_t *n)
{
    Py_ssize_t len, i;
    const char **v;

    *n = 0;
    if (seq == NULL || seq == Py_None) {
        return (const char **)calloc(1, sizeof(char *));
    }
    if ((len = PySequence_Size(seq)) < 0) {
        return NULL;
    }
    v = (const char **)calloc((size_t)len + 1, sizeof(char *));
    if (v == NULL) {
        PyErr_NoMemory();
        return NULL;
    }
    for (i = 0; i < len; i++) {
        PyObject *t = PySequence_GetItem(seq, i);
        if (t == NULL || !PyUnicode_Check(t)) {
            Py_XDECREF(t);
            free(v);
            if (!PyErr_Occurred()) {
                PyErr_SetString(PyExc_TypeError, "tags are strings");
            }
            return NULL;
        }
        v[i] = PyUnicode_AsUTF8AndSize(t, NULL);
        Py_DECREF(t); /* the sequence keeps the str alive */
        if (v[i] == NULL) {
            free(v);
            return NULL;
        }
    }
    *n = (size_t)len;
    return v;
}

/* cascade_new(ctx, name, [(rule, id, source, locus, note), ...]) -> capsule */
static PyObject *cascade_new(PyObject *self, PyObject *args)
{
    PyObject *cap, *laws, *fast, *ccap;
    const char *name;
    native_ctx *n;
    ap_cascade *c = NULL;
    ap_status st;
    Py_ssize_t i, len;
    Py_ssize_t max_onset = 0;

    (void)self;
    if (!PyArg_ParseTuple(args, "OsO|n", &cap, &name, &laws, &max_onset) || (n = get_ctx(cap)) == NULL) {
        return NULL;
    }
    if (max_onset < 0) {
        PyErr_SetString(PyExc_ValueError, "max_onset must be at least 1");
        return NULL;
    }
    fast = laws;
    if ((len = PySequence_Size(fast)) < 0) {
        return NULL;
    }
    Py_INCREF(fast);
    st = ap_cascade_new(name, &c);
    if (st != AP_OK) {
        Py_DECREF(fast);
        return raise_status(st, NULL, NULL);
    }
    if (max_onset > 0 && (st = ap_cascade_set_max_onset(c, (size_t)max_onset)) != AP_OK) {
        raise_status(st, NULL, NULL);
        goto fail;
    }
    for (i = 0; i < len; i++) {
        PyObject *t = PySequence_GetItem(fast, i);
        const char *f[5];
        Py_ssize_t k;
        ap_diagnosis d;
        if (t == NULL) {
            goto fail;
        }
        if (!PyTuple_Check(t) || (PyTuple_Size(t) != 5 && PyTuple_Size(t) != 7
                                  && PyTuple_Size(t) != 8 && PyTuple_Size(t) != 9)) {
            Py_DECREF(t);
            PyErr_SetString(PyExc_TypeError, "a law is (rule, id, source, locus, note[, only, unless[, flags[, prob]]])");
            goto fail;
        }
        for (k = 0; k < 5; k++) {
            if ((f[k] = opt_str(t, k)) == NULL) {
                Py_DECREF(t);
                goto fail;
            }
        }
        memset(&d, 0, sizeof(d));
        st = ap_cascade_add(c, n->ctx, f[0], f[1], f[2], f[3], f[4], &d);
        if (st == AP_OK && PyTuple_Size(t) >= 7) {
            size_t no = 0, nu = 0;
            const char **only = str_array(PyTuple_GetItem(t, 5), &no);
            const char **unless = only != NULL ? str_array(PyTuple_GetItem(t, 6), &nu) : NULL;
            if (only == NULL || unless == NULL) {
                free((void *)only);
                Py_DECREF(t);
                goto fail;
            }
            st = ap_cascade_set_law_tags(c, (size_t)i, only, no, unless, nu);
            free((void *)only);
            free((void *)unless);
            if (st != AP_OK) {
                Py_DECREF(t);
                raise_status(st, NULL, NULL);
                goto fail;
            }
        }
        if (st == AP_OK && PyTuple_Size(t) >= 8) {
            unsigned long fl = PyLong_AsUnsignedLong(PyTuple_GetItem(t, 7));
            if (fl == (unsigned long)-1 && PyErr_Occurred()) {
                Py_DECREF(t);
                goto fail;
            }
            if (fl != 0ul) {
                st = ap_cascade_set_law_flags(c, (size_t)i, (unsigned int)fl);
                if (st != AP_OK) {
                    Py_DECREF(t);
                    raise_status(st, NULL, NULL);
                    goto fail;
                }
            }
        }
        if (PyTuple_Size(t) >= 9) {
            double pr = PyFloat_AsDouble(PyTuple_GetItem(t, 8));
            if (pr == -1.0 && PyErr_Occurred()) {
                Py_DECREF(t);
                goto fail;
            }
            st = ap_cascade_set_law_prob(c, (size_t)i, pr);
            if (st != AP_OK) {
                Py_DECREF(t);
                raise_status(st, NULL, NULL);
                goto fail;
            }
        }
        Py_DECREF(t);
        if (st != AP_OK) {
            raise_status(st, &d, NULL);
            goto fail;
        }
    }
    Py_DECREF(fast);
    ccap = PyCapsule_New(c, CASCADE_NAME, cascade_destroy);
    if (ccap == NULL) {
        ap_cascade_free(c);
        return NULL;
    }
    Py_INCREF(cap);
    PyCapsule_SetContext(ccap, cap);
    return ccap;
fail:
    Py_DECREF(fast);
    ap_cascade_free(c);
    return NULL;
}

static PyObject *stages_list(const ap_derivation *d)
{
    size_t i, count = ap_derivation_stage_count(d);
    PyObject *out = PyList_New((Py_ssize_t)count);

    if (out == NULL) {
        return NULL;
    }
    for (i = 0; i < count; i++) {
        const ap_seg *s;
        size_t sl;
        PyObject *l;
        ap_derivation_stage(d, i, &s, &sl);
        if ((l = ids_to_list(s, sl)) == NULL) {
            Py_DECREF(out);
            return NULL;
        }
        PyList_SetItem(out, (Py_ssize_t)i, l);
    }
    return out;
}

/* cascade_derive(ctx, cascade, ids) -> [stage ids, ...] */
static PyObject *cascade_derive(PyObject *self, PyObject *args)
{
    PyObject *cap, *ccap, *seq, *out, *tags = NULL;
    native_ctx *n;
    ap_cascade *c;
    ap_seg *in;
    size_t len = 0, nt = 0;
    const char **tv;
    ap_derivation *d = NULL;
    ap_status st;

    (void)self;
    if (!PyArg_ParseTuple(args, "OOO|O", &cap, &ccap, &seq, &tags) || (n = get_ctx(cap)) == NULL
        || (c = get_cascade(ccap, n)) == NULL || (tv = str_array(tags, &nt)) == NULL) {
        return NULL;
    }
    if ((in = list_to_ids(seq, &len)) == NULL) {
        free((void *)tv);
        return NULL;
    }
    st = ap_cascade_derive_tagged(n->ctx, c, in, len, tv, nt, &d);
    free((void *)tv);
    free(in);
    if (st != AP_OK) {
        return raise_status(st, NULL, PyExc_IndexError);
    }
    out = stages_list(d);
    ap_derivation_free(d);
    return out;
}

/* cascade_antecedents(ctx, cascade, ids, limit[, tags[, max_latents]]) -> ([form ids, ...], complete) */
static PyObject *cascade_antecedents(PyObject *self, PyObject *args)
{
    PyObject *cap, *ccap, *seq, *out, *tags = NULL;
    native_ctx *n;
    ap_cascade *c;
    ap_seg *in;
    size_t len = 0, i, nt = 0;
    const char **tv;
    unsigned long limit, max_latents = 0;
    ap_candidates *cands = NULL;
    int complete = 0;
    ap_status st;

    (void)self;
    if (!PyArg_ParseTuple(args, "OOOk|Ok", &cap, &ccap, &seq, &limit, &tags, &max_latents)
        || (n = get_ctx(cap)) == NULL || (c = get_cascade(ccap, n)) == NULL
        || (tv = str_array(tags, &nt)) == NULL) {
        return NULL;
    }
    if ((in = list_to_ids(seq, &len)) == NULL) {
        free((void *)tv);
        return NULL;
    }
    if (max_latents > 0) {
        st = ap_cascade_antecedents_latent(
            n->ctx, c, in, len, tv, nt, (size_t)max_latents, (size_t)limit, &cands, &complete);
    } else {
        st = ap_cascade_antecedents_tagged(n->ctx, c, in, len, tv, nt, (size_t)limit, &cands, &complete);
    }
    free((void *)tv);
    free(in);
    if (st != AP_OK) {
        return raise_status(st, NULL, PyExc_IndexError);
    }
    out = PyList_New((Py_ssize_t)ap_candidates_count(cands));
    for (i = 0; out != NULL && i < ap_candidates_count(cands); i++) {
        const ap_seg *s;
        size_t sl;
        PyObject *l;
        ap_candidates_get(cands, i, &s, &sl);
        if ((l = ids_to_list(s, sl)) == NULL) {
            Py_CLEAR(out);
            break;
        }
        PyList_SetItem(out, (Py_ssize_t)i, l);
    }
    ap_candidates_free(cands);
    if (out == NULL) {
        return NULL;
    }
    return Py_BuildValue("(NO)", out, complete ? Py_True : Py_False);
}

static PyObject *seg_or_none(ap_seg s)
{
    if (s == AP_SEG_GAP) {
        Py_RETURN_NONE;
    }
    return PyLong_FromUnsignedLong((unsigned long)s);
}

/* cascade_check(ctx, cascade, proto ids, attested ids, gap)
 *   -> (stages, attested ids, [(position, derived|None, attested|None, left, right), ...]) */
static PyObject *cascade_check(PyObject *self, PyObject *args)
{
    PyObject *cap, *ccap, *pseq, *aseq, *stages = NULL, *att = NULL, *res = NULL, *tags = NULL;
    native_ctx *n;
    ap_cascade *c;
    ap_seg *p, *a;
    size_t plen = 0, alen = 0, i, nt = 0;
    const char **tv;
    double gap;
    ap_check *ch = NULL;
    ap_status st;
    const ap_seg *as;
    size_t asl;

    (void)self;
    if (!PyArg_ParseTuple(args, "OOOOd|O", &cap, &ccap, &pseq, &aseq, &gap, &tags) || (n = get_ctx(cap)) == NULL
        || (c = get_cascade(ccap, n)) == NULL || (tv = str_array(tags, &nt)) == NULL) {
        return NULL;
    }
    if ((p = list_to_ids(pseq, &plen)) == NULL) {
        free((void *)tv);
        return NULL;
    }
    if ((a = list_to_ids(aseq, &alen)) == NULL) {
        free((void *)tv);
        free(p);
        return NULL;
    }
    st = ap_cascade_check_tagged(n->ctx, c, p, plen, a, alen, tv, nt, gap, &ch);
    free((void *)tv);
    free(p);
    free(a);
    if (st != AP_OK) {
        return raise_status(st, NULL, PyExc_IndexError);
    }
    stages = stages_list(ap_check_derivation(ch));
    ap_check_attested(ch, &as, &asl);
    att = ids_to_list(as, asl);
    res = PyList_New((Py_ssize_t)ap_check_residue_count(ch));
    for (i = 0; res != NULL && i < ap_check_residue_count(ch); i++) {
        ap_residue r;
        PyObject *t;
        ap_check_residue(ch, i, &r);
        t = Py_BuildValue("(nNNkk)", (Py_ssize_t)r.position, seg_or_none(r.derived), seg_or_none(r.attested),
                          (unsigned long)r.left, (unsigned long)r.right);
        if (t == NULL) {
            Py_CLEAR(res);
            break;
        }
        PyList_SetItem(res, (Py_ssize_t)i, t);
    }
    ap_check_free(ch);
    if (stages == NULL || att == NULL || res == NULL) {
        Py_XDECREF(stages);
        Py_XDECREF(att);
        Py_XDECREF(res);
        return NULL;
    }
    return Py_BuildValue("(NNN)", stages, att, res);
}

static PyObject *str_tuple(const char *const *v, size_t n)
{
    PyObject *t = PyTuple_New((Py_ssize_t)n);
    size_t i;
    for (i = 0; t != NULL && i < n; i++) {
        PyObject *u = PyUnicode_FromString(v[i]);
        if (u == NULL) {
            Py_CLEAR(t);
            break;
        }
        PyTuple_SetItem(t, (Py_ssize_t)i, u);
    }
    return t;
}

static PyObject *induce_score(const ap_induction *ind, size_t i, const ap_induce_score *s, ap_induce_list g,
                              ap_induce_list b)
{
    const char *const *gv, *const *bv;
    size_t gn, bn;
    ap_induction_candidate_sets(ind, i, g, &gv, &gn);
    ap_induction_candidate_sets(ind, i, b, &bv, &bn);
    return Py_BuildValue("(nNNnn)", (Py_ssize_t)s->sets, str_tuple(gv, gn), str_tuple(bv, bn),
                         (Py_ssize_t)s->residue_removed, (Py_ssize_t)s->residue_created);
}

/* induce(ctx, cascade, [(set id, proto ids, attested ids)], held-out ids,
 *        [(class, [members])], universe size, min_support, top[, kinds bitmask[, environments bitmask]])
 * -> (train ids, held-out ids, train regular, held-out regular, examined,
 *     [(rule, derived, attested, left, right, generality, tied, support,
 *       train score, held-out score | None, [(left, right)])],
 *     [(derived, attested, support)]) */

/* I4: (position, tied positions, train, held or None, earlier, later,
 * reordering or None); a score is (sets, gained, broken, removed, created);
 * the reordering is (evaluated, interacting, orders, tied, improves, train,
 * held or None, order or None, direct). None when not placed. */
static PyObject *score5(const ap_induce_score *s)
{
    return Py_BuildValue("(nnnnn)", (Py_ssize_t)s->sets, (Py_ssize_t)s->gained, (Py_ssize_t)s->broken,
                         (Py_ssize_t)s->residue_removed, (Py_ssize_t)s->residue_created);
}

static PyObject *placement_tuple(const ap_induction *ind, size_t k)
{
    ap_induce_placement pl;
    ap_induce_reordering ro;
    PyObject *tied, *ro_obj, *held, *alt;
    size_t j;
    if (ap_induction_candidate_placement(ind, k, &pl) != AP_OK) {
        Py_RETURN_NONE;
    }
    tied = PyTuple_New((Py_ssize_t)pl.tied);
    for (j = 0; tied != NULL && j < pl.tied; j++) {
        size_t pos = 0;
        ap_induction_candidate_tied_position(ind, k, j, &pos);
        PyTuple_SetItem(tied, (Py_ssize_t)j, PyLong_FromSize_t(pos));
    }
    if (ap_induction_candidate_reordering(ind, k, &ro) == AP_OK) {
        PyObject *order;
        size_t law = 0;
        if (ro.evaluated) {
            Py_ssize_t m = 0;
            while (ap_induction_candidate_reorder_law(ind, k, (size_t)m, &law) == AP_OK) {
                m++;
            }
            order = PyTuple_New(m);
            for (j = 0; order != NULL && j < (size_t)m; j++) {
                ap_induction_candidate_reorder_law(ind, k, j, &law);
                PyTuple_SetItem(order, (Py_ssize_t)j, PyLong_FromSize_t(law));
            }
        } else {
            Py_INCREF(Py_None);
            order = Py_None;
        }
        if (ro.has_held_out) {
            held = score5(&ro.held_out);
        } else {
            Py_INCREF(Py_None);
            held = Py_None;
        }
        ro_obj = order == NULL ? NULL
            : Py_BuildValue("(innniNNNn)", ro.evaluated, (Py_ssize_t)ro.interacting, (Py_ssize_t)ro.orders,
                            (Py_ssize_t)ro.tied, ro.improves, score5(&ro.train), held, order,
                            (Py_ssize_t)ro.direct);
    } else {
        Py_INCREF(Py_None);
        ro_obj = Py_None;
    }
    if (pl.has_held_out) {
        held = score5(&pl.held_out);
    } else {
        Py_INCREF(Py_None);
        held = Py_None;
    }
    alt = PyTuple_New((Py_ssize_t)pl.alt_tied);
    for (j = 0; alt != NULL && j < pl.alt_tied; j++) {
        size_t pos = 0;
        ap_induction_candidate_alt_tied_position(ind, k, j, &pos);
        PyTuple_SetItem(alt, (Py_ssize_t)j, PyLong_FromSize_t(pos));
    }
    if (tied == NULL || ro_obj == NULL || alt == NULL) {
        Py_XDECREF(tied);
        Py_XDECREF(ro_obj);
        Py_XDECREF(held);
        Py_XDECREF(alt);
        return NULL;
    }
    return Py_BuildValue("(nNNN(nnnn)(nnnn)NzzN)", (Py_ssize_t)pl.position, tied, score5(&pl.train), held,
                         (Py_ssize_t)pl.earlier[0], (Py_ssize_t)pl.earlier[1], (Py_ssize_t)pl.earlier[2],
                         (Py_ssize_t)pl.earlier[3], (Py_ssize_t)pl.later[0], (Py_ssize_t)pl.later[1],
                         (Py_ssize_t)pl.later[2], (Py_ssize_t)pl.later[3], ro_obj, pl.end_rule, pl.alt_rule,
                         alt);
}

static PyObject *induce(PyObject *self, PyObject *args)
{
    PyObject *cap, *ccap, *rows, *held, *classes, *res = NULL, *cands = NULL, *unind = NULL;
    Py_ssize_t universe, min_support, top, i, nrows, ncls;
    unsigned int kinds = AP_INDUCE_SUBSTITUTION | AP_INDUCE_DELETION;
    unsigned int environments = AP_INDUCE_ENV_CLASSES;
    int place = 0;
    Py_ssize_t reorder_top = 0, max_reorder = 8;
    native_ctx *n;
    ap_cascade *c;
    ap_reflex_table *t = NULL;
    ap_class_pack *pack = NULL;
    ap_induction *ind = NULL;
    ap_induce_options o;
    const char **hv = NULL;
    size_t nh = 0, k;
    ap_status st = AP_OK;

    (void)self;
    if (!PyArg_ParseTuple(args, "OOOOOnnn|IIpnn", &cap, &ccap, &rows, &held, &classes, &universe, &min_support,
                          &top, &kinds, &environments, &place, &reorder_top, &max_reorder)
        || (n = get_ctx(cap)) == NULL || (c = get_cascade(ccap, n)) == NULL) {
        return NULL;
    }
    if (universe < 0 || min_support < 1 || top < 1 || reorder_top < 0 || max_reorder < 0) {
        PyErr_SetString(PyExc_ValueError, "universe, min_support and top out of range");
        return NULL;
    }
    if (ap_reflex_table_new(&t) != AP_OK || ap_class_pack_new((size_t)universe, &pack) != AP_OK) {
        ap_reflex_table_free(t);
        return PyErr_NoMemory();
    }
    if ((nrows = PySequence_Size(rows)) < 0) {
        goto fail;
    }
    for (i = 0; i < nrows; i++) {
        PyObject *r = PySequence_GetItem(rows, i), *sid, *pr, *at;
        ap_seg *p = NULL, *a = NULL;
        size_t pl = 0, al = 0;
        const char *sv;
        if (r == NULL) {
            goto fail;
        }
        sid = PySequence_GetItem(r, 0);
        pr = PySequence_GetItem(r, 1);
        at = PySequence_GetItem(r, 2);
        Py_DECREF(r);
        sv = sid == NULL ? NULL : PyUnicode_AsUTF8AndSize(sid, NULL);
        if (sv != NULL && pr != NULL && at != NULL && (p = list_to_ids(pr, &pl)) != NULL
            && (a = list_to_ids(at, &al)) != NULL) {
            st = ap_reflex_table_add(t, sv, p, pl, a, al);
        }
        free(p);
        free(a);
        Py_XDECREF(pr);
        Py_XDECREF(at);
        Py_XDECREF(sid);
        if (PyErr_Occurred()) {
            goto fail;
        }
        if (st != AP_OK) {
            raise_status(st, NULL, PyExc_ValueError);
            goto fail;
        }
    }
    if ((ncls = PySequence_Size(classes)) < 0) {
        goto fail;
    }
    for (i = 0; i < ncls; i++) {
        PyObject *r = PySequence_GetItem(classes, i), *name = NULL, *mem = NULL;
        const char **mv = NULL;
        const char *nm = NULL;
        size_t nm_count = 0;
        if (r == NULL) {
            goto fail;
        }
        name = PySequence_GetItem(r, 0);
        mem = PySequence_GetItem(r, 1);
        Py_DECREF(r);
        if (name != NULL) {
            nm = PyUnicode_AsUTF8AndSize(name, NULL);
        }
        if (nm != NULL && mem != NULL) {
            mv = str_array(mem, &nm_count);
        }
        if (mv != NULL) {
            st = ap_class_pack_add(pack, nm, mv, nm_count);
        }
        free((void *)mv);
        Py_XDECREF(name);
        Py_XDECREF(mem);
        if (PyErr_Occurred()) {
            goto fail;
        }
        if (st != AP_OK) {
            raise_status(st, NULL, PyExc_ValueError);
            goto fail;
        }
    }
    if ((hv = str_array(held, &nh)) == NULL) {
        goto fail;
    }
    ap_induce_options_init(&o);
    o.min_support = (size_t)min_support;
    o.top = (size_t)top;
    o.kinds = kinds;
    o.environments = environments;
    o.place = place;
    o.reorder_top = (size_t)reorder_top;
    o.max_reorder = (size_t)max_reorder;
    st = ap_induce(n->ctx, c, t, hv, nh, pack, &o, &ind);
    if (st != AP_OK) {
        raise_status(st, NULL, PyExc_ValueError);
        goto fail;
    }
    cands = PyList_New((Py_ssize_t)ap_induction_candidate_count(ind));
    for (k = 0; cands != NULL && k < ap_induction_candidate_count(ind); k++) {
        ap_induce_candidate cd;
        const char *const *sv;
        size_t sn, j;
        PyObject *occ, *item, *heldsc, *mems, *plc, *rivals;
        ap_induction_candidate(ind, k, &cd);
        plc = placement_tuple(ind, k);
        rivals = PyTuple_New((Py_ssize_t)ap_induction_candidate_rival_count(ind, k));
        for (j = 0; rivals != NULL && j < ap_induction_candidate_rival_count(ind, k); j++) {
            size_t other = 0;
            ap_induction_candidate_rival(ind, k, j, &other);
            PyTuple_SetItem(rivals, (Py_ssize_t)j, PyLong_FromSize_t(other));
        }
        mems = PyList_New((Py_ssize_t)ap_induction_candidate_member_count(ind, k));
        for (j = 0; mems != NULL && j < ap_induction_candidate_member_count(ind, k); j++) {
            const char *md, *ma;
            size_t mt, mh;
            PyObject *e;
            ap_induction_candidate_member(ind, k, j, &md, &ma, &mt, &mh);
            if ((e = Py_BuildValue("(ssnn)", md, ma, (Py_ssize_t)mt, (Py_ssize_t)mh)) == NULL) {
                Py_CLEAR(mems);
                break;
            }
            PyList_SetItem(mems, (Py_ssize_t)j, e);
        }
        ap_induction_candidate_sets(ind, k, AP_INDUCE_SUPPORT, &sv, &sn);
        occ = PyList_New((Py_ssize_t)ap_induction_occurrence_count(ind, cd.pattern));
        for (j = 0; occ != NULL && j < ap_induction_occurrence_count(ind, cd.pattern); j++) {
            const char *os, *ol, *orr;
            PyObject *e;
            ap_induction_occurrence(ind, cd.pattern, j, &os, &ol, &orr);
            if ((e = Py_BuildValue("(ss)", ol, orr)) == NULL) {
                Py_CLEAR(occ);
                break;
            }
            PyList_SetItem(occ, (Py_ssize_t)j, e);
        }
        if (cd.has_held_out) {
            heldsc = induce_score(ind, k, &cd.held_out, AP_INDUCE_HELD_OUT_GAINED, AP_INDUCE_HELD_OUT_BROKEN);
        } else {
            Py_INCREF(Py_None);
            heldsc = Py_None;
        }
        item = occ == NULL || heldsc == NULL || mems == NULL || plc == NULL || rivals == NULL ? NULL
            : Py_BuildValue("(sssssnnNNNNkNNN)", cd.rule, cd.derived, cd.attested, cd.left, cd.right,
                            (Py_ssize_t)cd.generality, (Py_ssize_t)cd.tied, str_tuple(sv, sn),
                            induce_score(ind, k, &cd.train, AP_INDUCE_TRAIN_GAINED, AP_INDUCE_TRAIN_BROKEN),
                            heldsc, occ, (unsigned long)ap_induction_candidate_kind(ind, k), mems, plc, rivals);
        if (item == NULL) {
            if (occ == NULL || heldsc == NULL || mems == NULL || plc == NULL || rivals == NULL) {
                Py_XDECREF(occ);
                Py_XDECREF(heldsc);
                Py_XDECREF(mems);
                Py_XDECREF(plc);
                Py_XDECREF(rivals);
            }
            Py_CLEAR(cands);
            break;
        }
        PyList_SetItem(cands, (Py_ssize_t)k, item);
    }
    unind = cands == NULL ? NULL : PyList_New((Py_ssize_t)ap_induction_uninduced_count(ind));
    for (k = 0; unind != NULL && k < ap_induction_uninduced_count(ind); k++) {
        const char *d, *a, *const *sv;
        size_t sn;
        PyObject *e;
        ap_induction_uninduced(ind, k, &d, &a, &sv, &sn);
        if ((e = Py_BuildValue("(ssN)", d, a, str_tuple(sv, sn))) == NULL) {
            Py_CLEAR(unind);
            break;
        }
        PyList_SetItem(unind, (Py_ssize_t)k, e);
    }
    if (cands != NULL && unind != NULL) {
        const char *const *tv, *const *hv2;
        size_t tn, hn;
        ap_induction_sets(ind, AP_INDUCE_TRAIN_SETS, &tv, &tn);
        ap_induction_sets(ind, AP_INDUCE_HELD_OUT_SETS, &hv2, &hn);
        res = Py_BuildValue("(NNnnnNN)", str_tuple(tv, tn), str_tuple(hv2, hn),
                            (Py_ssize_t)ap_induction_regular(ind, 0), (Py_ssize_t)ap_induction_regular(ind, 1),
                            (Py_ssize_t)ap_induction_examined(ind), cands, unind);
        cands = unind = NULL;
    }
fail:
    Py_XDECREF(cands);
    Py_XDECREF(unind);
    free((void *)hv);
    ap_induction_free(ind);
    ap_class_pack_free(pack);
    ap_reflex_table_free(t);
    return res;
}

static PyObject *segment_distance(PyObject *self, PyObject *args)
{
    PyObject *cap;
    const char *a, *b;
    native_ctx *n;
    double d = 1.0;
    int comparable = 0;
    ap_status st;

    (void)self;
    if (!PyArg_ParseTuple(args, "Oss", &cap, &a, &b) || (n = get_ctx(cap)) == NULL) {
        return NULL;
    }
    st = ap_segment_distance(n->ctx, a, b, &d, &comparable);
    if (st != AP_OK) {
        return raise_status(st, NULL, NULL);
    }
    if (!comparable) {
        Py_RETURN_NONE;
    }
    return PyFloat_FromDouble(d);
}

static PyObject *class_features(PyObject *self, PyObject *args)
{
    PyObject *cap;
    const char *g;
    native_ctx *n;
    char **labels = NULL;
    size_t count = 0;
    int found = 0;
    ap_status st;
    PyObject *t;

    (void)self;
    if (!PyArg_ParseTuple(args, "Os", &cap, &g) || (n = get_ctx(cap)) == NULL) {
        return NULL;
    }
    st = ap_class_features(n->ctx, g, &labels, &count, &found);
    if (st != AP_OK) {
        return raise_status(st, NULL, NULL);
    }
    if (!found) {
        Py_RETURN_NONE;
    }
    t = labels_tuple(labels, count);
    ap_strings_free(labels, count);
    return t;
}

static PyObject *features_grapheme(PyObject *self, PyObject *args)
{
    PyObject *cap;
    PyObject *labels;
    PyObject *fast;
    native_ctx *n;
    Py_ssize_t len;
    Py_ssize_t i;
    const char **arr;
    const char *g = NULL;
    int found = 0;
    ap_status st;

    (void)self;
    if (!PyArg_ParseTuple(args, "OO", &cap, &labels) || (n = get_ctx(cap)) == NULL) {
        return NULL;
    }
    fast = PySequence_Fast(labels, "labels must be a sequence of str");
    if (fast == NULL) {
        return NULL;
    }
    len = PySequence_Size(fast);
    arr = (const char **)malloc(((size_t)len + 1) * sizeof(char *));
    if (arr == NULL) {
        Py_DECREF(fast);
        return PyErr_NoMemory();
    }
    for (i = 0; i < len; i++) {
        PyObject *item = PySequence_GetItem(fast, i);
        arr[i] = item != NULL ? PyUnicode_AsUTF8AndSize(item, NULL) : NULL;
        Py_XDECREF(item);
        if (arr[i] == NULL) {
            free(arr);
            Py_DECREF(fast);
            return NULL;
        }
    }
    st = ap_features_grapheme(n->ctx, arr, (size_t)len, &g, &found);
    free(arr);
    Py_DECREF(fast);
    if (st != AP_OK) {
        return raise_status(st, NULL, NULL);
    }
    if (!found) {
        Py_RETURN_NONE;
    }
    return PyUnicode_FromString(g);
}


/* ---- the change model ---------------------------------------------------- */

#define MODEL_NAME "alteruphono._native.model"

static void model_destroy(PyObject *capsule)
{
    ap_model *m = (ap_model *)PyCapsule_GetPointer(capsule, MODEL_NAME);
    PyObject *ctx = (PyObject *)PyCapsule_GetContext(capsule);

    ap_model_free(m);
    Py_XDECREF(ctx);
}

static PyObject *model_load(PyObject *self, PyObject *args)
{
    PyObject *cap;
    const char *text;
    Py_ssize_t len;
    native_ctx *n;
    ap_model *m = NULL;
    ap_diagnosis d;
    ap_status st;
    PyObject *mcap;

    (void)self;
    if (!PyArg_ParseTuple(args, "Os#", &cap, &text, &len) || (n = get_ctx(cap)) == NULL) {
        return NULL;
    }
    memset(&d, 0, sizeof(d));
    st = ap_model_load(n->ctx, text, (size_t)len, &m, &d);
    if (st != AP_OK) {
        return raise_status(st, &d, NULL);
    }
    mcap = PyCapsule_New(m, MODEL_NAME, model_destroy);
    if (mcap == NULL) {
        ap_model_free(m);
        return NULL;
    }
    Py_INCREF(cap);
    PyCapsule_SetContext(mcap, cap);
    return mcap;
}

static PyObject *model_score(PyObject *args, int logprob)
{
    PyObject *cap;
    PyObject *mcap;
    PyObject *cands;
    PyObject *fast;
    const char *s;
    const char *l;
    const char *r;
    double offset = 0.0;
    native_ctx *n;
    ap_model *m;
    Py_ssize_t k;
    Py_ssize_t i;
    const char **arr;
    double *out;
    ap_status st;
    PyObject *res;

    if (!PyArg_ParseTuple(args, "OOsssO|d", &cap, &mcap, &s, &l, &r, &cands, &offset) || (n = get_ctx(cap)) == NULL
        || (m = (ap_model *)PyCapsule_GetPointer(mcap, MODEL_NAME)) == NULL) {
        return NULL;
    }
    fast = PySequence_Fast(cands, "candidates must be a sequence of str");
    if (fast == NULL) {
        return NULL;
    }
    k = PySequence_Size(fast);
    arr = (const char **)malloc(((size_t)k + 1) * sizeof(char *));
    out = (double *)malloc(((size_t)k + 1) * sizeof(double));
    if (arr == NULL || out == NULL) {
        free(arr);
        free(out);
        Py_DECREF(fast);
        return PyErr_NoMemory();
    }
    for (i = 0; i < k; i++) {
        PyObject *item = PySequence_GetItem(fast, i);
        arr[i] = item != NULL ? PyUnicode_AsUTF8AndSize(item, NULL) : NULL;
        Py_XDECREF(item);
        if (arr[i] == NULL) {
            free(arr);
            free(out);
            Py_DECREF(fast);
            return NULL;
        }
    }
    st = logprob ? ap_model_logprob(m, n->ctx, s, l, r, arr, (size_t)k, offset, out)
                 : ap_model_eta(m, n->ctx, s, l, r, arr, (size_t)k, offset, out);
    free(arr);
    Py_DECREF(fast);
    if (st != AP_OK) {
        free(out);
        return raise_status(st, NULL, NULL);
    }
    res = PyList_New(k);
    for (i = 0; res != NULL && i < k; i++) {
        PyList_SetItem(res, i, PyFloat_FromDouble(out[i]));
    }
    free(out);
    return res;
}

static PyObject *model_eta(PyObject *self, PyObject *args)
{
    (void)self;
    return model_score(args, 0);
}

static PyObject *model_logprob(PyObject *self, PyObject *args)
{
    (void)self;
    return model_score(args, 1);
}

static PyObject *version(PyObject *self, PyObject *args)
{
    (void)self;
    (void)args;
    return Py_BuildValue("(sk)", ap_version_string(), (unsigned long)ap_abi_version());
}

/* build_info([system]) -> (version, abi, commit, merkmal version, profile,
 * behavior version, fingerprint); the last two are "" if merkmal cannot
 * fingerprint the system. */
static PyObject *build_info(PyObject *self, PyObject *args)
{
    const char *system = NULL;
    ap_build_info info;

    (void)self;
    if (!PyArg_ParseTuple(args, "|z", &system)) {
        return NULL;
    }
    if (ap_build_info_get(system, &info) == AP_ERR_INVALID_ARGUMENT) {
        PyErr_SetString(PyExc_RuntimeError, "ap_build_info_get failed");
        return NULL;
    }
    return Py_BuildValue("(sksssss)", info.version, (unsigned long)info.abi_version,
                         info.git_commit, info.merkmal_version, info.merkmal_data_profile,
                         info.merkmal_behavior_version, info.merkmal_fingerprint);
}

/* watch_featureless(ctx, on) -> None */
static PyObject *watch_featureless(PyObject *self, PyObject *args)
{
    PyObject *cap;
    int on;
    native_ctx *n;
    ap_status st;

    (void)self;
    if (!PyArg_ParseTuple(args, "Op", &cap, &on) || (n = get_ctx(cap)) == NULL) {
        return NULL;
    }
    st = ap_context_watch_featureless(n->ctx, on);
    if (st != AP_OK) {
        return raise_status(st, NULL, NULL);
    }
    Py_RETURN_NONE;
}

/* cascade_audit(ctx, cascade, rows, gap) -> (regular, irregular, [law_applied], [(id, regular, residue)]) */
static PyObject *cascade_audit_py(PyObject *self, PyObject *args)
{
    PyObject *cap, *ccap, *rows;
    double gap = 1.0;
    native_ctx *n;
    const ap_cascade *c;
    ap_reflex_table *t = NULL;
    ap_audit *audit = NULL;
    Py_ssize_t nrows, i;
    ap_status st = AP_OK;
    PyObject *law_list = NULL, *entry_list = NULL, *ret = NULL;

    (void)self;
    if (!PyArg_ParseTuple(args, "OOO|d", &cap, &ccap, &rows, &gap)
        || (n = get_ctx(cap)) == NULL || (c = get_cascade(ccap, n)) == NULL) {
        return NULL;
    }
    if (ap_reflex_table_new(&t) != AP_OK) {
        return PyErr_NoMemory();
    }
    if ((nrows = PySequence_Size(rows)) < 0) {
        goto fail;
    }
    for (i = 0; i < nrows; i++) {
        PyObject *r = PySequence_GetItem(rows, i), *sid = NULL, *pr = NULL, *at = NULL;
        const char *sv = NULL;
        ap_seg *p = NULL, *a = NULL;
        size_t pl = 0, al = 0;
        if (r == NULL) {
            goto fail;
        }
        sid = PySequence_GetItem(r, 0);
        pr = PySequence_GetItem(r, 1);
        at = PySequence_GetItem(r, 2);
        Py_DECREF(r);
        sv = sid == NULL ? NULL : PyUnicode_AsUTF8AndSize(sid, NULL);
        if (sv != NULL && pr != NULL && at != NULL && (p = list_to_ids(pr, &pl)) != NULL
            && (a = list_to_ids(at, &al)) != NULL) {
            st = ap_reflex_table_add(t, sv, p, pl, a, al);
        }
        free(p);
        free(a);
        Py_XDECREF(pr);
        Py_XDECREF(at);
        Py_XDECREF(sid);
        if (PyErr_Occurred()) {
            goto fail;
        }
        if (st != AP_OK) {
            raise_status(st, NULL, PyExc_ValueError);
            goto fail;
        }
    }
    st = ap_cascade_audit(n->ctx, c, t, gap, &audit);
    if (st != AP_OK) {
        raise_status(st, NULL, PyExc_ValueError);
        goto fail;
    }
    law_list = PyList_New((Py_ssize_t)ap_cascade_count(c));
    for (i = 0; law_list != NULL && (size_t)i < ap_cascade_count(c); i++) {
        PyList_SetItem(law_list, i, PyLong_FromSize_t(ap_audit_law_applied(audit, (size_t)i)));
    }
    entry_list = law_list == NULL ? NULL : PyList_New((Py_ssize_t)ap_audit_total(audit));
    for (i = 0; entry_list != NULL && (size_t)i < ap_audit_total(audit); i++) {
        const char *eid = NULL;
        int reg = 0;
        size_t rcnt = 0;
        PyObject *item;
        ap_audit_entry(audit, (size_t)i, &eid, &reg, &rcnt);
        item = Py_BuildValue("(sOn)", eid, reg ? Py_True : Py_False, (Py_ssize_t)rcnt);
        if (item == NULL) {
            Py_CLEAR(entry_list);
            break;
        }
        PyList_SetItem(entry_list, i, item);
    }
    if (law_list != NULL && entry_list != NULL) {
        ret = Py_BuildValue("(nnOO)", (Py_ssize_t)ap_audit_regular_count(audit),
                            (Py_ssize_t)ap_audit_irregular_count(audit), law_list, entry_list);
    }
fail:
    Py_XDECREF(law_list);
    Py_XDECREF(entry_list);
    ap_audit_free(audit);
    ap_reflex_table_free(t);
    return ret;
}

/* chronology_infer(ctx, cascade, rows[, max_exhaustive, restarts, seed]) ->
 * (given_score, best_score, total, optimal_orders, orders_evaluated, exhaustive,
 *  best_order, precedences) */
static PyObject *chronology_infer_py(PyObject *self, PyObject *args)
{
    PyObject *cap, *ccap, *rows;
    Py_ssize_t max_exh = 8, restarts = 20;
    unsigned long long seed = 0;
    native_ctx *n;
    const ap_cascade *c;
    ap_reflex_table *t = NULL;
    ap_chronology_options opt;
    ap_chronology *ch = NULL;
    Py_ssize_t nrows, i;
    ap_status st = AP_OK;
    const size_t *best_ord = NULL;
    size_t n_ord = 0, k;
    PyObject *ord_tup = NULL, *prec_list = NULL, *ret = NULL;

    (void)self;
    if (!PyArg_ParseTuple(args, "OOO|nnK", &cap, &ccap, &rows, &max_exh, &restarts, &seed)
        || (n = get_ctx(cap)) == NULL || (c = get_cascade(ccap, n)) == NULL) {
        return NULL;
    }
    if (ap_reflex_table_new(&t) != AP_OK) {
        return PyErr_NoMemory();
    }
    if ((nrows = PySequence_Size(rows)) < 0) {
        goto fail;
    }
    for (i = 0; i < nrows; i++) {
        PyObject *r = PySequence_GetItem(rows, i), *sid = NULL, *pr = NULL, *at = NULL;
        const char *sv = NULL;
        ap_seg *p = NULL, *a = NULL;
        size_t pl = 0, al = 0;
        if (r == NULL) {
            goto fail;
        }
        sid = PySequence_GetItem(r, 0);
        pr = PySequence_GetItem(r, 1);
        at = PySequence_GetItem(r, 2);
        Py_DECREF(r);
        sv = sid == NULL ? NULL : PyUnicode_AsUTF8AndSize(sid, NULL);
        if (sv != NULL && pr != NULL && at != NULL && (p = list_to_ids(pr, &pl)) != NULL
            && (a = list_to_ids(at, &al)) != NULL) {
            st = ap_reflex_table_add(t, sv, p, pl, a, al);
        }
        free(p);
        free(a);
        Py_XDECREF(pr);
        Py_XDECREF(at);
        Py_XDECREF(sid);
        if (PyErr_Occurred()) {
            goto fail;
        }
        if (st != AP_OK) {
            raise_status(st, NULL, PyExc_ValueError);
            goto fail;
        }
    }
    ap_chronology_options_init(&opt);
    opt.max_exhaustive = max_exh > 0 ? (size_t)max_exh : 0;
    opt.restarts = restarts > 0 ? (size_t)restarts : 1;
    opt.seed = (uint64_t)seed;
    st = ap_chronology_infer(n->ctx, c, t, &opt, &ch);
    if (st != AP_OK) {
        raise_status(st, NULL, PyExc_ValueError);
        goto fail;
    }
    ap_chronology_best_order(ch, &best_ord, &n_ord);
    ord_tup = PyTuple_New((Py_ssize_t)n_ord);
    for (k = 0; ord_tup != NULL && k < n_ord; k++) {
        PyTuple_SetItem(ord_tup, (Py_ssize_t)k, PyLong_FromSize_t(best_ord[k]));
    }
    prec_list = ord_tup == NULL ? NULL : PyList_New((Py_ssize_t)ap_chronology_precedence_count(ch));
    for (k = 0; prec_list != NULL && k < ap_chronology_precedence_count(ch); k++) {
        ap_precedence pr;
        const char *const *sup = NULL, *const *agn = NULL;
        size_t nsup = 0, nagn = 0;
        PyObject *item;
        ap_chronology_precedence(ch, k, &pr);
        ap_chronology_precedence_sets(ch, k, 0, &sup, &nsup);
        ap_chronology_precedence_sets(ch, k, 1, &agn, &nagn);
        item = Py_BuildValue(
            "(nnOnO(nnnn)NN)",
            (Py_ssize_t)pr.earlier, (Py_ssize_t)pr.later,
            pr.established ? Py_True : Py_False, (Py_ssize_t)pr.margin,
            pr.in_given_order ? Py_True : Py_False,
            (Py_ssize_t)pr.interactions[0], (Py_ssize_t)pr.interactions[1],
            (Py_ssize_t)pr.interactions[2], (Py_ssize_t)pr.interactions[3],
            str_tuple(sup, nsup), str_tuple(agn, nagn));
        if (item == NULL) {
            Py_CLEAR(prec_list);
            break;
        }
        PyList_SetItem(prec_list, (Py_ssize_t)k, item);
    }
    if (ord_tup != NULL && prec_list != NULL) {
        ret = Py_BuildValue(
            "(nnnnnOOO)",
            (Py_ssize_t)ap_chronology_given_score(ch),
            (Py_ssize_t)ap_chronology_best_score(ch),
            (Py_ssize_t)ap_chronology_total(ch),
            (Py_ssize_t)ap_chronology_optimal_orders(ch),
            (Py_ssize_t)ap_chronology_orders_evaluated(ch),
            ap_chronology_exhaustive(ch) ? Py_True : Py_False,
            ord_tup, prec_list);
    }
fail:
    Py_XDECREF(ord_tup);
    Py_XDECREF(prec_list);
    ap_chronology_free(ch);
    ap_reflex_table_free(t);
    return ret;
}

static PyObject *form_dist_to_py(const ap_form_dist *d, int include_complete, int complete)
{
    size_t i, n = ap_form_dist_count(d);
    PyObject *items = PyList_New((Py_ssize_t)n);
    if (items == NULL) {
        return NULL;
    }
    for (i = 0; i < n; i++) {
        const ap_seg *s = NULL;
        size_t sl = 0;
        double pr = 0.0, lp = 0.0;
        PyObject *ids, *tup;
        ap_form_dist_get(d, i, &s, &sl, &pr, &lp);
        ids = ids_to_list(s, sl);
        if (ids == NULL) {
            Py_DECREF(items);
            return NULL;
        }
        tup = Py_BuildValue("(Ndd)", ids, pr, lp);
        if (tup == NULL) {
            Py_DECREF(items);
            return NULL;
        }
        PyList_SetItem(items, (Py_ssize_t)i, tup);
    }
    if (include_complete) {
        return Py_BuildValue("(NdO)", items, ap_form_dist_entropy(d),
                             complete ? Py_True : Py_False);
    }
    return Py_BuildValue("(Ndd)", items, ap_form_dist_entropy(d), ap_form_dist_total_mass(d));
}

/* cascade_derive_prob(ctx, cascade, ids[, tags, max_states]) -> ([(ids, p, logp)], H, mass) */
static PyObject *cascade_derive_prob_py(PyObject *self, PyObject *args)
{
    PyObject *cap, *ccap, *seq, *tags = NULL;
    Py_ssize_t max_states = 256;
    native_ctx *n;
    ap_cascade *c;
    ap_seg *in;
    size_t len = 0, nt = 0;
    const char **tv;
    ap_form_dist *d = NULL;
    ap_status st;
    PyObject *ret;

    (void)self;
    if (!PyArg_ParseTuple(args, "OOO|On", &cap, &ccap, &seq, &tags, &max_states)
        || (n = get_ctx(cap)) == NULL || (c = get_cascade(ccap, n)) == NULL
        || (tv = str_array(tags, &nt)) == NULL) {
        return NULL;
    }
    if ((in = list_to_ids(seq, &len)) == NULL) {
        free((void *)tv);
        return NULL;
    }
    st = ap_cascade_derive_prob(n->ctx, c, in, len, tv, nt,
                                max_states > 0 ? (size_t)max_states : 256, &d);
    free((void *)tv);
    free(in);
    if (st != AP_OK) {
        return raise_status(st, NULL, NULL);
    }
    ret = form_dist_to_py(d, 0, 1);
    ap_form_dist_free(d);
    return ret;
}

/* cascade_derive_dist(ctx, cascade, [(ids, prior), ...][, tags, max_states]) */
static PyObject *cascade_derive_dist_py(PyObject *self, PyObject *args)
{
    PyObject *cap, *ccap, *inputs_obj, *tags = NULL, *fast = NULL;
    Py_ssize_t max_states = 256, i, nf;
    native_ctx *n;
    ap_cascade *c;
    const char **tv = NULL;
    size_t nt = 0;
    ap_seg **forms = NULL;
    size_t *lens = NULL;
    double *priors = NULL;
    ap_form_dist *d = NULL;
    ap_status st = AP_OK;
    PyObject *ret = NULL;

    (void)self;
    if (!PyArg_ParseTuple(args, "OOO|On", &cap, &ccap, &inputs_obj, &tags, &max_states)
        || (n = get_ctx(cap)) == NULL || (c = get_cascade(ccap, n)) == NULL
        || (tv = str_array(tags, &nt)) == NULL) {
        return NULL;
    }
    fast = PySequence_Fast(inputs_obj, "inputs must be a sequence of (ids, prior) pairs");
    if (fast == NULL) {
        free((void *)tv);
        return NULL;
    }
    nf = PySequence_Size(fast);
    if (nf <= 0) {
        Py_DECREF(fast);
        free((void *)tv);
        PyErr_SetString(PyExc_ValueError, "inputs must be non-empty");
        return NULL;
    }
    forms = (ap_seg **)calloc((size_t)nf, sizeof(ap_seg *));
    lens = (size_t *)calloc((size_t)nf, sizeof(size_t));
    priors = (double *)calloc((size_t)nf, sizeof(double));
    if (forms == NULL || lens == NULL || priors == NULL) {
        PyErr_NoMemory();
        goto cleanup;
    }
    for (i = 0; i < nf; i++) {
        PyObject *item = PySequence_GetItem(fast, i);
        PyObject *seq_o;
        double pr;
        if (item == NULL || !PyArg_ParseTuple(item, "Od", &seq_o, &pr)) {
            Py_XDECREF(item);
            goto cleanup;
        }
        forms[i] = list_to_ids(seq_o, &lens[i]);
        priors[i] = pr;
        Py_DECREF(item);
        if (forms[i] == NULL) {
            goto cleanup;
        }
    }
    st = ap_cascade_derive_dist(n->ctx, c, (const ap_seg *const *)forms, lens, priors, (size_t)nf,
                                tv, nt, max_states > 0 ? (size_t)max_states : 256, &d);
    if (st != AP_OK) {
        raise_status(st, NULL, NULL);
        goto cleanup;
    }
    ret = form_dist_to_py(d, 0, 1);
cleanup:
    ap_form_dist_free(d);
    if (forms != NULL) {
        for (i = 0; i < nf; i++) free(forms[i]);
    }
    free(forms);
    free(lens);
    free(priors);
    Py_DECREF(fast);
    free((void *)tv);
    return ret;
}

/* cascade_antecedents_prob(ctx, cascade, ids, limit[, tags, max_latents]) */
static PyObject *cascade_antecedents_prob_py(PyObject *self, PyObject *args)
{
    PyObject *cap, *ccap, *seq, *tags = NULL;
    Py_ssize_t limit, max_latents = 0;
    native_ctx *n;
    ap_cascade *c;
    ap_seg *in;
    size_t len = 0, nt = 0;
    const char **tv;
    ap_form_dist *d = NULL;
    int complete = 1;
    ap_status st;
    PyObject *ret;

    (void)self;
    if (!PyArg_ParseTuple(args, "OOOn|On", &cap, &ccap, &seq, &limit, &tags, &max_latents)
        || (n = get_ctx(cap)) == NULL || (c = get_cascade(ccap, n)) == NULL
        || (tv = str_array(tags, &nt)) == NULL) {
        return NULL;
    }
    if (limit < 1) {
        free((void *)tv);
        PyErr_SetString(PyExc_ValueError, "limit must be >= 1");
        return NULL;
    }
    if ((in = list_to_ids(seq, &len)) == NULL) {
        free((void *)tv);
        return NULL;
    }
    st = ap_cascade_antecedents_prob(n->ctx, c, in, len, tv, nt,
                                     max_latents > 0 ? (size_t)max_latents : 0,
                                     (size_t)limit, &d, &complete);
    free((void *)tv);
    free(in);
    if (st != AP_OK) {
        return raise_status(st, NULL, PyExc_IndexError);
    }
    ret = form_dist_to_py(d, 1, complete);
    ap_form_dist_free(d);
    return ret;
}

/* diagnose_rule(ctx, rule_text[, model]) -> dict */
static PyObject *diagnose_rule_py(PyObject *self, PyObject *args)
{
    PyObject *cap;
    const char *rule_text;
    PyObject *mcap = Py_None;
    native_ctx *n;
    ap_model *mod = NULL;
    ap_rule_diagnosis d;
    ap_status st;

    (void)self;
    if (!PyArg_ParseTuple(args, "Os|O", &cap, &rule_text, &mcap) || (n = get_ctx(cap)) == NULL) {
        return NULL;
    }
    if (mcap != Py_None) {
        mod = (ap_model *)PyCapsule_GetPointer(mcap, MODEL_NAME);
        if (mod == NULL) {
            return NULL;
        }
    }
    st = ap_diagnose_rule(n->ctx, rule_text, mod, &d);
    if (st != AP_OK) {
        return raise_status(st, NULL, NULL);
    }
    return Py_BuildValue(
        "{s:O,s:O,s:O,s:O,s:O,s:n,s:N,s:i,s:O,s:d,s:d,s:O,s:d,s:d,s:s,s:s,s:s,s:s}",
        "valid", d.valid ? Py_True : Py_False,
        "is_deletion", d.is_deletion ? Py_True : Py_False,
        "is_insertion", d.is_insertion ? Py_True : Py_False,
        "is_class_rule", d.is_class_rule ? Py_True : Py_False,
        "has_context", d.has_context ? Py_True : Py_False,
        "feature_delta", (Py_ssize_t)d.feature_delta,
        "merkmal_distance", d.merkmal_distance >= 0.0 ? PyFloat_FromDouble(d.merkmal_distance) : (Py_INCREF(Py_None), Py_None),
        "direction", d.direction,
        "likely_telescoped", d.likely_telescoped ? Py_True : Py_False,
        "naturalness_prob", d.naturalness_prob,
        "uncertainty", d.uncertainty,
        "has_empirical", d.has_empirical ? Py_True : Py_False,
        "empirical_eta", d.empirical_eta,
        "empirical_logprob", d.empirical_logprob,
        "source_seg", d.source_seg,
        "target_seg", d.target_seg,
        "suggested_intermediate", d.suggested_intermediate,
        "summary", d.summary);
}

/* featureless_tested(ctx) -> [id] */
static PyObject *featureless_tested(PyObject *self, PyObject *args)
{
    PyObject *cap;
    native_ctx *n;
    const ap_seg *segs = NULL;
    size_t count = 0;
    ap_status st;

    (void)self;
    if (!PyArg_ParseTuple(args, "O", &cap) || (n = get_ctx(cap)) == NULL) {
        return NULL;
    }
    st = ap_context_featureless_tested(n->ctx, &segs, &count);
    if (st != AP_OK) {
        return raise_status(st, NULL, NULL);
    }
    return ids_to_list(segs, count);
}

static PyMethodDef methods[] = {
    { "new_context", new_context, METH_VARARGS, "new_context(system='descriptive') -> context" },
    { "parse_rule", parse_rule, METH_VARARGS, "parse_rule(ctx, text) -> (rule, json)" },
    { "parse_sequence", parse_sequence, METH_VARARGS, "parse_sequence(ctx, text) -> [id]" },
    { "seg_info", seg_info, METH_VARARGS, "seg_info(ctx, id) -> (grapheme, labels, partial)" },
    { "intern", intern, METH_VARARGS, "intern(ctx, grapheme[, labels, partial]) -> id" },
    { "forward", forward, METH_VARARGS, "forward(ctx, rule, [id]) -> [id]" },
    { "forward_group", forward_group, METH_VARARGS, "forward_group(ctx, [rule], [id]) -> [id]" },
    { "law_split", law_split, METH_VARARGS, "law_split(text) -> [rule text]" },
    { "forward_objs", forward_objs, METH_VARARGS,
      "forward_objs(ctx, rule, seq, objects, Boundary) -> tuple | [id] | None" },
    { "backward_objs", backward_objs, METH_VARARGS,
      "backward_objs(ctx, rule, seq, objects, Boundary) -> [tuple | [id]] | None" },
    { "forward_many", forward_many, METH_VARARGS, "forward_many(ctx, rule, [[id]]) -> [[id]]" },
    { "backward", backward, METH_VARARGS, "backward(ctx, rule, [id]) -> [[id]]" },
    { "grapheme_features", grapheme_features, METH_VARARGS, "grapheme_features(ctx, g) -> labels | None" },
    { "cascade_new", cascade_new, METH_VARARGS, "cascade_new(ctx, name, laws[, max_onset]) -> cascade" },
    { "cascade_derive", cascade_derive, METH_VARARGS, "cascade_derive(ctx, cascade, ids[, tags]) -> stages" },
    { "cascade_derive_prob", cascade_derive_prob_py, METH_VARARGS, "cascade_derive_prob(ctx, cascade, ids[, tags, max_states]) -> (items, entropy, mass)" },
    { "cascade_derive_dist", cascade_derive_dist_py, METH_VARARGS, "cascade_derive_dist(ctx, cascade, [(ids, prior)][, tags, max_states]) -> (items, entropy, mass)" },
    { "cascade_antecedents", cascade_antecedents, METH_VARARGS, "cascade_antecedents(ctx, cascade, ids, limit[, tags]) -> (forms, complete)" },
    { "cascade_antecedents_prob", cascade_antecedents_prob_py, METH_VARARGS, "cascade_antecedents_prob(ctx, cascade, ids, limit[, tags, max_latents]) -> (items, entropy, complete)" },
    { "cascade_check", cascade_check, METH_VARARGS, "cascade_check(ctx, cascade, proto, attested, gap[, tags]) -> (stages, attested, residue)" },
    { "cascade_audit", cascade_audit_py, METH_VARARGS, "cascade_audit(ctx, cascade, rows[, gap]) -> (regular, irregular, law_applied, entries)" },
    { "chronology_infer", chronology_infer_py, METH_VARARGS, "chronology_infer(ctx, cascade, rows[, max_exhaustive, restarts, seed]) -> chronology" },
    { "induce", induce, METH_VARARGS,
      "induce(ctx, cascade, rows, held_out, classes, universe, min_support, top) -> induction" },
    { "segment_distance", segment_distance, METH_VARARGS, "segment_distance(ctx, a, b) -> float | None" },
    { "class_features", class_features, METH_VARARGS, "class_features(ctx, name) -> labels | None" },
    { "features_grapheme", features_grapheme, METH_VARARGS, "features_grapheme(ctx, labels) -> str | None" },
    { "model_load", model_load, METH_VARARGS, "model_load(ctx, text) -> model" },
    { "model_eta", model_eta, METH_VARARGS, "model_eta(ctx, model, s, left, right, candidates[, offset]) -> [eta]" },
    { "model_logprob", model_logprob, METH_VARARGS,
      "model_logprob(ctx, model, s, left, right, candidates[, offset]) -> [log p]" },
    { "diagnose_rule", diagnose_rule_py, METH_VARARGS,
      "diagnose_rule(ctx, rule[, model]) -> dict" },
    { "watch_featureless", watch_featureless, METH_VARARGS, "watch_featureless(ctx, on) -> None" },
    { "featureless_tested", featureless_tested, METH_VARARGS, "featureless_tested(ctx) -> [id]" },
    { "version", version, METH_NOARGS, "version() -> (version, abi)" },
    { "build_info", build_info, METH_VARARGS,
      "build_info([system]) -> (version, abi, commit, merkmal, profile, behavior, fingerprint)" },
    { NULL, NULL, 0, NULL }
};

static struct PyModuleDef module = {
    PyModuleDef_HEAD_INIT, "alteruphono._native", "The alteruphono C engine.", -1, methods,
    NULL, NULL, NULL, NULL
};

PyMODINIT_FUNC PyInit__native(void);

PyMODINIT_FUNC PyInit__native(void)
{
    ap_id_name = PyUnicode_InternFromString("_ap_id");
    if (ap_id_name == NULL) {
        return NULL;
    }
    return PyModule_Create(&module);
}
