/* Law induction from residue (ROADMAP C3; docs/v2/INDUCTION-PLAN.md I0a).
 *
 * The C port of alteruphono.induction.induce_laws, written against the
 * public ABI only. Its output is byte-identical to the Python reference
 * (tests/induction_reference.py) on the same split: every ordering below
 * mirrors a Python sort, and every form handed back to the engine goes
 * through its graphemes, as the reference's tuples of strings do.
 *
 * Python's str ordering is code-point order, which strcmp on UTF-8 gives.
 */

#include <stddef.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "alteruphono.h"

#define GAP 0.55 /* derivation.GAP */

/* ---- small containers ---------------------------------------------------- */

typedef struct strvec {
    const char **items;
    size_t n, cap;
} strvec;

static int sv_push(strvec *v, const char *s)
{
    if (v->n == v->cap) {
        size_t cap = v->cap ? v->cap * 2 : 8;
        const char **items = (const char **)realloc((void *)v->items, cap * sizeof(*items));
        if (items == NULL) {
            return 0;
        }
        v->items = items;
        v->cap = cap;
    }
    v->items[v->n++] = s;
    return 1;
}

static void sv_free(strvec *v)
{
    free((void *)v->items);
    v->items = NULL;
    v->n = v->cap = 0;
}

/* owned strings, freed together */
typedef struct pool {
    char **items;
    size_t n, cap;
} pool;

static const char *pool_dup(pool *p, const char *s)
{
    size_t len = strlen(s);
    char *copy;
    if (p->n == p->cap) {
        size_t cap = p->cap ? p->cap * 2 : 64;
        char **items = (char **)realloc(p->items, cap * sizeof(*items));
        if (items == NULL) {
            return NULL;
        }
        p->items = items;
        p->cap = cap;
    }
    copy = (char *)malloc(len + 1);
    if (copy == NULL) {
        return NULL;
    }
    memcpy(copy, s, len + 1);
    p->items[p->n++] = copy;
    return copy;
}

static void pool_free(pool *p)
{
    size_t i;
    for (i = 0; i < p->n; i++) {
        free(p->items[i]);
    }
    free(p->items);
    p->items = NULL;
    p->n = p->cap = 0;
}

