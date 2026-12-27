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
    unsigned int flags;  /* AP_LAW_BLOCK_MORPHEME | AP_LAW_OPTIONAL | AP_LAW_SPORADIC */
    double prob;         /* application probability in (0, 1]; default 1.0 */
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
    l.prob = 1.0;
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

ap_status ap_cascade_set_law_flags(ap_cascade *c, size_t index, unsigned int flags)
{
    unsigned int allowed = AP_LAW_BLOCK_MORPHEME | AP_LAW_OPTIONAL | AP_LAW_SPORADIC;
    if (c == NULL || index >= c->count || (flags & ~allowed) != 0u) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    c->laws[index].flags = flags;
    if (c->laws[index].prob >= 1.0) {
        if ((flags & AP_LAW_SPORADIC) != 0u) {
            c->laws[index].prob = 0.15;
        } else if ((flags & AP_LAW_OPTIONAL) != 0u) {
            c->laws[index].prob = 0.5;
        }
    }
    return AP_OK;
}

ap_status ap_cascade_law_flags(const ap_cascade *c, size_t index, unsigned int *flags)
{
    if (c == NULL || index >= c->count || flags == NULL) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *flags = c->laws[index].flags;
    return AP_OK;
}

ap_status ap_cascade_set_law_prob(ap_cascade *c, size_t index, double prob)
{
    if (c == NULL || index >= c->count || !(prob > 0.0 && prob <= 1.0)) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    c->laws[index].prob = prob;
    return AP_OK;
}

