/* Derivations: cascades of laws, step traces, verified backward search and
 * the residue check (include/alteruphono.h, "derivations"). The reference is
 * the pure-Python implementation kept in tests/derivation_reference.py; the
 * two are compared by tests/test_derivation_parity.py. */

#include "internal.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct api_law {
    ap_rule *rule;
    char *text;
    char *id;
    char *source;
    char *locus;
    char *note;
} api_law;

struct ap_cascade {
    char *name;
    api_law *laws;
    size_t count;
    size_t capacity;
};

/* a normalised form, always wrapped: items[0] and items[count-1] are boundaries */
typedef api_segbuf form_t;

struct ap_derivation {
    const ap_context *ctx;
    form_t *stages;
    size_t count;
};

struct ap_check {
    ap_derivation *derivation;
    form_t attested;
    ap_residue *residue;
    size_t residue_count;
};

static char *dup_or_empty(const char *s)
{
    return api_strdup(s != NULL ? s : "");
}

/* ---- cascades -------------------------------------------------------------- */

ap_status ap_cascade_new(const char *name, ap_cascade **out)
{
    ap_cascade *c;

    if (out == NULL) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *out = NULL;
    c = (ap_cascade *)calloc(1, sizeof(*c));
    if (c == NULL) {
        return AP_ERR_OOM;
    }
    c->name = dup_or_empty(name);
    if (c->name == NULL) {
        free(c);
        return AP_ERR_OOM;
    }
    *out = c;
    return AP_OK;
}

static void law_free(api_law *l)
{
    ap_rule_free(l->rule);
    free(l->text);
    free(l->id);
    free(l->source);
    free(l->locus);
    free(l->note);
}

void ap_cascade_free(ap_cascade *c)
{
    size_t i;

    if (c == NULL) {
        return;
    }
    for (i = 0; i < c->count; i++) {
        law_free(&c->laws[i]);
    }
    free(c->laws);
    free(c->name);
    free(c);
}

ap_status ap_cascade_add(
    ap_cascade *c, ap_context *ctx, const char *rule, const char *id, const char *source,
    const char *locus, const char *note, ap_diagnosis *diag)
{
    api_law l;
    ap_status st;

    if (c == NULL || ctx == NULL || rule == NULL) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    memset(&l, 0, sizeof(l));
    st = ap_rule_parse(ctx, rule, &l.rule, diag);
    if (st != AP_OK) {
        return st;
    }
    l.text = api_strdup(rule);
    l.id = dup_or_empty(id);
    l.source = dup_or_empty(source);
    l.locus = dup_or_empty(locus);
    l.note = dup_or_empty(note);
    if (l.text == NULL || l.id == NULL || l.source == NULL || l.locus == NULL || l.note == NULL) {
        law_free(&l);
        return AP_ERR_OOM;
    }
    if (c->count == c->capacity) {
        size_t cap = c->capacity == 0 ? 8 : c->capacity * 2;
        api_law *grown = (api_law *)realloc(c->laws, cap * sizeof(api_law));
        if (grown == NULL) {
            law_free(&l);
            return AP_ERR_OOM;
        }
        c->laws = grown;
        c->capacity = cap;
    }
    c->laws[c->count++] = l;
    return AP_OK;
}

size_t ap_cascade_count(const ap_cascade *c)
{
    return c == NULL ? 0 : c->count;
}

const char *ap_cascade_name(const ap_cascade *c)
{
    return c == NULL ? NULL : c->name;
}

ap_status ap_cascade_law(
    const ap_cascade *c, size_t i, const char **rule, const char **id, const char **source,
    const char **locus, const char **note)
{
    if (c == NULL || i >= c->count) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    if (rule != NULL) {
        *rule = c->laws[i].text;
    }
    if (id != NULL) {
        *id = c->laws[i].id;
    }
    if (source != NULL) {
        *source = c->laws[i].source;
    }
    if (locus != NULL) {
        *locus = c->laws[i].locus;
    }
    if (note != NULL) {
        *note = c->laws[i].note;
    }
    return AP_OK;
}

