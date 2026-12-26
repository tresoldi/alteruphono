/* Cascade audit and relative chronology in C99 (include/alteruphono.h).
 *
 * Implements ap_cascade_audit (regularity counts, per-law work, per-set
 * residue counts) and ap_chronology_infer (exhaustive DFS up to max_exhaustive
 * laws or SplitMix64 local search beyond, established vs undetermined pairwise
 * precedences, margins, supporting/against sets, and feeding/bleeding/
 * counterfeeding/counterbleeding interaction classification). */

#include "internal.h"

#include <stdlib.h>
#include <string.h>

/* ---- cascade audit ------------------------------------------------------- */

typedef struct audit_row {
    char *id;
    int regular;
    size_t residue_count;
} audit_row;

struct ap_audit {
    audit_row *rows;
    size_t total;
    size_t regular_count;
    size_t *law_applied;
    size_t law_count;
};

void ap_audit_free(ap_audit *a)
{
    size_t i;
    if (a == NULL) {
        return;
    }
    for (i = 0; i < a->total; i++) {
        free(a->rows[i].id);
    }
    free(a->rows);
    free(a->law_applied);
    free(a);
}

ap_status ap_cascade_audit(
    ap_context *context, const ap_cascade *cascade, const ap_reflex_table *table,
    double gap, ap_audit **out)
{
    size_t n_sets, n_laws, i, k;
    ap_audit *a = NULL;
    ap_status st = AP_OK;

    if (context == NULL || cascade == NULL || table == NULL || out == NULL) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *out = NULL;
    n_sets = ap_reflex_table_count(table);
    n_laws = ap_cascade_count(cascade);
    a = (ap_audit *)calloc(1, sizeof(*a));
    if (a == NULL) {
        return AP_ERR_OOM;
    }
    a->total = n_sets;
    a->law_count = n_laws;
    if (n_sets > 0) {
        a->rows = (audit_row *)calloc(n_sets, sizeof(audit_row));
        if (a->rows == NULL) {
            ap_audit_free(a);
            return AP_ERR_OOM;
        }
    }
    if (n_laws > 0) {
        a->law_applied = (size_t *)calloc(n_laws, sizeof(size_t));
        if (a->law_applied == NULL) {
            ap_audit_free(a);
            return AP_ERR_OOM;
        }
    }
    for (i = 0; i < n_sets; i++) {
        const char *sid = NULL;
        const ap_seg *proto = NULL, *att = NULL;
        size_t plen = 0, alen = 0;
        ap_check *ch = NULL;
        const ap_derivation *der = NULL;

        st = ap_reflex_table_get(table, i, &sid, &proto, &plen, &att, &alen);
        if (st != AP_OK) {
            break;
        }
        a->rows[i].id = api_strdup(sid);
        if (a->rows[i].id == NULL) {
            st = AP_ERR_OOM;
            break;
        }
        st = ap_cascade_check(context, cascade, proto, plen, att, alen, gap, &ch);
        if (st != AP_OK) {
            break;
        }
        a->rows[i].residue_count = ap_check_residue_count(ch);
        a->rows[i].regular = a->rows[i].residue_count == 0 ? 1 : 0;
        if (a->rows[i].regular) {
            a->regular_count++;
        }
        der = ap_check_derivation(ch);
        for (k = 0; k < n_laws; k++) {
            int changed = 0;
            if (ap_derivation_changed(der, k, &changed) == AP_OK && changed) {
                a->law_applied[k]++;
            }
        }
        ap_check_free(ch);
    }
    if (st != AP_OK) {
        ap_audit_free(a);
        return st;
    }
    *out = a;
    return AP_OK;
}

size_t ap_audit_total(const ap_audit *audit)
{
    return audit == NULL ? 0 : audit->total;
}

size_t ap_audit_regular_count(const ap_audit *audit)
{
    return audit == NULL ? 0 : audit->regular_count;
}

size_t ap_audit_irregular_count(const ap_audit *audit)
{
    return audit == NULL ? 0 : audit->total - audit->regular_count;
}