ap_status ap_cascade_law_prob(const ap_cascade *c, size_t index, double *prob)
{
    if (c == NULL || index >= c->count || prob == NULL) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *prob = c->laws[index].prob;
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

static int law_sees_plus(const api_law *law)
{
    return law->juncture || (law->flags & AP_LAW_BLOCK_MORPHEME) != 0u;
}

static ap_status apply_law(ap_context *ctx, const api_law *law, const form_t *in, form_t *out)
{
    size_t np = law_sees_plus(law) ? 0 : plus_count(ctx, in);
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

    if (added != NULL) *added = 0;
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
    if (added != NULL) *added = 1;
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
    size_t np = law_sees_plus(law) ? 0 : plus_count(ctx, form), i;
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

/* ---- trace-licensed latent backward (vanished phonemes & fused "+") -------
 * A context-free deletion law (e.g. "h₁|h₂|h₃ > :null:" or "+ > :null:") has
 * infinitely many unverified preimages. Here we restore up to `max_latents`
 * deleted symbols per candidate only where an earlier law in the cascade can
 * interact with them, mark each inserted position as pending, and license a
 * pending position at an earlier law `lj` iff removing it changes `lj`'s
 * action: apply_law(lj, prop \ {q}) != cur \ {p}. This single counterfactual
 * test licenses both triggers (colouring, lengthening) and opaque blockers
 * (AP_LAW_BLOCK_MORPHEME preventing a change across "+"). Any candidate with
 * an unlicensed insertion remaining at the start of the cascade is dropped,
 * and every survivor is verified forward through the whole cascade. */

typedef struct latent_state {
    form_t form;
    uint8_t *pend;      /* pend[i] == 1 iff form.items[i] awaits licensing */
    size_t inserted;    /* total latent insertions used so far */
} latent_state;

typedef struct latent_set {
    latent_state *items;
    size_t count;
    size_t capacity;
} latent_set;

static void latent_state_free(latent_state *s)
{
    api_segbuf_free(&s->form);
    free(s->pend);
    s->pend = NULL;
    s->inserted = 0;
}

static void latent_set_free(latent_set *ls)
{
    size_t i;
    for (i = 0; i < ls->count; i++) {
        latent_state_free(&ls->items[i]);
    }
    free(ls->items);
    ls->items = NULL;
    ls->count = 0;
    ls->capacity = 0;
}

static int latent_state_equal(
    const ap_context *ctx, const latent_state *a, const form_t *b_form, const uint8_t *b_pend)
{
    size_t i;
    if (!form_equal(ctx, &a->form, b_form)) {
        return 0;
    }
    for (i = 0; i < a->form.count; i++) {
        if (a->pend[i] != b_pend[i]) {
            return 0;
        }
    }
    return 1;
}

static ap_status latent_set_add(
    const ap_context *ctx, latent_set *ls, const form_t *form, const uint8_t *pend,
    size_t inserted, int *added)
{
    size_t i;

    *added = 0;
    for (i = 0; i < ls->count; i++) {
        if (latent_state_equal(ctx, &ls->items[i], form, pend)) {
            if (inserted < ls->items[i].inserted) {
                ls->items[i].inserted = inserted;
            }
            return AP_OK;
        }
    }
    if (ls->count == ls->capacity) {
        size_t nc = ls->capacity ? ls->capacity * 2 : 32;
        latent_state *ni = (latent_state *)realloc(ls->items, nc * sizeof(*ni));
        if (ni == NULL) {
            return AP_ERR_OOM;
        }
        ls->items = ni;
        ls->capacity = nc;
    }
    memset(&ls->items[ls->count], 0, sizeof(latent_state));
    if (form->count > 0) {
        ls->items[ls->count].form.items = (ap_seg *)malloc(form->count * sizeof(ap_seg));
        ls->items[ls->count].pend = (uint8_t *)malloc(form->count * sizeof(uint8_t));
        if (ls->items[ls->count].form.items == NULL || ls->items[ls->count].pend == NULL) {
            latent_state_free(&ls->items[ls->count]);
            return AP_ERR_OOM;
        }
        memcpy(ls->items[ls->count].form.items, form->items, form->count * sizeof(ap_seg));
        memcpy(ls->items[ls->count].pend, pend, form->count * sizeof(uint8_t));
        ls->items[ls->count].form.count = form->count;
        ls->items[ls->count].form.capacity = form->count;
    }
    ls->items[ls->count].inserted = inserted;
    ls->count++;
    *added = 1;
    return AP_OK;
}

static int rule_post_is_empty(const ap_rule *r)
{
    if (r->post_count == 0) {
        return 1;
    }
    return r->post_count == 1 && r->post[0].kind == API_TOK_EMPTY;
}

static ap_status collect_cf_deleted_segs(const api_law *law, ap_seg **segs_out, size_t *count_out)
{
    size_t ri, ci, cap = 0, n = 0;
    ap_seg *arr = NULL;

    *segs_out = NULL;
    *count_out = 0;
    for (ri = 0; ri < law->rule_count; ri++) {
        const ap_rule *r = law->rules[ri];
        const api_tok *tok;
        if (r->left_len != 0 || r->right_len != 0 || !rule_post_is_empty(r) || r->ante_count != 1) {
            continue;
        }
        tok = &r->ante[0];
        if (tok->kind == API_TOK_SEGMENT) {
            size_t k;
            int dup = 0;
            for (k = 0; k < n; k++) {
                if (arr[k] == tok->seg) {
                    dup = 1;
                    break;
                }
            }
            if (!dup) {
                if (n == cap) {
                    size_t nc = cap ? cap * 2 : 8;
                    ap_seg *na = (ap_seg *)realloc(arr, nc * sizeof(ap_seg));
                    if (na == NULL) {
                        free(arr);
                        return AP_ERR_OOM;
                    }
                    arr = na;
                    cap = nc;
                }
                arr[n++] = tok->seg;
            }
        } else if (tok->kind == API_TOK_CHOICE || tok->kind == API_TOK_SET) {
            for (ci = 0; ci < tok->child_count; ci++) {
                if (tok->children[ci].kind == API_TOK_SEGMENT) {
                    ap_seg s = tok->children[ci].seg;
                    size_t k;
                    int dup = 0;
                    for (k = 0; k < n; k++) {
                        if (arr[k] == s) {
                            dup = 1;
                            break;
                        }
                    }
                    if (!dup) {
                        if (n == cap) {
                            size_t nc = cap ? cap * 2 : 8;
                            ap_seg *na = (ap_seg *)realloc(arr, nc * sizeof(ap_seg));
                            if (na == NULL) {
                                free(arr);
                                return AP_ERR_OOM;
                            }
                            arr = na;
                            cap = nc;
                        }
                        arr[n++] = s;
                    }
                }
            }
        }
    }
    *segs_out = arr;
    *count_out = n;
    return AP_OK;
}

static int seg_subset_of_partial(const ap_context *ctx, ap_seg concrete, ap_seg pattern)
{
    const ap_segment *p, *c;
    if (concrete == AP_SEG_BOUNDARY || pattern == AP_SEG_BOUNDARY) {
        return 0;
    }
    p = &ctx->segs[pattern];
    c = &ctx->segs[concrete];
    if (!p->partial) {
        return concrete == pattern;
    }
    if (api_labels_empty(&p->positive) && api_labels_empty(&p->negative)) {
        return 0;
    }
    return api_labels_subset(&p->positive, &c->labels)
        && !api_labels_intersect(&p->negative, &c->labels);
}

static int tok_could_use_seg(const ap_context *ctx, const api_tok *t, ap_seg seg)
{
    size_t i;
    if (t->kind == API_TOK_SEGMENT) {
        return t->seg == seg || seg_subset_of_partial(ctx, seg, t->seg);
    }
    for (i = 0; i < t->child_count; i++) {
        if (tok_could_use_seg(ctx, &t->children[i], seg)) {
            return 1;
        }
    }
    return 0;
}

static int earlier_law_uses_seg(
    const ap_context *ctx, const ap_cascade *c, const tagset *ts, size_t limit_li, ap_seg seg)
{
    size_t j, ri, ti;
    int plus = is_plus(ctx, seg);

    for (j = 0; j < limit_li; j++) {
        const api_law *law = &c->laws[j];
        if (!law_applies(law, ts)) {
            continue;
        }
        if (plus && law_sees_plus(law)) {
            return 1;
        }
        for (ri = 0; ri < law->rule_count; ri++) {
            const ap_rule *r = law->rules[ri];
            for (ti = 0; ti < r->ante_count; ti++) {
                if (tok_could_use_seg(ctx, &r->ante[ti], seg)) {
                    return 1;
                }
            }
            for (ti = 0; ti < r->post_count; ti++) {
                if (tok_could_use_seg(ctx, &r->post[ti], seg)) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* Remove index `skip` from `src` into `dst` (already allocated segbuf). */
static ap_status form_without_pos(const form_t *src, size_t skip, form_t *dst)
{
    size_t i;
    ap_status st = AP_OK;
    dst->count = 0;
    for (i = 0; i < src->count && st == AP_OK; i++) {
        if (i != skip) {
            st = api_segbuf_push(dst, src->items[i]);
        }
    }
    return st;
}

/* Map each position `p` of `cur` to its aligned position `q` in `prop`
 * (or `(size_t)-1` if `cur[p]` was rewritten/deleted by `prop`). */
static ap_status align_cur_to_prop(const form_t *cur, const form_t *prop, size_t *map_out)
{
    size_t n = cur->count, m = prop->count, i, j;
    size_t *dp;

    for (i = 0; i < n; i++) {
        map_out[i] = (size_t)-1;
    }
    if (n == m) {
        int all_match = 1;
        for (i = 0; i < n; i++) {
            map_out[i] = i;
            if (cur->items[i] != prop->items[i]) {
                all_match = 0;
            }
        }
        if (all_match) {
            return AP_OK;
        }
        /* Even on equal-length substitutions, index i aligns to index i if segments match */
        for (i = 0; i < n; i++) {
            map_out[i] = (cur->items[i] == prop->items[i]) ? i : (size_t)-1;
        }
        return AP_OK;
    }
    dp = (size_t *)malloc((n + 1) * (m + 1) * sizeof(size_t));
    if (dp == NULL) {
        return AP_ERR_OOM;
    }
#define DP(r, col) dp[(r) * (m + 1) + (col)]
    for (i = 0; i <= n; i++) {
        DP(i, 0) = i;
    }
    for (j = 0; j <= m; j++) {
        DP(0, j) = j;
    }
    for (i = 1; i <= n; i++) {
        for (j = 1; j <= m; j++) {
            size_t cost = (cur->items[i - 1] == prop->items[j - 1]) ? 0 : 1;
            size_t best = DP(i - 1, j - 1) + cost;
            if (DP(i - 1, j) + 1 < best) {
                best = DP(i - 1, j) + 1;
            }
            if (DP(i, j - 1) + 1 < best) {
                best = DP(i, j - 1) + 1;
            }
            DP(i, j) = best;
        }
    }
    i = n;
    j = m;
    while (i > 0 || j > 0) {
        if (i > 0 && j > 0) {
            size_t cost = (cur->items[i - 1] == prop->items[j - 1]) ? 0 : 1;
            if (DP(i, j) == DP(i - 1, j - 1) + cost) {
                if (cost == 0) {
                    map_out[i - 1] = j - 1;
                }
                i--;
                j--;
                continue;
            }
        }
        if (i > 0 && DP(i, j) == DP(i - 1, j) + 1) {
            i--;
        } else {
            j--;
        }
    }
#undef DP
    free(dp);
    return AP_OK;
}

/* Given state `cur_s` and verified backward proposal `prop` for `law`, compute
 * `new_pend` (length `prop->count`): a pending position `p` in `cur_s` maps to
 * `q` in `prop`; if removing `q` from `prop` changes `apply_law(law, ...)`
 * relative to `cur_s->form \ {p}`, then `q` is LICENSED (`new_pend[q] = 0`),
 * otherwise it stays PENDING (`new_pend[q] = 1`). */
static ap_status update_pending_for_prop(
    ap_context *ctx, const api_law *law, const latent_state *cur_s,
    const form_t *prop, uint8_t *new_pend)
{
    size_t i, has_pend = 0;
    size_t *map = NULL;
    form_t cur_wo = { NULL, 0, 0 }, prop_wo = { NULL, 0, 0 }, app_wo = { NULL, 0, 0 };
    ap_status st = AP_OK;

    memset(new_pend, 0, prop->count * sizeof(uint8_t));
    for (i = 0; i < cur_s->form.count; i++) {
        if (cur_s->pend[i]) {
            has_pend = 1;
            break;
        }
    }
    if (!has_pend) {
        return AP_OK;
    }
    map = (size_t *)malloc(cur_s->form.count * sizeof(size_t));
    if (map == NULL) {
        return AP_ERR_OOM;
    }
    st = align_cur_to_prop(&cur_s->form, prop, map);
    for (i = 0; st == AP_OK && i < cur_s->form.count; i++) {
        size_t q;
        if (!cur_s->pend[i]) {
            continue;
        }
        q = map[i];
        if (q == (size_t)-1 || q >= prop->count) {
            /* Law directly rewrote into this segment -> licensed! */
            continue;
        }
        st = form_without_pos(&cur_s->form, i, &cur_wo);
        if (st == AP_OK) {
            st = form_without_pos(prop, q, &prop_wo);
        }
        if (st == AP_OK) {
            st = apply_law(ctx, law, &prop_wo, &app_wo);
        }
        if (st == AP_OK) {
            if (form_equal(ctx, &app_wo, &cur_wo)) {
                /* Removing the latent segment did not change law's action -> still pending */
                new_pend[q] = 1;
            }
        }
    }
    free(map);
    api_segbuf_free(&cur_wo);
    api_segbuf_free(&prop_wo);
    api_segbuf_free(&app_wo);
    return st;
}

static ap_status insert_latents_recursive(
    ap_context *ctx, const api_law *law, const form_t *orig_form, const latent_state *base,
    const ap_seg *dels, size_t ndels, size_t max_latents, size_t work_limit,
    size_t start_pos, latent_set *dst, int *complete_flag)
{
    size_t pos, di;
    form_t cand = { NULL, 0, 0 }, back = { NULL, 0, 0 };
    uint8_t *pend = NULL;
    ap_status st = AP_OK;

    if (base->inserted >= max_latents || dst->count >= work_limit) {
        if (dst->count >= work_limit) {
            *complete_flag = 0;
        }
        return AP_OK;
    }
    /* Insert inside outer "#" boundaries: positions 1 .. base->form.count - 1 */
    for (pos = start_pos; st == AP_OK && pos < base->form.count; pos++) {
        for (di = 0; st == AP_OK && di < ndels; di++) {
            size_t k;
            int added = 0;
            if (dst->count >= work_limit) {
                *complete_flag = 0;
                break;
            }
            cand.count = 0;
            pend = (uint8_t *)malloc((base->form.count + 1) * sizeof(uint8_t));
            if (pend == NULL) {
                st = AP_ERR_OOM;
                break;
            }
            for (k = 0; k < pos && st == AP_OK; k++) {
                st = api_segbuf_push(&cand, base->form.items[k]);
                pend[k] = base->pend[k];
            }
            if (st == AP_OK) {
                st = api_segbuf_push(&cand, dels[di]);
                pend[pos] = 1;
            }
            for (k = pos; k < base->form.count && st == AP_OK; k++) {
                st = api_segbuf_push(&cand, base->form.items[k]);
                pend[k + 1] = base->pend[k];
            }
            if (st == AP_OK) {
                st = apply_law(ctx, law, &cand, &back);
            }
            if (st == AP_OK && form_equal(ctx, &back, orig_form)) {
                st = latent_set_add(ctx, dst, &cand, pend, base->inserted + 1, &added);
                if (st == AP_OK && added && base->inserted + 1 < max_latents) {
                    latent_state next_base;
                    next_base.form = cand;
                    next_base.pend = pend;
                    next_base.inserted = base->inserted + 1;
                    st = insert_latents_recursive(
                        ctx, law, orig_form, &next_base, dels, ndels, max_latents, work_limit,
                        pos + 1, dst, complete_flag);
                }
            }
            free(pend);
            pend = NULL;
        }
    }
    api_segbuf_free(&cand);
    api_segbuf_free(&back);
    return st;
}

ap_status ap_cascade_antecedents_latent(
    ap_context *ctx, const ap_cascade *c, const ap_seg *reflex, size_t length,
    const char *const *tags, size_t tag_count, size_t max_latents, size_t limit,
    ap_candidates **out, int *complete)
{
    tagset ts = { tags, tag_count };
    form_t target = { NULL, 0, 0 }, back = { NULL, 0, 0 };
    latent_set frontier, next;
    form_set survivors;
    ap_candidates *res = NULL;
    size_t inner = 0, li, fi, work_limit;
    uint8_t *zpend = NULL;
    int done = 1, added = 0;
    ap_status st;

    if (ctx == NULL || c == NULL || out == NULL || complete == NULL || limit == 0
        || (reflex == NULL && length > 0) || (tags == NULL && tag_count > 0)) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    if (max_latents == 0) {
        return ap_cascade_antecedents_tagged(ctx, c, reflex, length, tags, tag_count, limit, out, complete);
    }
    *out = NULL;
    *complete = 0;
    memset(&frontier, 0, sizeof(frontier));
    memset(&next, 0, sizeof(next));
    memset(&survivors, 0, sizeof(survivors));
    work_limit = limit < 512u ? 4096u : (limit <= GROUP_POOL_LIMIT / 8u ? limit * 8u : GROUP_POOL_LIMIT);

    st = normalize(ctx, reflex, length, &target, &inner);
    if (st == AP_OK && inner == 0) {
        st = AP_ERR_INVALID_ARGUMENT;
    }
    if (st == AP_OK) {
        zpend = (uint8_t *)calloc(target.count, sizeof(uint8_t));
        if (zpend == NULL) {
            st = AP_ERR_OOM;
        } else {
            st = latent_set_add(ctx, &frontier, &target, zpend, 0, &added);
            free(zpend);
            zpend = NULL;
        }
    }

    for (li = c->count; li-- > 0 && st == AP_OK;) {
        const api_law *law = &c->laws[li];
        ap_seg *dels = NULL, *useful = NULL;
        size_t ndels = 0, nuseful = 0, di;

        if (!law_applies(law, &ts)) {
            continue;
        }
        st = collect_cf_deleted_segs(law, &dels, &ndels);
        if (st == AP_OK && ndels > 0) {
            useful = (ap_seg *)malloc(ndels * sizeof(ap_seg));
            if (useful == NULL) {
                st = AP_ERR_OOM;
            } else {
                for (di = 0; di < ndels; di++) {
                    if (earlier_law_uses_seg(ctx, c, &ts, li, dels[di])) {
                        useful[nuseful++] = dels[di];
                    }
                }
            }
        }
        free(dels);
        dels = NULL;

        for (fi = 0; fi < frontier.count && st == AP_OK; fi++) {
            const latent_state *cur_s = &frontier.items[fi];
            form_set pool;
            size_t pi;
            memset(&pool, 0, sizeof(pool));
            st = law_proposals(ctx, law, &cur_s->form, &pool);
            for (pi = 0; st == AP_OK && pi < pool.count; pi++) {
                st = apply_law(ctx, law, &pool.items[pi], &back);
                if (st == AP_OK && form_equal(ctx, &back, &cur_s->form)) {
                    uint8_t *npend = (uint8_t *)calloc(pool.items[pi].count, sizeof(uint8_t));
                    if (npend == NULL) {
                        st = AP_ERR_OOM;
                    } else {
                        st = update_pending_for_prop(ctx, law, cur_s, &pool.items[pi], npend);
                        if (st == AP_OK) {
                            st = latent_set_add(ctx, &next, &pool.items[pi], npend, cur_s->inserted, &added);
                            if (st == AP_OK && added && next.count >= work_limit) {
                                done = 0;
                            }
                        }
                        free(npend);
                    }
                    if (!done && next.count >= work_limit) {
                        break;
                    }
                }
            }
            set_free(&pool);
            if (st == AP_OK && nuseful > 0 && cur_s->inserted < max_latents && next.count < work_limit) {
                st = insert_latents_recursive(
                    ctx, law, &cur_s->form, cur_s, useful, nuseful, max_latents, work_limit, 1, &next, &done);
            }
            if (!done && next.count >= work_limit) {
                break;
            }
        }
        free(useful);
        latent_set_free(&frontier);
        frontier = next;
        memset(&next, 0, sizeof(next));
        if (frontier.count == 0) {
            break;
        }
    }

    /* Keep only fully licensed candidates (zero pending positions remaining) */
    for (fi = 0; st == AP_OK && fi < frontier.count; fi++) {
        size_t i;
        int any_pend = 0;
        for (i = 0; i < frontier.items[fi].form.count; i++) {
            if (frontier.items[fi].pend[i]) {
                any_pend = 1;
                break;
            }
        }
        if (!any_pend) {
            st = set_add(ctx, &survivors, &frontier.items[fi].form, &added);
        }
    }
    if (st == AP_OK) {
        set_sort(ctx, &survivors);
        res = (ap_candidates *)calloc(1, sizeof(*res));
        if (res == NULL) {
            st = AP_ERR_OOM;
        }
    }
    if (st == AP_OK) {
        size_t cap = survivors.count < limit ? survivors.count : limit;
        res->seqs = (ap_seg **)calloc(cap + 1, sizeof(ap_seg *));
        res->lengths = (size_t *)calloc(cap + 1, sizeof(size_t));
        if (res->seqs == NULL || res->lengths == NULL) {
            st = AP_ERR_OOM;
        }
    }
    for (fi = 0; st == AP_OK && fi < survivors.count; fi++) {
        ap_derivation *d = NULL;
        if (res->count >= limit) {
            done = 0;
            break;
        }
        st = derive_form(ctx, c, &survivors.items[fi], &ts, &d);
        if (st == AP_OK && form_equal(ctx, &d->stages[d->count - 1], &target)) {
            size_t n = inner_count(&survivors.items[fi]);
            ap_seg *copy = (ap_seg *)malloc((n + 1) * sizeof(ap_seg));
            if (copy == NULL) {
                st = AP_ERR_OOM;
            } else {
                memcpy(copy, inner_items(&survivors.items[fi]), n * sizeof(ap_seg));
                res->seqs[res->count] = copy;
                res->lengths[res->count] = n;
                res->count++;
            }
        }
        ap_derivation_free(d);
    }
    latent_set_free(&frontier);
    latent_set_free(&next);
    set_free(&survivors);
    api_segbuf_free(&target);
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

/* ---- probabilistic forward distributions & posterior-scored antecedents --- */

typedef struct dist_entry {
    form_t form;
    char *key;
    double prob;
    double log_prob;
} dist_entry;

struct ap_form_dist {
    dist_entry *items;
    size_t count;
    size_t capacity;
    double entropy;
    double total_mass;
};

void ap_form_dist_free(ap_form_dist *d)
{
    size_t i;
    if (d == NULL) {
        return;
    }
    for (i = 0; i < d->count; i++) {
        api_segbuf_free(&d->items[i].form);
        free(d->items[i].key);
    }
    free(d->items);
    free(d);
}

size_t ap_form_dist_count(const ap_form_dist *d)
{
    return d != NULL ? d->count : 0;
}

ap_status ap_form_dist_get(
    const ap_form_dist *d, size_t index,
    const ap_seg **form, size_t *length, double *prob, double *log_prob)
{
    if (d == NULL || index >= d->count) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    if (form != NULL) {
        *form = inner_items(&d->items[index].form);
    }
    if (length != NULL) {
        *length = inner_count(&d->items[index].form);
    }
    if (prob != NULL) {
        *prob = d->items[index].prob;
    }
    if (log_prob != NULL) {
        *log_prob = d->items[index].log_prob;
    }
    return AP_OK;
}

double ap_form_dist_entropy(const ap_form_dist *d)
{
    return d != NULL ? d->entropy : 0.0;
}

double ap_form_dist_total_mass(const ap_form_dist *d)
{
    return d != NULL ? d->total_mass : 0.0;
}

static ap_status dist_add_mass(
    const ap_context *ctx, ap_form_dist *d, const form_t *f, double mass)
{
    char *k;
    size_t i;

    if (mass <= 0.0) {
        return AP_OK;
    }
    k = form_key(ctx, f);
    if (k == NULL) {
        return AP_ERR_OOM;
    }
    for (i = 0; i < d->count; i++) {
        if (strcmp(d->items[i].key, k) == 0) {
            d->items[i].prob += mass;
            free(k);
            return AP_OK;
        }
    }
    if (d->count == d->capacity) {
        size_t nc = d->capacity == 0 ? 8 : d->capacity * 2;
        dist_entry *grown = (dist_entry *)realloc(d->items, nc * sizeof(dist_entry));
        if (grown == NULL) {
            free(k);
            return AP_ERR_OOM;
        }
        d->items = grown;
        d->capacity = nc;
    }
    memset(&d->items[d->count], 0, sizeof(dist_entry));
    if (form_copy(f, &d->items[d->count].form) != AP_OK) {
        free(k);
        return AP_ERR_OOM;
    }
    d->items[d->count].key = k;
    d->items[d->count].prob = mass;
    d->items[d->count].log_prob = log(mass);
    d->count++;
    return AP_OK;
}

static int dist_entry_cmp(const void *a, const void *b)
{
    const dist_entry *x = (const dist_entry *)a;
    const dist_entry *y = (const dist_entry *)b;
    if (x->prob > y->prob + 1e-15) return -1;
    if (y->prob > x->prob + 1e-15) return 1;
    return strcmp(x->key, y->key);
}

static void dist_finalize(ap_form_dist *d, size_t max_states, int renormalize)
{
    size_t i;
    double mass = 0.0, h = 0.0;

    if (d->count > 1) {
        qsort(d->items, d->count, sizeof(dist_entry), dist_entry_cmp);
    }
    if (max_states > 0 && d->count > max_states) {
        for (i = max_states; i < d->count; i++) {
            api_segbuf_free(&d->items[i].form);
            free(d->items[i].key);
        }
        d->count = max_states;
    }
    for (i = 0; i < d->count; i++) {
        mass += d->items[i].prob;
    }
    d->total_mass = mass;
    if (renormalize && mass > 0.0) {
        for (i = 0; i < d->count; i++) {
            d->items[i].prob /= mass;
        }
    }
    for (i = 0; i < d->count; i++) {
        double p = d->items[i].prob;
        d->items[i].log_prob = p > 0.0 ? log(p) : -1e300;
        if (p > 1e-15) {
            h -= p * log2(p);
        }
    }
    d->entropy = h < 0.0 ? 0.0 : h;
}

ap_status ap_cascade_derive_dist(
    ap_context *ctx, const ap_cascade *c,
    const ap_seg *const *forms, const size_t *lengths, const double *priors, size_t form_count,
    const char *const *tags, size_t tag_count,
    size_t max_states, ap_form_dist **out)
{
    ap_form_dist *cur = NULL;
    tagset ts;
    size_t i, k;
    double psum = 0.0;
    ap_status st = AP_OK;

    if (ctx == NULL || c == NULL || forms == NULL || lengths == NULL || form_count == 0 || out == NULL) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *out = NULL;
    if (max_states == 0) {
        max_states = 256;
    }
    ts.tags = tags;
    ts.count = tag_count;

    cur = (ap_form_dist *)calloc(1, sizeof(*cur));
    if (cur == NULL) {
        return AP_ERR_OOM;
    }
    for (i = 0; i < form_count; i++) {
        double pr = priors != NULL ? priors[i] : 1.0;
        if (pr < 0.0) {
            ap_form_dist_free(cur);
            return AP_ERR_INVALID_ARGUMENT;
        }
        psum += pr;
    }
    if (psum <= 0.0) {
        ap_form_dist_free(cur);
        return AP_ERR_INVALID_ARGUMENT;
    }
    for (i = 0; i < form_count && st == AP_OK; i++) {
        form_t nf;
        size_t inner = 0;
        double pr = (priors != NULL ? priors[i] : 1.0) / psum;
        if (pr <= 0.0) continue;
        memset(&nf, 0, sizeof(nf));
        st = normalize(ctx, forms[i], lengths[i], &nf, &inner);
        if (st == AP_OK && inner == 0) {
            st = AP_ERR_INVALID_ARGUMENT;
        }
        if (st == AP_OK) {
            st = dist_add_mass(ctx, cur, &nf, pr);
        }
        api_segbuf_free(&nf);
    }

    for (k = 0; k < c->count && st == AP_OK; k++) {
        const api_law *law = &c->laws[k];
        ap_form_dist *next;
        if (!law_applies(law, &ts)) {
            continue;
        }
        next = (ap_form_dist *)calloc(1, sizeof(*next));
        if (next == NULL) {
            st = AP_ERR_OOM;
            break;
        }
        for (i = 0; i < cur->count && st == AP_OK; i++) {
            form_t applied;
            int changed = 0;
            memset(&applied, 0, sizeof(applied));
            st = apply_law(ctx, law, &cur->items[i].form, &applied);
            if (st == AP_OK) {
                changed = !form_equal(ctx, &cur->items[i].form, &applied);
                if (!changed || law->prob >= 1.0) {
                    st = dist_add_mass(ctx, next, &applied, cur->items[i].prob);
                } else {
                    st = dist_add_mass(ctx, next, &applied, cur->items[i].prob * law->prob);
                    if (st == AP_OK) {
                        st = dist_add_mass(ctx, next, &cur->items[i].form,
                                           cur->items[i].prob * (1.0 - law->prob));
                    }
                }
            }
            api_segbuf_free(&applied);
        }
        ap_form_dist_free(cur);
        cur = next;
        if (st == AP_OK) {
            dist_finalize(cur, max_states, 0);
        }
    }

    if (st != AP_OK) {
        ap_form_dist_free(cur);
        return st;
    }
    dist_finalize(cur, max_states, 1);
    *out = cur;
    return AP_OK;
}

ap_status ap_cascade_derive_prob(
    ap_context *ctx, const ap_cascade *c,
    const ap_seg *form, size_t length,
    const char *const *tags, size_t tag_count,
    size_t max_states, ap_form_dist **out)
{
    const ap_seg *forms[1];
    size_t lengths[1];
    double priors[1] = {1.0};
    if (form == NULL) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    forms[0] = form;
    lengths[0] = length;
    return ap_cascade_derive_dist(ctx, c, forms, lengths, priors, 1, tags, tag_count, max_states, out);
}

ap_status ap_cascade_antecedents_prob(
    ap_context *ctx, const ap_cascade *c,
    const ap_seg *reflex, size_t length,
    const char *const *tags, size_t tag_count,
    size_t max_latents, size_t limit,
    ap_form_dist **out, int *complete_out)
{
    form_t target;
    size_t inner = 0, i, k;
    form_set cur, next, pool;
    tagset ts;
    int complete = 1;
    ap_form_dist *res = NULL;
    char *target_key = NULL;
    ap_status st = AP_OK;

    if (ctx == NULL || c == NULL || reflex == NULL || out == NULL || limit == 0) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *out = NULL;
    if (complete_out != NULL) *complete_out = 1;
    memset(&target, 0, sizeof(target));
    memset(&cur, 0, sizeof(cur));
    memset(&next, 0, sizeof(next));
    memset(&pool, 0, sizeof(pool));
    ts.tags = tags;
    ts.count = tag_count;

    st = normalize(ctx, reflex, length, &target, &inner);
    if (st == AP_OK && inner == 0) {
        st = AP_ERR_INVALID_ARGUMENT;
    }
    if (st == AP_OK) {
        target_key = form_key(ctx, &target);
        if (target_key == NULL) st = AP_ERR_OOM;
    }
    if (st == AP_OK) {
        st = set_add(ctx, &cur, &target, NULL);
    }

    /* 1. Backward pass honoring optional/probabilistic laws (both applied and skipped branches) */
    for (k = c->count; k-- > 0 && st == AP_OK;) {
        const api_law *law = &c->laws[k];
        if (!law_applies(law, &ts)) {
            continue;
        }
        memset(&next, 0, sizeof(next));
        for (i = 0; i < cur.count && st == AP_OK; i++) {
            size_t j;
            /* If optional/probabilistic, the law may have been skipped */
            if (law->prob < 1.0) {
                if (next.count >= limit) {
                    complete = 0;
                } else {
                    st = set_add(ctx, &next, &cur.items[i], NULL);
                }
            }
            memset(&pool, 0, sizeof(pool));
            if (st == AP_OK) {
                st = law_proposals(ctx, law, &cur.items[i], &pool);
            }
            for (j = 0; j < pool.count && st == AP_OK; j++) {
                form_t chk;
                memset(&chk, 0, sizeof(chk));
                st = apply_law(ctx, law, &pool.items[j], &chk);
                if (st == AP_OK && form_equal(ctx, &chk, &cur.items[i])) {
                    if (next.count >= limit) {
                        complete = 0;
                    } else {
                        st = set_add(ctx, &next, &pool.items[j], NULL);
                    }
                }
                api_segbuf_free(&chk);
            }
            set_free(&pool);
        }
        set_free(&cur);
        cur = next;
        memset(&next, 0, sizeof(next));
    }

    /* 2. Union in trace-licensed latent antecedents if max_latents > 0 */
    if (st == AP_OK && max_latents > 0) {
        ap_candidates *lat = NULL;
        int lat_comp = 1;
        if (ap_cascade_antecedents_latent(ctx, c, reflex, length, tags, tag_count,
                                          max_latents, limit, &lat, &lat_comp) == AP_OK) {
            size_t li, ln = ap_candidates_count(lat);
            if (!lat_comp) complete = 0;
            for (li = 0; li < ln && st == AP_OK; li++) {
                const ap_seg *ls = NULL;
                size_t ll = 0;
                form_t lf;
                size_t linner = 0;
                memset(&lf, 0, sizeof(lf));
                if (ap_candidates_get(lat, li, &ls, &ll) == AP_OK
                    && normalize(ctx, ls, ll, &lf, &linner) == AP_OK && linner > 0) {
                    st = set_add(ctx, &cur, &lf, NULL);
                }
                api_segbuf_free(&lf);
            }
            ap_candidates_free(lat);
        }
    }

    /* 3. Exact forward-probabilistic likelihood verification & posterior normalization */
    if (st == AP_OK) {
        res = (ap_form_dist *)calloc(1, sizeof(*res));
        if (res == NULL) {
            st = AP_ERR_OOM;
        }
    }
    for (i = 0; i < cur.count && st == AP_OK; i++) {
        ap_form_dist *fwd = NULL;
        double lik = 0.0;
        size_t fi;
        st = ap_cascade_derive_prob(ctx, c, inner_items(&cur.items[i]), inner_count(&cur.items[i]),
                                    tags, tag_count, 256, &fwd);
        if (st == AP_OK) {
            for (fi = 0; fi < fwd->count; fi++) {
                if (strcmp(fwd->items[fi].key, target_key) == 0) {
                    lik = fwd->items[fi].prob;
                    break;
                }
            }
            ap_form_dist_free(fwd);
        }
        if (st == AP_OK && lik > 0.0) {
            /* Exact cascade likelihood P(reflex | antecedent, cascade) with uniform prior */
            st = dist_add_mass(ctx, res, &cur.items[i], lik);
        }
    }

    set_free(&cur);
    free(target_key);
    api_segbuf_free(&target);

    if (st != AP_OK) {
        ap_form_dist_free(res);
        return st;
    }
    dist_finalize(res, limit, 1);
    *out = res;
    if (complete_out != NULL) *complete_out = complete;
    return AP_OK;
}