/* ---- forms ----------------------------------------------------------------- */

static int inner_segment(const ap_context *ctx, ap_seg s)
{
    const char *g;

    if (s == AP_SEG_BOUNDARY) {
        return 0;
    }
    g = ctx->segs[s].grapheme;
    return g[0] != '\0' && strcmp(g, "#") != 0;
}

/* Normalise `in` (any sequence) into `out` (reset first): its written text re-parsed. */
static ap_status normalize(ap_context *ctx, const ap_seg *in, size_t n, form_t *out, size_t *inner)
{
    size_t i, len = 2, k = 0;
    char *text, *p;
    ap_status st;

    out->count = 0;
    for (i = 0; i < n; i++) {
        if (in[i] >= ctx->seg_count) {
            return AP_ERR_INVALID_ARGUMENT;
        }
        if (inner_segment(ctx, in[i])) {
            len += strlen(ctx->segs[in[i]].grapheme) + 1;
            k++;
        }
    }
    text = (char *)malloc(len + 3);
    if (text == NULL) {
        return AP_ERR_OOM;
    }
    p = text;
    *p++ = '#';
    for (i = 0; i < n; i++) {
        if (inner_segment(ctx, in[i])) {
            size_t gl = strlen(ctx->segs[in[i]].grapheme);
            *p++ = ' ';
            memcpy(p, ctx->segs[in[i]].grapheme, gl);
            p += gl;
        }
    }
    if (k == 0) {
        *p++ = ' '; /* "#  #", as the reference writes an empty form */
    }
    *p++ = ' ';
    *p++ = '#';
    *p = '\0';
    for (;;) {
        size_t got = 0;
        st = ap_parse_sequence(ctx, text, out->items, out->capacity, &got, NULL);
        if (st == AP_ERR_BUFFER_TOO_SMALL) {
            ap_seg *grown = (ap_seg *)realloc(out->items, got * sizeof(ap_seg));
            if (grown == NULL) {
                st = AP_ERR_OOM;
                break;
            }
            out->items = grown;
            out->capacity = got;
            continue;
        }
        if (st == AP_OK) {
            out->count = got;
        }
        break;
    }
    free(text);
    if (st == AP_OK && inner != NULL) {
        *inner = out->count >= 2 ? out->count - 2 : 0;
    }
    return st;
}

static const ap_seg *inner_items(const form_t *f)
{
    return f->count >= 2 ? f->items + 1 : f->items;
}

static size_t inner_count(const form_t *f)
{
    return f->count >= 2 ? f->count - 2 : 0;
}

/* compare two normalised forms by grapheme, code point order, then length */
static int form_cmp(const ap_context *ctx, const form_t *a, const form_t *b)
{
    size_t na = inner_count(a), nb = inner_count(b), i;
    const ap_seg *x = inner_items(a), *y = inner_items(b);

    for (i = 0; i < na && i < nb; i++) {
        int c = strcmp(ctx->segs[x[i]].grapheme, ctx->segs[y[i]].grapheme);
        if (c != 0) {
            return c;
        }
    }
    return (na > nb) - (na < nb);
}

static int form_equal(const ap_context *ctx, const form_t *a, const form_t *b)
{
    return inner_count(a) == inner_count(b) && form_cmp(ctx, a, b) == 0;
}

static ap_status form_copy(const form_t *src, form_t *dst)
{
    dst->count = 0;
    return api_segbuf_extend(dst, src->items, src->count);
}

/* the form's key: graphemes joined by U+001F */
static char *form_key(const ap_context *ctx, const form_t *f)
{
    size_t n = inner_count(f), i, len = 1;
    const ap_seg *x = inner_items(f);
    char *key, *p;

    for (i = 0; i < n; i++) {
        len += strlen(ctx->segs[x[i]].grapheme) + 1;
    }
    key = (char *)malloc(len);
    if (key == NULL) {
        return NULL;
    }
    p = key;
    for (i = 0; i < n; i++) {
        size_t gl = strlen(ctx->segs[x[i]].grapheme);
        if (i > 0) {
            *p++ = '\x1f';
        }
        memcpy(p, ctx->segs[x[i]].grapheme, gl);
        p += gl;
    }
    *p = '\0';
    return key;
}

