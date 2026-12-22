/* Derivations: cascades of laws, step traces, verified backward search and
 * the residue check (include/alteruphono.h, "derivations"). The reference is
 * the pure-Python implementation kept in tests/derivation_reference.py; the
 * two are compared by tests/test_derivation_parity.py. */

#include "internal.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct api_law {
    ap_rule **rules;     /* one, or a simultaneous group (ap_law_split) */
    size_t rule_count;
    char *text;
    char *id;
    char *source;
    char *locus;
    char *note;
    /* morphological conditioning (N3): the law applies to a form whose tags
     * meet one of `only` (all forms if none) and none of `except` */
    char **only;
    size_t only_count;
    char **except;
    size_t except_count;
    int juncture;        /* a rule of the law mentions the morpheme boundary "+" */
} api_law;

static int rule_mentions_plus(const ap_context *ctx, const ap_rule *r);

typedef struct tagset {
    const char *const *tags;
    size_t count;
} tagset;

struct ap_cascade {
    char *name;
    api_law *laws;
    size_t count;
    size_t capacity;
    size_t max_onset;           /* 0: the rules' default */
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

/* ---- laws: simultaneous groups and sets of sequences ---------------------- */

typedef struct strlist {
    char **items;
    size_t count;
    size_t capacity;
} strlist;

static ap_status strlist_push(strlist *l, char *s)
{
    if (s == NULL) {
        return AP_ERR_OOM;
    }
    if (l->count == l->capacity) {
        size_t cap = l->capacity == 0 ? 4 : l->capacity * 2;
        char **grown = (char **)realloc(l->items, cap * sizeof(char *));
        if (grown == NULL) {
            free(s);
            return AP_ERR_OOM;
        }
        l->items = grown;
        l->capacity = cap;
    }
    l->items[l->count++] = s;
    return AP_OK;
}

static int is_space(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

/* a copy of s[a..b) without leading and trailing blanks */
static char *trimmed(const char *s, size_t a, size_t b)
{
    while (a < b && is_space(s[a])) {
        a++;
    }
    while (b > a && is_space(s[b - 1])) {
        b--;
    }
    return api_strndup(s + a, b - a);
}

typedef struct seqset {
    size_t start;   /* the "{" */
    size_t end;     /* one past the "}" */
    strlist alts;
} seqset;

/* Expands one rule's sets of sequences; pushes the rules to `out`. */
static ap_status expand_rule(const char *rule, strlist *out)
{
    size_t len = strlen(rule), i = 0, ns = 0, k, a;
    seqset sets[16];
    size_t nalts = 0;
    ap_status st = AP_OK;

    memset(sets, 0, sizeof(sets));
    while (i < len && st == AP_OK) {
        size_t close, j, from;
        int multi = 0;
        if (rule[i] != '{') {
            i++;
            continue;
        }
        close = i + 1;
        while (close < len && rule[close] != '}' && rule[close] != '{') {
            close++;
        }
        if (close >= len || rule[close] != '}') {
            break; /* not a set: the rule parser reports it */
        }
        for (j = i + 1; j < close; j++) {
            if (is_space(rule[j])) {
                multi = 1;
            }
        }
        if (!multi) {
            i = close + 1;
            continue;
        }
        if (ns == sizeof(sets) / sizeof(sets[0])) {
            st = AP_ERR_LIMIT;
            break;
        }
        sets[ns].start = i;
        sets[ns].end = close + 1;
        from = i + 1;
        for (j = i + 1; j <= close && st == AP_OK; j++) {
            if (j == close || rule[j] == '|') {
                st = strlist_push(&sets[ns].alts, trimmed(rule, from, j));
                from = j + 1;
            }
        }
        ns++;
        i = close + 1;
    }
    for (k = 0; k < ns && st == AP_OK; k++) {
        if (k == 0) {
            nalts = sets[k].alts.count;
        } else if (sets[k].alts.count != nalts) {
            st = AP_ERR_PARSE; /* sets of sequences must correspond one to one */
        }
        for (a = 0; a < sets[k].alts.count && st == AP_OK; a++) {
            if (sets[k].alts.items[a][0] == '\0') {
                st = AP_ERR_PARSE;
            }
        }
    }
    if (st == AP_OK && ns == 0) {
        st = strlist_push(out, api_strdup(rule));
    }
    for (a = 0; st == AP_OK && ns > 0 && a < nalts; a++) {
        size_t total = len + 1, pos = 0, w = 0;
        char *r;
        for (k = 0; k < ns; k++) {
            total += strlen(sets[k].alts.items[a]);
        }
        r = (char *)malloc(total);
        if (r == NULL) {
            st = AP_ERR_OOM;
            break;
        }
        for (k = 0; k < ns; k++) {
            size_t al = strlen(sets[k].alts.items[a]);
            memcpy(r + w, rule + pos, sets[k].start - pos);
            w += sets[k].start - pos;
            memcpy(r + w, sets[k].alts.items[a], al);
            w += al;
            pos = sets[k].end;
        }
        memcpy(r + w, rule + pos, len - pos);
        w += len - pos;
        r[w] = '\0';
        st = strlist_push(out, r);
    }
    for (k = 0; k < ns; k++) {
        ap_strings_free(sets[k].alts.items, sets[k].alts.count);
    }
    return st;
}

ap_status ap_law_split(const char *text, char ***rules, size_t *count)
{
    strlist out = { NULL, 0, 0 };
    size_t len, i, from = 0;
    ap_status st = AP_OK;

    if (text == NULL || rules == NULL || count == NULL) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *rules = NULL;
    *count = 0;
    len = strlen(text);
    for (i = 0; i <= len && st == AP_OK; i++) {
        if (i == len || text[i] == ';') {
            char *part = trimmed(text, from, i);
            if (part == NULL) {
                st = AP_ERR_OOM;
                break;
            }
            if (part[0] != '\0' || (i == len && out.count == 0 && from == 0)) {
                st = expand_rule(part, &out);
            } else if (part[0] == '\0' && memchr(text, ';', len) != NULL) {
                st = AP_ERR_PARSE; /* an empty rule in a group */
            }
            free(part);
            from = i + 1;
        }
    }
    if (st != AP_OK) {
        ap_strings_free(out.items, out.count);
        return st;
    }
    *rules = out.items;
    *count = out.count;
    return AP_OK;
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
    size_t i;

    for (i = 0; i < l->rule_count; i++) {
        ap_rule_free(l->rules[i]);
    }
    free(l->rules);
    free(l->text);
    free(l->id);
    free(l->source);
    free(l->locus);
    free(l->note);
    for (i = 0; i < l->only_count; i++) {
        free(l->only[i]);
    }
    free(l->only);
    for (i = 0; i < l->except_count; i++) {
        free(l->except[i]);
    }
    free(l->except);
}

static int tag_in(const tagset *t, const char *name)
{
    size_t i;
    for (i = 0; t != NULL && i < t->count; i++) {
        if (strcmp(t->tags[i], name) == 0) {
            return 1;
        }
    }
    return 0;
}

static int law_applies(const api_law *l, const tagset *t)
{
    size_t i;
    int any = l->only_count == 0;
    for (i = 0; !any && i < l->only_count; i++) {
        any = tag_in(t, l->only[i]);
    }
    for (i = 0; any && i < l->except_count; i++) {
        if (tag_in(t, l->except[i])) {
            return 0;
        }
    }
    return any;
}

static ap_status copy_tags(const char *const *in, size_t n, char ***out, size_t *count)
{
    char **v = NULL;
    size_t i;

    *out = NULL;
    *count = 0;
    if (n == 0) {
        return AP_OK;
    }
    if (in == NULL) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    v = (char **)calloc(n, sizeof(char *));
    if (v == NULL) {
        return AP_ERR_OOM;
    }
    for (i = 0; i < n; i++) {
        if (in[i] == NULL || in[i][0] == '\0' || (v[i] = api_strdup(in[i])) == NULL) {
            size_t j;
            for (j = 0; j < i; j++) {
                free(v[j]);
            }
            free(v);
            return in[i] == NULL || in[i][0] == '\0' ? AP_ERR_INVALID_ARGUMENT : AP_ERR_OOM;
        }
    }
    *out = v;
    *count = n;
    return AP_OK;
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
    {
        char **parts = NULL;
        size_t np = 0, i;
        st = ap_law_split(rule, &parts, &np);
        if (st != AP_OK) {
            api_diag(diag, st, 0, "Cannot parse law: %s", rule);
            return st;
        }
        l.rules = (ap_rule **)calloc(np, sizeof(ap_rule *));
        if (l.rules == NULL) {
            ap_strings_free(parts, np);
            return AP_ERR_OOM;
        }
        for (i = 0; i < np && st == AP_OK; i++) {
            st = ap_rule_parse(ctx, parts[i], &l.rules[i], diag);
            if (st == AP_OK) {
                l.rule_count++;
            }
        }
        ap_strings_free(parts, np);
        if (st == AP_OK && np > 1) {
            for (i = 0; i < np; i++) {
                if (l.rules[i]->has_quantifiers) {
                    api_diag(diag, AP_ERR_RULE, 0, "A simultaneous law takes fixed-length rules only: %s", rule);
                    st = AP_ERR_RULE;
                    break;
                }
            }
        }
        if (st != AP_OK) {
            law_free(&l);
            return st;
        }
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
    if (c->max_onset > 0) {
        size_t i;
        for (i = 0; i < l.rule_count; i++) {
            l.rules[i]->max_onset = c->max_onset;
        }
    }
    {
        size_t r;
        for (r = 0; r < l.rule_count; r++) {
            l.juncture |= rule_mentions_plus(ctx, l.rules[r]);
        }
    }
    c->laws[c->count++] = l;
    return AP_OK;
}

ap_status ap_cascade_set_max_onset(ap_cascade *c, size_t n)
{
    size_t i, j;

    if (c == NULL || n == 0) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    c->max_onset = n;
    for (i = 0; i < c->count; i++) {
        for (j = 0; j < c->laws[i].rule_count; j++) {
            c->laws[i].rules[j]->max_onset = n;
        }
    }
    return AP_OK;
}

ap_status ap_cascade_set_law_tags(
    ap_cascade *c, size_t index, const char *const *only, size_t only_count,
    const char *const *except, size_t except_count)
{
    char **o = NULL, **e = NULL;
    size_t on = 0, en = 0, i;
    api_law *l;
    ap_status st;

    if (c == NULL || index >= c->count) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    st = copy_tags(only, only_count, &o, &on);
    if (st == AP_OK) {
        st = copy_tags(except, except_count, &e, &en);
    }
    if (st != AP_OK) {
        for (i = 0; i < on; i++) {
            free(o[i]);
        }
        free(o);
        return st;
    }
    l = &c->laws[index];
    for (i = 0; i < l->only_count; i++) {
        free(l->only[i]);
    }
    free(l->only);
    for (i = 0; i < l->except_count; i++) {
        free(l->except[i]);
    }
    free(l->except);
    l->only = o;
    l->only_count = on;
    l->except = e;
    l->except_count = en;
    return AP_OK;
}

ap_status ap_cascade_law_tags(
    const ap_cascade *c, size_t index, const char *const **only, size_t *only_count,
    const char *const **except, size_t *except_count)
{
    if (c == NULL || index >= c->count) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    if (only != NULL) {
        *only = (const char *const *)c->laws[index].only;
    }
    if (only_count != NULL) {
        *only_count = c->laws[index].only_count;
    }
    if (except != NULL) {
        *except = (const char *const *)c->laws[index].except;
    }
    if (except_count != NULL) {
        *except_count = c->laws[index].except_count;
    }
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

static int is_boundary(const ap_context *ctx, ap_seg s)
{
    return s == AP_SEG_BOUNDARY || strcmp(ctx->segs[s].grapheme, "#") == 0;
}

/* Normalise `in` (any sequence) into `out` (reset first): its written text
 * re-parsed. The outer boundaries are dropped and put back. A boundary
 * inside the form (a word or morpheme boundary, "a m # k a") is kept, with
 * runs of boundaries written once. */
static ap_status normalize(ap_context *ctx, const ap_seg *in, size_t n, form_t *out, size_t *inner)
{
    size_t i, len = 2, k = 0, first = n, last = 0;
    int prev_boundary = 0;
    char *text, *p;
    ap_status st;

    out->count = 0;
    for (i = 0; i < n; i++) {
        if (in[i] >= ctx->seg_count) {
            return AP_ERR_INVALID_ARGUMENT;
        }
        if (inner_segment(ctx, in[i])) {
            if (first == n) {
                first = i;
            }
            last = i;
        }
    }
    for (i = first; i < n && i <= last; i++) {
        if (inner_segment(ctx, in[i]) || is_boundary(ctx, in[i])) {
            len += strlen(ctx->segs[in[i]].grapheme) + 2;
        }
    }
    text = (char *)malloc(len + 3);
    if (text == NULL) {
        return AP_ERR_OOM;
    }
    p = text;
    *p++ = '#';
    for (i = first; i < n && i <= last; i++) {
        const char *g;
        size_t gl;
        if (inner_segment(ctx, in[i])) {
            g = ctx->segs[in[i]].grapheme;
            prev_boundary = 0;
            k++;
        } else if (is_boundary(ctx, in[i]) && !prev_boundary) {
            g = "#";
            prev_boundary = 1;
        } else {
            continue;
        }
        gl = strlen(g);
        *p++ = ' ';
        memcpy(p, g, gl);
        p += gl;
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
/* ---- the morpheme boundary (N3) -------------------------------------------
 * "+" in a form is a morpheme boundary. A law whose rules write "+" sees it as
 * a segment; any other law applies as if it were not there, and the boundary
 * is put back where it was, after the segments of the morpheme before it
 * (aligned on the output: a segment a law inserts at the boundary follows
 * it). */

static int is_plus(const ap_context *ctx, ap_seg s)
{
    return s != AP_SEG_BOUNDARY && strcmp(ctx->segs[s].grapheme, "+") == 0;
}

static int tok_mentions_plus(const ap_context *ctx, const api_tok *t)
{
    size_t i;
    if (t->kind == API_TOK_SEGMENT && is_plus(ctx, t->seg)) {
        return 1;
    }
    for (i = 0; i < t->child_count; i++) {
        if (tok_mentions_plus(ctx, &t->children[i])) {
            return 1;
        }
    }
    return 0;
}

static int rule_mentions_plus(const ap_context *ctx, const ap_rule *r)
{
    size_t i;
    for (i = 0; i < r->ante_count; i++) {
        if (tok_mentions_plus(ctx, &r->ante[i])) {
            return 1;
        }
    }
    for (i = 0; i < r->post_count; i++) {
        if (tok_mentions_plus(ctx, &r->post[i])) {
            return 1;
        }
    }
    return 0;
}

static size_t plus_count(const ap_context *ctx, const form_t *f)
{
    size_t i, n = 0;
    for (i = 0; i < f->count; i++) {
        n += (size_t)is_plus(ctx, f->items[i]);
    }
    return n;
}

/* f without its "+"; at[k] is how many segments of the stripped form precede
 * the k-th "+" */
static ap_status strip_plus(const ap_context *ctx, const form_t *f, form_t *out, size_t *at)
{
    size_t i, k = 0;
    ap_status st = AP_OK;

    out->count = 0;
    for (i = 0; i < f->count && st == AP_OK; i++) {
        if (is_plus(ctx, f->items[i])) {
            at[k++] = out->count;
        } else {
            st = api_segbuf_push(out, f->items[i]);
        }
    }
    return st;
}

/* Put the boundaries of `at` (positions in a) back into b, a's image under a
 * law, by a minimal alignment of a and b: equal segments cost 0, a gap 1, a
 * substitution merkmal's distance (1 if not comparable), so a changed
 * segment is aligned with what it most resembles. */
static double sub_cost(ap_context *ctx, ap_seg x, ap_seg y)
{
    double dist = 1.0;
    int cmp = 0;
    if (x == y) {
        return 0.0;
    }
    if (x == AP_SEG_BOUNDARY || y == AP_SEG_BOUNDARY) {
        return 2.0; /* never align an edge with a segment */
    }
    if (ap_segment_distance(ctx, ctx->segs[x].grapheme, ctx->segs[y].grapheme, &dist, &cmp) != AP_OK || !cmp) {
        dist = 1.0;
    }
    return dist < 1e-9 ? 1e-9 : dist;
}

static ap_status unstrip_plus(
    ap_context *ctx, const form_t *a, const form_t *b, const size_t *at, size_t nplus, ap_seg plus, form_t *out)
{
    size_t n = a->count, m = b->count, i, j, k;
    double *d = (double *)malloc((n + 1) * (m + 1) * sizeof(double));
    double *sc = (double *)malloc((n + 1) * (m + 1) * sizeof(double));
    size_t *img = (size_t *)malloc((n + 1) * sizeof(size_t));
    const double eps = 1e-12;
    ap_status st = AP_OK;

    if (d == NULL || sc == NULL || img == NULL) {
        free(d);
        free(sc);
        free(img);
        return AP_ERR_OOM;
    }
#define DD(i, j) d[(i) * (m + 1) + (j)]
#define SC(i, j) sc[(i) * (m + 1) + (j)]
    for (i = 0; i <= n; i++) {
        for (j = 0; j <= m; j++) {
            if (i == 0 || j == 0) {
                DD(i, j) = (double)(i + j);
            } else {
                double best;
                SC(i, j) = sub_cost(ctx, a->items[i - 1], b->items[j - 1]);
                best = DD(i - 1, j - 1) + SC(i, j);
                if (DD(i - 1, j) + 1.0 < best) {
                    best = DD(i - 1, j) + 1.0;
                }
                if (DD(i, j - 1) + 1.0 < best) {
                    best = DD(i, j - 1) + 1.0;
                }
                DD(i, j) = best;
            }
        }
    }
    /* backtrack; img[i] = the shortest prefix of b aligned with a's first i */
    for (i = 0; i <= n; i++) {
        img[i] = m;
    }
    i = n;
    j = m;
    while (i > 0 || j > 0) {
        if (i > 0 && j > 0 && DD(i, j) + eps >= DD(i - 1, j - 1) + SC(i, j) && DD(i, j) - eps <= DD(i - 1, j - 1) + SC(i, j)) {
            i--;
            j--;
        } else if (j > 0 && (i == 0 || (DD(i, j) - eps <= DD(i, j - 1) + 1.0 && DD(i, j) + eps >= DD(i, j - 1) + 1.0))) {
            j--;
        } else {
            i--;
        }
        if (j < img[i]) {
            img[i] = j;
        }
    }
#undef DD
#undef SC
    out->count = 0;
    k = 0;
    for (j = 0; j <= m && st == AP_OK; j++) {
        while (k < nplus && img[at[k]] == j && st == AP_OK) {
            st = api_segbuf_push(out, plus);
            k++;
        }
        if (j < m) {
            st = api_segbuf_push(out, b->items[j]);
        }
    }
    free(d);
    free(sc);
    free(img);
    return st;
}

static ap_status apply_law_raw(ap_context *ctx, const api_law *law, const form_t *in, form_t *out);

static ap_seg first_plus(const ap_context *ctx, const form_t *f)
{
    size_t i;
    for (i = 0; i < f->count; i++) {
        if (is_plus(ctx, f->items[i])) {
            return f->items[i];
        }
    }
    return AP_SEG_BOUNDARY;
}

static ap_status apply_law(ap_context *ctx, const api_law *law, const form_t *in, form_t *out)
{
    size_t np = law->juncture ? 0 : plus_count(ctx, in);
    form_t bare = { NULL, 0, 0 }, done = { NULL, 0, 0 };
    size_t *at;
    ap_status st;

    if (np == 0) {
        return apply_law_raw(ctx, law, in, out);
    }
    at = (size_t *)malloc(np * sizeof(size_t));
    if (at == NULL) {
        return AP_ERR_OOM;
    }
    st = strip_plus(ctx, in, &bare, at);
    if (st == AP_OK) {
        st = apply_law_raw(ctx, law, &bare, &done);
    }
    if (st == AP_OK) {
        st = unstrip_plus(ctx, &bare, &done, at, np, first_plus(ctx, in), out);
    }
    free(at);
    api_segbuf_free(&bare);
    api_segbuf_free(&done);
    return st;
}

static ap_status apply_law_raw(ap_context *ctx, const api_law *law, const form_t *in, form_t *out)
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
        st = ap_forward_group(ctx, (const ap_rule *const *)law->rules, law->rule_count, in->items, in->count,
            buf, cap, &written);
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
static ap_status derive_form(
    ap_context *ctx, const ap_cascade *c, const form_t *start, const tagset *tags, ap_derivation **out)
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
        if (law_applies(&c->laws[i], tags)) {
            st = apply_law(ctx, &c->laws[i], &d->stages[i], &d->stages[i + 1]);
        } else {
            st = form_copy(&d->stages[i], &d->stages[i + 1]);
        }
    }
    if (st != AP_OK) {
        ap_derivation_free(d);
        return st;
    }
    *out = d;
    return AP_OK;
}

/* I4 (induction placement): run a sequence of laws, law k being law
 * laws[k] of cascades[k], untagged, on a form; *out is the last stage's
 * segments (malloc'd, without the edge boundaries). */
ap_status api_run_laws(ap_context *ctx, const ap_cascade *const *cascades, const size_t *laws, size_t n,
                       const ap_seg *form, size_t length, ap_seg **out, size_t *out_length)
{
    tagset none = { NULL, 0 };
    form_t a = { NULL, 0, 0 }, b = { NULL, 0, 0 };
    size_t inner = 0, k;
    ap_status st;

    *out = NULL;
    *out_length = 0;
    st = normalize(ctx, form, length, &a, &inner);
    if (st == AP_OK && inner == 0) {
        st = AP_ERR_INVALID_ARGUMENT;
    }
    for (k = 0; st == AP_OK && k < n; k++) {
        const api_law *law;
        form_t t;
        if (laws[k] >= cascades[k]->count) {
            st = AP_ERR_INVALID_ARGUMENT;
            break;
        }
        law = &cascades[k]->laws[laws[k]];
        if (!law_applies(law, &none)) {
            continue;
        }
        b.count = 0;
        st = apply_law(ctx, law, &a, &b);
        t = a;
        a = b;
        b = t;
    }
    if (st == AP_OK) {
        size_t m = inner_count(&a);
        *out = (ap_seg *)malloc((m ? m : 1) * sizeof(ap_seg));
        if (*out == NULL) {
            st = AP_ERR_OOM;
        } else {
            memcpy(*out, inner_items(&a), m * sizeof(ap_seg));
            *out_length = m;
        }
    }
    api_segbuf_free(&a);
    api_segbuf_free(&b);
    return st;
}

ap_status ap_cascade_derive(ap_context *ctx, const ap_cascade *c, const ap_seg *form, size_t length, ap_derivation **out)
{
    return ap_cascade_derive_tagged(ctx, c, form, length, NULL, 0, out);
}

ap_status ap_cascade_derive_tagged(
    ap_context *ctx, const ap_cascade *c, const ap_seg *form, size_t length,
    const char *const *tags, size_t tag_count, ap_derivation **out)
{
    tagset ts = { tags, tag_count };
    form_t start = { NULL, 0, 0 };
    size_t inner = 0;
    ap_status st;

    if (ctx == NULL || c == NULL || out == NULL || (form == NULL && length > 0)
        || (tags == NULL && tag_count > 0)) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *out = NULL;
    st = normalize(ctx, form, length, &start, &inner);
    if (st == AP_OK && inner == 0) {
        st = AP_ERR_INVALID_ARGUMENT; /* a form needs at least one segment */
    }
    if (st == AP_OK) {
        st = derive_form(ctx, c, &start, &ts, out);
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

#define GROUP_POOL_LIMIT 20000u

/* Unverified antecedents of `form` under a law, normalised, into `pool`.
 * One rule: ap_backward's proposals. A simultaneous group: each rule is
 * undone in turn on everything proposed so far (the form included), so a
 * form changed at several places by different rules is reached. */
static ap_status law_proposals_raw(ap_context *ctx, const api_law *law, const form_t *form, form_set *pool);

/* backward through a law that does not see "+": proposals for the form
 * without its boundaries, each given them back (verified forward later) */
static ap_status law_proposals(ap_context *ctx, const api_law *law, const form_t *form, form_set *pool)
{
    size_t np = law->juncture ? 0 : plus_count(ctx, form), i;
    form_t bare = { NULL, 0, 0 }, back = { NULL, 0, 0 };
    form_set raw;
    size_t *at;
    int added;
    ap_status st;

    if (np == 0) {
        return law_proposals_raw(ctx, law, form, pool);
    }
    at = (size_t *)malloc(np * sizeof(size_t));
    if (at == NULL) {
        return AP_ERR_OOM;
    }
    memset(&raw, 0, sizeof(raw));
    st = strip_plus(ctx, form, &bare, at);
    if (st == AP_OK) {
        st = law_proposals_raw(ctx, law, &bare, &raw);
    }
    for (i = 0; st == AP_OK && i < raw.count; i++) {
        st = unstrip_plus(ctx, &bare, &raw.items[i], at, np, first_plus(ctx, form), &back);
        if (st == AP_OK) {
            st = set_add(ctx, pool, &back, &added);
        }
    }
    set_free(&raw);
    free(at);
    api_segbuf_free(&bare);
    api_segbuf_free(&back);
    return st;
}

static ap_status law_proposals_raw(ap_context *ctx, const api_law *law, const form_t *form, form_set *pool)
{
    size_t ri, j, i;
    int added;
    form_t cand;
    ap_status st = AP_OK;

    memset(&cand, 0, sizeof(cand));
    if (law->rule_count > 1) {
        st = set_add(ctx, pool, form, &added);
    }
    for (ri = 0; ri < law->rule_count && st == AP_OK; ri++) {
        size_t n0 = law->rule_count > 1 ? pool->count : 1;
        for (j = 0; j < n0 && st == AP_OK; j++) {
            const form_t *src = law->rule_count > 1 ? &pool->items[j] : form;
            ap_candidates *props = NULL;
            st = ap_backward(ctx, law->rules[ri], src->items, src->count, &props);
            for (i = 0; st == AP_OK && i < props->count && pool->count < GROUP_POOL_LIMIT; i++) {
                size_t k = 0;
                st = normalize(ctx, props->seqs[i], props->lengths[i], &cand, &k);
                if (st != AP_OK || k == 0) {
                    continue;
                }
                st = set_add(ctx, pool, &cand, &added);
            }
            ap_candidates_free(props);
        }
    }
    api_segbuf_free(&cand);
    return st;
}

ap_status ap_cascade_antecedents(
    ap_context *ctx, const ap_cascade *c, const ap_seg *reflex, size_t length, size_t limit,
    ap_candidates **out, int *complete)
{
    return ap_cascade_antecedents_tagged(ctx, c, reflex, length, NULL, 0, limit, out, complete);
}

ap_status ap_cascade_antecedents_tagged(
    ap_context *ctx, const ap_cascade *c, const ap_seg *reflex, size_t length,
    const char *const *tags, size_t tag_count, size_t limit,
    ap_candidates **out, int *complete)
{
    tagset ts = { tags, tag_count };
    form_t target = { NULL, 0, 0 }, cand = { NULL, 0, 0 }, back = { NULL, 0, 0 };
    form_set frontier, next;
    ap_candidates *res = NULL;
    size_t inner = 0, li, fi;
    int done = 1, added;
    ap_status st;

    if (ctx == NULL || c == NULL || out == NULL || complete == NULL || limit == 0
        || (reflex == NULL && length > 0) || (tags == NULL && tag_count > 0)) {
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
        if (!law_applies(law, &ts)) {
            continue; /* the law did not apply to forms with these tags */
        }
        set_sort(ctx, &frontier);
        for (fi = 0; fi < frontier.count && st == AP_OK; fi++) {
            form_set pool;
            size_t pi;
            memset(&pool, 0, sizeof(pool));
            st = law_proposals(ctx, law, &frontier.items[fi], &pool);
            for (pi = 0; st == AP_OK && pi < pool.count; pi++) {
                st = apply_law(ctx, law, &pool.items[pi], &back);
                if (st == AP_OK && form_equal(ctx, &back, &frontier.items[fi])) {
                    st = set_add(ctx, &next, &pool.items[pi], &added);
                    if (st == AP_OK && added && next.count >= limit) {
                        done = 0;
                        break;
                    }
                }
            }
            set_free(&pool);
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
        st = derive_form(ctx, c, &frontier.items[fi], &ts, &d);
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

static uint64_t dist_hash(uint64_t k)
{
    k ^= k >> 33;
    k *= 0xFF51AFD7ED558CCDull;
    k ^= k >> 33;
    return k;
}

static ap_status dist_grow(ap_context *ctx)
{
    size_t cap = ctx->dist_capacity ? ctx->dist_capacity * 2 : 1024, i;
    uint64_t *keys = (uint64_t *)calloc(cap, sizeof(uint64_t));
    double *vals = (double *)malloc(cap * sizeof(double));
    if (keys == NULL || vals == NULL) {
        free(keys);
        free(vals);
        return AP_ERR_OOM;
    }
    for (i = 0; i < ctx->dist_capacity; i++) {
        if (ctx->dist_keys[i] != 0) {
            size_t slot = (size_t)dist_hash(ctx->dist_keys[i]) & (cap - 1);
            while (keys[slot] != 0) {
                slot = (slot + 1) & (cap - 1);
            }
            keys[slot] = ctx->dist_keys[i];
            vals[slot] = ctx->dist_vals[i];
        }
    }
    free(ctx->dist_keys);
    free(ctx->dist_vals);
    ctx->dist_keys = keys;
    ctx->dist_vals = vals;
    ctx->dist_capacity = cap;
    return AP_OK;
}

/* merkmal's distance, cached per pair of segments: a segment's grapheme
 * never changes, so the distance of two ids is fixed for the context */
static ap_status seg_dist(ap_context *ctx, ap_seg a, ap_seg b, double *out)
{
    const char *ga = ctx->segs[a].grapheme, *gb = ctx->segs[b].grapheme;
    int cmp = 0;
    uint64_t key = a < b ? ((uint64_t)a << 32 | b) : ((uint64_t)b << 32 | a);
    size_t slot = 0;
    ap_status st;

    if (ctx->dist_capacity) {
        slot = (size_t)dist_hash(key) & (ctx->dist_capacity - 1);
        while (ctx->dist_keys[slot] != 0) {
            if (ctx->dist_keys[slot] == key) {
                *out = ctx->dist_vals[slot];
                return AP_OK;
            }
            slot = (slot + 1) & (ctx->dist_capacity - 1);
        }
    }
    if (strcmp(ga, gb) > 0) { /* canonical order: symmetric by construction */
        const char *t = ga;
        ga = gb;
        gb = t;
    }
    st = ap_segment_distance(ctx, ga, gb, out, &cmp);
    if (st != AP_OK || key == 0) {
        return st;
    }
    if (2 * (ctx->dist_count + 1) > ctx->dist_capacity) {
        if (dist_grow(ctx) != AP_OK) {
            return AP_OK; /* uncached, still correct */
        }
        slot = (size_t)dist_hash(key) & (ctx->dist_capacity - 1);
        while (ctx->dist_keys[slot] != 0) {
            slot = (slot + 1) & (ctx->dist_capacity - 1);
        }
    }
    ctx->dist_keys[slot] = key;
    ctx->dist_vals[slot] = *out;
    ctx->dist_count++;
    return AP_OK;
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
    return ap_cascade_check_tagged(ctx, c, proto, plen, attested, alen, NULL, 0, gap, out);
}

ap_status ap_cascade_check_tagged(
    ap_context *ctx, const ap_cascade *c, const ap_seg *proto, size_t plen,
    const ap_seg *attested, size_t alen, const char *const *tags, size_t tag_count,
    double gap, ap_check **out)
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
    st = ap_cascade_derive_tagged(ctx, c, proto, plen, tags, tag_count, &ch->derivation);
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
