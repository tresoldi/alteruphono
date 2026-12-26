/* Law induction from residue (ROADMAP C3; docs/v2/INDUCTION-PLAN.md I0a).
 *
 * The C port of alteruphono.induction.induce_laws, written against the
 * public ABI, except the feature bundles (I2), which read segment labels
 * and the grapheme universe through internal.h. Its output is byte-identical to the Python reference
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
#include "internal.h"
#include "generated/compat1x.h"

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

ap_status ap_reflex_table_get(
    const ap_reflex_table *t, size_t index, const char **set_id,
    const ap_seg **proto, size_t *proto_length,
    const ap_seg **attested, size_t *attested_length)
{
    if (t == NULL || index >= t->n) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    if (set_id != NULL) {
        *set_id = t->items[index].id;
    }
    if (proto != NULL) {
        *proto = t->items[index].proto;
    }
    if (proto_length != NULL) {
        *proto_length = t->items[index].plen;
    }
    if (attested != NULL) {
        *attested = t->items[index].attested;
    }
    if (attested_length != NULL) {
        *attested_length = t->items[index].alen;
    }
    return AP_OK;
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
    o->environments = AP_INDUCE_ENV_CLASSES;
    o->place = 0;
    o->reorder_top = 0;
    o->max_reorder = 8;
}

/* the kind of a correspondence */
static unsigned pattern_kind(const char *derived, const char *attested)
{
    if (strchr(derived, ' ') != NULL || strchr(attested, ' ') != NULL) {
        return AP_INDUCE_MULTI; /* a run (I3) */
    }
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

typedef struct member_gain {
    const char *derived, *attested;
    size_t train_gained, held_gained;
} member_gain;

/* I4: a candidate's placement and re-ordering */
typedef struct cscore {
    size_t gained, broken, removed, created;
} cscore;

typedef struct place_info {
    ap_induce_placement pub;
    size_t *tied;            /* the tying positions, ascending */
    int reordered;           /* re-ordering was asked for this candidate */
    ap_induce_reordering ro;
    size_t *order;           /* the best order, n + 1 labels (n = the candidate) */
    size_t norder;
} place_info;

typedef struct cand {
    ap_induce_candidate pub;
    place_info *pl;
    int has_placed;      /* ranked by pnet, pcreated (I4) */
    long long pnet;
    size_t pcreated;
    strvec support; /* shared with the pattern; not owned */
    score train, held;
    unsigned kind;
    member_gain *mem; /* merged: one per member */
    size_t nmem;
    const char *end_rule; /* I4: the rule as read after the last law, if the output was changed */
    const char *alt_rule; /* I4: an output read at an earlier stage that fits as well (not taken) */
    size_t *alt_tied;     /* its tying positions, ascending */
    size_t alt_ntied;
    strvec pgained;       /* I4: training sets it derives in full at its placement */
    size_t *rivals;       /* other-kind candidates deriving one of the same sets in full */
    size_t nrivals;
} cand;

typedef struct occurrence {
    const char *set, *left, *right;
} occurrence;

typedef struct ipattern {
    const char *derived, *attested;
    occurrence *occ;
    size_t nocc;
    strvec support;
    strvec held;          /* held-out sets showing it (with merged laws asked for) */
    int merged;           /* I2: a group of substitutions with one feature change */
    int staged;           /* I4: the focus read at an earlier stage (merged only with its like) */
    const char *ante, *post;
    size_t *members;      /* merged: the member patterns */
    size_t nmembers;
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
    int multi; /* I3: runs were asked for */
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
        free(ind->cands[i].mem);
        free(ind->cands[i].alt_tied);
        sv_free(&ind->cands[i].pgained);
        free(ind->cands[i].rivals);
        if (ind->cands[i].pl != NULL) {
            free(ind->cands[i].pl->tied);
            free(ind->cands[i].pl->order);
            free(ind->cands[i].pl);
        }
    }
    free(ind->cands);
    for (i = 0; i < ind->npatterns; i++) {
        free(ind->patterns[i].occ);
        sv_free(&ind->patterns[i].support);
        sv_free(&ind->patterns[i].held);
        free(ind->patterns[i].members);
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
    ap_seg **stage;   /* I4: the form before each law of the cascade, and after the last */
    size_t *stage_len;
    size_t nstage;
    struct pmemo *memo; /* I4: per stage, the residue after the suffix for forms seen there */
} row;

/* I4: a few forms entering a stage, and the residue the rest of the cascade leaves */
#define PMEMO 4
typedef struct pmemo {
    ap_seg *form[PMEMO];
    size_t len[PMEMO], after[PMEMO];
    size_t n, next;
} pmemo;

static void rows_free(row *rows, size_t n)
{
    size_t i;
    for (i = 0; rows != NULL && i < n; i++) {
        sv_free(&rows[i].out);
        sv_free(&rows[i].att);
        free(rows[i].out_ids);
        free(rows[i].att_ids);
        if (rows[i].stage != NULL) {
            size_t k;
            for (k = 0; k < rows[i].nstage; k++) {
                free(rows[i].stage[k]);
            }
        }
        free(rows[i].stage);
        free(rows[i].stage_len);
        if (rows[i].memo != NULL) {
            size_t k, j;
            for (k = 0; k < rows[i].nstage; k++) {
                for (j = 0; j < rows[i].memo[k].n; j++) {
                    free(rows[i].memo[k].form[j]);
                }
            }
            free(rows[i].memo);
        }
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

/* ---- feature bundles (I2) ------------------------------------------------ */

/* bundle text -> the number of universe graphemes it admits, per induction */
typedef struct bcache {
    const char **text;
    size_t *gen;
    size_t n, cap;
    int has_stress; /* the table's forms carry stress (N3), so V[-stress] can say something */
} bcache;

static void bcache_free(bcache *bc)
{
    free(bc->text);
    free(bc->gen);
    memset(bc, 0, sizeof(*bc));
}

static int seg_admits(const ap_segment *p, const ap_labels *l)
{
    return !api_labels_empty(l) && api_labels_subset(&p->positive, l) && !api_labels_intersect(&p->negative, l);
}

static ap_status bundle_generality(ap_context *ctx, bcache *bc, const char *text, ap_seg seg, size_t *out)
{
    size_t i, count = 0;
    const ap_segment *p;
    for (i = 0; i < bc->n; i++) {
        if (strcmp(bc->text[i], text) == 0) {
            *out = bc->gen[i];
            return AP_OK;
        }
    }
    for (i = 0; i < ap1_universe_count; i++) {
        ap_labels l;
        int found = 0;
        ap_status st = api_lookup(ctx, ap1_universe[i], &l, &found);
        if (st != AP_OK) {
            return st;
        }
        p = api_seg(ctx, seg); /* the lookup may grow the segment table */
        if (found && seg_admits(p, &l)) {
            count++;
        }
    }
    if (count == 0) {
        count = 1; /* a bundle the universe lacks (a stressed vowel) still admits its observed */
    }
    if (bc->n == bc->cap) {
        size_t c = bc->cap ? bc->cap * 2 : 64;
        const char **t = (const char **)realloc((void *)bc->text, c * sizeof(char *));
        size_t *g;
        if (t == NULL) {
            return AP_ERR_OOM;
        }
        bc->text = t;
        g = (size_t *)realloc(bc->gen, c * sizeof(size_t));
        if (g == NULL) {
            return AP_ERR_OOM;
        }
        bc->gen = g;
        bc->cap = c;
    }
    bc->text[bc->n] = text; /* pooled by the caller */
    bc->gen[bc->n++] = count;
    *out = count;
    return AP_OK;
}

static int cmp_name_ptr(const void *a, const void *b)
{
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

/* The bundle prefix[+names[j] for keep[j]], pooled, with its generality;
 * *valid is 0 when the parser reads it otherwise or an observed neighbour
 * falls outside it, or nothing is kept and there is no prefix. */
static ap_status make_bundle(ap_context *ctx, pool *p, bcache *bc, const char *prefix, const char *const *names,
                             size_t nnames, const int *keep, const ap_seg *obs, size_t nobs, const char **out,
                             size_t *gen, int *valid)
{
    size_t len = strlen(prefix) + 3, kept = 0, j;
    char *text, *w;
    ap_seg seg;
    ap_status st;
    int ok = 1;
    *valid = 0;
    for (j = 0; j < nnames; j++) {
        len += strlen(names[j]) + 2;
    }
    text = (char *)malloc(len);
    if (text == NULL) {
        return AP_ERR_OOM;
    }
    w = text + sprintf(text, "%s[", prefix);
    for (j = 0; j < nnames; j++) {
        if (keep[j]) {
            w += sprintf(w, "%s%s%s", kept ? "," : "", names[j][0] == '-' ? "" : "+", names[j]);
            kept++;
        }
    }
    sprintf(w, "]");
    if (kept == 0) { /* nothing beyond the prefix's class: the class itself */
        if (prefix[0] == '\0') {
            free(text);
            return AP_OK;
        }
        text[strlen(prefix)] = '\0';
        st = ap_intern(ctx, text, &seg);
    } else {
        st = api_parse_bundle(ctx, text, &seg);
    }
    if (st == AP_ERR_OOM) {
        free(text);
        return st;
    }
    for (j = 0; st == AP_OK && j < nobs && ok; j++) {
        ok = seg_admits(api_seg(ctx, seg), &api_seg(ctx, obs[j])->labels);
    }
    if (st != AP_OK || !ok) { /* a name the parser reads otherwise: not offered */
        free(text);
        return AP_OK;
    }
    *out = pool_dup(p, text);
    free(text);
    if (*out == NULL) {
        return AP_ERR_OOM;
    }
    st = bundle_generality(ctx, bc, *out, seg, gen);
    if (st == AP_OK) {
        *valid = 1;
    }
    return st;
}

#define BUNDLE_MAX 32

/* What the segments segs (plain graphemes) share: the C or V prefix whose
 * class labels they all carry, and the writable features beyond it, sorted.
 * *ok is 0 when a segment has no features, or nothing is shared. */
typedef struct bundle_base {
    const char *prefix;
    const char *names[BUNDLE_MAX];
    size_t nnames;
    ap_seg obs[16];
    size_t nobs;
} bundle_base;

static ap_status bundle_shared(ap_context *ctx, const strvec *segs, int has_stress, bundle_base *b, int *ok)
{
    ap_labels shared;
    const ap_labels *base = NULL;
    size_t i, j;
    uint32_t id, cls;
    static const char *const cv[] = { "C", "V" };

    *ok = 0;
    b->prefix = "";
    b->nnames = 0;
    b->nobs = 0;
    memset(&shared, 0, sizeof(shared));
    if (segs->n == 0 || segs->n > 16) {
        return AP_OK;
    }
    for (i = 0; i < segs->n; i++) {
        const ap_segment *e;
        ap_status st = ap_intern(ctx, segs->items[i], &b->obs[b->nobs]);
        if (st != AP_OK) {
            return st == AP_ERR_OOM ? st : AP_OK;
        }
        e = api_seg(ctx, b->obs[b->nobs]);
        if (e->partial || api_labels_empty(&e->labels)) {
            return AP_OK;
        }
        if (b->nobs == 0) {
            shared = e->labels;
        } else {
            for (j = 0; j < AP_LABEL_WORDS; j++) {
                shared.w[j] &= e->labels.w[j];
            }
        }
        b->nobs++;
    }
    if (api_labels_empty(&shared)) {
        return AP_OK;
    }
    for (i = 0; i < 2; i++) {
        if (api_strmap_get(&ctx->class_index, cv[i], &cls) && !api_labels_empty(&ctx->classes[cls].labels)
            && api_labels_subset(&ctx->classes[cls].labels, &shared)) {
            b->prefix = cv[i];
            base = &ctx->classes[cls].labels;
            break;
        }
    }
    for (id = 0; id < (uint32_t)ctx->label_count && b->nnames < BUNDLE_MAX; id++) {
        const char *name = ctx->label_names[id];
        if (!api_labels_has(&shared, id) || (base != NULL && api_labels_has(base, id)) || name[0] == '-') {
            continue;
        }
        if (id < ctx->vocabulary_count || api_prosody_name(name)) {
            b->names[b->nnames++] = name;
        }
    }
    if (b->nnames > 1) {
        qsort((void *)b->names, b->nnames, sizeof(char *), cmp_name_ptr);
    }
    /* a feature no neighbour has, written "-f", only for stress (N3): the
     * grapheme universe has no stressed vowels, so an unstressed environment
     * can be told from V only by saying so, as V[-stress] */
    if (has_stress && strcmp(b->prefix, "V") == 0 && !api_labels_has(&shared, ctx->lab_stress)
        && b->nnames < BUNDLE_MAX) {
        int any = 0;
        for (i = 0; i < b->nobs; i++) {
            any |= api_labels_has(&api_seg(ctx, b->obs[i])->labels, ctx->lab_stress);
        }
        if (!any) {
            b->names[b->nnames++] = "-stress";
        }
    }
    if (b->nnames == 0 && b->prefix[0] == '\0') {
        return AP_OK;
    }
    *ok = 1;
    return AP_OK;
}

/* The minimal bundle: each feature whose removal leaves the universe
 * extension unchanged is dropped (nasals are all voiced: C[+nasal], not
 * C[+nasal,+voiced]). keep[] says which names remain; *valid as make_bundle. */
static ap_status bundle_minimal(ap_context *ctx, pool *p, bcache *bc, const bundle_base *b, int *keep,
                                const char **text, size_t *gen, int *valid)
{
    size_t j, g2;
    ap_status st;
    for (j = 0; j < b->nnames; j++) {
        keep[j] = 1;
    }
    st = make_bundle(ctx, p, bc, b->prefix, b->names, b->nnames, keep, b->obs, b->nobs, text, gen, valid);
    if (st != AP_OK || !*valid) {
        return st;
    }
    for (j = 0; j < b->nnames; j++) {
        const char *t2;
        int v2;
        if (b->names[j][0] == '-') {
            continue; /* the universe cannot tell it adds nothing */
        }
        keep[j] = 0;
        st = make_bundle(ctx, p, bc, b->prefix, b->names, b->nnames, keep, b->obs, b->nobs, &t2, &g2, &v2);
        if (st != AP_OK) {
            return st;
        }
        if (v2 && g2 == *gen) {
            *text = t2; /* the feature adds nothing */
        } else {
            keep[j] = 1;
        }
    }
    return AP_OK;
}

/* The minimal bundle of the observed neighbours, segs (plain, unique), and
 * each relaxation of it by one feature, as slot options. Nothing is added
 * when a neighbour has no features, or none is shared. */
static ap_status bundle_options(ap_context *ctx, pool *p, bcache *bc, const strvec *segs, option **out,
                                size_t *nout, size_t *cap)
{
    bundle_base b;
    int keep[BUNDLE_MAX];
    const char *text;
    size_t gen, drop;
    int ok, valid;
    ap_status st = bundle_shared(ctx, segs, bc->has_stress, &b, &ok);
    if (st != AP_OK || !ok) {
        return st;
    }
    st = bundle_minimal(ctx, p, bc, &b, keep, &text, &gen, &valid);
    if (st != AP_OK || !valid) {
        return st;
    }
    if (!opt_add(out, nout, cap, text, gen)) {
        return AP_ERR_OOM;
    }
    for (drop = 0; drop < b.nnames; drop++) {
        if (!keep[drop]) {
            continue;
        }
        keep[drop] = 0;
        st = make_bundle(ctx, p, bc, b.prefix, b.names, b.nnames, keep, b.obs, b.nobs, &text, &gen, &valid);
        keep[drop] = 1;
        if (st != AP_OK) {
            return st;
        }
        if (valid && !opt_add(out, nout, cap, text, gen)) {
            return AP_ERR_OOM;
        }
    }
    return AP_OK;
}

static ap_status spec_options(ap_context *ctx, pool *p, bcache *bc, unsigned envs, const char *const *observed,
                              size_t nobs, const ap_class_pack *classes, option **out, size_t *nout)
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
    if (st == AP_OK && (envs & AP_INDUCE_ENV_BUNDLES) && all_plain) {
        st = bundle_options(ctx, p, bc, &segs, out, nout, &cap);
    }
    for (k = 0; st == AP_OK && (envs & AP_INDUCE_ENV_CLASSES) && k < classes->n; k++) {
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

/* I3: a run "a b" > "b a" is a metathesis, written @2 @1 */
static const char *swap_post(const char *x, const char *y)
{
    const char *sx = strchr(x, ' '), *sy = strchr(y, ' ');
    size_t lx, ly;
    if (sx == NULL || sy == NULL || strchr(sx + 1, ' ') != NULL || strchr(sy + 1, ' ') != NULL) {
        return y;
    }
    lx = (size_t)(sx - x);
    ly = (size_t)(sy - y);
    if (strlen(sy + 1) == lx && strncmp(sy + 1, x, lx) == 0 && strlen(sx + 1) == ly && strncmp(sx + 1, y, ly) == 0) {
        return "@2 @1";
    }
    return y;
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
    const char *const *hit;
    if (n == 0) { /* ids may then be NULL, which bsearch must not see */
        return (size_t)-1;
    }
    hit = (const char *const *)bsearch(&id, ids, n, sizeof(char *), cmp_str);
    return hit == NULL ? (size_t)-1 : (size_t)(hit - ids);
}

/* ---- ranking ------------------------------------------------------------- */

typedef struct scored {
    char *rule;
    const char *left, *right;
    size_t generality;
    score sc;
    long long pnet;      /* I4: the best placed score's net residue and created */
    size_t pcreated;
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

/* I4: by the best placed score */
static int cmp_scored_placed(const void *a, const void *b)
{
    const scored *x = (const scored *)a, *y = (const scored *)b;
    return cmp_scored_keys(x->pnet, x->pcreated, x->generality, x->rule, y->pnet, y->pcreated, y->generality,
                           y->rule);
}

static int cmp_cand(const void *a, const void *b)
{
    const cand *x = (const cand *)a, *y = (const cand *)b;
    if (x->has_placed) {
        return cmp_scored_keys(x->pnet, x->pcreated, x->pub.generality, x->pub.rule, y->pnet, y->pcreated,
                               y->pub.generality, y->pub.rule);
    }
    return cmp_scored_keys(net(&x->train), x->train.created, x->pub.generality, x->pub.rule, net(&y->train),
                           y->train.created, y->pub.generality, y->pub.rule);
}

/* residue occurrences, grouped by ipattern */
typedef struct raw_occ {
    const char *x, *y, *set, *left, *right;
    size_t seq;
    /* I4, read at an earlier stage: the stage, the residue entry, and whether
     * the focus is the segment as it was at that stage (x differs from the
     * derived form's) */
    size_t stage, entry;
    int sfocus;
} raw_occ;

static int cmp_staged(const void *a, const void *b)
{
    const raw_occ *p = (const raw_occ *)a, *q = (const raw_occ *)b;
    int c = strcmp(p->x, q->x);
    if (c == 0) {
        c = strcmp(p->y, q->y);
    }
    if (c == 0 && p->stage != q->stage) {
        c = p->stage < q->stage ? -1 : 1;
    }
    if (c == 0 && p->seq != q->seq) {
        c = p->seq < q->seq ? -1 : 1;
    }
    return c;
}

/* by residue entry, the latest stage first */
static int cmp_entry_latest(const void *a, const void *b)
{
    const raw_occ *p = (const raw_occ *)a, *q = (const raw_occ *)b;
    if (p->entry != q->entry) {
        return p->entry < q->entry ? -1 : 1;
    }
    return p->stage > q->stage ? -1 : (p->stage < q->stage ? 1 : 0);
}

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
static ap_status push_occ(raw_occ **occ, size_t *nocc, size_t *capocc, raw_occ o)
{
    if (*nocc == *capocc) {
        size_t cap = *capocc ? *capocc * 2 : 64;
        raw_occ *grown = (raw_occ *)realloc(*occ, cap * sizeof(raw_occ));
        if (grown == NULL) {
            return AP_ERR_OOM;
        }
        *occ = grown;
        *capocc = cap;
    }
    o.seq = *nocc;
    (*occ)[(*nocc)++] = o;
    return AP_OK;
}

/* "a" + " " + "b", in the pool; a gap ("-") adds nothing */
static const char *run_side(pool *p, const raw_occ *e, size_t n, int attested, size_t *count)
{
    char buf[256];
    size_t i, w = 0;
    *count = 0;
    buf[0] = '\0';
    for (i = 0; i < n; i++) {
        const char *g = attested ? e[i].y : e[i].x;
        size_t len = strlen(g);
        if (strcmp(g, "-") == 0) {
            continue;
        }
        if (w + len + 2 >= sizeof(buf)) {
            return NULL;
        }
        if (w > 0) {
            buf[w++] = ' ';
        }
        memcpy(buf + w, g, len);
        w += len;
        buf[w] = '\0';
        (*count)++;
    }
    return pool_dup(p, buf);
}

/* I3: the runs of one set's residue. Two or three adjacent entries (their
 * positions at most one apart) covering one or two derived and one or two
 * attested segments, three in all at least, give one occurrence; its sides
 * are the segments without the gaps, so two alignments of one change give
 * one pattern, and its context is the first entry's left and the last
 * entry's right. The same substitution at adjacent positions is two changes,
 * not a run. */
static ap_status add_runs(pool *p, const raw_occ *e, const size_t *pos, size_t n, raw_occ **occ, size_t *nocc,
                          size_t *capocc)
{
    size_t i, len;
    ap_status st = AP_OK;
    for (i = 0; st == AP_OK && i + 1 < n; i++) {
        for (len = 2; st == AP_OK && len <= 3 && i + len <= n; len++) {
            size_t dx, dy, k;
            int same = 1;
            raw_occ o = {0};
            if (pos[i + len - 1] - pos[i + len - 2] > 1) {
                break;
            }
            for (k = 1; k < len; k++) {
                same &= strcmp(e[i + k].x, e[i].x) == 0 && strcmp(e[i + k].y, e[i].y) == 0
                    && strcmp(e[i].x, "-") != 0 && strcmp(e[i].y, "-") != 0;
            }
            o.x = run_side(p, e + i, len, 0, &dx);
            o.y = run_side(p, e + i, len, 1, &dy);
            if (o.x == NULL || o.y == NULL) {
                return AP_ERR_OOM;
            }
            if (same || dx < 1 || dx > 2 || dy < 1 || dy > 2 || dx + dy < 3 || strcmp(o.x, o.y) == 0) {
                continue;
            }
            o.set = e[i].set;
            o.left = e[i].left;
            o.right = e[i + len - 1].right;
            st = push_occ(occ, nocc, capocc, o);
        }
    }
    /* a metathesis the alignment wrote as an insertion and a deletion two
     * positions apart (a tie: the segment moved past equals its other
     * neighbour, t a k a > t a a k), read back as the swap */
    for (i = 0; st == AP_OK && i + 1 < n; i++) {
        const raw_occ *f = &e[i], *g = &e[i + 1];
        char buf[256];
        raw_occ o = {0};
        if (pos[i + 1] - pos[i] == 1 && strcmp(f->x, "-") == 0 && strcmp(g->y, "-") == 0
            && strcmp(f->y, g->x) == 0 && strcmp(f->right, g->left) == 0 && strcmp(f->right, "#") != 0) {
            /* s inserted before y, the s after y deleted: y s > s y */
            o.left = f->left;
            o.right = g->right;
            if (snprintf(buf, sizeof(buf), "%s %s", f->right, g->x) >= (int)sizeof(buf)) {
                continue;
            }
            o.x = pool_dup(p, buf);
            snprintf(buf, sizeof(buf), "%s %s", g->x, f->right);
            goto push;
        }
        if (pos[i + 1] - pos[i] != 2) {
            continue;
        }
        if (strcmp(f->x, "-") == 0 && strcmp(g->y, "-") == 0 && strcmp(f->y, g->x) == 0
            && strcmp(f->right, f->y) == 0 && strcmp(g->left, "#") != 0) {
            /* s inserted before s, s deleted after y: y s > s y */
            o.left = f->right;
            o.right = g->right;
            if (snprintf(buf, sizeof(buf), "%s %s", g->left, g->x) >= (int)sizeof(buf)) {
                continue;
            }
            o.x = pool_dup(p, buf);
            snprintf(buf, sizeof(buf), "%s %s", g->x, g->left);
        } else if (strcmp(f->y, "-") == 0 && strcmp(g->x, "-") == 0 && strcmp(f->x, g->y) == 0
                   && strcmp(f->right, "#") != 0) {
            /* s deleted before y, s inserted after y: s y > y s */
            o.left = f->left;
            o.right = g->right;
            if (snprintf(buf, sizeof(buf), "%s %s", f->x, f->right) >= (int)sizeof(buf)) {
                continue;
            }
            o.x = pool_dup(p, buf);
            snprintf(buf, sizeof(buf), "%s %s", f->right, f->x);
        } else {
            continue;
        }
    push:
        o.y = pool_dup(p, buf);
        if (o.x == NULL || o.y == NULL) {
            return AP_ERR_OOM;
        }
        o.set = f->set;
        st = push_occ(occ, nocc, capocc, o);
    }
    return st;
}

static ap_status make_rows(ap_context *ctx, const ap_cascade *c, const ap_reflex_table *t, const strvec *ids,
                           pool *p, row **out, raw_occ **occ, size_t *nocc, size_t *capocc, size_t *regular,
                           int runs, int stages)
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
        if (st == AP_OK && stages) { /* I4: the prefix stages, kept once */
            const ap_derivation *d = ap_check_derivation(ch);
            size_t ns = ap_derivation_stage_count(d), sk;
            rows[i].stage = (ap_seg **)calloc(ns ? ns : 1, sizeof(ap_seg *));
            rows[i].stage_len = (size_t *)calloc(ns ? ns : 1, sizeof(size_t));
            rows[i].memo = (pmemo *)calloc(ns ? ns : 1, sizeof(pmemo));
            if (rows[i].stage == NULL || rows[i].stage_len == NULL || rows[i].memo == NULL) {
                st = AP_ERR_OOM;
            }
            rows[i].nstage = rows[i].stage != NULL ? ns : 0;
            for (sk = 0; st == AP_OK && sk < ns; sk++) {
                const ap_seg *sf;
                size_t sl;
                st = ap_derivation_stage(d, sk, &sf, &sl);
                if (st == AP_OK) {
                    rows[i].stage[sk] = seg_copy(sf, sl);
                    rows[i].stage_len[sk] = sl;
                    if (rows[i].stage[sk] == NULL) {
                        st = AP_ERR_OOM;
                    }
                }
            }
        }
        size_t first = occ != NULL ? *nocc : 0, *pos = NULL;
        if (runs && occ != NULL && rows[i].before > 1
            && (pos = (size_t *)malloc(rows[i].before * sizeof(size_t))) == NULL) {
            st = AP_ERR_OOM;
        }
        for (r = 0; st == AP_OK && occ != NULL && r < rows[i].before; r++) {
            ap_residue res;
            raw_occ o = {0};
            st = ap_check_residue(ch, r, &res);
            if (st == AP_OK && pos != NULL) {
                pos[r] = res.position;
            }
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
                st = push_occ(occ, nocc, capocc, o);
            }
        }
        if (st == AP_OK && pos != NULL) {
            size_t ne = rows[i].before;
            raw_occ *copy = (raw_occ *)malloc(ne * sizeof(raw_occ));
            if (copy == NULL) {
                st = AP_ERR_OOM;
            } else {
                memcpy(copy, *occ + first, ne * sizeof(raw_occ));
                st = add_runs(p, copy, pos, ne, occ, nocc, capocc);
                free(copy);
            }
        }
        free(pos);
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

/* ---- placement and re-ordering (I4) ---------------------------------------- */

/* one step of a law sequence: law `law` of `c` */
typedef struct step {
    const ap_cascade *c;
    size_t law;
} step;

static ap_status run_steps(ap_context *ctx, const step *s, size_t n, const ap_seg *f, size_t len, ap_seg **out,
                           size_t *olen)
{
    const ap_cascade *cs[64] = { 0 };
    size_t li[64] = { 0 }, k;
    const ap_cascade **pc = cs;
    size_t *pl = li;
    ap_status st;
    if (n > 64) {
        pc = (const ap_cascade **)malloc(n * sizeof(*pc));
        pl = (size_t *)malloc(n * sizeof(*pl));
        if (pc == NULL || pl == NULL) {
            free((void *)pc);
            free(pl);
            return AP_ERR_OOM;
        }
    }
    for (k = 0; k < n; k++) {
        pc[k] = s[k].c;
        pl[k] = s[k].law;
    }
    st = api_run_laws(ctx, pc, pl, n, f, len, out, olen);
    if (pc != cs) {
        free((void *)pc);
        free(pl);
    }
    return st;
}

static int same_form(const ap_seg *a, size_t na, const ap_seg *b, size_t nb)
{
    return na == nb && (na == 0 || memcmp(a, b, na * sizeof(ap_seg)) == 0);
}

/* the residue of a final form against the row's attested form; the same
 * output as the cascade's keeps the row's residue, the attested form has none */
static ap_status residue_of(ap_context *ctx, const ap_cascade *empty, const ap_seg *f, size_t len, const row *r,
                            size_t *count)
{
    ap_check *ch = NULL;
    ap_status st;
    if (r->nstage && same_form(f, len, r->stage[r->nstage - 1], r->stage_len[r->nstage - 1])) {
        *count = r->before;
        return AP_OK;
    }
    if (same_form(f, len, r->att_ids, r->att_len)) {
        *count = 0;
        return AP_OK;
    }
    st = ap_cascade_check(ctx, empty, f, len, r->att_ids, r->att_len, GAP, &ch);
    if (st == AP_OK) {
        *count = ap_check_residue_count(ch);
    }
    ap_check_free(ch);
    return st;
}

static void cscore_add(cscore *s, size_t before, size_t after)
{
    s->gained += before && !after;
    s->broken += !before && after;
    if (after < before) {
        s->removed += before - after;
    } else {
        s->created += after - before;
    }
}

/* -1 when a is better: net residue, then fewer created */
static int cscore_cmp(const cscore *a, const cscore *b)
{
    long long na = (long long)a->removed - (long long)a->created, nb = (long long)b->removed - (long long)b->created;
    if (na != nb) {
        return na > nb ? -1 : 1;
    }
    if (a->created != b->created) {
        return a->created < b->created ? -1 : 1;
    }
    return 0;
}

static int cscore_equal(const cscore *a, const cscore *b)
{
    return a->gained == b->gained && a->broken == b->broken && a->removed == b->removed && a->created == b->created;
}

static void cscore_pub(const cscore *s, size_t sets, ap_induce_score *out)
{
    out->sets = sets;
    out->gained = s->gained;
    out->broken = s->broken;
    out->residue_removed = s->removed;
    out->residue_created = s->created;
}

/* a row that cannot be scored (a form not parsed back) keeps its residue */
static int row_usable(const row *r, size_t nlaws)
{
    return r->stage != NULL && r->nstage == nlaws + 1 && r->att_ids != NULL;
}

/* the candidate (law 0 of cc) inserted before law k of the cascade */
static ap_status place_score(ap_context *ctx, const ap_cascade *given, const ap_cascade *cc, const ap_cascade *empty,
                             const row *rows, size_t nr, size_t k, step *buf, cscore *sc)
{
    size_t n = ap_cascade_count(given), i, j;
    ap_status st = AP_OK;
    memset(sc, 0, sizeof(*sc));
    for (j = k; j < n; j++) {
        buf[j - k].c = given;
        buf[j - k].law = j;
    }
    for (i = 0; st == AP_OK && i < nr; i++) {
        const row *r = &rows[i];
        ap_seg *y = NULL, *f = NULL;
        size_t ylen = 0, flen = 0, after = r->before;
        step one;
        if (!row_usable(r, n)) {
            continue;
        }
        one.c = cc;
        one.law = 0;
        st = run_steps(ctx, &one, 1, r->stage[k], r->stage_len[k], &y, &ylen);
        if (st == AP_OK && !same_form(y, ylen, r->stage[k], r->stage_len[k])) {
            pmemo *pm = &r->memo[k];
            size_t e;
            int hit = 0;
            for (e = 0; e < pm->n; e++) {
                if (same_form(y, ylen, pm->form[e], pm->len[e])) {
                    after = pm->after[e];
                    hit = 1;
                    break;
                }
            }
            if (!hit) {
                st = run_steps(ctx, buf, n - k, y, ylen, &f, &flen);
                if (st == AP_OK) {
                    st = residue_of(ctx, empty, f, flen, r, &after);
                }
                if (st == AP_OK) { /* remember it, replacing the oldest */
                    size_t slot = pm->n < PMEMO ? pm->n++ : pm->next;
                    if (slot == pm->next && pm->n == PMEMO) {
                        pm->next = (pm->next + 1) % PMEMO;
                    }
                    free(pm->form[slot]);
                    pm->form[slot] = y;
                    pm->len[slot] = ylen;
                    pm->after[slot] = after;
                    y = NULL;
                }
            }
        }
        free(y);
        free(f);
        if (st != AP_OK && st != AP_ERR_OOM) {
            st = AP_OK; /* not derivable: the set keeps its residue */
            after = r->before;
        }
        cscore_add(sc, r->before, after);
    }
    return st;
}

/* the candidate (law 0 of cc) at every position 0..n at once, scs[n + 1]:
 * where a law left a set's form as it was, the candidate's output there is
 * the one before it, and if that law leaves the output as it is too, so is
 * the residue */
static ap_status place_all(ap_context *ctx, const ap_cascade *given, const ap_cascade *cc, const ap_cascade *empty,
                           const row *rows, size_t nr, cscore *scs)
{
    size_t n = ap_cascade_count(given), i, k;
    step *buf = (step *)malloc((n + 1) * sizeof(step));
    ap_status st = buf == NULL ? AP_ERR_OOM : AP_OK;
    memset(scs, 0, (n + 1) * sizeof(cscore));
    for (k = 0; k < n && buf != NULL; k++) {
        buf[k].c = given;
        buf[k].law = k;
    }
    for (i = 0; st == AP_OK && i < nr; i++) {
        const row *r = &rows[i];
        ap_seg *prev = NULL;
        size_t plen = 0, pafter = 0;
        int pchanged = 0, have = 0;
        if (!row_usable(r, n)) {
            continue;
        }
        for (k = 0; st == AP_OK && k <= n; k++) {
            ap_seg *y = NULL, *f = NULL;
            size_t ylen = 0, flen = 0, after = r->before;
            int changed;
            step one = { cc, 0 };
            if (have && same_form(r->stage[k], r->stage_len[k], r->stage[k - 1], r->stage_len[k - 1])) {
                /* the same input: the same output */
                if (!pchanged) {
                    cscore_add(&scs[k], r->before, r->before);
                    continue;
                }
                {
                    ap_seg *z = NULL;
                    size_t zlen = 0;
                    step lk = { given, k - 1 };
                    st = run_steps(ctx, &lk, 1, prev, plen, &z, &zlen);
                    if (st == AP_OK && same_form(z, zlen, prev, plen)) {
                        free(z);
                        cscore_add(&scs[k], r->before, pafter);
                        continue;
                    }
                    free(z);
                    if (st != AP_OK && st != AP_ERR_OOM) {
                        st = AP_OK; /* compute it below */
                    }
                }
                y = seg_copy(prev, plen);
                ylen = plen;
                if (y == NULL) {
                    st = AP_ERR_OOM;
                    break;
                }
            } else {
                st = run_steps(ctx, &one, 1, r->stage[k], r->stage_len[k], &y, &ylen);
                if (st != AP_OK) {
                    free(y);
                    if (st == AP_ERR_OOM) {
                        break;
                    }
                    st = AP_OK; /* not derivable here: the set keeps its residue */
                    free(prev);
                    prev = NULL;
                    have = 0;
                    cscore_add(&scs[k], r->before, r->before);
                    continue;
                }
            }
            changed = !same_form(y, ylen, r->stage[k], r->stage_len[k]);
            if (changed) {
                st = run_steps(ctx, buf + k, n - k, y, ylen, &f, &flen);
                if (st == AP_OK) {
                    st = residue_of(ctx, empty, f, flen, r, &after);
                }
                free(f);
                if (st != AP_OK && st != AP_ERR_OOM) {
                    st = AP_OK;
                    after = r->before;
                }
            }
            cscore_add(&scs[k], r->before, after);
            free(prev);
            prev = y;
            plen = ylen;
            pafter = after;
            pchanged = changed;
            have = 1;
        }
        free(prev);
    }
    free(buf);
    return st;
}

/* chronology's classification of a (earlier) and b (later) on form x */
static ap_status classify(ap_context *ctx, step a, step b, const ap_seg *x, size_t xl, int kinds[4])
{
    ap_seg *ax = NULL, *bx = NULL, *bax = NULL, *abx = NULL;
    size_t axl = 0, bxl = 0, baxl = 0, abxl = 0;
    ap_status st = run_steps(ctx, &a, 1, x, xl, &ax, &axl);
    int achg, bchg;
    memset(kinds, 0, 4 * sizeof(int));
    if (st == AP_OK) {
        st = run_steps(ctx, &b, 1, x, xl, &bx, &bxl);
    }
    if (st == AP_OK) {
        st = run_steps(ctx, &b, 1, ax, axl, &bax, &baxl);
    }
    if (st == AP_OK) {
        st = run_steps(ctx, &a, 1, bx, bxl, &abx, &abxl);
    }
    if (st == AP_OK) {
        achg = !same_form(ax, axl, x, xl);
        bchg = !same_form(bx, bxl, x, xl);
        kinds[0] = !bchg && !same_form(bax, baxl, ax, axl); /* feeding */
        kinds[1] = bchg && same_form(bax, baxl, ax, axl);   /* bleeding */
        kinds[2] = !achg && !same_form(abx, abxl, bx, bxl); /* counterfeeding */
        kinds[3] = achg && same_form(abx, abxl, bx, bxl);   /* counterbleeding */
    }
    free(ax);
    free(bx);
    free(bax);
    free(abx);
    if (st != AP_OK && st != AP_ERR_OOM) {
        st = AP_OK; /* a form not derivable has no interaction */
    }
    return st;
}

/* relations over the training rows, counted per kind; *any set when one holds */
static ap_status relations(ap_context *ctx, step a, step b, const row *rows, size_t nr, size_t nlaws, size_t slot,
                           size_t counts[4], int *any)
{
    size_t i, k;
    ap_status st = AP_OK;
    if (counts != NULL) {
        memset(counts, 0, 4 * sizeof(size_t));
    }
    *any = 0;
    for (i = 0; st == AP_OK && i < nr; i++) {
        int kinds[4];
        if (!row_usable(&rows[i], nlaws)) {
            continue;
        }
        st = classify(ctx, a, b, rows[i].stage[slot], rows[i].stage_len[slot], kinds);
        for (k = 0; st == AP_OK && k < 4; k++) {
            if (kinds[k]) {
                *any = 1;
                if (counts != NULL) {
                    counts[k]++;
                }
            }
        }
        if (*any && counts == NULL) {
            break; /* only whether */
        }
    }
    return st;
}

/* an order's score: placed sequence seq (n + 1 steps), from slot q0 */
static ap_status order_score(ap_context *ctx, const step *seq, size_t nseq, size_t q0, const ap_cascade *empty,
                             const row *rows, size_t nr, size_t nlaws, ap_seg **ident, size_t *ident_len,
                             const size_t *ident_after, cscore *sc)
{
    size_t i;
    ap_status st = AP_OK;
    memset(sc, 0, sizeof(*sc));
    for (i = 0; st == AP_OK && i < nr; i++) {
        const row *r = &rows[i];
        ap_seg *f = NULL;
        size_t flen = 0, after = r->before;
        if (!row_usable(r, nlaws)) {
            continue;
        }
        st = run_steps(ctx, seq + q0, nseq - q0, r->stage[q0], r->stage_len[q0], &f, &flen);
        if (st == AP_OK) {
            if (ident != NULL && ident[i] != NULL && same_form(f, flen, ident[i], ident_len[i])) {
                after = ident_after[i];
            } else {
                st = residue_of(ctx, empty, f, flen, r, &after);
            }
        }
        free(f);
        if (st != AP_OK && st != AP_ERR_OOM) {
            st = AP_OK;
            after = r->before;
        }
        cscore_add(sc, r->before, after);
    }
    return st;
}

static int next_perm(size_t *a, size_t n)
{
    size_t i, j, t;
    if (n < 2) {
        return 0;
    }
    i = n - 1;
    while (i > 0 && a[i - 1] >= a[i]) {
        i--;
    }
    if (i == 0) {
        return 0;
    }
    j = n - 1;
    while (a[j] <= a[i - 1]) {
        j--;
    }
    t = a[i - 1];
    a[i - 1] = a[j];
    a[j] = t;
    for (j = n - 1; i < j; i++, j--) {
        t = a[i];
        a[i] = a[j];
        a[j] = t;
    }
    return 1;
}

/* the best position of a rule (the latest of the best) and its score */
static ap_status best_place(ap_context *ctx, const ap_cascade *given, const char *rule, const row *rows, size_t nr,
                            size_t *pos, cscore *best)
{
    size_t n = ap_cascade_count(given), k;
    ap_cascade *cc = NULL, *empty = NULL;
    cscore *scs = (cscore *)malloc((n + 1) * sizeof(cscore));
    ap_status st = scs == NULL ? AP_ERR_OOM : candidate_cascade(ctx, rule, "candidate", &cc);
    if (st == AP_OK) {
        st = ap_cascade_new("empty", &empty);
    }
    *pos = n;
    memset(best, 0, sizeof(*best));
    if (st == AP_OK) {
        st = place_all(ctx, given, cc, empty, rows, nr, scs);
    }
    for (k = 0; st == AP_OK && k <= n; k++) {
        if (k == 0 || cscore_cmp(&scs[k], best) <= 0) {
            *best = scs[k];
            *pos = k;
        }
    }
    ap_cascade_free(cc);
    ap_cascade_free(empty);
    free(scs);
    return st;
}

/* Place one candidate; re-order when asked. */
static ap_status place_candidate(ap_context *ctx, const ap_cascade *given, const ap_cascade *empty, cand *c,
                                 const row *train, size_t ntrain, const row *test, size_t ntest, int reorder,
                                 size_t max_reorder)
{
    size_t n = ap_cascade_count(given), k, best = 0, nt = 0, q, m = 0;
    ap_cascade *cc = NULL;
    cscore *scs = NULL, bsc;
    step *buf = NULL, *seq = NULL;
    size_t *slots = NULL, *perm = NULL, *label = NULL;
    ap_seg **ident = NULL;
    size_t *ident_len = NULL, *ident_after = NULL;
    place_info *pl;
    ap_status st;
    int any;

    pl = (place_info *)calloc(1, sizeof(place_info));
    if (pl == NULL) {
        return AP_ERR_OOM;
    }
    c->pl = pl;
    st = candidate_cascade(ctx, c->pub.rule, "candidate", &cc);
    if (st != AP_OK) {
        return st == AP_ERR_OOM ? st : AP_OK; /* not placeable: left unplaced */
    }
    scs = (cscore *)calloc(n + 1, sizeof(cscore));
    buf = (step *)malloc((n + 1) * sizeof(step));
    pl->tied = (size_t *)malloc((n + 1) * sizeof(size_t));
    if (scs == NULL || buf == NULL || pl->tied == NULL) {
        st = AP_ERR_OOM;
        goto out;
    }
    st = place_all(ctx, given, cc, empty, train, ntrain, scs);
    for (k = 0; st == AP_OK && k <= n; k++) {
        if (k == 0 || cscore_cmp(&scs[k], &scs[best]) <= 0) {
            best = k; /* the latest of the best */
        }
    }
    if (st != AP_OK) {
        goto out;
    }
    for (k = 0; k <= n; k++) {
        if (cscore_equal(&scs[k], &scs[best])) {
            pl->tied[nt++] = k;
        }
    }
    pl->pub.position = best;
    pl->pub.tied = nt;
    cscore_pub(&scs[best], ntrain, &pl->pub.train);
    if (ntest) {
        st = place_score(ctx, given, cc, empty, test, ntest, best, buf, &bsc);
        cscore_pub(&bsc, ntest, &pl->pub.held_out);
        pl->pub.has_held_out = 1;
    }
    if (st == AP_OK && best > 0) {
        step a = { given, best - 1 }, b = { cc, 0 };
        st = relations(ctx, a, b, train, ntrain, n, best - 1, pl->pub.earlier, &any);
    }
    if (st == AP_OK && best < n) {
        step a = { cc, 0 }, b = { given, best };
        st = relations(ctx, a, b, train, ntrain, n, best, pl->pub.later, &any);
    }
    if (st != AP_OK || !reorder) {
        goto out;
    }

    /* re-ordering: the placed sequence, and the laws interacting with the candidate */
    pl->reordered = 1;
    seq = (step *)malloc((n + 1) * sizeof(step));
    slots = (size_t *)malloc((n + 1) * sizeof(size_t));
    label = (size_t *)malloc((n + 1) * sizeof(size_t));
    if (seq == NULL || slots == NULL || label == NULL) {
        st = AP_ERR_OOM;
        goto out;
    }
    for (q = 0; q <= n; q++) {
        if (q < best) {
            seq[q].c = given;
            seq[q].law = q;
            label[q] = q;
        } else if (q == best) {
            seq[q].c = cc;
            seq[q].law = 0;
            label[q] = n;
        } else {
            seq[q].c = given;
            seq[q].law = q - 1;
            label[q] = q - 1;
        }
    }
    /* the laws interacting with the candidate, then those interacting with
     * them, and so on (Tiago's choice: the transitive closure); each pair is
     * classified on the form entering the earlier law's slot in the given
     * cascade, as chronology does */
    {
        unsigned char *in = (unsigned char *)calloc(n + 1, 1);
        size_t head = 0;
        if (in == NULL) {
            st = AP_ERR_OOM;
            goto out;
        }
        slots[m++] = best;
        in[best] = 1;
        while (st == AP_OK && head < m && m <= max_reorder) {
            size_t p = slots[head++];
            for (q = 0; st == AP_OK && q <= n; q++) {
                size_t e, l2, sidx;
                int inter = 0;
                if (in[q]) {
                    continue;
                }
                e = p < q ? p : q;
                l2 = p < q ? q : p;
                sidx = e <= best ? e : e - 1;
                {
                    step a = { seq[e].c, seq[e].law }, b = { seq[l2].c, seq[l2].law };
                    st = relations(ctx, a, b, train, ntrain, n, sidx, NULL, &inter);
                }
                if (inter) {
                    in[q] = 1;
                    slots[m++] = q;
                    if (p == best) {
                        pl->ro.direct++;
                    }
                }
            }
        }
        free(in);
    }
    if (st != AP_OK) {
        goto out;
    }
    pl->ro.interacting = m - 1;
    if (m > max_reorder) {
        pl->ro.interacting = m - 1; /* at least this many: the closure stopped growing past the bound */
        goto out; /* evaluated stays 0 */
    }
    {
        size_t a2, b2;
        for (a2 = 1; a2 < m; a2++) { /* the slots in cascade order */
            size_t v = slots[a2];
            for (b2 = a2; b2 > 0 && slots[b2 - 1] > v; b2--) {
                slots[b2] = slots[b2 - 1];
            }
            slots[b2] = v;
        }
    }
    pl->ro.evaluated = 1;
    perm = (size_t *)malloc(m * sizeof(size_t));
    ident = (ap_seg **)calloc(ntrain ? ntrain : 1, sizeof(ap_seg *));
    ident_len = (size_t *)calloc(ntrain ? ntrain : 1, sizeof(size_t));
    ident_after = (size_t *)calloc(ntrain ? ntrain : 1, sizeof(size_t));
    pl->order = (size_t *)malloc((n + 1) * sizeof(size_t));
    if (perm == NULL || ident == NULL || ident_len == NULL || ident_after == NULL || pl->order == NULL) {
        st = AP_ERR_OOM;
        goto out;
    }
    pl->norder = n + 1;
    memcpy(pl->order, label, (n + 1) * sizeof(size_t));
    /* the placement's own finals, so orders that leave a form as it was cost no alignment */
    for (k = 0; st == AP_OK && k < ntrain; k++) {
        if (!row_usable(&train[k], n)) {
            continue;
        }
        st = run_steps(ctx, seq + slots[0], n + 1 - slots[0], train[k].stage[slots[0]], train[k].stage_len[slots[0]],
                       &ident[k], &ident_len[k]);
        if (st == AP_OK) {
            st = residue_of(ctx, empty, ident[k], ident_len[k], &train[k], &ident_after[k]);
        }
        if (st != AP_OK && st != AP_ERR_OOM) {
            free(ident[k]);
            ident[k] = NULL;
            st = AP_OK;
        }
    }
    {
        step *base = (step *)malloc((n + 1) * sizeof(step));
        cscore bestsc, cur;
        size_t a;
        if (base == NULL) {
            st = AP_ERR_OOM;
            goto out;
        }
        memcpy(base, seq, (n + 1) * sizeof(step));
        for (a = 0; a < m; a++) {
            perm[a] = a;
        }
        memset(&bestsc, 0, sizeof(bestsc));
        do {
            for (a = 0; a < m; a++) {
                seq[slots[a]] = base[slots[perm[a]]];
            }
            st = order_score(ctx, seq, n + 1, slots[0], empty, train, ntrain, n, ident, ident_len, ident_after, &cur);
            if (st != AP_OK) {
                break;
            }
            pl->ro.orders++;
            if (pl->ro.orders == 1 || cscore_cmp(&cur, &bestsc) < 0) {
                bestsc = cur;
                pl->ro.tied = 1;
                for (q = 0; q <= n; q++) {
                    pl->order[q] = label[q];
                }
                for (a = 0; a < m; a++) {
                    pl->order[slots[a]] = label[slots[perm[a]]];
                }
            } else if (cscore_equal(&cur, &bestsc)) {
                pl->ro.tied++;
            }
        } while (next_perm(perm, m));
        if (st == AP_OK) {
            cscore_pub(&bestsc, ntrain, &pl->ro.train);
            pl->ro.improves = cscore_cmp(&bestsc, &scs[best]) < 0;
            if (ntest) { /* the best order's held-out score, once */
                cscore hs;
                for (q = 0; q <= n; q++) {
                    seq[q] = pl->order[q] == n ? base[best] : (step){ given, pl->order[q] };
                }
                st = order_score(ctx, seq, n + 1, slots[0], empty, test, ntest, n, NULL, NULL, NULL, &hs);
                cscore_pub(&hs, ntest, &pl->ro.held_out);
                pl->ro.has_held_out = 1;
            }
        }
        free(base);
    }
out:
    if (ident != NULL) {
        for (k = 0; k < ntrain; k++) {
            free(ident[k]);
        }
    }
    free(ident);
    free(ident_len);
    free(ident_after);
    free(perm);
    free(slots);
    free(label);
    free(seq);
    free(buf);
    free(scs);
    ap_cascade_free(cc);
    if (st == AP_OK) {
        pl->pub.train.sets = pl->pub.train.sets ? pl->pub.train.sets : ntrain;
    }
    return st;
}

/* ---- environments at earlier stages (I4) ----------------------------------- */

/* map each position of form b to its aligned position in form a (or -1), by
 * the cheapest alignment (equal segments 0, substitution, insertion and
 * deletion 1), the diagonal preferred on ties */
static ap_status align_map(const ap_seg *a, size_t na, const ap_seg *b, size_t nb, long *map)
{
    size_t *d = (size_t *)malloc((na + 1) * (nb + 1) * sizeof(size_t)), i, j;
#define DM(i, j) d[(i) * (nb + 1) + (j)]
    if (d == NULL) {
        return AP_ERR_OOM;
    }
    for (i = 0; i <= na; i++) {
        for (j = 0; j <= nb; j++) {
            if (i == 0 || j == 0) {
                DM(i, j) = i + j;
            } else {
                size_t s = DM(i - 1, j - 1) + (a[i - 1] != b[j - 1]), u = DM(i - 1, j) + 1, l = DM(i, j - 1) + 1;
                DM(i, j) = s <= u && s <= l ? s : (u <= l ? u : l);
            }
        }
    }
    for (j = 0; j < nb; j++) {
        map[j] = -1;
    }
    i = na;
    j = nb;
    while (i > 0 && j > 0) {
        if (DM(i, j) == DM(i - 1, j - 1) + (a[i - 1] != b[j - 1])) {
            map[j - 1] = (long)(i - 1);
            i--;
            j--;
        } else if (DM(i, j) == DM(i - 1, j) + 1) {
            i--;
        } else {
            j--;
        }
    }
#undef DM
    free(d);
    return AP_OK;
}

/* For every one-segment residue entry of the training rows and every stage
 * before the last at which the form differs from the derived one, the
 * focus's neighbours at that stage (for an insertion: where both neighbours
 * are adjacent). Where the focus is the same segment there, they give slot
 * options to the derived form's pattern only, never support. Where it was
 * another segment (a later law changed it: lː before a degemination), the
 * entry is marked `sfocus`, with that segment as x: such entries make
 * patterns of their own, read at the stage. */
static ap_status stage_neighbours(ap_context *ctx, pool *p, const row *rows, size_t nr, size_t nlaws, raw_occ **out,
                                  size_t *nout, size_t *cap)
{
    ap_cascade *empty = NULL;
    ap_status st = ap_cascade_new("empty", &empty);
    size_t i, r, k, entry0 = 0;
    for (i = 0; st == AP_OK && i < nr; i++) {
        const row *rw = &rows[i];
        ap_check *ch = NULL;
        const ap_seg *fin;
        size_t nf;
        long *map = NULL;
        if (!row_usable(rw, nlaws) || rw->before == 0) {
            continue;
        }
        fin = rw->stage[nlaws];
        nf = rw->stage_len[nlaws];
        st = ap_cascade_check(ctx, empty, fin, nf, rw->att_ids, rw->att_len, GAP, &ch);
        if (st != AP_OK) {
            if (st != AP_ERR_OOM) {
                st = AP_OK;
            }
            continue;
        }
        map = (long *)malloc((nf ? nf : 1) * sizeof(long));
        if (map == NULL) {
            st = AP_ERR_OOM;
        }
        for (k = 0; st == AP_OK && k < nlaws; k++) {
            const ap_seg *sf = rw->stage[k];
            size_t sl = rw->stage_len[k];
            if (same_form(sf, sl, fin, nf)) {
                continue; /* the derived form's neighbours: nothing new */
            }
            st = align_map(sf, sl, fin, nf, map);
            for (r = 0; st == AP_OK && r < ap_check_residue_count(ch); r++) {
                ap_residue res;
                ap_seg ls, rs;
                raw_occ o;
                long m;
                st = ap_check_residue(ch, r, &res);
                if (st != AP_OK) {
                    break;
                }
                o.sfocus = 0;
                if (res.derived != AP_SEG_GAP) {
                    if (res.position >= nf || (m = map[res.position]) < 0 || sf[m] == res.attested
                        || sf[m] == AP_SEG_BOUNDARY) {
                        continue;
                    }
                    o.sfocus = sf[m] != res.derived;
                    ls = m > 0 ? sf[m - 1] : AP_SEG_BOUNDARY;
                    rs = (size_t)m + 1 < sl ? sf[m + 1] : AP_SEG_BOUNDARY;
                } else { /* an insertion before derived position `position` */
                    size_t q = res.position;
                    long ml = q > 0 && q - 1 < nf ? map[q - 1] : -1;
                    long mr = q < nf ? map[q] : -1;
                    if ((q > 0 && ml < 0) || (q < nf && mr < 0) || (q > 0 && q < nf && mr != ml + 1)
                        || (q == 0 && q < nf && mr != 0) || (q >= nf && q > 0 && (size_t)ml + 1 != sl)) {
                        continue; /* the two neighbours are not adjacent at this stage */
                    }
                    ls = q > 0 ? sf[ml] : AP_SEG_BOUNDARY;
                    rs = q < nf ? sf[mr] : AP_SEG_BOUNDARY;
                }
                st = seg_text(ctx, p, o.sfocus ? sf[m] : res.derived, &o.x);
                if (st == AP_OK) {
                    st = seg_text(ctx, p, res.attested, &o.y);
                }
                if (st == AP_OK) {
                    st = seg_text(ctx, p, ls, &o.left);
                }
                if (st == AP_OK) {
                    st = seg_text(ctx, p, rs, &o.right);
                }
                if (st == AP_OK) {
                    o.set = rw->id;
                    o.stage = k;
                    o.entry = entry0 + r;
                    st = push_occ(out, nout, cap, o);
                }
            }
        }
        entry0 += ap_check_residue_count(ch);
        free(map);
        ap_check_free(ch);
    }
    ap_cascade_free(empty);
    return st;
}

/* I4: patterns whose focus is read at an earlier stage (entries marked
 * sfocus, grouped by change), where the derived forms have no pattern for
 * the change; one occurrence per residue entry, at the latest stage at which
 * the focus was that segment. Only kinds asked for: residue that the derived
 * forms do not show is never reported as uninduced. */
static ap_status stage_patterns(ap_induction *ind, const raw_occ *snb, size_t nsnb, unsigned kinds)
{
    size_t lo, hi, k;
    for (lo = 0; lo < nsnb; lo = hi) {
        raw_occ *g;
        size_t n = 0, e;
        int exists = 0, any = 0;
        ipattern *pt;
        for (hi = lo; hi < nsnb && strcmp(snb[hi].x, snb[lo].x) == 0 && strcmp(snb[hi].y, snb[lo].y) == 0; hi++) {
            any |= snb[hi].sfocus;
        }
        if (!any || !(kinds & pattern_kind(snb[lo].x, snb[lo].y))) {
            continue;
        }
        for (k = 0; k < ind->npatterns && !exists; k++) {
            exists = strcmp(ind->patterns[k].derived, snb[lo].x) == 0 && strcmp(ind->patterns[k].attested, snb[lo].y) == 0;
        }
        if (exists) {
            continue; /* its stage entries give slot options to the derived forms' pattern */
        }
        g = (raw_occ *)malloc((hi - lo) * sizeof(raw_occ));
        if (g == NULL) {
            return AP_ERR_OOM;
        }
        memcpy(g, snb + lo, (hi - lo) * sizeof(raw_occ));
        qsort(g, hi - lo, sizeof(raw_occ), cmp_entry_latest);
        for (e = 0; e < hi - lo; e++) {
            if (g[e].sfocus && (n == 0 || g[n - 1].entry != g[e].entry)) {
                g[n++] = g[e];
            }
        }
        {
            ipattern *grown = (ipattern *)realloc(ind->patterns, (ind->npatterns + 1) * sizeof(ipattern));
            if (grown == NULL) {
                free(g);
                return AP_ERR_OOM;
            }
            ind->patterns = grown;
        }
        pt = &ind->patterns[ind->npatterns];
        memset(pt, 0, sizeof(*pt));
        pt->derived = snb[lo].x;
        pt->attested = snb[lo].y;
        pt->staged = 1;
        pt->nocc = n;
        pt->occ = (occurrence *)malloc((n ? n : 1) * sizeof(occurrence));
        if (pt->occ == NULL) {
            free(g);
            return AP_ERR_OOM;
        }
        ind->npatterns++;
        for (e = 0; e < n; e++) {
            pt->occ[e].set = g[e].set;
            pt->occ[e].left = g[e].left;
            pt->occ[e].right = g[e].right;
            if (!sv_push(&pt->support, g[e].set)) {
                free(g);
                return AP_ERR_OOM;
            }
        }
        free(g);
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
    }
    return AP_OK;
}

/* ---- the output read at an earlier stage (I4) ------------------------------ */

/* the candidate's placed scores: best position (the latest), best score,
 * tying positions and the earliest of them */
static ap_status placed_scores(ap_context *ctx, const ap_cascade *given, const char *rule, const row *rows, size_t nr,
                               size_t *pos, cscore *best, size_t *ties, size_t *first, size_t **tied)
{
    size_t n = ap_cascade_count(given), k;
    ap_cascade *cc = NULL, *empty = NULL;
    cscore *scs = (cscore *)malloc((n + 1) * sizeof(cscore));
    ap_status st = scs == NULL ? AP_ERR_OOM : candidate_cascade(ctx, rule, "candidate", &cc);
    if (st == AP_OK) {
        st = ap_cascade_new("empty", &empty);
    }
    *pos = n;
    *ties = 0;
    memset(best, 0, sizeof(*best));
    if (st == AP_OK) {
        st = place_all(ctx, given, cc, empty, rows, nr, scs);
    }
    for (k = 0; st == AP_OK && k <= n; k++) {
        if (k == 0 || cscore_cmp(&scs[k], best) <= 0) {
            *best = scs[k];
            *pos = k;
        }
    }
    *first = *pos;
    for (k = n + 1; st == AP_OK && k-- > 0;) {
        if (cscore_equal(&scs[k], best)) {
            (*ties)++;
            *first = k;
        }
    }
    if (st == AP_OK && tied != NULL) {
        size_t t = 0;
        *tied = (size_t *)malloc((*ties ? *ties : 1) * sizeof(size_t));
        if (*tied == NULL) {
            st = AP_ERR_OOM;
        }
        for (k = 0; st == AP_OK && k <= n; k++) {
            if (cscore_equal(&scs[k], best)) {
                (*tied)[t++] = k;
            }
        }
    }
    ap_cascade_free(cc);
    ap_cascade_free(empty);
    free(scs);
    return st;
}

/* one set's score with the rule at position k */
/* the training sets the rule, inserted before law k, derives in full */
static ap_status placed_gained(ap_context *ctx, const ap_cascade *given, const ap_cascade *empty, const char *rule,
                               const row *rows, size_t nr, size_t k, strvec *out)
{
    size_t n = ap_cascade_count(given), i;
    ap_cascade *cc = NULL;
    step *buf = (step *)malloc((n + 1) * sizeof(step));
    ap_status st = buf == NULL ? AP_ERR_OOM : candidate_cascade(ctx, rule, "candidate", &cc);
    if (st != AP_OK && st != AP_ERR_OOM) {
        st = AP_OK; /* not placeable: no sets */
        nr = 0;
    }
    for (i = 0; st == AP_OK && i < nr; i++) {
        cscore sc;
        st = place_score(ctx, given, cc, empty, &rows[i], 1, k, buf, &sc);
        if (st == AP_OK && sc.gained && !sv_push(out, rows[i].id)) {
            st = AP_ERR_OOM;
        }
    }
    ap_cascade_free(cc);
    free(buf);
    return st;
}

/* Rivals: candidates of another kind that derive in full one of the same
 * training sets (at the placement when placed, else after the last law), so
 * that each alone accounts for that set's whole residue. Kinds stay side by
 * side; this only links them. */
static const strvec *full_sets(const cand *c)
{
    return c->pl != NULL && c->pl->tied != NULL ? &c->pgained : &c->train.gained;
}

static ap_status find_rivals(ap_induction *ind)
{
    size_t i, j, a, b;
    for (i = 0; i < ind->ncands; i++) {
        cand *c = &ind->cands[i];
        const strvec *g = full_sets(c);
        for (j = 0; j < ind->ncands; j++) {
            const cand *d = &ind->cands[j];
            const strvec *h = full_sets(d);
            int shared = 0;
            if (j == i || d->kind == c->kind) {
                continue;
            }
            for (a = 0; a < g->n && !shared; a++) {
                for (b = 0; b < h->n && !shared; b++) {
                    shared = strcmp(g->items[a], h->items[b]) == 0;
                }
            }
            if (shared) {
                size_t *t = (size_t *)realloc(c->rivals, (c->nrivals + 1) * sizeof(size_t));
                if (t == NULL) {
                    return AP_ERR_OOM;
                }
                c->rivals = t;
                c->rivals[c->nrivals++] = j;
            }
        }
    }
    return AP_OK;
}

static ap_status row_score(ap_context *ctx, const ap_cascade *given, const char *rule, const ap_cascade *empty,
                           const row *r, size_t k, step *buf, cscore *sc)
{
    ap_cascade *cc = NULL;
    ap_status st = candidate_cascade(ctx, rule, "candidate", &cc);
    if (st == AP_OK) {
        st = place_score(ctx, given, cc, empty, r, 1, k, buf, sc);
    }
    ap_cascade_free(cc);
    if (st != AP_OK && st != AP_ERR_OOM) { /* a variant that does not parse: no score */
        memset(sc, 0, sizeof(*sc));
        st = AP_OK;
    }
    return st;
}

static int plain_segment(const char *t, size_t len)
{
    size_t i;
    if (len == 0 || t[0] == ':' || t[0] == '@') {
        return 0;
    }
    for (i = 0; i < len; i++) {
        if (t[i] == ' ' || t[i] == '[' || t[i] == '{' || t[i] == '|' || t[i] == '}' || t[i] == '/') {
            return 0;
        }
    }
    return 1;
}

/* the rule with output member m replaced by y */
static char *rule_with(const char *pre, char **mem, size_t nm, int set, const char *post, size_t m, const char *y)
{
    size_t len = strlen(pre) + strlen(post) + 3, i;
    char *r;
    for (i = 0; i < nm; i++) {
        len += strlen(i == m ? y : mem[i]) + 1;
    }
    r = (char *)malloc(len);
    if (r == NULL) {
        return NULL;
    }
    strcpy(r, pre);
    if (set) {
        strcat(r, "{");
    }
    for (i = 0; i < nm; i++) {
        if (i) {
            strcat(r, "|");
        }
        strcat(r, i == m ? y : mem[i]);
    }
    if (set) {
        strcat(r, "}");
    }
    strcat(r, post);
    return r;
}

/* For a candidate whose output is one segment or a set of segments, each
 * member in turn is replaced by every segment of the training forms (stages
 * and attested). A variant counts if, on one training set the candidate
 * improves, it does as well at the candidate's best position (only if the
 * later laws turn its output into the attested segment, tried at the
 * earliest position the candidate ties at), and, placed at every position,
 * it scores at least as well as the candidate. It is taken only if it is
 * the one best-scoring such segment (with several, a chain of later laws or
 * a coincidence, nothing is reported; how many positions a variant ties at
 * does not decide, since that follows from the output). A variant that
 * scores better replaces the candidate's output, the end reading kept as
 * end_rule; one that scores as well is only reported, as alt_rule with its
 * tying positions, since the data do not choose between the two. */
static ap_status earlier_output(ap_context *ctx, const ap_cascade *given, ap_induction *ind, cand *c,
                                const row *rows, size_t nr, const strvec *inventory)
{
    const char *rule = c->pub.rule, *gt = strstr(rule, " > "), *out, *env;
    size_t n = ap_cascade_count(given), olen, nm = 0, m, v, g, bpos, bties, bfirst = 0;
    char *mem[16], *pre = NULL, *post = NULL, *cur = NULL;
    int set, changed = 0;
    cscore bbest, gbase, obest, *gat = NULL;
    size_t *btied = NULL, bt;
    ap_cascade *empty = NULL;
    step *buf = NULL;
    ap_status st = AP_OK;
    if (gt == NULL || c->kind == AP_INDUCE_DELETION) {
        return AP_OK;
    }
    out = gt + 3;
    env = strstr(out, " / ");
    olen = env != NULL ? (size_t)(env - out) : strlen(out);
    set = olen > 2 && out[0] == '{' && out[olen - 1] == '}';
    { /* the members: the output itself, or those of {a|b|c} */
        const char *q = set ? out + 1 : out, *e = set ? out + olen - 1 : out + olen;
        for (;;) {
            const char *bar = q;
            while (bar < e && (!set || *bar != '|')) {
                bar++;
            }
            if (nm == 16 || !plain_segment(q, (size_t)(bar - q))) {
                goto out; /* not plain segments: the output stays */
            }
            mem[nm] = (char *)malloc((size_t)(bar - q) + 1);
            if (mem[nm] == NULL) {
                st = AP_ERR_OOM;
                goto out;
            }
            memcpy(mem[nm], q, (size_t)(bar - q));
            mem[nm][bar - q] = '\0';
            nm++;
            if (bar >= e) {
                break;
            }
            q = bar + 1;
        }
    }
    pre = (char *)malloc((size_t)(out - rule) + 1);
    post = (char *)malloc(strlen(out + olen) + 1);
    if (pre == NULL || post == NULL) {
        st = AP_ERR_OOM;
        goto out;
    }
    strcpy(post, out + olen);
    memcpy(pre, rule, (size_t)(out - rule));
    pre[out - rule] = '\0';
    st = placed_scores(ctx, given, rule, rows, nr, &bpos, &bbest, &bties, &bfirst, &btied);
    obest = bbest;
    if (st != AP_OK || bbest.removed == 0) {
        goto out;
    }
    buf = (step *)malloc((n + 1) * sizeof(step));
    st = buf == NULL ? AP_ERR_OOM : ap_cascade_new("empty", &empty);
    cur = st == AP_OK ? rule_with(pre, mem, nm, set, post, nm, "") : NULL;
    if (st == AP_OK && cur == NULL) {
        st = AP_ERR_OOM;
    }
    for (m = 0; st == AP_OK && m < nm; m++) {
        char *win = NULL;
        size_t nwin = 0, wpos = 0, wfirst = 0;
        cscore wbest;
        /* a training set the current rule improves at its earliest tying
         * position, and its score there at each tying position */
        for (g = 0; st == AP_OK && g < nr; g++) {
            st = row_score(ctx, given, cur, empty, &rows[g], bfirst, buf, &gbase);
            if (st == AP_OK && gbase.removed > gbase.created) {
                break;
            }
        }
        free(gat);
        gat = (cscore *)malloc((bties ? bties : 1) * sizeof(cscore));
        if (st == AP_OK && gat == NULL) {
            st = AP_ERR_OOM;
        }
        for (bt = 0; st == AP_OK && g < nr && bt < bties; bt++) {
            st = row_score(ctx, given, cur, empty, &rows[g], btied[bt], buf, &gat[bt]);
        }
        for (v = 0; st == AP_OK && g < nr && v < inventory->n; v++) {
            const char *y = inventory->items[v];
            size_t vpos, vties, vfirst, x;
            cscore vrow, vbest;
            char *vr;
            int clash = 0;
            for (x = 0; x < nm && !clash; x++) {
                clash = strcmp(mem[x], y) == 0;
            }
            if (clash) {
                continue; /* the member itself, or another member's output */
            }
            vr = rule_with(pre, mem, nm, set, post, m, y);
            if (vr == NULL) {
                st = AP_ERR_OOM;
                break;
            }
            {
                int fits = 0; /* the variant does as well on the set at some tying position */
                for (bt = 0; st == AP_OK && bt < bties && !fits; bt++) {
                    st = row_score(ctx, given, vr, empty, &rows[g], btied[bt], buf, &vrow);
                    fits = st == AP_OK && gat[bt].removed > gat[bt].created && cscore_cmp(&vrow, &gat[bt]) <= 0;
                }
                if (!fits) {
                    free(vr);
                    continue;
                }
            }
            if (st == AP_OK) {
                st = placed_scores(ctx, given, vr, rows, nr, &vpos, &vbest, &vties, &vfirst, NULL);
                if (st == AP_OK && vbest.removed > 0 && cscore_cmp(&vbest, &bbest) <= 0) {
                    /* judged on the score alone: fitting fewer positions is a
                     * consequence of the output, not evidence for it */
                    int cmpw = nwin == 0 ? -1 : cscore_cmp(&vbest, &wbest);
                    if (cmpw < 0) { /* a new best */
                        free(win);
                        win = (char *)malloc(strlen(y) + 1);
                        if (win == NULL) {
                            st = AP_ERR_OOM;
                        } else {
                            strcpy(win, y);
                        }
                        nwin = 1;
                        wbest = vbest;
                        wpos = vpos;
                        wfirst = vfirst;
                    } else if (cmpw == 0) {
                        nwin++;
                    }
                }
            }
            free(vr);
        }
        if (st == AP_OK && nwin == 1) {
            free(mem[m]);
            mem[m] = win;
            win = NULL;
            free(cur);
            cur = rule_with(pre, mem, nm, set, post, nm, "");
            if (cur == NULL) {
                st = AP_ERR_OOM;
            }
            bbest = wbest;
            bpos = wpos;
            bfirst = wfirst;
            changed = 1;
            free(btied);
            btied = NULL;
            if (st == AP_OK) {
                st = placed_scores(ctx, given, cur, rows, nr, &bpos, &bbest, &bties, &bfirst, &btied);
            }
        }
        free(win);
    }
    if (st == AP_OK && changed && cscore_cmp(&bbest, &obest) == 0) {
        /* as well, not better: the data do not prefer the earlier output to
         * the end reading (both fit; a detour through a later law's input
         * differs only where an intervening law acts on it, which the score
         * would show). Reported as an alternative reading, not taken. */
        const char *kept = pool_dup(&ind->strings, cur);
        size_t p2, t2, f2;
        cscore b2;
        if (kept == NULL) {
            st = AP_ERR_OOM;
        } else {
            c->alt_rule = kept;
            st = placed_scores(ctx, given, kept, rows, nr, &p2, &b2, &t2, &f2, &c->alt_tied);
            c->alt_ntied = st == AP_OK ? t2 : 0;
        }
    } else if (st == AP_OK && changed) {
        ap_cascade *cc = NULL;
        const char *kept = pool_dup(&ind->strings, cur);
        if (kept == NULL) {
            st = AP_ERR_OOM;
        } else {
            c->end_rule = c->pub.rule;
            c->pub.rule = kept;
            c->pnet = (long long)bbest.removed - (long long)bbest.created;
            c->pcreated = bbest.created;
            st = candidate_cascade(ctx, kept, "candidate", &cc);
            if (st == AP_OK) { /* after the last law, as for every candidate */
                score_free(&c->train);
                st = score_law(ctx, cc, rows, nr, &c->train);
            }
            ap_cascade_free(cc);
        }
    }
out:
    free(btied);
    free(gat);
    for (m = 0; m < nm; m++) {
        free(mem[m]);
    }
    free(pre);
    free(post);
    free(cur);
    free(buf);
    ap_cascade_free(empty);
    return st;
}

/* ---- merged laws (I2) ----------------------------------------------------- */

/* the label change x > y: labels lost and gained; *ok is 0 when either has no
 * features, either is a class, or the two carry the same labels */
static ap_status label_change(ap_context *ctx, const char *x, const char *y, ap_labels *lost, ap_labels *gained,
                              int *ok)
{
    ap_seg sx, sy;
    const ap_segment *ex, *ey;
    size_t j;
    ap_status st;
    *ok = 0;
    if (strchr(x, '|') != NULL || strchr(y, '|') != NULL) {
        return AP_OK;
    }
    if ((st = ap_intern(ctx, x, &sx)) != AP_OK || (st = ap_intern(ctx, y, &sy)) != AP_OK) {
        return st == AP_ERR_OOM ? st : AP_OK;
    }
    ex = api_seg(ctx, sx);
    ey = api_seg(ctx, sy);
    if (ex->partial || ey->partial || api_labels_empty(&ex->labels) || api_labels_empty(&ey->labels)) {
        return AP_OK;
    }
    for (j = 0; j < AP_LABEL_WORDS; j++) {
        lost->w[j] = ex->labels.w[j] & ~ey->labels.w[j];
        gained->w[j] = ey->labels.w[j] & ~ex->labels.w[j];
    }
    *ok = !api_labels_empty(lost) || !api_labels_empty(gained);
    return AP_OK;
}

/* "+g1,+g2" (gained), then ",-l1" (lost) when with_lost; NULL when a label is
 * not writable; malloc'd */
static char *modifier_text(const ap_context *ctx, const ap_labels *lost, const ap_labels *gained, int with_lost)
{
    size_t len = 3, id, n = 0;
    char *t, *w;
    for (id = 0; id < ctx->label_count; id++) {
        if (api_labels_has(gained, (uint32_t)id) || (with_lost && api_labels_has(lost, (uint32_t)id))) {
            const char *name = ctx->label_names[id];
            if (name[0] == '-' || !(id < ctx->vocabulary_count || api_prosody_name(name))) {
                return NULL;
            }
            len += strlen(name) + 2;
        }
    }
    t = (char *)malloc(len);
    if (t == NULL) {
        return NULL;
    }
    w = t;
    *w = '\0';
    for (id = 0; id < ctx->label_count; id++) {
        if (api_labels_has(gained, (uint32_t)id)) {
            w += sprintf(w, "%s+%s", n++ ? "," : "", ctx->label_names[id]);
        }
    }
    for (id = 0; with_lost && id < ctx->label_count; id++) {
        if (api_labels_has(lost, (uint32_t)id)) {
            w += sprintf(w, "%s-%s", n++ ? "," : "", ctx->label_names[id]);
        }
    }
    if (n == 0) {
        free(t);
        return NULL;
    }
    return t;
}

/* whether the law, applied alone, turns each member's x into its y */
static ap_status law_maps(ap_context *ctx, const char *rule, const ipattern *pats, const size_t *members, size_t n,
                          int *ok)
{
    ap_cascade *cc = NULL;
    size_t i;
    ap_status st = candidate_cascade(ctx, rule, "merged", &cc);
    *ok = 0;
    if (st != AP_OK) {
        return st == AP_ERR_OOM ? st : AP_OK;
    }
    *ok = 1;
    for (i = 0; i < n && *ok; i++) {
        ap_seg in[4];
        size_t len = 0, outlen = 0, stages;
        const ap_seg *outf;
        const char *g;
        ap_derivation *d = NULL;
        st = ap_parse_sequence(ctx, pats[members[i]].derived, in, 4, &len, NULL);
        if (st == AP_OK) {
            st = ap_cascade_derive(ctx, cc, in, len, &d);
        }
        if (st == AP_OK && (stages = ap_derivation_stage_count(d)) > 0) {
            st = ap_derivation_stage(d, stages - 1, &outf, &outlen);
            if (strcmp(pats[members[i]].attested, "-") == 0) { /* a deletion: nothing is left */
                *ok = st == AP_OK && outlen == 0;
            } else {
                char buf[256];
                size_t q, w = 0;
                *ok = st == AP_OK && outlen >= 1;
                for (q = 0; *ok && q < outlen; q++) { /* the output, as the pattern writes it */
                    size_t gl;
                    *ok = ap_seg_grapheme(ctx, outf[q], &g) == AP_OK && w + (gl = strlen(g)) + 2 < sizeof(buf);
                    if (*ok) {
                        if (w > 0) {
                            buf[w++] = ' ';
                        }
                        memcpy(buf + w, g, gl);
                        w += gl;
                        buf[w] = '\0';
                    }
                }
                *ok = *ok && strcmp(buf, pats[members[i]].attested) == 0;
            }
        } else {
            *ok = 0;
        }
        ap_derivation_free(d);
        if (st == AP_ERR_OOM) {
            break;
        }
        st = AP_OK;
    }
    ap_cascade_free(cc);
    return st;
}

static const ipattern *g_sort_pats; /* qsort has no context argument in C99 */

static int cmp_member_derived(const void *a, const void *b)
{
    const ipattern *p = &g_sort_pats[*(const size_t *)a], *q = &g_sort_pats[*(const size_t *)b];
    int c = strcmp(p->derived, q->derived);
    return c ? c : strcmp(p->attested, q->attested);
}

/* "a|b|c" of the members' derived or attested texts, pooled */
static const char *joined(pool *p, const ipattern *pats, const size_t *members, size_t n, int attested)
{
    size_t len = 1, i;
    char *t, *w;
    const char *out;
    for (i = 0; i < n; i++) {
        len += strlen(attested ? pats[members[i]].attested : pats[members[i]].derived) + 1;
    }
    t = (char *)malloc(len);
    if (t == NULL) {
        return NULL;
    }
    w = t;
    for (i = 0; i < n; i++) {
        w += sprintf(w, "%s%s", i ? "|" : "", attested ? pats[members[i]].attested : pats[members[i]].derived);
    }
    out = pool_dup(p, t);
    free(t);
    return out;
}

/* Try one group of member patterns (sorted here): its focus the members'
 * minimal bundle (or fixed_ante, when given), then each output in posts until
 * the law X > post maps every member; append it as a merged pattern if one
 * does, and say so in *added (may be NULL). */
static ap_status try_group(ap_context *ctx, ap_induction *ind, bcache *bc, size_t *mem, size_t nm,
                           const char *fixed_ante, const char *const *posts, size_t nposts, int *added)
{
    strvec xs = {0};
    bundle_base b;
    int keep[BUNDLE_MAX], ok = 0, valid, mapped = 0;
    const char *ante = NULL, *post = NULL;
    size_t gen, a, k, w;
    ap_status st = AP_OK;
    ipattern *g, *np;
    size_t *owned, total = 0;

    if (added != NULL) {
        *added = 0;
    }
    if (nm < 2) {
        return AP_OK;
    }
    g_sort_pats = ind->patterns;
    qsort(mem, nm, sizeof(size_t), cmp_member_derived);
    if (fixed_ante != NULL) {
        ok = (ante = pool_dup(&ind->strings, fixed_ante)) != NULL;
        if (!ok) {
            return AP_ERR_OOM;
        }
    }
    for (a = 0; fixed_ante == NULL && a < nm; a++) {
        if (!sv_push(&xs, ind->patterns[mem[a]].derived)) {
            st = AP_ERR_OOM;
        }
    }
    if (st == AP_OK && fixed_ante == NULL) {
        st = bundle_shared(ctx, &xs, bc->has_stress, &b, &ok);
    }
    sv_free(&xs);
    if (st == AP_OK && ok && fixed_ante == NULL) {
        st = bundle_minimal(ctx, &ind->strings, bc, &b, keep, &ante, &gen, &valid);
        ok = valid;
    }
    for (w = 0; st == AP_OK && ok && w < nposts && !mapped; w++) {
        char *rule;
        if (posts[w] == NULL) {
            continue;
        }
        rule = (char *)malloc(strlen(ante) + strlen(posts[w]) + 4);
        if (rule == NULL) {
            return AP_ERR_OOM;
        }
        sprintf(rule, "%s > %s", ante, posts[w]);
        st = law_maps(ctx, rule, ind->patterns, mem, nm, &mapped);
        free(rule);
        if (st == AP_OK && mapped && (post = pool_dup(&ind->strings, posts[w])) == NULL) {
            st = AP_ERR_OOM;
        }
    }
    if (st != AP_OK || !ok || !mapped) {
        return st;
    }
    owned = (size_t *)malloc(nm * sizeof(size_t));
    g = (ipattern *)realloc(ind->patterns, (ind->npatterns + 1) * sizeof(ipattern));
    if (g == NULL || owned == NULL) {
        free(owned);
        return AP_ERR_OOM;
    }
    memcpy(owned, mem, nm * sizeof(size_t));
    if (added != NULL) {
        *added = 1;
    }
    ind->patterns = g;
    np = &ind->patterns[ind->npatterns];
    memset(np, 0, sizeof(*np));
    ind->npatterns++;
    np->merged = 1;
    np->ante = ante;
    np->post = post;
    np->members = owned;
    np->nmembers = nm;
    np->derived = joined(&ind->strings, ind->patterns, owned, nm, 0);
    np->attested = joined(&ind->strings, ind->patterns, owned, nm, 1);
    for (a = 0; a < nm; a++) {
        total += ind->patterns[owned[a]].nocc;
    }
    np->occ = (occurrence *)malloc((total ? total : 1) * sizeof(occurrence));
    if (np->derived == NULL || np->attested == NULL || np->occ == NULL) {
        return AP_ERR_OOM;
    }
    for (a = 0; a < nm; a++) {
        const ipattern *m = &ind->patterns[owned[a]];
        memcpy(np->occ + np->nocc, m->occ, m->nocc * sizeof(occurrence));
        np->nocc += m->nocc;
        for (k = 0; k < m->support.n; k++) {
            if (!sv_push(&np->support, m->support.items[k])) {
                return AP_ERR_OOM;
            }
        }
    }
    if (np->support.n > 1) { /* the union, sorted */
        qsort((void *)np->support.items, np->support.n, sizeof(char *), cmp_str);
        for (a = 1, k = 1; a < np->support.n; a++) {
            if (strcmp(np->support.items[a], np->support.items[k - 1]) != 0) {
                np->support.items[k++] = np->support.items[a];
            }
        }
        np->support.n = k;
    }
    return AP_OK;
}

/* 1 consonant, 2 vowel, 0 neither (the C or V class labels) */
static int cv_of(ap_context *ctx, const char *g)
{
    ap_seg s;
    const ap_segment *e;
    if (strchr(g, '|') != NULL || ap_intern(ctx, g, &s) != AP_OK) {
        return 0;
    }
    e = api_seg(ctx, s);
    if (e->partial) {
        return 0;
    }
    if (ctx->lab_consonant >= 0 && api_labels_has(&e->labels, (uint32_t)ctx->lab_consonant)) {
        return 1;
    }
    if (ctx->lab_vowel >= 0 && api_labels_has(&e->labels, (uint32_t)ctx->lab_vowel)) {
        return 2;
    }
    return 0;
}

/* "a b" into "a" and "b"; 0 unless two segments */
static int split2(const char *s, char *a, char *b, size_t cap)
{
    const char *sp = strchr(s, ' ');
    size_t la;
    if (sp == NULL || strchr(sp + 1, ' ') != NULL || (la = (size_t)(sp - s)) >= cap || strlen(sp + 1) >= cap) {
        return 0;
    }
    memcpy(a, s, la);
    a[la] = '\0';
    strcpy(b, sp + 1);
    return 1;
}

/* the minimal bundle of the members' segments at one position of a
 * two-segment run; *text NULL when there is none */
static ap_status position_bundle(ap_context *ctx, ap_induction *ind, bcache *bc, const size_t *mem, size_t nm,
                                 int which, const char **text)
{
    strvec xs = {0};
    bundle_base b;
    int keep[BUNDLE_MAX], ok = 0, valid = 0;
    size_t a, gen;
    ap_status st = AP_OK;
    *text = NULL;
    for (a = 0; st == AP_OK && a < nm; a++) {
        char x1[64], x2[64];
        const char *seg;
        if (!split2(ind->patterns[mem[a]].derived, x1, x2, sizeof(x1))) {
            sv_free(&xs);
            return AP_OK;
        }
        size_t q;
        int seen = 0;
        for (q = 0; q < xs.n; q++) { /* distinct segments only */
            seen |= strcmp(xs.items[q], which ? x2 : x1) == 0;
        }
        if (seen) {
            continue;
        }
        seg = pool_dup(&ind->strings, which ? x2 : x1);
        if (seg == NULL || !sv_push(&xs, seg)) {
            st = AP_ERR_OOM;
        }
    }
    if (st == AP_OK) {
        st = bundle_shared(ctx, &xs, bc->has_stress, &b, &ok);
    }
    if (st == AP_OK && ok) {
        if (xs.n == 1) {
            *text = xs.items[0]; /* one segment: itself, not a bundle */
        } else {
            st = bundle_minimal(ctx, &ind->strings, bc, &b, keep, text, &gen, &valid);
            if (st == AP_OK && !valid) {
                *text = NULL;
            }
        }
    }
    sv_free(&xs);
    return st;
}

/* Merged laws: correspondences grouped into one law over the members'
 * minimal bundle, proposed beside them. Three groupings:
 *   - the same label change (p:b, t:d, k:g): X[...] > @1[...] (INDUCTION-PLAN.md §4);
 *   - deletions of consonants, or of vowels: X[...] > :null:;
 *   - substitutions with one target, x's all consonants or all vowels: X[...] > y.
 * The last two go beyond the plan's text: they are the shapes of the
 * benchmark's merged laws (class deletions, neutralisations). A group is kept
 * only if its law, applied alone, maps every member. */
static ap_status merge_patterns(ap_context *ctx, ap_induction *ind, bcache *bc)
{
    size_t n0 = ind->npatterns, i, j, nm;
    ap_labels *lost, *gained;
    int *okc, *done, *cv, *stg;
    size_t *mem;
    unsigned *kind;
    ap_status st = AP_OK;
    if (n0 < 2) {
        return AP_OK;
    }
    lost = (ap_labels *)calloc(n0, sizeof(ap_labels));
    gained = (ap_labels *)calloc(n0, sizeof(ap_labels));
    okc = (int *)calloc(n0, sizeof(int));
    done = (int *)calloc(n0, sizeof(int));
    cv = (int *)calloc(n0, sizeof(int));
    kind = (unsigned *)calloc(n0, sizeof(unsigned));
    stg = (int *)calloc(n0, sizeof(int));
    mem = (size_t *)malloc(n0 * sizeof(size_t));
    if (lost == NULL || gained == NULL || okc == NULL || done == NULL || cv == NULL || kind == NULL || mem == NULL || stg == NULL) {
        st = AP_ERR_OOM;
        goto out;
    }
    for (i = 0; st == AP_OK && i < n0; i++) {
        const ipattern *pt = &ind->patterns[i];
        kind[i] = pattern_kind(pt->derived, pt->attested);
        stg[i] = pt->staged;
        if (kind[i] != AP_INDUCE_INSERTION) {
            cv[i] = cv_of(ctx, pt->derived);
        }
        if (kind[i] == AP_INDUCE_SUBSTITUTION) {
            st = label_change(ctx, pt->derived, pt->attested, &lost[i], &gained[i], &okc[i]);
        }
    }
    /* the same label change */
    for (i = 0; st == AP_OK && i < n0; i++) {
        char *posts[2];
        if (!okc[i] || done[i]) {
            continue;
        }
        for (j = i, nm = 0; j < n0; j++) {
            if (okc[j] && !done[j] && stg[j] == stg[i] && api_labels_equal(&lost[j], &lost[i])
                && api_labels_equal(&gained[j], &gained[i])) {
                mem[nm++] = j;
                done[j] = 1;
            }
        }
        if (nm < 2) {
            continue;
        }
        posts[0] = modifier_text(ctx, &lost[i], &gained[i], 0);
        posts[1] = modifier_text(ctx, &lost[i], &gained[i], 1);
        for (j = 0; j < 2; j++) { /* "+g" -> "@1[+g]" */
            if (posts[j] != NULL) {
                char *t = (char *)malloc(strlen(posts[j]) + 6);
                if (t != NULL) {
                    sprintf(t, "@1[%s]", posts[j]);
                }
                free(posts[j]);
                posts[j] = t;
            }
        }
        {
            const char *cp[2];
            cp[0] = posts[0];
            cp[1] = posts[1];
            st = try_group(ctx, ind, bc, mem, nm, NULL, cp, 2, NULL);
        }
        free(posts[0]);
        free(posts[1]);
    }
    /* deletions, consonants and vowels apart (and patterns read at an
     * earlier stage apart from the derived forms') */
    for (i = 1; st == AP_OK && i <= 4; i++) {
        const char *post = ":null:";
        for (j = 0, nm = 0; j < n0; j++) {
            if (kind[j] == AP_INDUCE_DELETION && cv[j] == (int)((i + 1) / 2) && stg[j] == (int)((i + 1) % 2)) {
                mem[nm++] = j;
            }
        }
        st = try_group(ctx, ind, bc, mem, nm, NULL, &post, 1, NULL);
    }
    /* one target */
    memset(done, 0, n0 * sizeof(int));
    for (i = 0; st == AP_OK && i < n0; i++) {
        const char *post;
        int c;
        if (kind[i] != AP_INDUCE_SUBSTITUTION || done[i] || cv[i] == 0 || strchr(ind->patterns[i].attested, '|')) {
            continue;
        }
        for (c = 1; st == AP_OK && c <= 2; c++) {
            for (j = i, nm = 0; j < n0; j++) {
                if (kind[j] == AP_INDUCE_SUBSTITUTION && cv[j] == c && stg[j] == stg[i]
                    && strcmp(ind->patterns[j].attested, ind->patterns[i].attested) == 0) {
                    mem[nm++] = j;
                    done[j] = 1;
                }
            }
            post = ind->patterns[i].attested;
            st = try_group(ctx, ind, bc, mem, nm, NULL, &post, 1, NULL);
        }
    }
    /* a shared core change with other features differing (Grimm's p:f, t:θ,
     * k:x all lose stop and gain fricative, but change place too): the
     * modifier of the core change if it maps every member, else a set law
     * {p|t|k} > {f|θ|x} over the members, in order */
    memset(done, 0, n0 * sizeof(int));
    for (i = 0; st == AP_OK && i < n0; i++) {
        ap_labels cl, cg;
        size_t a, b, w;
        int uniform = 1, added = 0;
        if (!okc[i] || done[i] || cv[i] == 0) {
            continue;
        }
        cl = lost[i];
        cg = gained[i];
        mem[0] = i;
        nm = 1;
        for (j = i + 1; j < n0; j++) {
            ap_labels nl, ng;
            int clash = 0;
            if (!okc[j] || done[j] || cv[j] != cv[i] || stg[j] != stg[i]) {
                continue;
            }
            for (w = 0; w < AP_LABEL_WORDS; w++) {
                nl.w[w] = cl.w[w] & lost[j].w[w];
                ng.w[w] = cg.w[w] & gained[j].w[w];
            }
            if (api_labels_empty(&nl) || api_labels_empty(&ng)) {
                continue;
            }
            for (a = 0; a < nm && !clash; a++) { /* one output per input, one input per output */
                clash = strcmp(ind->patterns[mem[a]].derived, ind->patterns[j].derived) == 0
                    || strcmp(ind->patterns[mem[a]].attested, ind->patterns[j].attested) == 0;
            }
            if (clash) {
                continue;
            }
            uniform &= api_labels_equal(&lost[j], &lost[i]) && api_labels_equal(&gained[j], &gained[i]);
            cl = nl;
            cg = ng;
            mem[nm++] = j;
        }
        if (nm < 2 || uniform) {
            continue; /* the same change throughout was merged above */
        }
        for (a = 0; a < nm; a++) {
            done[mem[a]] = 1;
        }
        {
            char *m0 = modifier_text(ctx, &cl, &cg, 0), *m1 = modifier_text(ctx, &cl, &cg, 1);
            char *p0 = NULL, *p1 = NULL;
            const char *cp[2];
            if (m0 != NULL && (p0 = (char *)malloc(strlen(m0) + 6)) != NULL) {
                sprintf(p0, "@1[%s]", m0);
            }
            if (m1 != NULL && (p1 = (char *)malloc(strlen(m1) + 6)) != NULL) {
                sprintf(p1, "@1[%s]", m1);
            }
            cp[0] = p0;
            cp[1] = p1;
            st = try_group(ctx, ind, bc, mem, nm, NULL, cp, 2, &added);
            free(m0);
            free(m1);
            free(p0);
            free(p1);
        }
        if (st == AP_OK && !added) {
            size_t lx = 3, ly = 3;
            char *sx, *sy;
            const char *cp[1];
            g_sort_pats = ind->patterns;
            qsort(mem, nm, sizeof(size_t), cmp_member_derived);
            for (a = 0; a < nm; a++) {
                lx += strlen(ind->patterns[mem[a]].derived) + 1;
                ly += strlen(ind->patterns[mem[a]].attested) + 1;
            }
            sx = (char *)malloc(lx);
            sy = (char *)malloc(ly);
            if (sx == NULL || sy == NULL) {
                free(sx);
                free(sy);
                st = AP_ERR_OOM;
                break;
            }
            strcpy(sx, "{");
            strcpy(sy, "{");
            for (b = 0; b < nm; b++) {
                if (b > 0) {
                    strcat(sx, "|");
                    strcat(sy, "|");
                }
                strcat(sx, ind->patterns[mem[b]].derived);
                strcat(sy, ind->patterns[mem[b]].attested);
            }
            strcat(sx, "}");
            strcat(sy, "}");
            cp[0] = sy;
            st = try_group(ctx, ind, bc, mem, nm, sx, cp, 1, NULL);
            free(sx);
            free(sy);
        }
    }
    /* I3 runs: metatheses of segments of the same kinds (C V, V r) as one
     * law, each position's minimal bundle, X Y > @2 @1 */
    if (ind->multi) {
        int c1, c2;
        for (c1 = 1; st == AP_OK && c1 <= 2; c1++) {
            for (c2 = 1; st == AP_OK && c2 <= 2; c2++) {
                const char *b1 = NULL, *b2 = NULL;
                const char *post = "@2 @1";
                for (j = 0, nm = 0; j < n0; j++) {
                    const ipattern *pt = &ind->patterns[j];
                    char x1[64], x2[64];
                    if (kind[j] != AP_INDUCE_MULTI || strcmp(swap_post(pt->derived, pt->attested), "@2 @1") != 0
                        || !split2(pt->derived, x1, x2, sizeof(x1))) {
                        continue;
                    }
                    if (cv_of(ctx, x1) == c1 && cv_of(ctx, x2) == c2) {
                        mem[nm++] = j;
                    }
                }
                if (nm < 2) {
                    continue;
                }
                st = position_bundle(ctx, ind, bc, mem, nm, 0, &b1);
                if (st == AP_OK) {
                    st = position_bundle(ctx, ind, bc, mem, nm, 1, &b2);
                }
                if (st == AP_OK && b1 != NULL && b2 != NULL) {
                    char *ante = (char *)malloc(strlen(b1) + strlen(b2) + 2);
                    if (ante == NULL) {
                        st = AP_ERR_OOM;
                        break;
                    }
                    sprintf(ante, "%s %s", b1, b2);
                    st = try_group(ctx, ind, bc, mem, nm, ante, &post, 1, NULL);
                    free(ante);
                }
            }
        }
    }
out:
    free(lost);
    free(gained);
    free(okc);
    free(done);
    free(cv);
    free(kind);
    free(stg);
    free(mem);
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
    raw_occ *occ = NULL, *hocc = NULL, *snb = NULL; /* snb: neighbours at earlier stages (I4) */
    size_t nsnb = 0, capsnb = 0;
    size_t nhocc = 0, caphocc = 0;
    bcache bc = {0};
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
        || (o.kinds & ~(AP_INDUCE_SUBSTITUTION | AP_INDUCE_DELETION | AP_INDUCE_INSERTION | AP_INDUCE_MERGED
                        | AP_INDUCE_MULTI)) != 0
        || o.environments == 0 || (o.environments & ~(AP_INDUCE_ENV_CLASSES | AP_INDUCE_ENV_BUNDLES)) != 0
        || (o.place != 0 && o.place != 1) || (o.reorder_top > 0 && !o.place) || o.max_reorder < 1
        || o.max_reorder > 10) {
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
                   &ind->train_regular, (o.kinds & AP_INDUCE_MULTI) != 0, o.place);
    ind->multi = (o.kinds & AP_INDUCE_MULTI) != 0;
    if (st == AP_OK && o.place) {
        st = stage_neighbours(ctx, &ind->strings, train_rows, ind->train.n, ap_cascade_count(cascade), &snb, &nsnb,
                              &capsnb);
        if (st == AP_OK && nsnb) {
            qsort(snb, nsnb, sizeof(raw_occ), cmp_staged); /* by x, y, stage */
        }
    }
    if (st == AP_OK) {
        int merged = (o.kinds & AP_INDUCE_MERGED) != 0;
        st = make_rows(ctx, cascade, t, &ind->held, &ind->strings, &test_rows, merged ? &hocc : NULL,
                       merged ? &nhocc : NULL, merged ? &caphocc : &dummy, &ind->held_regular, 0, o.place);
    }
    if (st != AP_OK) {
        goto done;
    }

    /* bundles may say V[-stress] only where the forms carry stress */
    if ((o.environments & AP_INDUCE_ENV_BUNDLES) && ctx->cat_stress >= 0) {
        for (i = 0; i < ntrain_rows && !bc.has_stress; i++) {
            for (k = 0; k < train_rows[i].out_len && !bc.has_stress; k++) {
                bc.has_stress = train_rows[i].out_ids[k] != AP_SEG_BOUNDARY
                    && api_labels_has(&api_seg(ctx, train_rows[i].out_ids[k])->labels, ctx->lab_stress);
            }
        }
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
    if (nsnb) {
        st = stage_patterns(ind, snb, nsnb, o.kinds);
        if (st != AP_OK) {
            goto done;
        }
    }
    if (ind->npatterns) {
        qsort(ind->patterns, ind->npatterns, sizeof(ipattern), cmp_pattern);
    }
    if (o.kinds & AP_INDUCE_MERGED) {
        /* each pattern's held-out sets, for the merged laws' per-member gains */
        for (i = 0; i < nhocc; i++) {
            for (k = 0; k < ind->npatterns; k++) {
                ipattern *pt = &ind->patterns[k];
                if (strcmp(pt->derived, hocc[i].x) == 0 && strcmp(pt->attested, hocc[i].y) == 0) {
                    if ((pt->held.n == 0 || strcmp(pt->held.items[pt->held.n - 1], hocc[i].set) != 0)
                        && !sv_push(&pt->held, hocc[i].set)) {
                        st = AP_ERR_OOM;
                        goto done;
                    }
                    break;
                }
            }
        }
        st = merge_patterns(ctx, ind, &bc);
        if (st != AP_OK) {
            goto done;
        }
    }

    for (k = 0; k < ind->npatterns; k++) {
        ipattern *pt = &ind->patterns[k];
        option *lefts = NULL, *rights = NULL, **envl = NULL, **envr = NULL;
        size_t *envnl = NULL, *envnr = NULL, nenv = 0, es;
        size_t ppos = 0;
        cscore pbest;
        int s_ok = 0;
        strvec tried = {0};
        size_t nl = 0, nr = 0, a, b, nsc = 0, capsc = 0, tied = 0;
        unsigned kind;
        scored *sc = NULL;
        strvec obs = {0};
        char *id;
        if (pt->support.n < o.min_support) {
            continue;
        }
        kind = pt->merged ? AP_INDUCE_MERGED : pattern_kind(pt->derived, pt->attested);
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
            st = spec_options(ctx, &ind->strings, &bc, o.environments, obs.items, obs.n, classes, &lefts, &nl);
        }
        obs.n = 0;
        for (a = 0; st == AP_OK && a < pt->nocc; a++) {
            if (!sv_push(&obs, pt->occ[a].right)) {
                st = AP_ERR_OOM;
            }
        }
        if (st == AP_OK) {
            st = spec_options(ctx, &ind->strings, &bc, o.environments, obs.items, obs.n, classes, &rights, &nr);
        }
        sv_free(&obs);
        /* I4: slot options from the neighbours at each earlier stage where
         * they differ from the derived form's, for one-segment laws */
        nenv = 1;
        envl = (option **)malloc(sizeof(option *));
        envr = (option **)malloc(sizeof(option *));
        envnl = (size_t *)malloc(sizeof(size_t));
        envnr = (size_t *)malloc(sizeof(size_t));
        if (st == AP_OK && (envl == NULL || envr == NULL || envnl == NULL || envnr == NULL)) {
            st = AP_ERR_OOM;
        }
        if (st == AP_OK) {
            envl[0] = lefts;
            envr[0] = rights;
            envnl[0] = nl;
            envnr[0] = nr;
        }
        if (st == AP_OK && nsnb && !pt->merged
            && (kind == AP_INDUCE_SUBSTITUTION || kind == AP_INDUCE_DELETION || kind == AP_INDUCE_INSERTION)) {
            size_t lo = 0, hi;
            while (lo < nsnb && (strcmp(snb[lo].x, pt->derived) != 0 || strcmp(snb[lo].y, pt->attested) != 0)) {
                lo++;
            }
            for (; st == AP_OK && lo < nsnb && strcmp(snb[lo].x, pt->derived) == 0
                   && strcmp(snb[lo].y, pt->attested) == 0; lo = hi) {
                strvec ol = {0}, orr = {0};
                option *el = NULL, *er = NULL;
                size_t enl = 0, enr = 0, e;
                int fresh = 0;
                for (hi = lo; hi < nsnb && snb[hi].stage == snb[lo].stage && strcmp(snb[hi].x, pt->derived) == 0
                              && strcmp(snb[hi].y, pt->attested) == 0; hi++) {
                    if (!sv_push(&ol, snb[hi].left) || !sv_push(&orr, snb[hi].right)) {
                        st = AP_ERR_OOM;
                    }
                }
                /* a stage whose neighbours all occur among the derived form's adds nothing */
                for (e = 0; st == AP_OK && e < ol.n && !fresh; e++) {
                    size_t f;
                    int seen_l = 0, seen_r = 0;
                    for (f = 0; f < pt->nocc; f++) {
                        seen_l |= strcmp(pt->occ[f].left, ol.items[e]) == 0;
                        seen_r |= strcmp(pt->occ[f].right, orr.items[e]) == 0;
                    }
                    fresh = !seen_l || !seen_r;
                }
                if (st == AP_OK && fresh) {
                    st = spec_options(ctx, &ind->strings, &bc, o.environments, ol.items, ol.n, classes, &el, &enl);
                    if (st == AP_OK) {
                        st = spec_options(ctx, &ind->strings, &bc, o.environments, orr.items, orr.n, classes, &er,
                                          &enr);
                    }
                    if (st == AP_OK) {
                        option **g1 = (option **)realloc(envl, (nenv + 1) * sizeof(option *));
                        option **g2 = g1 == NULL ? NULL : (option **)realloc(envr, (nenv + 1) * sizeof(option *));
                        size_t *g3 = g2 == NULL ? NULL : (size_t *)realloc(envnl, (nenv + 1) * sizeof(size_t));
                        size_t *g4 = g3 == NULL ? NULL : (size_t *)realloc(envnr, (nenv + 1) * sizeof(size_t));
                        if (g1 != NULL) {
                            envl = g1;
                        }
                        if (g2 != NULL) {
                            envr = g2;
                        }
                        if (g3 != NULL) {
                            envnl = g3;
                        }
                        if (g4 == NULL) {
                            st = AP_ERR_OOM;
                        } else {
                            envnr = g4;
                            envl[nenv] = el;
                            envr[nenv] = er;
                            envnl[nenv] = enl;
                            envnr[nenv] = enr;
                            nenv++;
                            el = er = NULL;
                        }
                    }
                }
                free(el);
                free(er);
                sv_free(&ol);
                sv_free(&orr);
            }
        }
        id = (char *)malloc(strlen(pt->derived) + strlen(pt->attested) + 16);
        if (st == AP_OK && id == NULL) {
            st = AP_ERR_OOM;
        }
        if (id != NULL) {
            sprintf(id, "induced:%s>%s", pt->derived, pt->attested);
        }
        for (es = 0; st == AP_OK && es < nenv; es++) {
            const option *cl = envl[es], *cr = envr[es];
            for (a = 0; st == AP_OK && a < envnl[es]; a++) {
                for (b = 0; st == AP_OK && b < envnr[es]; b++) {
                    ap_cascade *cc = NULL;
                    char *rule;
                    ap_status cs;
                    score s;
                    /* an insertion with both slots unconditioned would insert
                     * between any two segments; one conditioned slot suffices
                     * (a > w a inserts before every a, whatever precedes it) */
                    if (kind == AP_INDUCE_INSERTION && cl[a].text[0] == '\0' && cr[b].text[0] == '\0') {
                        continue;
                    }
                    rule = pt->merged ? rule_text(pt->ante, pt->post, cl[a].text, cr[b].text)
                                      : rule_text(pt->derived, swap_post(pt->derived, pt->attested), cl[a].text,
                                                  cr[b].text);
                    if (rule == NULL) {
                        st = AP_ERR_OOM;
                        break;
                    }
                    if (nenv > 1) { /* tried already, from the derived form's or an earlier stage's options */
                        size_t d2;
                        int dup = 0;
                        const char *kept;
                        for (d2 = 0; d2 < tried.n && !dup; d2++) {
                            dup = strcmp(tried.items[d2], rule) == 0;
                        }
                        if (dup) {
                            free(rule);
                            continue;
                        }
                        kept = pool_dup(&ind->strings, rule);
                        if (kept == NULL || !sv_push(&tried, kept)) {
                            free(rule);
                            st = AP_ERR_OOM;
                            break;
                        }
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
                    s_ok = st == AP_OK;
                    /* a law that removes no residue is dropped: after the last law,
                     * or, when placing, at its best position (a law whose
                     * environment a later law changed removes none at the end) */
                    if (st == AP_OK && o.place) {
                        st = best_place(ctx, cascade, rule, train_rows, ntrain_rows, &ppos, &pbest);
                    }
                    if (st != AP_OK || (o.place ? pbest.removed == 0 : s.removed == 0)) {
                        if (s_ok) {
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
                    sc[nsc].left = cl[a].text;
                    sc[nsc].right = cr[b].text;
                    sc[nsc].generality = cl[a].generality * cr[b].generality;
                    sc[nsc].sc = s;
                    sc[nsc].pnet = net(&s);
                    sc[nsc].pcreated = s.created;
                    nsc++;
                    if (o.place) {
                        sc[nsc - 1].pnet = (long long)pbest.removed - (long long)pbest.created;
                        sc[nsc - 1].pcreated = pbest.created;
                    }
                }
            }
        }
        if (st == AP_OK && nsc) {
            qsort(sc, nsc, sizeof(scored), o.place ? cmp_scored_placed : cmp_scored);
            for (a = 0; a < nsc; a++) {
                if (sc[a].pnet == sc[0].pnet && sc[a].pcreated == sc[0].pcreated) {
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
            c->kind = kind;
            c->support = pt->support;
            c->has_placed = o.place;
            c->pnet = sc[a].pnet;
            c->pcreated = sc[a].pcreated;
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
        sv_free(&tried);
        for (es = 1; es < nenv; es++) {
            free(envl[es]);
            free(envr[es]);
        }
        free(envl);
        free(envr);
        free(envnl);
        free(envnr);
        free(lefts);
        free(rights);
        free(id);
        if (st != AP_OK) {
            goto done;
        }
    }
    if (o.place && ind->ncands) { /* I4: the output read at an earlier stage */
        strvec inv = {0};
        for (i = 0; st == AP_OK && i < ntrain_rows; i++) {
            const row *r = &train_rows[i];
            size_t sk2, e2;
            for (sk2 = 0; st == AP_OK && r->stage != NULL && sk2 <= r->nstage; sk2++) {
                const ap_seg *f2 = sk2 < r->nstage ? r->stage[sk2] : r->att_ids;
                size_t fl2 = sk2 < r->nstage ? r->stage_len[sk2] : r->att_len;
                for (e2 = 0; st == AP_OK && f2 != NULL && e2 < fl2; e2++) {
                    const char *t2 = NULL;
                    size_t q2;
                    int seen2 = 0;
                    if (f2[e2] == AP_SEG_BOUNDARY || f2[e2] == AP_SEG_GAP) {
                        continue;
                    }
                    st = seg_text(ctx, &ind->strings, f2[e2], &t2);
                    for (q2 = 0; st == AP_OK && q2 < inv.n && !seen2; q2++) {
                        seen2 = strcmp(inv.items[q2], t2) == 0;
                    }
                    if (st == AP_OK && !seen2 && !sv_push(&inv, t2)) {
                        st = AP_ERR_OOM;
                    }
                }
            }
        }
        /* and the segments the cascade's laws name: those the later laws can
         * turn into an output, though no training form shows them */
        for (i = 0; st == AP_OK && i < ap_cascade_count(cascade); i++) {
            const char *lr = NULL, *lid, *lsrc, *lloc, *lnote, *q3;
            if (ap_cascade_law(cascade, i, &lr, &lid, &lsrc, &lloc, &lnote) != AP_OK || lr == NULL) {
                continue;
            }
            for (q3 = lr; st == AP_OK && *q3;) {
                const char *e3 = q3;
                size_t l3, q4;
                int plain3 = 1, upper3 = 1, seen3 = 0;
                while (*e3 && strchr(" {}|;>/_()", *e3) == NULL) {
                    e3++;
                }
                l3 = (size_t)(e3 - q3);
                while (l3 && strchr("+*?", q3[l3 - 1]) != NULL) {
                    l3--;
                }
                for (q4 = 0; q4 < l3; q4++) {
                    plain3 &= strchr("[]@#:!~0123456789", q3[q4]) == NULL;
                    upper3 &= q3[q4] >= 'A' && q3[q4] <= 'Z';
                }
                if (l3 && plain3 && !upper3) {
                    char *tok = (char *)malloc(l3 + 1);
                    const char *kept3;
                    if (tok == NULL) {
                        st = AP_ERR_OOM;
                        break;
                    }
                    memcpy(tok, q3, l3);
                    tok[l3] = '\0';
                    for (q4 = 0; q4 < inv.n && !seen3; q4++) {
                        seen3 = strcmp(inv.items[q4], tok) == 0;
                    }
                    kept3 = seen3 ? NULL : pool_dup(&ind->strings, tok);
                    if (!seen3 && (kept3 == NULL || !sv_push(&inv, kept3))) {
                        st = AP_ERR_OOM;
                    }
                    free(tok);
                }
                q3 = *e3 ? e3 + 1 : e3;
            }
        }
        if (inv.n) {
            qsort((void *)inv.items, inv.n, sizeof(char *), cmp_str);
        }
        for (i = 0; st == AP_OK && i < ind->ncands; i++) {
            st = earlier_output(ctx, cascade, ind, &ind->cands[i], train_rows, ntrain_rows, &inv);
            if (st == AP_OK && ind->cands[i].end_rule != NULL && ntest_rows) {
                ap_cascade *cc = NULL;
                score_free(&ind->cands[i].held);
                st = candidate_cascade(ctx, ind->cands[i].pub.rule, "candidate", &cc);
                if (st == AP_OK) {
                    st = score_law(ctx, cc, test_rows, ntest_rows, &ind->cands[i].held);
                }
                ap_cascade_free(cc);
            }
        }
        sv_free(&inv);
        if (st != AP_OK) {
            goto done;
        }
    }
    if (ind->ncands) {
        qsort(ind->cands, ind->ncands, sizeof(cand), cmp_cand);
    }
    for (i = 0; i < ind->ncands; i++) {
        cand *c = &ind->cands[i];
        const ipattern *pt = &ind->patterns[c->pub.pattern];
        if (pt->merged) {
            c->mem = (member_gain *)calloc(pt->nmembers, sizeof(member_gain));
            if (c->mem == NULL) {
                st = AP_ERR_OOM;
                goto done;
            }
            c->nmem = pt->nmembers;
            for (j = 0; j < pt->nmembers; j++) {
                const ipattern *m = &ind->patterns[pt->members[j]];
                c->mem[j].derived = m->derived;
                c->mem[j].attested = m->attested;
                for (k = 0; k < c->train.gained.n; k++) {
                    c->mem[j].train_gained += index_of(m->support.items, m->support.n, c->train.gained.items[k])
                                              != (size_t)-1;
                }
                for (k = 0; k < c->held.gained.n; k++) {
                    c->mem[j].held_gained += index_of(m->held.items, m->held.n, c->held.gained.items[k])
                                             != (size_t)-1;
                }
            }
        }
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
    if (o.place) { /* I4 */
        ap_cascade *empty = NULL;
        st = ap_cascade_new("empty", &empty);
        for (i = 0; st == AP_OK && i < ind->ncands; i++) {
            st = place_candidate(ctx, cascade, empty, &ind->cands[i], train_rows, ntrain_rows, test_rows, ntest_rows,
                                 i < o.reorder_top, o.max_reorder);
            if (st == AP_OK && ind->cands[i].pl != NULL && ind->cands[i].pl->tied != NULL) {
                st = placed_gained(ctx, cascade, empty, ind->cands[i].pub.rule, train_rows, ntrain_rows,
                                   ind->cands[i].pl->pub.position, &ind->cands[i].pgained);
            }
            if (st == AP_OK && ind->cands[i].pl != NULL) {
                ind->cands[i].pl->pub.end_rule = ind->cands[i].end_rule;
                ind->cands[i].pl->pub.alt_rule = ind->cands[i].alt_rule;
                ind->cands[i].pl->pub.alt_tied = ind->cands[i].alt_ntied;
            }
        }
        ap_cascade_free(empty);
        if (st != AP_OK) {
            goto done;
        }
    }
    st = find_rivals(ind);

done:
    bcache_free(&bc);
    rows_free(train_rows, ntrain_rows);
    rows_free(test_rows, ntest_rows);
    free(occ);
    free(hocc);
    free(snb);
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

unsigned ap_induction_candidate_kind(const ap_induction *ind, size_t index)
{
    return ind == NULL || index >= ind->ncands ? 0 : ind->cands[index].kind;
}

size_t ap_induction_candidate_member_count(const ap_induction *ind, size_t index)
{
    return ind == NULL || index >= ind->ncands ? 0 : ind->cands[index].nmem;
}

ap_status ap_induction_candidate_member(const ap_induction *ind, size_t index, size_t member, const char **derived,
                                        const char **attested, size_t *train_gained, size_t *held_out_gained)
{
    const member_gain *m;
    if (ind == NULL || index >= ind->ncands || member >= ind->cands[index].nmem || derived == NULL
        || attested == NULL || train_gained == NULL || held_out_gained == NULL) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    m = &ind->cands[index].mem[member];
    *derived = m->derived;
    *attested = m->attested;
    *train_gained = m->train_gained;
    *held_out_gained = m->held_gained;
    return AP_OK;
}

/* ---- I4 accessors ---------------------------------------------------------- */

ap_status ap_induction_candidate_placement(const ap_induction *ind, size_t index, ap_induce_placement *out)
{
    if (ind == NULL || out == NULL || index >= ind->ncands || ind->cands[index].pl == NULL
        || ind->cands[index].pl->tied == NULL) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *out = ind->cands[index].pl->pub;
    return AP_OK;
}

ap_status ap_induction_candidate_tied_position(const ap_induction *ind, size_t index, size_t tie, size_t *position)
{
    if (ind == NULL || position == NULL || index >= ind->ncands || ind->cands[index].pl == NULL
        || ind->cands[index].pl->tied == NULL || tie >= ind->cands[index].pl->pub.tied) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *position = ind->cands[index].pl->tied[tie];
    return AP_OK;
}

size_t ap_induction_candidate_rival_count(const ap_induction *ind, size_t index)
{
    return ind == NULL || index >= ind->ncands ? 0 : ind->cands[index].nrivals;
}

ap_status ap_induction_candidate_rival(const ap_induction *ind, size_t index, size_t rival, size_t *other)
{
    if (ind == NULL || other == NULL || index >= ind->ncands || rival >= ind->cands[index].nrivals) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *other = ind->cands[index].rivals[rival];
    return AP_OK;
}

ap_status ap_induction_candidate_alt_tied_position(const ap_induction *ind, size_t index, size_t tie,
                                                  size_t *position)
{
    if (ind == NULL || position == NULL || index >= ind->ncands || ind->cands[index].alt_tied == NULL
        || tie >= ind->cands[index].alt_ntied) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *position = ind->cands[index].alt_tied[tie];
    return AP_OK;
}

ap_status ap_induction_candidate_reordering(const ap_induction *ind, size_t index, ap_induce_reordering *out)
{
    if (ind == NULL || out == NULL || index >= ind->ncands || ind->cands[index].pl == NULL
        || !ind->cands[index].pl->reordered) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *out = ind->cands[index].pl->ro;
    return AP_OK;
}

ap_status ap_induction_candidate_reorder_law(const ap_induction *ind, size_t index, size_t slot, size_t *law)
{
    if (ind == NULL || law == NULL || index >= ind->ncands || ind->cands[index].pl == NULL
        || ind->cands[index].pl->order == NULL || slot >= ind->cands[index].pl->norder) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *law = ind->cands[index].pl->order[slot];
    return AP_OK;
}