/* apply one law to a normalised form; `out` gets the normalised result */
static ap_status apply_law(ap_context *ctx, const api_law *law, const form_t *in, form_t *out)
{
    ap_seg *buf = NULL;
    size_t cap = in->count + 8, written = 0;
    ap_status st;

    for (;;) {
        ap_seg *grown = (ap_seg *)realloc(buf, cap * sizeof(ap_seg));
        if (grown == NULL) {
            free(buf);
            return AP_ERR_OOM;
        }
        buf = grown;
        st = ap_forward(ctx, law->rule, in->items, in->count, buf, cap, &written);
        if (st == AP_ERR_BUFFER_TOO_SMALL) {
            cap = written;
            continue;
        }
        break;
    }
    if (st == AP_OK) {
        st = normalize(ctx, buf, written, out, NULL);
    }
    free(buf);
    return st;
}

/* ---- derivations ----------------------------------------------------------- */

void ap_derivation_free(ap_derivation *d)
{
    size_t i;

    if (d == NULL) {
        return;
    }
    for (i = 0; i < d->count; i++) {
        api_segbuf_free(&d->stages[i]);
    }
    free(d->stages);
    free(d);
}

/* derive from an already normalised form */
static ap_status derive_form(ap_context *ctx, const ap_cascade *c, const form_t *start, ap_derivation **out)
{
    ap_derivation *d;
    ap_status st;
    size_t i;

    d = (ap_derivation *)calloc(1, sizeof(*d));
    if (d == NULL) {
        return AP_ERR_OOM;
    }
    d->stages = (form_t *)calloc(c->count + 1, sizeof(form_t));
    if (d->stages == NULL) {
        free(d);
        return AP_ERR_OOM;
    }
    d->count = c->count + 1;
    d->ctx = ctx;
    st = form_copy(start, &d->stages[0]);
    for (i = 0; i < c->count && st == AP_OK; i++) {
        st = apply_law(ctx, &c->laws[i], &d->stages[i], &d->stages[i + 1]);
    }
    if (st != AP_OK) {
        ap_derivation_free(d);
        return st;
    }
    *out = d;
    return AP_OK;
}

ap_status ap_cascade_derive(ap_context *ctx, const ap_cascade *c, const ap_seg *form, size_t length, ap_derivation **out)
{
    form_t start = { NULL, 0, 0 };
    size_t inner = 0;
    ap_status st;

    if (ctx == NULL || c == NULL || out == NULL || (form == NULL && length > 0)) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *out = NULL;
    st = normalize(ctx, form, length, &start, &inner);
    if (st == AP_OK && inner == 0) {
        st = AP_ERR_INVALID_ARGUMENT; /* a form needs at least one segment */
    }
    if (st == AP_OK) {
        st = derive_form(ctx, c, &start, out);
    }
    api_segbuf_free(&start);
    return st;
}

size_t ap_derivation_stage_count(const ap_derivation *d)
{
    return d == NULL ? 0 : d->count;
}

ap_status ap_derivation_stage(const ap_derivation *d, size_t i, const ap_seg **form, size_t *length)
{
    if (d == NULL || form == NULL || length == NULL || i >= d->count) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *form = inner_items(&d->stages[i]);
    *length = inner_count(&d->stages[i]);
    return AP_OK;
}

ap_status ap_derivation_changed(const ap_derivation *d, size_t i, int *changed)
{
    if (d == NULL || changed == NULL || i + 1 >= d->count) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *changed = !form_equal(d->ctx, &d->stages[i], &d->stages[i + 1]);
    return AP_OK;
}

/* ---- sets of forms (insertion order kept; a key map for membership) -------- */

typedef struct form_set {
    form_t *items;
    size_t count;
    size_t capacity;
    api_strmap index;
} form_set;