size_t ap_audit_law_applied(const ap_audit *audit, size_t law_index)
{
    if (audit == NULL || law_index >= audit->law_count) {
        return 0;
    }
    return audit->law_applied[law_index];
}

ap_status ap_audit_entry(
    const ap_audit *audit, size_t index, const char **set_id, int *regular, size_t *residue_count)
{
    if (audit == NULL || index >= audit->total) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    if (set_id != NULL) {
        *set_id = audit->rows[index].id;
    }
    if (regular != NULL) {
        *regular = audit->rows[index].regular;
    }
    if (residue_count != NULL) {
        *residue_count = audit->rows[index].residue_count;
    }
    return AP_OK;
}

/* ---- relative chronology ------------------------------------------------- */

typedef struct seg_form {
    ap_seg *segs;
    size_t len;
} seg_form;

static void seg_form_free(seg_form *f)
{
    free(f->segs);
    f->segs = NULL;
    f->len = 0;
}

static int seg_forms_equal(const ap_context *ctx, const seg_form *a, const seg_form *b)
{
    size_t i;
    if (a->len != b->len) {
        return 0;
    }
    for (i = 0; i < a->len; i++) {
        const char *ga = NULL, *gb = NULL;
        if (a->segs[i] == b->segs[i]) {
            continue;
        }
        if (ap_seg_grapheme(ctx, a->segs[i], &ga) != AP_OK
            || ap_seg_grapheme(ctx, b->segs[i], &gb) != AP_OK
            || ga == NULL || gb == NULL || strcmp(ga, gb) != 0) {
            return 0;
        }
    }
    return 1;
}

static ap_status apply_one_law(
    ap_context *ctx, const ap_cascade *cascade, size_t law_idx,
    const seg_form *in, seg_form *out)
{
    const ap_cascade *cs[1];
    size_t ls[1];
    out->segs = NULL;
    out->len = 0;
    if (in->len == 0) {
        return AP_OK;
    }
    cs[0] = cascade;
    ls[0] = law_idx;
    return api_run_laws(ctx, cs, ls, 1, in->segs, in->len, &out->segs, &out->len);
}

static ap_status normalize_form(ap_context *ctx, const ap_seg *segs, size_t len, seg_form *out)
{
    ap_cascade *empty = NULL;
    ap_derivation *der = NULL;
    const ap_seg *f = NULL;
    size_t flen = 0;
    ap_status st;

    out->segs = NULL;
    out->len = 0;
    st = ap_cascade_new(NULL, &empty);
    if (st != AP_OK) {
        return st;
    }
    st = ap_cascade_derive(ctx, empty, segs, len, &der);
    if (st == AP_OK) {
        st = ap_derivation_stage(der, 0, &f, &flen);
    }
    if (st == AP_OK && flen > 0) {
        out->segs = (ap_seg *)malloc(flen * sizeof(ap_seg));
        if (out->segs == NULL) {
            st = AP_ERR_OOM;
        } else {
            memcpy(out->segs, f, flen * sizeof(ap_seg));
            out->len = flen;
        }
    }
    ap_derivation_free(der);
    ap_cascade_free(empty);
    return st;
}

/* Classify interactions between law a (earlier) and law b (later) on form x. */
static ap_status classify_pair(
    ap_context *ctx, const ap_cascade *cascade, size_t a, size_t b,
    const seg_form *x, size_t interactions[4])
{
    seg_form ax = {NULL, 0}, bx = {NULL, 0}, bax = {NULL, 0}, abx = {NULL, 0};
    ap_status st;

    st = apply_one_law(ctx, cascade, a, x, &ax);
    if (st == AP_OK) {
        st = apply_one_law(ctx, cascade, b, x, &bx);
    }
    if (st == AP_OK) {
        st = apply_one_law(ctx, cascade, b, &ax, &bax);
    }
    if (st == AP_OK) {
        st = apply_one_law(ctx, cascade, a, &bx, &abx);
    }
    if (st == AP_OK) {
        int ax_eq_x = seg_forms_equal(ctx, &ax, x);
        int bx_eq_x = seg_forms_equal(ctx, &bx, x);
        int bax_eq_ax = seg_forms_equal(ctx, &bax, &ax);
        int abx_eq_bx = seg_forms_equal(ctx, &abx, &bx);
        if (bx_eq_x && !bax_eq_ax) {
            interactions[0]++; /* feeding */
        }
        if (!bx_eq_x && bax_eq_ax) {
            interactions[1]++; /* bleeding */
        }
        if (ax_eq_x && !abx_eq_bx) {
            interactions[2]++; /* counterfeeding */
        }
        if (!ax_eq_x && abx_eq_bx) {
            interactions[3]++; /* counterbleeding */
        }
    }
    seg_form_free(&ax);
    seg_form_free(&bx);
    seg_form_free(&bax);
    seg_form_free(&abx);
    return st;
}