static int cmp_str(const void *a, const void *b)
{
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

/* ---- the reflex table ---------------------------------------------------- */

typedef struct reflex {
    char *id;
    ap_seg *proto, *attested;
    size_t plen, alen;
} reflex;

struct ap_reflex_table {
    reflex *items;
    size_t n, cap;
};

ap_status ap_reflex_table_new(ap_reflex_table **out)
{
    if (out == NULL) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *out = (ap_reflex_table *)calloc(1, sizeof(**out));
    return *out == NULL ? AP_ERR_OOM : AP_OK;
}

void ap_reflex_table_free(ap_reflex_table *t)
{
    size_t i;
    if (t == NULL) {
        return;
    }
    for (i = 0; i < t->n; i++) {
        free(t->items[i].id);
        free(t->items[i].proto);
        free(t->items[i].attested);
    }
    free(t->items);
    free(t);
}

static ap_seg *seg_copy(const ap_seg *s, size_t n)
{
    ap_seg *c = (ap_seg *)malloc((n ? n : 1) * sizeof(ap_seg));
    if (c != NULL && n) {
        memcpy(c, s, n * sizeof(ap_seg));
    }
    return c;
}

ap_status ap_reflex_table_add(ap_reflex_table *t, const char *set_id, const ap_seg *proto, size_t plen,
                              const ap_seg *attested, size_t alen)
{
    reflex r;
    size_t i;
    if (t == NULL || set_id == NULL || set_id[0] == '\0' || (proto == NULL && plen > 0) || attested == NULL
        || alen == 0) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    for (i = 0; i < t->n; i++) {
        if (strcmp(t->items[i].id, set_id) == 0) {
            return AP_ERR_INVALID_ARGUMENT;
        }
    }
    if (t->n == t->cap) {
        size_t cap = t->cap ? t->cap * 2 : 16;
        reflex *items = (reflex *)realloc(t->items, cap * sizeof(*items));
        if (items == NULL) {
            return AP_ERR_OOM;
        }
        t->items = items;
        t->cap = cap;
    }
    r.id = (char *)malloc(strlen(set_id) + 1);
    r.proto = seg_copy(proto, plen);
    r.attested = seg_copy(attested, alen);
    if (r.id == NULL || r.proto == NULL || r.attested == NULL) {
        free(r.id);
        free(r.proto);
        free(r.attested);
        return AP_ERR_OOM;
    }
    strcpy(r.id, set_id);
    r.plen = plen;
    r.alen = alen;
    t->items[t->n++] = r;
    return AP_OK;
}

size_t ap_reflex_table_count(const ap_reflex_table *t)
{
    return t == NULL ? 0 : t->n;
}

/* ---- the class pack ------------------------------------------------------ */

typedef struct sclass {
    char *name;
    char **members; /* sorted */
    size_t n;
} sclass;

struct ap_class_pack {
    size_t universe;
    sclass *items;
    size_t n, cap;
};

ap_status ap_class_pack_new(size_t universe_size, ap_class_pack **out)
{
    if (out == NULL) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *out = (ap_class_pack *)calloc(1, sizeof(**out));
    if (*out == NULL) {
        return AP_ERR_OOM;
    }
    (*out)->universe = universe_size;
    return AP_OK;
}

static void sclass_free(sclass *c)
{
    size_t i;
    for (i = 0; c->members != NULL && i < c->n; i++) {
        free(c->members[i]);
    }
    free(c->members);
    free(c->name);
}

void ap_class_pack_free(ap_class_pack *p)
{
    size_t i;
    if (p == NULL) {
        return;
    }
    for (i = 0; i < p->n; i++) {
        sclass_free(&p->items[i]);
    }
    free(p->items);
    free(p);
}

static const sclass *class_named(const ap_class_pack *p, const char *name)
{
    size_t i;
    for (i = 0; i < p->n; i++) {
        if (strcmp(p->items[i].name, name) == 0) {
            return &p->items[i];
        }
    }
    return NULL;
}

ap_status ap_class_pack_add(ap_class_pack *p, const char *name, const char *const *members, size_t count)
{
    sclass c;
    size_t i, k;
    if (p == NULL || name == NULL || name[0] == '\0' || (members == NULL && count > 0)) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    for (i = 0; i < count; i++) {
        if (members[i] == NULL) {
            return AP_ERR_INVALID_ARGUMENT;
        }
    }
    if (class_named(p, name) != NULL) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    if (count == 0) {
        return AP_OK; /* sound_class_graphemes' empty classes are dropped */
    }
    if (p->n == p->cap) {
        size_t cap = p->cap ? p->cap * 2 : 16;
        sclass *items = (sclass *)realloc(p->items, cap * sizeof(*items));
        if (items == NULL) {
            return AP_ERR_OOM;
        }
        p->items = items;
        p->cap = cap;
    }
    c.name = (char *)malloc(strlen(name) + 1);
    c.members = (char **)calloc(count, sizeof(char *));
    c.n = count;
    if (c.name == NULL || c.members == NULL) {
        sclass_free(&c);
        return AP_ERR_OOM;
    }
    strcpy(c.name, name);
    for (i = 0; i < count; i++) {
        c.members[i] = (char *)malloc(strlen(members[i]) + 1);
        if (c.members[i] == NULL) {
            sclass_free(&c);
            return AP_ERR_OOM;
        }
        strcpy(c.members[i], members[i]);
    }
    qsort(c.members, count, sizeof(char *), cmp_str);
    /* a set: drop repeated members */
    for (i = 1, k = 1; i < count; i++) {
        if (strcmp(c.members[i], c.members[k - 1]) != 0) {
            c.members[k++] = c.members[i];
        } else {
            free(c.members[i]);
        }
    }
    c.n = k;
    p->items[p->n++] = c;
    return AP_OK;
}

static int class_has(const sclass *c, const char *g)
{
    return bsearch(&g, c->members, c->n, sizeof(char *), cmp_str) != NULL;
}

/* ---- options ------------------------------------------------------------- */

void ap_induce_options_init(ap_induce_options *o)
{
    if (o == NULL) {
        return;
    }
    memset(o, 0, sizeof(*o));
    o->struct_size = sizeof(*o);
    o->min_support = 2;
    o->top = 3;
    o->held_out_fraction = 0.3;
    o->seed = 0;
    o->kinds = AP_INDUCE_SUBSTITUTION | AP_INDUCE_DELETION;
}

/* the kind of a correspondence */
static unsigned pattern_kind(const char *derived, const char *attested)
{
    if (strcmp(derived, "-") == 0) {
        return AP_INDUCE_INSERTION;
    }
    return strcmp(attested, "-") == 0 ? AP_INDUCE_DELETION : AP_INDUCE_SUBSTITUTION;
}

/* ---- the induction ------------------------------------------------------- */

typedef struct score {
    size_t sets;
    strvec gained, broken;
    size_t removed, created;
} score;

typedef struct cand {
    ap_induce_candidate pub;
    strvec support; /* shared with the pattern; not owned */
    score train, held;
} cand;

typedef struct occurrence {
    const char *set, *left, *right;
} occurrence;

typedef struct ipattern {
    const char *derived, *attested;
    occurrence *occ;
    size_t nocc;
    strvec support;
} ipattern;

typedef struct uninduced {
    const char *derived, *attested;
    const strvec *support;
} uninduced;

struct ap_induction {
    pool strings;
    strvec train, held;
    size_t train_regular, held_regular, examined;
    ipattern *patterns;
    size_t npatterns;
    cand *cands;
    size_t ncands, capcands;
    uninduced *unind;
    size_t nunind;
};

static void score_free(score *s)
{
    sv_free(&s->gained);
    sv_free(&s->broken);
}

void ap_induction_free(ap_induction *ind)
{
    size_t i;
    if (ind == NULL) {
        return;
    }
    for (i = 0; i < ind->ncands; i++) {
        score_free(&ind->cands[i].train);
        score_free(&ind->cands[i].held);
    }
    free(ind->cands);
    for (i = 0; i < ind->npatterns; i++) {
        free(ind->patterns[i].occ);
        sv_free(&ind->patterns[i].support);
    }
    free(ind->patterns);
    free(ind->unind);
    sv_free(&ind->train);
    sv_free(&ind->held);
    pool_free(&ind->strings);
    free(ind);
}

/* one cognate set after the given cascade: its output and attested form as
 * graphemes (pool strings), and its residue */
typedef struct row {
    const char *id;
    strvec out, att;
    ap_seg *out_ids, *att_ids; /* the graphemes parsed back, once */
    size_t out_len, att_len;
    size_t before;
} row;

static void rows_free(row *rows, size_t n)
{
    size_t i;
    for (i = 0; rows != NULL && i < n; i++) {
        sv_free(&rows[i].out);
        sv_free(&rows[i].att);
        free(rows[i].out_ids);
        free(rows[i].att_ids);
    }
    free(rows);
}

static ap_status seg_text(ap_context *ctx, pool *p, ap_seg s, const char **out)
{
    const char *g;
    ap_status st;
    if (s == AP_SEG_GAP) {
        *out = "-";
        return AP_OK;
    }
    if (s == AP_SEG_BOUNDARY) {
        *out = "#";
        return AP_OK;
    }
    st = ap_seg_grapheme(ctx, s, &g);
    if (st != AP_OK) {
        return st;
    }
    *out = pool_dup(p, g);
    return *out == NULL ? AP_ERR_OOM : AP_OK;
}

static ap_status graphemes(ap_context *ctx, pool *p, const ap_seg *s, size_t n, strvec *out)
{
    size_t i;
    for (i = 0; i < n; i++) {
        const char *g;
        ap_status st = seg_text(ctx, p, s[i], &g);
        if (st != AP_OK) {
            return st;
        }
        if (!sv_push(out, g)) {
            return AP_ERR_OOM;
        }
    }
    return AP_OK;
}

/* graphemes back to engine ids, as the reference's _ids(_split(form)):
 * joined by spaces and parsed. A form of boundaries only is the reference's
 * ValueError, AP_ERR_INVALID_ARGUMENT here. */
static ap_status reparse(ap_context *ctx, const strvec *g, ap_seg **out, size_t *len)
{
    size_t i, total = 1, cap;
    char *text, *w;
    int any = 0;
    ap_status st;
    for (i = 0; i < g->n; i++) {
        total += strlen(g->items[i]) + 1;
        if (strcmp(g->items[i], "#") != 0 && g->items[i][0] != '\0') {
            any = 1;
        }
    }
    if (!any) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    text = (char *)malloc(total);
    if (text == NULL) {
        return AP_ERR_OOM;
    }
    w = text;
    for (i = 0; i < g->n; i++) {
        size_t l = strlen(g->items[i]);
        if (i) {
            *w++ = ' ';
        }
        memcpy(w, g->items[i], l);
        w += l;
    }
    *w = '\0';
    cap = g->n + 4;
    for (;;) {
        *out = (ap_seg *)malloc(cap * sizeof(ap_seg));
        if (*out == NULL) {
            free(text);
            return AP_ERR_OOM;
        }
        st = ap_parse_sequence(ctx, text, *out, cap, len, NULL);
        if (st != AP_ERR_BUFFER_TOO_SMALL) {
            break;
        }
        free(*out);
        cap = *len;
    }
    free(text);
    if (st != AP_OK) {
        free(*out);
        *out = NULL;
    }
    return st;
}

static ap_status residue_count(ap_context *ctx, const ap_cascade *c, const row *r, size_t *count)
{
    ap_check *ch = NULL;
    ap_status st = ap_cascade_check(ctx, c, r->out_ids, r->out_len, r->att_ids, r->att_len, GAP, &ch);
    if (st == AP_OK) {
        *count = ap_check_residue_count(ch);
    }
    ap_check_free(ch);
    return st;
}

/* whether the candidate leaves the form unchanged (derive(out).output == out) */
static ap_status unchanged(ap_context *ctx, const ap_cascade *c, const row *r, int *same)
{
    size_t n, i;
    ap_derivation *d = NULL;
    const ap_seg *f;
    ap_status st = ap_cascade_derive(ctx, c, r->out_ids, r->out_len, &d);
    if (st == AP_OK) {
        st = ap_derivation_stage(d, ap_derivation_stage_count(d) - 1, &f, &n);
    }
    if (st == AP_OK) {
        *same = n == r->out.n;
        for (i = 0; *same && i < n; i++) {
            const char *g = "#";
            if (f[i] != AP_SEG_BOUNDARY && (st = ap_seg_grapheme(ctx, f[i], &g)) != AP_OK) {
                break;
            }
            *same = strcmp(g, r->out.items[i]) == 0;
        }
    }
    ap_derivation_free(d);
    return st;
}

static ap_status score_law(ap_context *ctx, const ap_cascade *c, const row *rows, size_t n, score *sc)
{
    size_t i;
    memset(sc, 0, sizeof(*sc));
    sc->sets = n;
    for (i = 0; i < n; i++) {
        size_t after = rows[i].before, before = rows[i].before;
        int same = 0;
        ap_status st = rows[i].out_ids == NULL ? AP_ERR_INVALID_ARGUMENT : unchanged(ctx, c, &rows[i], &same);
        if (st == AP_OK && !same) {
            st = residue_count(ctx, c, &rows[i], &after);
        }
        if (st != AP_OK) {
            score_free(sc);
            return st;
        }
        if (before && !after && !sv_push(&sc->gained, rows[i].id)) {
            score_free(sc);
            return AP_ERR_OOM;
        }
        if (!before && after && !sv_push(&sc->broken, rows[i].id)) {
            score_free(sc);
            return AP_ERR_OOM;
        }
        if (after < before) {
            sc->removed += before - after;
        } else {
            sc->created += after - before;
        }
    }
    return AP_OK;
}

static long long net(const score *s)
{
    return (long long)s->removed - (long long)s->created;
}

/* ---- environment slot options (_spec_options) ---------------------------- */

typedef struct option {
    const char *text;
    size_t generality;
} option;

static int cmp_option(const void *a, const void *b)
{
    const option *x = (const option *)a, *y = (const option *)b;
    if (x->generality != y->generality) {
        return x->generality > y->generality ? -1 : 1;
    }
    return strcmp(x->text, y->text);
}

static int opt_add(option **opts, size_t *n, size_t *cap, const char *text, size_t gen)
{
    size_t i;
    for (i = 0; i < *n; i++) {
        if (strcmp((*opts)[i].text, text) == 0) {
            (*opts)[i].generality = gen; /* a dict: the later assignment wins */
            return 1;
        }
    }
    if (*n == *cap) {
        size_t c = *cap ? *cap * 2 : 16;
        option *o = (option *)realloc(*opts, c * sizeof(*o));
        if (o == NULL) {
            return 0;
        }
        *opts = o;
        *cap = c;
    }
    (*opts)[*n].text = text;
    (*opts)[*n].generality = gen;
    (*n)++;
    return 1;
}

static ap_status spec_options(pool *p, const char *const *observed, size_t nobs, const ap_class_pack *classes,
                              option **out, size_t *nout)
{
    strvec segs = {0};
    size_t i, k, cap = 0;
    int boundary = 0, all_plain = 1;
    ap_status st = AP_OK;
    *out = NULL;
    *nout = 0;
    for (i = 0; i < nobs; i++) {
        if (strcmp(observed[i], "#") == 0) {
            boundary = 1;
        } else if (!sv_push(&segs, observed[i])) {
            st = AP_ERR_OOM;
        }
    }
    if (st == AP_OK) {
        if (segs.n > 1) {
            qsort((void *)segs.items, segs.n, sizeof(char *), cmp_str);
        }
        for (i = 1, k = segs.n ? 1 : 0; i < segs.n; i++) {
            if (strcmp(segs.items[i], segs.items[k - 1]) != 0) {
                segs.items[k++] = segs.items[i];
            }
        }
        segs.n = k;
    }
    if (st == AP_OK && !opt_add(out, nout, &cap, "", classes->universe + 1)) {
        st = AP_ERR_OOM;
    }
    if (st == AP_OK && boundary && !opt_add(out, nout, &cap, "#", 1)) {
        st = AP_ERR_OOM;
    }
    for (i = 0; st == AP_OK && i < segs.n; i++) {
        int is_class = class_named(classes, segs.items[i]) != NULL;
        if (is_class) {
            all_plain = 0;
        }
        if (!is_class && strchr(segs.items[i], '|') == NULL && !opt_add(out, nout, &cap, segs.items[i], 1)) {
            st = AP_ERR_OOM;
        }
    }
    if (st == AP_OK && segs.n >= 2 && segs.n <= 4 && all_plain) {
        size_t len = 1;
        char *joined, *w;
        const char *kept;
        for (i = 0; i < segs.n; i++) {
            len += strlen(segs.items[i]) + 1;
        }
        joined = (char *)malloc(len);
        if (joined == NULL) {
            st = AP_ERR_OOM;
        } else {
            w = joined;
            for (i = 0; i < segs.n; i++) {
                size_t l = strlen(segs.items[i]);
                if (i) {
                    *w++ = '|';
                }
                memcpy(w, segs.items[i], l);
                w += l;
            }
            *w = '\0';
            kept = pool_dup(p, joined);
            free(joined);
            if (kept == NULL || !opt_add(out, nout, &cap, kept, segs.n)) {
                st = AP_ERR_OOM;
            }
        }
    }
    for (k = 0; st == AP_OK && k < classes->n; k++) {
        const sclass *c = &classes->items[k];
        for (i = 0; i < segs.n; i++) {
            if (class_has(c, segs.items[i])) {
                if (!opt_add(out, nout, &cap, c->name, c->n)) {
                    st = AP_ERR_OOM;
                }
                break;
            }
        }
    }
    sv_free(&segs);
    if (st != AP_OK) {
        free(*out);
        *out = NULL;
        *nout = 0;
        return st;
    }
    qsort(*out, *nout, sizeof(option), cmp_option);
    return AP_OK;
}

/* _rule */
static char *rule_text(const char *x, const char *y, const char *left, const char *right)
{
    const char *post = strcmp(y, "-") == 0 ? ":null:" : y;
    const char *ante = strcmp(x, "-") == 0 ? ":null:" : x;
    size_t len = strlen(ante) + strlen(post) + strlen(left) + strlen(right) + 16;
    char *r = (char *)malloc(len), *w;
    if (r == NULL) {
        return NULL;
    }
    w = r;
    w += sprintf(w, "%s > %s", ante, post);
    if (left[0] == '\0' && right[0] == '\0') {
        return r;
    }
    w += sprintf(w, " /");
    if (left[0]) {
        w += sprintf(w, " %s", left);
    }
    w += sprintf(w, " _");
    if (right[0]) {
        sprintf(w, " %s", right);
    }
    return r;
}

/* ---- the split ----------------------------------------------------------- */

static uint64_t splitmix64(uint64_t *state)
{
    uint64_t z = (*state += 0x9E3779B97F4A7C15ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}

static size_t index_of(const char *const *ids, size_t n, const char *id)
{
    const char *const *hit = (const char *const *)bsearch(&id, ids, n, sizeof(char *), cmp_str);
    return hit == NULL ? (size_t)-1 : (size_t)(hit - ids);
}

/* ---- ranking ------------------------------------------------------------- */

typedef struct scored {
    char *rule;
    const char *left, *right;
    size_t generality;
    score sc;
} scored;

static int cmp_scored_keys(long long na, size_t ca, size_t ga, const char *ra, long long nb, size_t cb,
                           size_t gb, const char *rb)
{
    if (na != nb) {
        return na > nb ? -1 : 1;
    }
    if (ca != cb) {
        return ca < cb ? -1 : 1;
    }
    if (ga != gb) {
        return ga > gb ? -1 : 1;
    }
    return strcmp(ra, rb);
}

static int cmp_scored(const void *a, const void *b)
{
    const scored *x = (const scored *)a, *y = (const scored *)b;
    return cmp_scored_keys(net(&x->sc), x->sc.created, x->generality, x->rule, net(&y->sc), y->sc.created,
                           y->generality, y->rule);
}

static int cmp_cand(const void *a, const void *b)
{
    const cand *x = (const cand *)a, *y = (const cand *)b;
    return cmp_scored_keys(net(&x->train), x->train.created, x->pub.generality, x->pub.rule, net(&y->train),
                           y->train.created, y->pub.generality, y->pub.rule);
}

/* residue occurrences, grouped by ipattern */
typedef struct raw_occ {
    const char *x, *y, *set, *left, *right;
    size_t seq;
} raw_occ;

static int cmp_raw(const void *a, const void *b)
{
    const raw_occ *p = (const raw_occ *)a, *q = (const raw_occ *)b;
    int c = strcmp(p->x, q->x);
    if (c == 0) {
        c = strcmp(p->y, q->y);
    }
    if (c == 0) {
        c = p->seq < q->seq ? -1 : (p->seq > q->seq ? 1 : 0);
    }
    return c;
}

static int cmp_pattern(const void *a, const void *b)
{
    const ipattern *p = (const ipattern *)a, *q = (const ipattern *)b;
    int c;
    if (p->support.n != q->support.n) {
        return p->support.n > q->support.n ? -1 : 1;
    }
    c = strcmp(p->derived, q->derived);
    return c ? c : strcmp(p->attested, q->attested);
}

/* the rows of a group of sets, after the given cascade; occurrences of the
 * training residue appended to *occ when occ is given */
static ap_status make_rows(ap_context *ctx, const ap_cascade *c, const ap_reflex_table *t, const strvec *ids,
                           pool *p, row **out, raw_occ **occ, size_t *nocc, size_t *capocc, size_t *regular)
{
    size_t i, r;
    ap_status st = AP_OK;
    row *rows = (row *)calloc(ids->n ? ids->n : 1, sizeof(row));
    *out = rows;
    *regular = 0;
    if (rows == NULL) {
        return AP_ERR_OOM;
    }
    for (i = 0; st == AP_OK && i < ids->n; i++) {
        const reflex *rf = NULL;
        ap_check *ch = NULL;
        const ap_seg *f;
        size_t n, k;
        for (k = 0; k < t->n; k++) {
            if (strcmp(t->items[k].id, ids->items[i]) == 0) {
                rf = &t->items[k];
                break;
            }
        }
        rows[i].id = ids->items[i];
        st = ap_cascade_check(ctx, c, rf->proto, rf->plen, rf->attested, rf->alen, GAP, &ch);
        if (st == AP_OK) {
            const ap_derivation *d = ap_check_derivation(ch);
            st = ap_derivation_stage(d, ap_derivation_stage_count(d) - 1, &f, &n);
        }
        if (st == AP_OK) {
            st = graphemes(ctx, p, f, n, &rows[i].out);
        }
        if (st == AP_OK) {
            st = ap_check_attested(ch, &f, &n);
        }
        if (st == AP_OK) {
            st = graphemes(ctx, p, f, n, &rows[i].att);
        }
        /* a form of boundaries only cannot be parsed back: the reference
         * raises when a candidate is scored on it, and so does this */
        if (st == AP_OK && reparse(ctx, &rows[i].out, &rows[i].out_ids, &rows[i].out_len) == AP_ERR_OOM) {
            st = AP_ERR_OOM;
        }
        if (st == AP_OK && rows[i].out_ids != NULL
            && (st = reparse(ctx, &rows[i].att, &rows[i].att_ids, &rows[i].att_len)) != AP_OK) {
            free(rows[i].out_ids);
            rows[i].out_ids = NULL;
            if (st != AP_ERR_OOM) {
                st = AP_OK;
            }
        }
        if (st == AP_OK) {
            rows[i].before = ap_check_residue_count(ch);
            if (rows[i].before == 0) {
                (*regular)++;
            }
        }
        for (r = 0; st == AP_OK && occ != NULL && r < rows[i].before; r++) {
            ap_residue res;
            raw_occ o;
            st = ap_check_residue(ch, r, &res);
            if (st == AP_OK) {
                st = seg_text(ctx, p, res.derived, &o.x);
            }
            if (st == AP_OK) {
                st = seg_text(ctx, p, res.attested, &o.y);
            }
            if (st == AP_OK) {
                st = seg_text(ctx, p, res.left, &o.left);
            }
            if (st == AP_OK) {
                st = seg_text(ctx, p, res.right, &o.right);
            }
            if (st == AP_OK) {
                o.set = ids->items[i];
                o.seq = *nocc;
                if (*nocc == *capocc) {
                    size_t cap = *capocc ? *capocc * 2 : 64;
                    raw_occ *grown = (raw_occ *)realloc(*occ, cap * sizeof(raw_occ));
                    if (grown == NULL) {
                        st = AP_ERR_OOM;
                        break;
                    }
                    *occ = grown;
                    *capocc = cap;
                }
                (*occ)[(*nocc)++] = o;
            }
        }
        ap_check_free(ch);
    }
    return st;
}

static ap_status candidate_cascade(ap_context *ctx, const char *rule, const char *id, ap_cascade **out)
{
    ap_status st = ap_cascade_new("candidate", out);
    if (st != AP_OK) {
        return st;
    }
    st = ap_cascade_add(*out, ctx, rule, id, "", "", "", NULL);
    if (st != AP_OK) {
        ap_cascade_free(*out);
        *out = NULL;
    }
    return st;
}

ap_status ap_induce(ap_context *ctx, const ap_cascade *cascade, const ap_reflex_table *t,
                    const char *const *held_out, size_t held_out_count, const ap_class_pack *classes,
                    const ap_induce_options *opt, ap_induction **out)
{
    ap_induce_options o;
    ap_induction *ind;
    const char **sids = NULL;
    char *is_test = NULL;
    size_t n, i, j, k, ntrain_rows = 0, ntest_rows = 0, nocc = 0, capocc = 0, dummy;
    row *train_rows = NULL, *test_rows = NULL;
    raw_occ *occ = NULL;
    ap_status st = AP_OK;

    if (ctx == NULL || cascade == NULL || t == NULL || classes == NULL || out == NULL
        || (held_out == NULL && held_out_count > 0)) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *out = NULL;
    ap_induce_options_init(&o);
    if (opt != NULL) {
        /* a struct from before a field was added keeps that field's default */
        if (opt->struct_size < offsetof(ap_induce_options, kinds)) {
            return AP_ERR_INVALID_ARGUMENT;
        }
        memcpy(&o, opt, opt->struct_size < sizeof(o) ? opt->struct_size : sizeof(o));
        o.struct_size = sizeof(o);
    }
    n = t->n;
    if (n == 0 || o.min_support < 1 || o.top < 1 || o.kinds == 0
        || (o.kinds & ~(AP_INDUCE_SUBSTITUTION | AP_INDUCE_DELETION | AP_INDUCE_INSERTION)) != 0) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    if (held_out == NULL && !(o.held_out_fraction >= 0.0 && o.held_out_fraction < 1.0)) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    ind = (ap_induction *)calloc(1, sizeof(*ind));
    sids = (const char **)malloc(n * sizeof(char *));
    is_test = (char *)calloc(n, 1);
    if (ind == NULL || sids == NULL || is_test == NULL) {
        st = AP_ERR_OOM;
        goto done;
    }
    for (i = 0; i < n; i++) {
        sids[i] = t->items[i].id;
    }
    qsort((void *)sids, n, sizeof(char *), cmp_str);

    /* the split */
    if (held_out != NULL) {
        for (i = 0; i < held_out_count; i++) {
            size_t at = held_out[i] == NULL ? (size_t)-1 : index_of(sids, n, held_out[i]);
            if (at == (size_t)-1) {
                st = AP_ERR_INVALID_ARGUMENT;
                goto done;
            }
            is_test[at] = 1;
        }
    } else {
        size_t *order = (size_t *)malloc(n * sizeof(size_t)), want;
        uint64_t state = o.seed;
        if (order == NULL) {
            st = AP_ERR_OOM;
            goto done;
        }
        for (i = 0; i < n; i++) {
            order[i] = i;
        }
        for (i = n - 1; i > 0; i--) {
            size_t r = (size_t)(splitmix64(&state) % (uint64_t)(i + 1)), tmp = order[i];
            order[i] = order[r];
            order[r] = tmp;
        }
        want = (size_t)nearbyint(o.held_out_fraction * (double)n);
        for (i = 0; i < want && i < n; i++) {
            is_test[order[i]] = 1;
        }
        free(order);
    }
    for (i = 0; i < n; i++) {
        if (!sv_push(is_test[i] ? &ind->held : &ind->train, sids[i])) {
            st = AP_ERR_OOM;
            goto done;
        }
    }
    if (ind->train.n == 0) {
        st = AP_ERR_INVALID_ARGUMENT;
        goto done;
    }
    /* the set ids, as the induction's own strings */
    for (i = 0; i < ind->train.n; i++) {
        if ((ind->train.items[i] = pool_dup(&ind->strings, ind->train.items[i])) == NULL) {
            st = AP_ERR_OOM;
            goto done;
        }
    }
    for (i = 0; i < ind->held.n; i++) {
        if ((ind->held.items[i] = pool_dup(&ind->strings, ind->held.items[i])) == NULL) {
            st = AP_ERR_OOM;
            goto done;
        }
    }

    ntrain_rows = ind->train.n;
    ntest_rows = ind->held.n;
    st = make_rows(ctx, cascade, t, &ind->train, &ind->strings, &train_rows, &occ, &nocc, &capocc,
                   &ind->train_regular);
    if (st == AP_OK) {
        st = make_rows(ctx, cascade, t, &ind->held, &ind->strings, &test_rows, NULL, NULL, &dummy,
                       &ind->held_regular);
    }
    if (st != AP_OK) {
        goto done;
    }

    /* group the occurrences into patterns */
    if (nocc) {
        qsort(occ, nocc, sizeof(raw_occ), cmp_raw);
        ind->patterns = (ipattern *)calloc(nocc, sizeof(ipattern));
        if (ind->patterns == NULL) {
            st = AP_ERR_OOM;
            goto done;
        }
    }
    for (i = 0; i < nocc; i = j) {
        ipattern *pt = &ind->patterns[ind->npatterns];
        for (j = i; j < nocc && strcmp(occ[j].x, occ[i].x) == 0 && strcmp(occ[j].y, occ[i].y) == 0; j++) {
        }
        pt->derived = occ[i].x;
        pt->attested = occ[i].y;
        pt->nocc = j - i;
        pt->occ = (occurrence *)malloc(pt->nocc * sizeof(occurrence));
        if (pt->occ == NULL) {
            st = AP_ERR_OOM;
            goto done;
        }
        for (k = i; k < j; k++) {
            pt->occ[k - i].set = occ[k].set;
            pt->occ[k - i].left = occ[k].left;
            pt->occ[k - i].right = occ[k].right;
            if (!sv_push(&pt->support, occ[k].set)) {
                st = AP_ERR_OOM;
                goto done;
            }
        }
        qsort((void *)pt->support.items, pt->support.n, sizeof(char *), cmp_str);
        {
            size_t a, b;
            for (a = 1, b = pt->support.n ? 1 : 0; a < pt->support.n; a++) {
                if (strcmp(pt->support.items[a], pt->support.items[b - 1]) != 0) {
                    pt->support.items[b++] = pt->support.items[a];
                }
            }
            pt->support.n = b;
        }
        ind->npatterns++;
    }
    if (ind->npatterns) {
        qsort(ind->patterns, ind->npatterns, sizeof(ipattern), cmp_pattern);
    }

    for (k = 0; k < ind->npatterns; k++) {
        ipattern *pt = &ind->patterns[k];
        option *lefts = NULL, *rights = NULL;
        size_t nl = 0, nr = 0, a, b, nsc = 0, capsc = 0, tied = 0;
        unsigned kind;
        scored *sc = NULL;
        strvec obs = {0};
        char *id;
        if (pt->support.n < o.min_support) {
            continue;
        }
        kind = pattern_kind(pt->derived, pt->attested);
        if (!(o.kinds & kind)) {
            uninduced *u = (uninduced *)realloc(ind->unind, (ind->nunind + 1) * sizeof(uninduced));
            if (u == NULL) {
                st = AP_ERR_OOM;
                goto done;
            }
            ind->unind = u;
            u[ind->nunind].derived = pt->derived;
            u[ind->nunind].attested = pt->attested;
            u[ind->nunind].support = &pt->support;
            ind->nunind++;
            continue;
        }
        for (a = 0; st == AP_OK && a < pt->nocc; a++) {
            if (!sv_push(&obs, pt->occ[a].left)) {
                st = AP_ERR_OOM;
            }
        }
        if (st == AP_OK) {
            st = spec_options(&ind->strings, obs.items, obs.n, classes, &lefts, &nl);
        }
        obs.n = 0;
        for (a = 0; st == AP_OK && a < pt->nocc; a++) {
            if (!sv_push(&obs, pt->occ[a].right)) {
                st = AP_ERR_OOM;
            }
        }
        if (st == AP_OK) {
            st = spec_options(&ind->strings, obs.items, obs.n, classes, &rights, &nr);
        }
        sv_free(&obs);
        id = (char *)malloc(strlen(pt->derived) + strlen(pt->attested) + 16);
        if (st == AP_OK && id == NULL) {
            st = AP_ERR_OOM;
        }
        if (id != NULL) {
            sprintf(id, "induced:%s>%s", pt->derived, pt->attested);
        }
        for (a = 0; st == AP_OK && a < nl; a++) {
            for (b = 0; st == AP_OK && b < nr; b++) {
                ap_cascade *cc = NULL;
                char *rule;
                ap_status cs;
                score s;
                /* an insertion with both slots unconditioned would insert
                 * between any two segments; one conditioned slot suffices
                 * (a > w a inserts before every a, whatever precedes it) */
                if (kind == AP_INDUCE_INSERTION && lefts[a].text[0] == '\0' && rights[b].text[0] == '\0') {
                    continue;
                }
                rule = rule_text(pt->derived, pt->attested, lefts[a].text, rights[b].text);
                if (rule == NULL) {
                    st = AP_ERR_OOM;
                    break;
                }
                cs = candidate_cascade(ctx, rule, id, &cc);
                if (cs == AP_ERR_OOM) {
                    st = cs;
                }
                if (cs != AP_OK) { /* the reference skips a rule Law() refuses */
                    free(rule);
                    continue;
                }
                ind->examined++;
                st = score_law(ctx, cc, train_rows, ntrain_rows, &s);
                ap_cascade_free(cc);
                if (st != AP_OK || s.removed == 0) {
                    if (st == AP_OK) {
                        score_free(&s);
                    }
                    free(rule);
                    continue;
                }
                if (nsc == capsc) {
                    size_t cap = capsc ? capsc * 2 : 32;
                    scored *g = (scored *)realloc(sc, cap * sizeof(scored));
                    if (g == NULL) {
                        score_free(&s);
                        free(rule);
                        st = AP_ERR_OOM;
                        break;
                    }
                    sc = g;
                    capsc = cap;
                }
                sc[nsc].rule = rule;
                sc[nsc].left = lefts[a].text;
                sc[nsc].right = rights[b].text;
                sc[nsc].generality = lefts[a].generality * rights[b].generality;
                sc[nsc].sc = s;
                nsc++;
            }
        }
        if (st == AP_OK && nsc) {
            qsort(sc, nsc, sizeof(scored), cmp_scored);
            for (a = 0; a < nsc; a++) {
                if (net(&sc[a].sc) == net(&sc[0].sc) && sc[a].sc.created == sc[0].sc.created) {
                    tied++;
                }
            }
        }
        for (a = 0; st == AP_OK && a < nsc && a < o.top; a++) {
            cand *c;
            if (ind->ncands == ind->capcands) {
                size_t cap = ind->capcands ? ind->capcands * 2 : 16;
                cand *g = (cand *)realloc(ind->cands, cap * sizeof(cand));
                if (g == NULL) {
                    st = AP_ERR_OOM;
                    break;
                }
                ind->cands = g;
                ind->capcands = cap;
            }
            c = &ind->cands[ind->ncands];
            memset(c, 0, sizeof(*c));
            c->pub.rule = pool_dup(&ind->strings, sc[a].rule);
            if (c->pub.rule == NULL) {
                st = AP_ERR_OOM;
                break;
            }
            c->pub.derived = pt->derived;
            c->pub.attested = pt->attested;
            c->pub.left = sc[a].left;
            c->pub.right = sc[a].right;
            c->pub.generality = sc[a].generality;
            c->pub.tied = tied;
            c->pub.pattern = k;
            c->support = pt->support;
            c->train = sc[a].sc;
            memset(&sc[a].sc, 0, sizeof(score)); /* moved */
            if (ntest_rows) {
                ap_cascade *cc = NULL;
                st = candidate_cascade(ctx, sc[a].rule, id, &cc);
                if (st == AP_OK) {
                    st = score_law(ctx, cc, test_rows, ntest_rows, &c->held);
                }
                ap_cascade_free(cc);
                c->pub.has_held_out = 1;
            }
            ind->ncands++;
        }
        for (a = 0; a < nsc; a++) {
            free(sc[a].rule);
            score_free(&sc[a].sc);
        }
        free(sc);
        free(lefts);
        free(rights);
        free(id);
        if (st != AP_OK) {
            goto done;
        }
    }
    if (ind->ncands) {
        qsort(ind->cands, ind->ncands, sizeof(cand), cmp_cand);
    }
    for (i = 0; i < ind->ncands; i++) {
        cand *c = &ind->cands[i];
        c->pub.train.sets = c->train.sets;
        c->pub.train.gained = c->train.gained.n;
        c->pub.train.broken = c->train.broken.n;
        c->pub.train.residue_removed = c->train.removed;
        c->pub.train.residue_created = c->train.created;
        c->pub.held_out.sets = c->held.sets;
        c->pub.held_out.gained = c->held.gained.n;
        c->pub.held_out.broken = c->held.broken.n;
        c->pub.held_out.residue_removed = c->held.removed;
        c->pub.held_out.residue_created = c->held.created;
    }

done:
    rows_free(train_rows, ntrain_rows);
    rows_free(test_rows, ntest_rows);
    free(occ);
    free((void *)sids);
    free(is_test);
    if (st != AP_OK) {
        ap_induction_free(ind);
        return st;
    }
    *out = ind;
    return AP_OK;
}

/* ---- accessors ----------------------------------------------------------- */

size_t ap_induction_regular(const ap_induction *ind, int held_out)
{
    return ind == NULL ? 0 : (held_out ? ind->held_regular : ind->train_regular);
}

size_t ap_induction_examined(const ap_induction *ind)
{
    return ind == NULL ? 0 : ind->examined;
}

ap_status ap_induction_sets(const ap_induction *ind, ap_induce_list list, const char *const **ids, size_t *count)
{
    const strvec *v;
    if (ind == NULL || ids == NULL || count == NULL) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    if (list == AP_INDUCE_TRAIN_SETS) {
        v = &ind->train;
    } else if (list == AP_INDUCE_HELD_OUT_SETS) {
        v = &ind->held;
    } else {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *ids = v->items;
    *count = v->n;
    return AP_OK;
}

size_t ap_induction_candidate_count(const ap_induction *ind)
{
    return ind == NULL ? 0 : ind->ncands;
}

ap_status ap_induction_candidate(const ap_induction *ind, size_t index, ap_induce_candidate *out)
{
    if (ind == NULL || out == NULL || index >= ind->ncands) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *out = ind->cands[index].pub;
    return AP_OK;
}

ap_status ap_induction_candidate_sets(const ap_induction *ind, size_t index, ap_induce_list list,
                                      const char *const **ids, size_t *count)
{
    const cand *c;
    const strvec *v;
    if (ind == NULL || ids == NULL || count == NULL || index >= ind->ncands) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    c = &ind->cands[index];
    switch (list) {
    case AP_INDUCE_SUPPORT:
        v = &c->support;
        break;
    case AP_INDUCE_TRAIN_GAINED:
        v = &c->train.gained;
        break;
    case AP_INDUCE_TRAIN_BROKEN:
        v = &c->train.broken;
        break;
    case AP_INDUCE_HELD_OUT_GAINED:
        v = &c->held.gained;
        break;
    case AP_INDUCE_HELD_OUT_BROKEN:
        v = &c->held.broken;
        break;
    default:
        return AP_ERR_INVALID_ARGUMENT;
    }
    *ids = v->items;
    *count = v->n;
    return AP_OK;
}

size_t ap_induction_uninduced_count(const ap_induction *ind)
{
    return ind == NULL ? 0 : ind->nunind;
}

ap_status ap_induction_uninduced(const ap_induction *ind, size_t index, const char **derived,
                                 const char **attested, const char *const **support, size_t *count)
{
    if (ind == NULL || derived == NULL || attested == NULL || support == NULL || count == NULL
        || index >= ind->nunind) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *derived = ind->unind[index].derived;
    *attested = ind->unind[index].attested;
    *support = ind->unind[index].support->items;
    *count = ind->unind[index].support->n;
    return AP_OK;
}

size_t ap_induction_occurrence_count(const ap_induction *ind, size_t pattern)
{
    return ind == NULL || pattern >= ind->npatterns ? 0 : ind->patterns[pattern].nocc;
}

ap_status ap_induction_occurrence(const ap_induction *ind, size_t pattern, size_t index, const char **set_id,
                                  const char **left, const char **right)
{
    const occurrence *o;
    if (ind == NULL || set_id == NULL || left == NULL || right == NULL || pattern >= ind->npatterns
        || index >= ind->patterns[pattern].nocc) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    o = &ind->patterns[pattern].occ[index];
    *set_id = o->set;
    *left = o->left;
    *right = o->right;
    return AP_OK;
}