static void set_free(form_set *s)
{
    size_t i;

    for (i = 0; i < s->count; i++) {
        api_segbuf_free(&s->items[i]);
    }
    free(s->items);
    api_strmap_free(&s->index);
    memset(s, 0, sizeof(*s));
}

/* add a copy of f unless present; *added says which */
static ap_status set_add(const ap_context *ctx, form_set *s, const form_t *f, int *added)
{
    uint32_t dummy;
    char *key = form_key(ctx, f);
    ap_status st;

    *added = 0;
    if (key == NULL) {
        return AP_ERR_OOM;
    }
    if (api_strmap_get(&s->index, key, &dummy)) {
        free(key);
        return AP_OK;
    }
    if (s->count == s->capacity) {
        size_t cap = s->capacity == 0 ? 16 : s->capacity * 2;
        form_t *grown = (form_t *)realloc(s->items, cap * sizeof(form_t));
        if (grown == NULL) {
            free(key);
            return AP_ERR_OOM;
        }
        s->items = grown;
        s->capacity = cap;
    }
    memset(&s->items[s->count], 0, sizeof(form_t));
    st = form_copy(f, &s->items[s->count]);
    if (st == AP_OK) {
        st = api_strmap_put(&s->index, key, (uint32_t)s->count);
    }
    free(key);
    if (st != AP_OK) {
        api_segbuf_free(&s->items[s->count]);
        return st;
    }
    s->count++;
    *added = 1;
    return AP_OK;
}

static const ap_context *sort_ctx; /* qsort has no closure; contexts are single-threaded */

static int sort_cmp(const void *a, const void *b)
{
    return form_cmp(sort_ctx, (const form_t *)a, (const form_t *)b);
}

static void set_sort(const ap_context *ctx, form_set *s)
{
    sort_ctx = ctx;
    if (s->count > 1) {
        qsort(s->items, s->count, sizeof(form_t), sort_cmp);
    }
    sort_ctx = NULL;
    /* the key index now points at old positions; it is only used for membership */
}

/* ---- antecedents ----------------------------------------------------------- */

ap_status ap_cascade_antecedents(
    ap_context *ctx, const ap_cascade *c, const ap_seg *reflex, size_t length, size_t limit,
    ap_candidates **out, int *complete)
{
    form_t target = { NULL, 0, 0 }, cand = { NULL, 0, 0 }, back = { NULL, 0, 0 };
    form_set frontier, next;
    ap_candidates *res = NULL;
    size_t inner = 0, li, fi, i;
    int done = 1, added;
    ap_status st;

    if (ctx == NULL || c == NULL || out == NULL || complete == NULL || limit == 0
        || (reflex == NULL && length > 0)) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *out = NULL;
    *complete = 0;
    memset(&frontier, 0, sizeof(frontier));
    memset(&next, 0, sizeof(next));
    st = normalize(ctx, reflex, length, &target, &inner);
    if (st == AP_OK && inner == 0) {
        st = AP_ERR_INVALID_ARGUMENT;
    }
    if (st == AP_OK) {
        st = set_add(ctx, &frontier, &target, &added);
    }
    for (li = c->count; li-- > 0 && st == AP_OK;) {
        const api_law *law = &c->laws[li];
        set_sort(ctx, &frontier);
        for (fi = 0; fi < frontier.count && st == AP_OK; fi++) {
            ap_candidates *props = NULL;
            st = ap_backward(ctx, law->rule, frontier.items[fi].items, frontier.items[fi].count, &props);
            for (i = 0; st == AP_OK && i < props->count; i++) {
                size_t k = 0;
                st = normalize(ctx, props->seqs[i], props->lengths[i], &cand, &k);
                if (st != AP_OK || k == 0) {
                    continue;
                }
                st = apply_law(ctx, law, &cand, &back);
                if (st == AP_OK && form_equal(ctx, &back, &frontier.items[fi])) {
                    st = set_add(ctx, &next, &cand, &added);
                    if (st == AP_OK && added && next.count >= limit) {
                        done = 0;
                        break;
                    }
                }
            }
            ap_candidates_free(props);
            if (!done && next.count >= limit) {
                break;
            }
        }
        set_free(&frontier);
        frontier = next;
        memset(&next, 0, sizeof(next));
        if (frontier.count == 0) {
            break;
        }
    }
    if (st == AP_OK) {
        res = (ap_candidates *)calloc(1, sizeof(*res));
        if (res == NULL) {
            st = AP_ERR_OOM;
        }
    }
    if (st == AP_OK) {
        set_sort(ctx, &frontier);
        res->seqs = (ap_seg **)calloc(frontier.count + 1, sizeof(ap_seg *));
        res->lengths = (size_t *)calloc(frontier.count + 1, sizeof(size_t));
        if (res->seqs == NULL || res->lengths == NULL) {
            st = AP_ERR_OOM;
        }
    }
    for (fi = 0; st == AP_OK && fi < frontier.count; fi++) {
        ap_derivation *d = NULL;
        st = derive_form(ctx, c, &frontier.items[fi], &d);
        if (st == AP_OK && form_equal(ctx, &d->stages[d->count - 1], &target)) {
            size_t n = inner_count(&frontier.items[fi]);
            ap_seg *copy = (ap_seg *)malloc((n + 1) * sizeof(ap_seg));
            if (copy == NULL) {
                st = AP_ERR_OOM;
            } else {
                memcpy(copy, inner_items(&frontier.items[fi]), n * sizeof(ap_seg));
                res->seqs[res->count] = copy;
                res->lengths[res->count] = n;
                res->count++;
            }
        }
        ap_derivation_free(d);
    }
    set_free(&frontier);
    set_free(&next);
    api_segbuf_free(&target);
    api_segbuf_free(&cand);
    api_segbuf_free(&back);
    if (st != AP_OK) {
        ap_candidates_free(res);
        return st;
    }
    *out = res;
    *complete = done;
    return AP_OK;
}