typedef struct best_pair {
    int has;
    size_t score;
    unsigned char *mask; /* n_sets bytes (0/1) */
    size_t *order;       /* n_laws indices */
} best_pair;

typedef struct prec_entry {
    ap_precedence info;
    char **support;
    size_t n_support;
    char **against;
    size_t n_against;
} prec_entry;

struct ap_chronology {
    size_t total;
    size_t law_count;
    size_t given_score;
    size_t best_score;
    size_t optimal_orders;
    size_t orders_evaluated;
    int exhaustive;
    size_t *best_order;
    prec_entry *precs;
    size_t prec_count;
};

void ap_chronology_options_init(ap_chronology_options *options)
{
    if (options == NULL) {
        return;
    }
    memset(options, 0, sizeof(*options));
    options->struct_size = sizeof(*options);
    options->max_exhaustive = 8;
    options->restarts = 20;
    options->seed = 0;
}

void ap_chronology_free(ap_chronology *c)
{
    size_t i, j;
    if (c == NULL) {
        return;
    }
    free(c->best_order);
    for (i = 0; i < c->prec_count; i++) {
        for (j = 0; j < c->precs[i].n_support; j++) {
            free(c->precs[i].support[j]);
        }
        for (j = 0; j < c->precs[i].n_against; j++) {
            free(c->precs[i].against[j]);
        }
        free(c->precs[i].support);
        free(c->precs[i].against);
    }
    free(c->precs);
    free(c);
}

typedef struct chron_state {
    ap_context *ctx;
    const ap_cascade *cascade;
    size_t n_laws;
    size_t n_sets;
    seg_form *starts;
    seg_form *targets;
    char **ids;
    best_pair *pair_best; /* n_laws * n_laws */
    size_t top_score;
    int has_top;
    size_t optimal_orders;
    size_t orders_evaluated;
    size_t *top_order;
    unsigned char *tmp_mask;
    size_t *tmp_pos;
    ap_status status;
} chron_state;

static ap_status record_order(chron_state *st_ctx, const size_t *order, const seg_form *forms)
{
    size_t i, j, score = 0;
    size_t n_laws = st_ctx->n_laws;
    size_t n_sets = st_ctx->n_sets;

    for (i = 0; i < n_sets; i++) {
        if (seg_forms_equal(st_ctx->ctx, &forms[i], &st_ctx->targets[i])) {
            st_ctx->tmp_mask[i] = 1;
            score++;
        } else {
            st_ctx->tmp_mask[i] = 0;
        }
    }
    st_ctx->orders_evaluated++;
    if (!st_ctx->has_top || score > st_ctx->top_score) {
        st_ctx->has_top = 1;
        st_ctx->top_score = score;
        st_ctx->optimal_orders = 1;
        if (n_laws > 0) {
            memcpy(st_ctx->top_order, order, n_laws * sizeof(size_t));
        }
    } else if (score == st_ctx->top_score) {
        st_ctx->optimal_orders++;
    }
    for (i = 0; i < n_laws; i++) {
        st_ctx->tmp_pos[order[i]] = i;
    }
    for (i = 0; i < n_laws; i++) {
        for (j = 0; j < n_laws; j++) {
            if (i != j && st_ctx->tmp_pos[i] < st_ctx->tmp_pos[j]) {
                best_pair *bp = &st_ctx->pair_best[i * n_laws + j];
                if (!bp->has || score > bp->score) {
                    bp->has = 1;
                    bp->score = score;
                    if (n_sets > 0) {
                        memcpy(bp->mask, st_ctx->tmp_mask, n_sets);
                    }
                    if (n_laws > 0) {
                        memcpy(bp->order, order, n_laws * sizeof(size_t));
                    }
                }
            }
        }
    }
    return AP_OK;
}

static void dfs_orders(
    chron_state *st_ctx, size_t depth, size_t *order, unsigned char *used,
    const seg_form *forms)
{
    size_t k, i;
    if (st_ctx->status != AP_OK) {
        return;
    }
    if (depth == st_ctx->n_laws) {
        st_ctx->status = record_order(st_ctx, order, forms);
        return;
    }
    for (k = 0; k < st_ctx->n_laws && st_ctx->status == AP_OK; k++) {
        seg_form *next_forms;
        if (used[k]) {
            continue;
        }
        next_forms = (seg_form *)calloc(st_ctx->n_sets ? st_ctx->n_sets : 1, sizeof(seg_form));
        if (next_forms == NULL) {
            st_ctx->status = AP_ERR_OOM;
            return;
        }
        for (i = 0; i < st_ctx->n_sets && st_ctx->status == AP_OK; i++) {
            st_ctx->status = apply_one_law(st_ctx->ctx, st_ctx->cascade, k, &forms[i], &next_forms[i]);
        }
        if (st_ctx->status == AP_OK) {
            used[k] = 1;
            order[depth] = k;
            dfs_orders(st_ctx, depth + 1, order, used, next_forms);
            used[k] = 0;
        }
        for (i = 0; i < st_ctx->n_sets; i++) {
            seg_form_free(&next_forms[i]);
        }
        free(next_forms);
    }
}

static ap_status eval_order(chron_state *st_ctx, const size_t *order, size_t *score_out, int record)
{
    size_t i, k, score = 0;
    seg_form *cur = NULL;
    ap_status st = AP_OK;

    cur = (seg_form *)calloc(st_ctx->n_sets ? st_ctx->n_sets : 1, sizeof(seg_form));
    if (cur == NULL) {
        return AP_ERR_OOM;
    }
    for (i = 0; i < st_ctx->n_sets && st == AP_OK; i++) {
        if (st_ctx->starts[i].len > 0) {
            cur[i].segs = (ap_seg *)malloc(st_ctx->starts[i].len * sizeof(ap_seg));
            if (cur[i].segs == NULL) {
                st = AP_ERR_OOM;
                break;
            }
            memcpy(cur[i].segs, st_ctx->starts[i].segs, st_ctx->starts[i].len * sizeof(ap_seg));
            cur[i].len = st_ctx->starts[i].len;
        }
        for (k = 0; k < st_ctx->n_laws && st == AP_OK; k++) {
            seg_form nxt = {NULL, 0};
            st = apply_one_law(st_ctx->ctx, st_ctx->cascade, order[k], &cur[i], &nxt);
            seg_form_free(&cur[i]);
            cur[i] = nxt;
        }
        if (st == AP_OK && seg_forms_equal(st_ctx->ctx, &cur[i], &st_ctx->targets[i])) {
            score++;
        }
    }
    if (st == AP_OK && record) {
        st = record_order(st_ctx, order, cur);
    }
    for (i = 0; i < st_ctx->n_sets; i++) {
        seg_form_free(&cur[i]);
    }
    free(cur);
    if (score_out != NULL) {
        *score_out = score;
    }
    return st;
}