/* ---- check ----------------------------------------------------------------- */

static ap_status seg_dist(ap_context *ctx, ap_seg a, ap_seg b, double *out)
{
    const char *ga = ctx->segs[a].grapheme, *gb = ctx->segs[b].grapheme;
    int cmp = 0;

    if (strcmp(ga, gb) > 0) { /* canonical order: symmetric by construction */
        const char *t = ga;
        ga = gb;
        gb = t;
    }
    return ap_segment_distance(ctx, ga, gb, out, &cmp);
}

void ap_check_free(ap_check *ch)
{
    if (ch == NULL) {
        return;
    }
    ap_derivation_free(ch->derivation);
    api_segbuf_free(&ch->attested);
    free(ch->residue);
    free(ch);
}

ap_status ap_cascade_check(
    ap_context *ctx, const ap_cascade *c, const ap_seg *proto, size_t plen,
    const ap_seg *attested, size_t alen, double gap, ap_check **out)
{
    ap_check *ch;
    const ap_seg *a, *b;
    size_t n, m, i, j, k, steps = 0, pos = 0, inner = 0;
    double *d = NULL, *sub = NULL;
    ap_seg (*path)[2] = NULL;
    ap_status st;
    const double eps = 1e-12;

    if (ctx == NULL || c == NULL || out == NULL || (attested == NULL && alen > 0) || !(gap > 0.0)) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *out = NULL;
    ch = (ap_check *)calloc(1, sizeof(*ch));
    if (ch == NULL) {
        return AP_ERR_OOM;
    }
    st = ap_cascade_derive(ctx, c, proto, plen, &ch->derivation);
    if (st == AP_OK) {
        st = normalize(ctx, attested, alen, &ch->attested, &inner);
        if (st == AP_OK && inner == 0) {
            st = AP_ERR_INVALID_ARGUMENT;
        }
    }
    if (st != AP_OK) {
        ap_check_free(ch);
        return st;
    }
    a = inner_items(&ch->derivation->stages[ch->derivation->count - 1]);
    n = inner_count(&ch->derivation->stages[ch->derivation->count - 1]);
    b = inner_items(&ch->attested);
    m = inner_count(&ch->attested);
    d = (double *)malloc((n + 1) * (m + 1) * sizeof(double));
    sub = (double *)malloc((n + 1) * (m + 1) * sizeof(double));
    path = (ap_seg(*)[2])malloc((n + m + 1) * sizeof(*path));
    ch->residue = (ap_residue *)malloc((n + m + 1) * sizeof(ap_residue));
    if (d == NULL || sub == NULL || path == NULL || ch->residue == NULL) {
        st = AP_ERR_OOM;
    }
#define D(i, j) d[(i) * (m + 1) + (j)]
#define S(i, j) sub[(i) * (m + 1) + (j)]
    for (i = 0; st == AP_OK && i <= n; i++) {
        for (j = 0; st == AP_OK && j <= m; j++) {
            if (i == 0) {
                D(i, j) = (double)j * gap;
            } else if (j == 0) {
                D(i, j) = (double)i * gap;
            } else {
                double s = 0.0, best;
                if (a[i - 1] != b[j - 1]
                    && strcmp(ctx->segs[a[i - 1]].grapheme, ctx->segs[b[j - 1]].grapheme) != 0) {
                    st = seg_dist(ctx, a[i - 1], b[j - 1], &s);
                }
                S(i, j) = s;
                best = D(i - 1, j - 1) + s;
                if (D(i - 1, j) + gap < best) {
                    best = D(i - 1, j) + gap;
                }
                if (D(i, j - 1) + gap < best) {
                    best = D(i, j - 1) + gap;
                }
                D(i, j) = best;
            }
        }
    }
    /* traceback, as the reference: substitution, then a gap in the attested form */
    i = n;
    j = m;
    while (st == AP_OK && (i > 0 || j > 0)) {
        if (i > 0 && j > 0 && fabs(D(i, j) - (D(i - 1, j - 1) + S(i, j))) < eps) {
            path[steps][0] = a[i - 1];
            path[steps][1] = b[j - 1];
            i--;
            j--;
        } else if (i > 0 && fabs(D(i, j) - (D(i - 1, j) + gap)) < eps) {
            path[steps][0] = a[i - 1];
            path[steps][1] = AP_SEG_GAP;
            i--;
        } else {
            path[steps][0] = AP_SEG_GAP;
            path[steps][1] = b[j - 1];
            j--;
        }
        steps++;
    }
#undef D
#undef S
    for (k = steps; st == AP_OK && k-- > 0;) {
        ap_seg x = path[k][0], y = path[k][1];
        int same = x != AP_SEG_GAP && y != AP_SEG_GAP
                   && strcmp(ctx->segs[x].grapheme, ctx->segs[y].grapheme) == 0;
        if (!same) {
            ap_residue *r = &ch->residue[ch->residue_count++];
            size_t right_i = x != AP_SEG_GAP ? pos + 1 : pos;
            r->position = pos;
            r->derived = x;
            r->attested = y;
            r->left = pos > 0 ? a[pos - 1] : AP_SEG_BOUNDARY;
            r->right = right_i < n ? a[right_i] : AP_SEG_BOUNDARY;
        }
        if (x != AP_SEG_GAP) {
            pos++;
        }
    }
    free(d);
    free(sub);
    free(path);
    if (st != AP_OK) {
        ap_check_free(ch);
        return st;
    }
    *out = ch;
    return AP_OK;
}

const ap_derivation *ap_check_derivation(const ap_check *ch)
{
    return ch == NULL ? NULL : ch->derivation;
}

ap_status ap_check_attested(const ap_check *ch, const ap_seg **form, size_t *length)
{
    if (ch == NULL || form == NULL || length == NULL) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *form = inner_items(&ch->attested);
    *length = inner_count(&ch->attested);
    return AP_OK;
}

size_t ap_check_residue_count(const ap_check *ch)
{
    return ch == NULL ? 0 : ch->residue_count;
}

ap_status ap_check_residue(const ap_check *ch, size_t i, ap_residue *out)
{
    if (ch == NULL || out == NULL || i >= ch->residue_count) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *out = ch->residue[i];
    return AP_OK;
}