static uint64_t splitmix64(uint64_t *state)
{
    uint64_t z = (*state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

ap_status ap_chronology_infer(
    ap_context *context, const ap_cascade *cascade, const ap_reflex_table *table,
    const ap_chronology_options *options, ap_chronology **out)
{
    ap_chronology_options opt;
    chron_state s;
    ap_chronology *res = NULL;
    size_t i, j, k, n_laws, n_sets;
    size_t *order = NULL;
    unsigned char *used = NULL;
    size_t given_score = 0;
    ap_status st = AP_OK;

    if (context == NULL || cascade == NULL || table == NULL || out == NULL) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *out = NULL;
    n_sets = ap_reflex_table_count(table);
    n_laws = ap_cascade_count(cascade);
    if (n_sets == 0) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    ap_chronology_options_init(&opt);
    if (options != NULL) {
        if (options->struct_size != sizeof(ap_chronology_options)) {
            return AP_ERR_INVALID_ARGUMENT;
        }
        opt = *options;
    }

    memset(&s, 0, sizeof(s));
    s.ctx = context;
    s.cascade = cascade;
    s.n_laws = n_laws;
    s.n_sets = n_sets;
    s.status = AP_OK;

    s.starts = (seg_form *)calloc(n_sets, sizeof(seg_form));
    s.targets = (seg_form *)calloc(n_sets, sizeof(seg_form));
    s.ids = (char **)calloc(n_sets, sizeof(char *));
    s.tmp_mask = (unsigned char *)calloc(n_sets, 1);
    if (n_laws > 0) {
        s.pair_best = (best_pair *)calloc(n_laws * n_laws, sizeof(best_pair));
        s.top_order = (size_t *)calloc(n_laws, sizeof(size_t));
        s.tmp_pos = (size_t *)calloc(n_laws, sizeof(size_t));
        order = (size_t *)calloc(n_laws, sizeof(size_t));
        used = (unsigned char *)calloc(n_laws, 1);
    }
    if (s.starts == NULL || s.targets == NULL || s.ids == NULL || s.tmp_mask == NULL
        || (n_laws > 0 && (s.pair_best == NULL || s.top_order == NULL || s.tmp_pos == NULL
                           || order == NULL || used == NULL))) {
        st = AP_ERR_OOM;
        goto cleanup;
    }
    for (i = 0; i < n_laws * n_laws; i++) {
        s.pair_best[i].mask = (unsigned char *)calloc(n_sets, 1);
        s.pair_best[i].order = (size_t *)calloc(n_laws, sizeof(size_t));
        if (s.pair_best[i].mask == NULL || s.pair_best[i].order == NULL) {
            st = AP_ERR_OOM;
            goto cleanup;
        }
    }
    for (i = 0; i < n_sets; i++) {
        const char *sid = NULL;
        const ap_seg *proto = NULL, *att = NULL;
        size_t plen = 0, alen = 0;
        st = ap_reflex_table_get(table, i, &sid, &proto, &plen, &att, &alen);
        if (st != AP_OK) {
            goto cleanup;
        }
        s.ids[i] = api_strdup(sid);
        if (s.ids[i] == NULL) {
            st = AP_ERR_OOM;
            goto cleanup;
        }
        st = normalize_form(context, proto, plen, &s.starts[i]);
        if (st != AP_OK) {
            goto cleanup;
        }
        st = normalize_form(context, att, alen, &s.targets[i]);
        if (st != AP_OK) {
            goto cleanup;
        }
    }

    if (n_laws <= opt.max_exhaustive) {
        dfs_orders(&s, 0, order, used, s.starts);
        st = s.status;
    } else {
        uint64_t rng = opt.seed;
        size_t r;
        size_t *cand = (size_t *)malloc(n_laws * sizeof(size_t));
        if (cand == NULL) {
            st = AP_ERR_OOM;
            goto cleanup;
        }
        for (r = 0; r < opt.restarts && st == AP_OK; r++) {
            size_t cur_score = 0;
            int improved = 1;
            for (i = 0; i < n_laws; i++) {
                order[i] = i;
            }
            if (r > 0) {
                for (i = n_laws - 1; i > 0; i--) {
                    size_t swap_idx = (size_t)(splitmix64(&rng) % (uint64_t)(i + 1));
                    size_t tmp = order[i];
                    order[i] = order[swap_idx];
                    order[swap_idx] = tmp;
                }
            }
            st = eval_order(&s, order, &cur_score, 1);
            while (improved && st == AP_OK) {
                improved = 0;
                for (i = 0; i < n_laws && !improved && st == AP_OK; i++) {
                    for (j = i + 1; j < n_laws && !improved && st == AP_OK; j++) {
                        size_t cand_score = 0;
                        memcpy(cand, order, n_laws * sizeof(size_t));
                        cand[i] = order[j];
                        cand[j] = order[i];
                        st = eval_order(&s, cand, &cand_score, 1);
                        if (st == AP_OK && cand_score > cur_score) {
                            memcpy(order, cand, n_laws * sizeof(size_t));
                            cur_score = cand_score;
                            improved = 1;
                        }
                    }
                }
            }
        }
        free(cand);
    }
    if (st != AP_OK) {
        goto cleanup;
    }
    for (i = 0; i < n_laws; i++) {
        order[i] = i;
    }
    st = eval_order(&s, order, &given_score, 0);
    if (st != AP_OK) {
        goto cleanup;
    }

    res = (ap_chronology *)calloc(1, sizeof(*res));
    if (res == NULL) {
        st = AP_ERR_OOM;
        goto cleanup;
    }
    res->total = n_sets;
    res->law_count = n_laws;
    res->given_score = given_score;
    res->best_score = s.top_score;
    res->optimal_orders = s.optimal_orders;
    res->orders_evaluated = s.orders_evaluated;
    res->exhaustive = n_laws <= opt.max_exhaustive ? 1 : 0;
    if (n_laws > 0) {
        res->best_order = (size_t *)malloc(n_laws * sizeof(size_t));
        if (res->best_order == NULL) {
            st = AP_ERR_OOM;
            goto cleanup;
        }
        memcpy(res->best_order, s.top_order, n_laws * sizeof(size_t));
    }
    if (n_laws >= 2) {
        size_t max_precs = (n_laws * (n_laws - 1)) / 2;
        res->precs = (prec_entry *)calloc(max_precs, sizeof(prec_entry));
        if (res->precs == NULL) {
            st = AP_ERR_OOM;
            goto cleanup;
        }
        for (i = 0; i < n_laws; i++) {
            for (j = i + 1; j < n_laws; j++) {
                const best_pair *bij = &s.pair_best[i * n_laws + j];
                const best_pair *bji = &s.pair_best[j * n_laws + i];
                prec_entry *pe;
                const best_pair *win, *lose;
                size_t e, l, b;
                if (!bij->has || !bji->has) {
                    continue;
                }
                pe = &res->precs[res->prec_count++];
                if (bij->score == bji->score) {
                    pe->info.earlier = i;
                    pe->info.later = j;
                    pe->info.established = 0;
                    pe->info.margin = 0;
                    pe->info.in_given_order = 1;
                    continue;
                }
                if (bij->score > bji->score) {
                    e = i;
                    l = j;
                    win = bij;
                    lose = bji;
                } else {
                    e = j;
                    l = i;
                    win = bji;
                    lose = bij;
                }
                pe->info.earlier = e;
                pe->info.later = l;
                pe->info.established = 1;
                pe->info.margin = win->score - lose->score;
                pe->info.in_given_order = e < l ? 1 : 0;
                for (b = 0; b < n_sets; b++) {
                    if (win->mask[b] && !lose->mask[b]) {
                        pe->n_support++;
                    } else if (lose->mask[b] && !win->mask[b]) {
                        pe->n_against++;
                    }
                }
                if (pe->n_support > 0) {
                    pe->support = (char **)calloc(pe->n_support, sizeof(char *));
                    if (pe->support == NULL) {
                        st = AP_ERR_OOM;
                        goto cleanup;
                    }
                }
                if (pe->n_against > 0) {
                    pe->against = (char **)calloc(pe->n_against, sizeof(char *));
                    if (pe->against == NULL) {
                        st = AP_ERR_OOM;
                        goto cleanup;
                    }
                }
                {
                    size_t si = 0, ai = 0;
                    for (b = 0; b < n_sets; b++) {
                        if (win->mask[b] && !lose->mask[b]) {
                            seg_form f = {NULL, 0};
                            pe->support[si++] = api_strdup(s.ids[b]);
                            if (pe->support[si - 1] == NULL) {
                                st = AP_ERR_OOM;
                                goto cleanup;
                            }
                            if (s.starts[b].len > 0) {
                                f.segs = (ap_seg *)malloc(s.starts[b].len * sizeof(ap_seg));
                                if (f.segs == NULL) {
                                    st = AP_ERR_OOM;
                                    goto cleanup;
                                }
                                memcpy(f.segs, s.starts[b].segs, s.starts[b].len * sizeof(ap_seg));
                                f.len = s.starts[b].len;
                            }
                            for (k = 0; k < n_laws; k++) {
                                seg_form nxt = {NULL, 0};
                                if (win->order[k] == e) {
                                    break;
                                }
                                st = apply_one_law(context, cascade, win->order[k], &f, &nxt);
                                seg_form_free(&f);
                                f = nxt;
                                if (st != AP_OK) {
                                    goto cleanup;
                                }
                            }
                            st = classify_pair(context, cascade, e, l, &f, pe->info.interactions);
                            seg_form_free(&f);
                            if (st != AP_OK) {
                                goto cleanup;
                            }
                        } else if (lose->mask[b] && !win->mask[b]) {
                            pe->against[ai++] = api_strdup(s.ids[b]);
                            if (pe->against[ai - 1] == NULL) {
                                st = AP_ERR_OOM;
                                goto cleanup;
                            }
                        }
                    }
                }
            }
        }
    }

    *out = res;
    res = NULL;

cleanup:
    ap_chronology_free(res);
    free(order);
    free(used);
    if (s.pair_best != NULL) {
        for (i = 0; i < n_laws * n_laws; i++) {
            free(s.pair_best[i].mask);
            free(s.pair_best[i].order);
        }
        free(s.pair_best);
    }
    free(s.top_order);
    free(s.tmp_pos);
    free(s.tmp_mask);
    if (s.starts != NULL) {
        for (i = 0; i < n_sets; i++) {
            seg_form_free(&s.starts[i]);
        }
        free(s.starts);
    }
    if (s.targets != NULL) {
        for (i = 0; i < n_sets; i++) {
            seg_form_free(&s.targets[i]);
        }
        free(s.targets);
    }
    if (s.ids != NULL) {
        for (i = 0; i < n_sets; i++) {
            free(s.ids[i]);
        }
        free(s.ids);
    }
    return st;
}

size_t ap_chronology_total(const ap_chronology *c)
{
    return c == NULL ? 0 : c->total;
}

size_t ap_chronology_given_score(const ap_chronology *c)
{
    return c == NULL ? 0 : c->given_score;
}

size_t ap_chronology_best_score(const ap_chronology *c)
{
    return c == NULL ? 0 : c->best_score;
}

size_t ap_chronology_optimal_orders(const ap_chronology *c)
{
    return c == NULL ? 0 : c->optimal_orders;
}

size_t ap_chronology_orders_evaluated(const ap_chronology *c)
{
    return c == NULL ? 0 : c->orders_evaluated;
}

int ap_chronology_exhaustive(const ap_chronology *c)
{
    return c == NULL ? 0 : c->exhaustive;
}

ap_status ap_chronology_best_order(
    const ap_chronology *c, const size_t **order, size_t *count)
{
    if (c == NULL || order == NULL || count == NULL) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *order = c->best_order;
    *count = c->law_count;
    return AP_OK;
}

size_t ap_chronology_precedence_count(const ap_chronology *c)
{
    return c == NULL ? 0 : c->prec_count;
}

ap_status ap_chronology_precedence(
    const ap_chronology *c, size_t index, ap_precedence *out)
{
    if (c == NULL || out == NULL || index >= c->prec_count) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *out = c->precs[index].info;
    return AP_OK;
}

ap_status ap_chronology_precedence_sets(
    const ap_chronology *c, size_t index, int against,
    const char *const **ids, size_t *count)
{
    if (c == NULL || ids == NULL || count == NULL || index >= c->prec_count) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    if (against) {
        *ids = (const char *const *)c->precs[index].against;
        *count = c->precs[index].n_against;
    } else {
        *ids = (const char *const *)c->precs[index].support;
        *count = c->precs[index].n_support;
    }
    return AP_OK;
}
