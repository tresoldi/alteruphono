/* Backward reconstruction, as alteruphono 1.x backward.py with the fix of
 * tresoldi/alteruphono 3fdb52b: a choice or set the output does not resolve
 * stands for every one of its alternatives. */

#include "internal.h"

#include <stdlib.h>
#include <string.h>

/* One reconstructed position: either an element, or a choice/set token of
 * the rule's ante (its alternatives are expanded at the end). */
typedef struct recon_item {
    int is_token;
    ap_seg seg;
    const api_tok *tok;
} recon_item;

typedef struct alt_list {
    ap_seg **options;     /* each option is a run of elements */
    size_t *option_len;
    size_t count;
} alt_list;

static void alt_free(alt_list *a)
{
    size_t i;

    for (i = 0; i < a->count; i++) {
        free(a->options[i]);
    }
    free(a->options);
    free(a->option_len);
    memset(a, 0, sizeof(*a));
}

static ap_status alt_add(alt_list *a, const ap_seg *run, size_t n)
{
    ap_seg **opts = (ap_seg **)realloc(a->options, (a->count + 1) * sizeof(ap_seg *));
    size_t *lens;

    if (opts == NULL) {
        return AP_ERR_OOM;
    }
    a->options = opts;
    lens = (size_t *)realloc(a->option_len, (a->count + 1) * sizeof(size_t));
    if (lens == NULL) {
        return AP_ERR_OOM;
    }
    a->option_len = lens;
    a->options[a->count] = (ap_seg *)malloc((n + 1) * sizeof(ap_seg));
    if (a->options[a->count] == NULL) {
        return AP_ERR_OOM;
    }
    if (n > 0) {
        memcpy(a->options[a->count], run, n * sizeof(ap_seg));
    }
    a->option_len[a->count] = n;
    a->count++;
    return AP_OK;
}

static long py_index(long index, size_t len, int *ok)
{
    if (index < 0) {
        index += (long)len;
    }
    *ok = index >= 0 && (size_t)index < len;
    return index;
}

/* 1.x _carry_backref_modifier */
static ap_status carry(ap_context *ctx, const api_tok *ante, const api_tok *post, api_tok *out)
{
    ap_status st = api_tok_copy(ante, out);
    const ap_segment *s;
    ap_labels labels;

    if (st != AP_OK || post->modifier == NULL || ante->kind != API_TOK_SEGMENT) {
        return st;
    }
    s = api_seg(ctx, ante->seg);
    if (api_labels_empty(&s->labels)) {
        return AP_OK;
    }
    st = api_modify_labels(ctx, post->modifier, &s->labels, &labels);
    if (st == AP_OK) {
        int partial = s->partial;
        char *old = api_strdup(s->grapheme);
        if (old == NULL) {
            return AP_ERR_OOM;
        }
        st = api_render_labels(ctx, old, &labels, partial, 1, &out->seg);
        free(old);
    }
    return st;
}

/* 1.x invert step for a back-reference with a modifier, restoring any
 * category-specific positive constraint stated on `ante` (e.g. V[+tone_55]
 * when inverted from @1[+tone_21]). */
static ap_status uncarry(
    ap_context *ctx, ap_seg elem, const api_modifier *m, const api_tok *ante, ap_seg *out)
{
    api_modifier *inv = NULL;
    const ap_segment *s;
    ap_labels labels;
    ap_status st;

    *out = elem;
    if (elem == AP_SEG_BOUNDARY) {
        return AP_OK;
    }
    s = api_seg(ctx, elem);
    if (api_labels_empty(&s->labels)) {
        return AP_OK;
    }
    st = api_modifier_invert(ctx, m, &inv);
    if (st != AP_OK) {
        return st;
    }
    s = api_seg(ctx, elem); /* inverting may intern labels, not segments */
    st = api_modify_labels(ctx, inv, &s->labels, &labels);
    api_modifier_free(inv);
    if (st == AP_OK && ante != NULL && ante->kind == API_TOK_SEGMENT) {
        const ap_segment *as = api_seg(ctx, ante->seg);
        if (as->partial && !api_labels_empty(&as->positive)) {
            size_t j, lid;
            int changed = 0;
            for (j = 0; j < m->add_count; j++) {
                uint32_t added = m->adds[j];
                int cat = added < ctx->label_count ? ctx->label_category[added] : -1;
                if (cat < 0) {
                    continue;
                }
                for (lid = 0; lid < ctx->label_count; lid++) {
                    if (ctx->label_category[lid] == cat && api_labels_has(&as->positive, (uint32_t)lid)) {
                        size_t c;
                        for (c = 0; c < ctx->label_count; c++) {
                            if (ctx->label_category[c] == cat) {
                                api_labels_clear(&labels, (uint32_t)c);
                            }
                        }
                        api_labels_set(&labels, (uint32_t)lid);
                        changed = 1;
                        break;
                    }
                }
            }
            if (changed && ctx->cat_contour >= 0) {
                /* Re-derive H/M/L/rising/falling/tone bits if contour changed */
                api_modifier empty_m;
                memset(&empty_m, 0, sizeof(empty_m));
                (void)api_prosody_after_modifier(ctx, &empty_m, &labels);
            }
        }
    }
    if (st == AP_OK) {
        char *old = api_strdup(api_seg(ctx, elem)->grapheme);
        if (old == NULL) {
            return AP_ERR_OOM;
        }
        st = api_render_labels(ctx, old, &labels, 0, 1, out);
        free(old);
    }
    return st;
}

/* 1.x _backward_translate: every reconstruction of one matched window */
static ap_status translate(
    ap_context *ctx, const ap_rule *rule, const ap_seg *sub, size_t sub_len,
    const api_binding *bindings, size_t nb, alt_list *alts)
{
    recon_item *recons = (recon_item *)calloc(rule->ante_count + 1, sizeof(recon_item));
    size_t *set_positions = (size_t *)malloc((rule->ante_count + 1) * sizeof(size_t));
    size_t nset = 0;
    size_t set_cursor = 0;
    size_t seq_idx = 0;
    size_t i;
    ap_status st = AP_OK;

    if (recons == NULL || set_positions == NULL) {
        free(recons);
        free(set_positions);
        return AP_ERR_OOM;
    }
    for (i = 0; i < rule->ante_count; i++) {
        const api_tok *t = &rule->ante[i];
        if (t->kind == API_TOK_SEGMENT) {
            recons[i].seg = t->seg;
        } else if (t->kind == API_TOK_CHOICE || t->kind == API_TOK_SET) {
            recons[i].is_token = 1;
            recons[i].tok = t;
            if (t->kind == API_TOK_SET) {
                set_positions[nset++] = i;
            }
        } else {
            recons[i].seg = AP_SEG_BOUNDARY; /* 1.x: Boundary for anything else */
        }
    }
    for (i = 0; i < rule->post_count && st == AP_OK; i++) {
        const api_tok *p = &rule->post[i];
        ap_seg elem;
        api_binding b;
        if (p->kind == API_TOK_EMPTY) {
            continue;
        }
        if (seq_idx >= sub_len || seq_idx >= nb) {
            break;
        }
        elem = sub[seq_idx];
        b = bindings[seq_idx];
        seq_idx++;
        if (p->kind == API_TOK_BACKREF) {
            int ok;
            long k = py_index(p->index, rule->ante_count, &ok);
            if (!ok) {
                st = AP_ERR_RULE; /* 1.x: IndexError */
                break;
            }
            recons[k].is_token = 0;
            recons[k].seg = elem;
            if (p->modifier != NULL) {
                st = uncarry(ctx, elem, p->modifier, &rule->ante[k], &recons[k].seg);
            }
        } else if (p->kind == API_TOK_SET && b.is_set) {
            if (set_cursor < nset) {
                size_t at = set_positions[set_cursor++];
                const api_tok *set = &rule->ante[at];
                const api_tok *choice;
                if (b.set_index >= set->child_count) {
                    st = AP_ERR_RULE; /* 1.x: IndexError */
                    break;
                }
                choice = &set->children[b.set_index];
                if (choice->kind == API_TOK_SEGMENT) {
                    recons[at].is_token = 0;
                    recons[at].seg = choice->seg;
                }
            }
        }
    }
    if (st == AP_OK) {
        /* product over positions, last position varying fastest */
        size_t n = rule->ante_count;
        size_t *choice_count = (size_t *)calloc(n + 1, sizeof(size_t));
        size_t *odo = (size_t *)calloc(n + 1, sizeof(size_t));
        ap_seg *run = (ap_seg *)malloc((n + 1) * sizeof(ap_seg));
        size_t total = 1;
        if (choice_count == NULL || odo == NULL || run == NULL) {
            st = AP_ERR_OOM;
        } else {
            for (i = 0; i < n; i++) {
                size_t c = 1;
                if (recons[i].is_token) {
                    size_t j;
                    c = 0;
                    for (j = 0; j < recons[i].tok->child_count; j++) {
                        if (recons[i].tok->children[j].kind == API_TOK_SEGMENT) {
                            c++;
                        }
                    }
                    if (c == 0) {
                        c = 1; /* [Boundary()] */
                    }
                }
                choice_count[i] = c;
                if (total > ctx->options.max_backward_candidates / c) {
                    st = AP_ERR_LIMIT;
                }
                total *= c;
            }
            while (st == AP_OK) {
                for (i = 0; i < n; i++) {
                    if (!recons[i].is_token) {
                        run[i] = recons[i].seg;
                    } else {
                        size_t j;
                        size_t seen = 0;
                        run[i] = AP_SEG_BOUNDARY;
                        for (j = 0; j < recons[i].tok->child_count; j++) {
                            if (recons[i].tok->children[j].kind == API_TOK_SEGMENT) {
                                if (seen == odo[i]) {
                                    run[i] = recons[i].tok->children[j].seg;
                                    break;
                                }
                                seen++;
                            }
                        }
                    }
                }
                st = alt_add(alts, run, n);
                /* advance the odometer */
                i = n;
                while (i > 0) {
                    i--;
                    if (++odo[i] < choice_count[i]) {
                        break;
                    }
                    odo[i] = 0;
                    if (i == 0) {
                        i = n + 1; /* done */
                        break;
                    }
                }
                if (n == 0 || i == n + 1) {
                    break;
                }
            }
        }
        free(choice_count);
        free(odo);
        free(run);
    }
    free(recons);
    free(set_positions);
    return st;
}

void ap_candidates_free(ap_candidates *c)
{
    size_t i;

    if (c == NULL) {
        return;
    }
    for (i = 0; i < c->count; i++) {
        free(c->seqs[i]);
    }
    free(c->seqs);
    free(c->lengths);
    free(c);
}

size_t ap_candidates_count(const ap_candidates *c)
{
    return c == NULL ? 0 : c->count;
}

ap_status ap_candidates_get(const ap_candidates *c, size_t index, const ap_seg **seq, size_t *length)
{
    if (c == NULL || seq == NULL || length == NULL || index >= c->count) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *seq = c->seqs[index];
    *length = c->lengths[index];
    return AP_OK;
}

typedef struct cand_key {
    char *key;    /* " ".join(str(e)) */
    size_t order; /* position in product order */
    ap_seg *seq;
    size_t len;
} cand_key;

static int cmp_cand(const void *a, const void *b)
{
    const cand_key *x = (const cand_key *)a;
    const cand_key *y = (const cand_key *)b;
    int c = strcmp(x->key, y->key);

    if (c != 0) {
        return c;
    }
    return x->order < y->order ? -1 : x->order > y->order ? 1 : 0;
}

/* Reconstruct ONLY the focus slice [left_len .. ante_count - right_len) for a
 * contextual rule whose left/right context contains quantifiers (e.g. ..., C+). */
static ap_status translate_focus(
    ap_context *ctx, const ap_rule *rule, const ap_seg *sub, size_t sub_len,
    const api_binding *bindings, size_t nb, alt_list *alts)
{
    size_t left = rule->left_len;
    size_t right = rule->right_len;
    size_t f_ante_n = rule->ante_count - left - right;
    size_t f_post_end = rule->post_count - right;
    recon_item *recons = (recon_item *)calloc(f_ante_n + 1, sizeof(recon_item));
    size_t *set_positions = (size_t *)calloc(f_ante_n + 1, sizeof(size_t));
    size_t nset = 0, set_cursor = 0, seq_idx = 0, i;
    ap_status st = AP_OK;

    if (recons == NULL || set_positions == NULL) {
        free(recons);
        free(set_positions);
        return AP_ERR_OOM;
    }
    for (i = 0; i < f_ante_n; i++) {
        const api_tok *t = &rule->ante[left + i];
        if (t->kind == API_TOK_SEGMENT) {
            recons[i].seg = t->seg;
        } else if (t->kind == API_TOK_BOUNDARY) {
            recons[i].seg = AP_SEG_BOUNDARY;
        } else if (t->kind == API_TOK_CHOICE || t->kind == API_TOK_SET) {
            recons[i].is_token = 1;
            recons[i].tok = t;
            if (t->kind == API_TOK_SET) {
                set_positions[nset++] = i;
            }
        } else {
            recons[i].seg = AP_SEG_BOUNDARY;
        }
    }
    for (i = left; i < f_post_end && st == AP_OK; i++) {
        const api_tok *p = &rule->post[i];
        ap_seg elem;
        api_binding b;
        if (p->kind == API_TOK_EMPTY) {
            continue;
        }
        if (seq_idx >= sub_len || seq_idx >= nb) {
            break;
        }
        elem = sub[seq_idx];
        b = bindings[seq_idx];
        seq_idx++;
        if (p->kind == API_TOK_BACKREF) {
            int ok;
            long k = py_index(p->index, rule->ante_count, &ok);
            if (!ok) {
                st = AP_ERR_RULE;
                break;
            }
            if ((size_t)k >= left && (size_t)k < left + f_ante_n) {
                size_t fi = (size_t)k - left;
                recons[fi].is_token = 0;
                recons[fi].seg = elem;
                if (p->modifier != NULL) {
                    st = uncarry(ctx, elem, p->modifier, &rule->ante[k], &recons[fi].seg);
                }
            }
        } else if (p->kind == API_TOK_SET && b.is_set) {
            if (set_cursor < nset) {
                size_t at = set_positions[set_cursor++];
                const api_tok *set = &rule->ante[left + at];
                const api_tok *choice;
                if (b.set_index >= set->child_count) {
                    st = AP_ERR_RULE;
                    break;
                }
                choice = &set->children[b.set_index];
                if (choice->kind == API_TOK_SEGMENT) {
                    recons[at].is_token = 0;
                    recons[at].seg = choice->seg;
                }
            }
        }
    }
    if (st == AP_OK) {
        size_t *choice_count = (size_t *)calloc(f_ante_n + 1, sizeof(size_t));
        size_t *odo = (size_t *)calloc(f_ante_n + 1, sizeof(size_t));
        ap_seg *run = (ap_seg *)malloc((f_ante_n + 1) * sizeof(ap_seg));
        size_t total = 1;
        if (choice_count == NULL || odo == NULL || run == NULL) {
            st = AP_ERR_OOM;
        } else {
            for (i = 0; i < f_ante_n; i++) {
                size_t c = 1;
                if (recons[i].is_token) {
                    size_t j;
                    c = 0;
                    for (j = 0; j < recons[i].tok->child_count; j++) {
                        if (recons[i].tok->children[j].kind == API_TOK_SEGMENT) {
                            c++;
                        }
                    }
                    if (c == 0) c = 1;
                }
                choice_count[i] = c;
                if (total > ctx->options.max_backward_candidates / c) {
                    st = AP_ERR_LIMIT;
                }
                total *= c;
            }
            while (st == AP_OK) {
                for (i = 0; i < f_ante_n; i++) {
                    if (!recons[i].is_token) {
                        run[i] = recons[i].seg;
                    } else {
                        size_t j, seen = 0;
                        run[i] = AP_SEG_BOUNDARY;
                        for (j = 0; j < recons[i].tok->child_count; j++) {
                            if (recons[i].tok->children[j].kind == API_TOK_SEGMENT) {
                                if (seen == odo[i]) {
                                    run[i] = recons[i].tok->children[j].seg;
                                    break;
                                }
                                seen++;
                            }
                        }
                    }
                }
                st = alt_add(alts, run, f_ante_n);
                i = f_ante_n;
                while (i > 0) {
                    i--;
                    if (++odo[i] < choice_count[i]) break;
                    odo[i] = 0;
                    if (i == 0) {
                        i = f_ante_n + 1;
                        break;
                    }
                }
                if (f_ante_n == 0 || i == f_ante_n + 1) break;
            }
        }
        free(choice_count);
        free(odo);
        free(run);
    }
    free(recons);
    free(set_positions);
    return st;
}

ap_status ap_backward(ap_context *ctx, const ap_rule *rule, const ap_seg *input, size_t length, ap_candidates **out)
{
    api_tok *post_ast = NULL;
    size_t len_post = 0;
    alt_list *alts = NULL;
    size_t nalts = 0;
    size_t idx = 0;
    size_t i;
    ap_status st = AP_OK;
    ap_candidates *res;
    cand_key *keys = NULL;
    size_t nkeys = 0;
    size_t input_inside = 0;     /* boundaries inside the input */

    if (ctx == NULL || rule == NULL || out == NULL || (input == NULL && length > 0)) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *out = NULL;
    for (i = 0; i < length; i++) {
        if (input[i] >= ctx->seg_count) {
            return AP_ERR_INVALID_ARGUMENT;
        }
        if (input[i] == AP_SEG_BOUNDARY && i > 0 && i + 1 < length) {
            input_inside++;
        }
    }
    res = (ap_candidates *)calloc(1, sizeof(ap_candidates));
    if (res == NULL) {
        return AP_ERR_OOM;
    }
    post_ast = (api_tok *)calloc(rule->post_count + 1, sizeof(api_tok));
    if (post_ast == NULL) {
        free(res);
        return AP_ERR_OOM;
    }
    for (i = 0; i < rule->post_count && st == AP_OK; i++) {
        const api_tok *t = &rule->post[i];
        if (t->kind == API_TOK_EMPTY) {
            continue;
        }
        if (t->kind == API_TOK_BACKREF) {
            int ok;
            long k = py_index(t->index, rule->ante_count, &ok);
            if (!ok) {
                st = AP_ERR_RULE; /* 1.x: IndexError */
                break;
            }
            st = carry(ctx, &rule->ante[k], t, &post_ast[len_post]);
        } else {
            st = api_tok_copy(t, &post_ast[len_post]);
        }
        len_post++;
    }
    if (st == AP_OK && (len_post == 0 || length == 0)) {
        res->seqs = (ap_seg **)malloc(sizeof(ap_seg *));
        res->lengths = (size_t *)malloc(sizeof(size_t));
        if (res->seqs == NULL || res->lengths == NULL) {
            st = AP_ERR_OOM;
        } else {
            res->seqs[0] = (ap_seg *)malloc((length + 1) * sizeof(ap_seg));
            if (res->seqs[0] == NULL) {
                st = AP_ERR_OOM;
            } else {
                if (length > 0) {
                    memcpy(res->seqs[0], input, length * sizeof(ap_seg));
                }
                res->lengths[0] = length;
                res->count = 1;
            }
        }
        goto finish;
    }
    alts = (alt_list *)calloc(length + 1, sizeof(alt_list));
    if (st == AP_OK && alts == NULL) {
        st = AP_ERR_OOM;
    }
    {
        /* Detect contextual quantified rules (e.g. non-local `...` or `C+` in
         * left/right context with a fixed-length focus) so backward matches
         * variable-span contexts cleanly instead of fixed len_post windows. */
        int use_ctx_quant = 0;
        size_t left = rule->left_len, right = rule->right_len;
        size_t focus_post_len = 0;
        if (len_post >= left + right) {
            int ctx_q = 0, foc_q = 0;
            focus_post_len = len_post - left - right;
            for (i = 0; i < left; i++) {
                if (post_ast[i].kind == API_TOK_QUANT) ctx_q = 1;
            }
            for (i = left; i < left + focus_post_len; i++) {
                if (post_ast[i].kind == API_TOK_QUANT) foc_q = 1;
            }
            for (i = left + focus_post_len; i < len_post; i++) {
                if (post_ast[i].kind == API_TOK_QUANT) ctx_q = 1;
            }
            if (ctx_q && !foc_q && focus_post_len > 0 && rule->ante_count > left + right) {
                use_ctx_quant = 1;
            }
        }
        while (st == AP_OK && idx < length) {
            if (use_ctx_quant) {
                if (idx + focus_post_len <= length) {
                    int matched = 0;
                    api_binding *b = NULL;
                    size_t nb = 0;
                    st = api_match_pattern(ctx, input + idx, focus_post_len,
                                           post_ast + left, focus_post_len, &matched, &b, &nb);
                    if (st == AP_OK && matched) {
                        int l_ok = api_match_ctx_span(ctx, input, length, post_ast, left, idx, 0);
                        int r_ok = l_ok == 1
                            ? api_match_ctx_span(ctx, input, length,
                                                 post_ast + left + focus_post_len, right,
                                                 idx + focus_post_len, 1)
                            : 0;
                        if (l_ok == -1 || r_ok == -1) {
                            st = AP_ERR_LIMIT;
                        } else if (l_ok == 1 && r_ok == 1) {
                            st = alt_add(&alts[nalts], input + idx, focus_post_len);
                            if (st == AP_OK) {
                                st = translate_focus(ctx, rule, input + idx, focus_post_len,
                                                     b, nb, &alts[nalts]);
                            }
                            free(b);
                            nalts++;
                            idx += focus_post_len;
                            continue;
                        }
                    }
                    free(b);
                }
            } else if (idx + len_post <= length) {
                int matched = 0;
                api_binding *b = NULL;
                size_t nb = 0;
                st = api_match_pattern(ctx, input + idx, len_post, post_ast, len_post, &matched, &b, &nb);
                if (st == AP_OK && matched) {
                    st = alt_add(&alts[nalts], input + idx, len_post);
                    if (st == AP_OK) {
                        st = translate(ctx, rule, input + idx, len_post, b, nb, &alts[nalts]);
                    }
                    free(b);
                    nalts++;
                    idx += len_post;
                    continue;
                }
                free(b);
            }
            if (st == AP_OK) {
                st = alt_add(&alts[nalts], input + idx, 1);
                nalts++;
                idx++;
            }
        }
    }
    if (st == AP_OK) {
        /* the product of the alternatives */
        size_t total = 1;
        size_t *odo = (size_t *)calloc(nalts + 1, sizeof(size_t));
        size_t maxlen = 0;
        ap_seg *flat = NULL;
        for (i = 0; i < nalts; i++) {
            size_t j;
            size_t m = 0;
            if (total > ctx->options.max_backward_candidates / alts[i].count) {
                st = AP_ERR_LIMIT;
            }
            total *= alts[i].count;
            for (j = 0; j < alts[i].count; j++) {
                if (alts[i].option_len[j] > m) {
                    m = alts[i].option_len[j];
                }
            }
            maxlen += m;
        }
        if (st == AP_OK) {
            flat = (ap_seg *)malloc((maxlen + 1) * sizeof(ap_seg));
            keys = (cand_key *)calloc(total + 1, sizeof(cand_key));
            if (odo == NULL || flat == NULL || keys == NULL) {
                st = AP_ERR_OOM;
            }
        }
        while (st == AP_OK) {
            size_t len = 0;
            int interior_boundary = 0;
            for (i = 0; i < nalts; i++) {
                memcpy(flat + len, alts[i].options[odo[i]], alts[i].option_len[odo[i]] * sizeof(ap_seg));
                len += alts[i].option_len[odo[i]];
            }
            /* 1.x drops a candidate with a boundary inside it. A v2 form may
             * have word boundaries inside ("k a # p a"): a candidate may keep
             * those, so it is dropped only when it has more interior
             * boundaries than the input (an edge the pattern matched,
             * turned into a word boundary, as "r # k a" for "k a") */
            if (len >= 3) {
                size_t inside = 0;
                for (i = 1; i + 1 < len; i++) {
                    if (flat[i] == AP_SEG_BOUNDARY) {
                        inside++;
                    }
                }
                interior_boundary = inside > input_inside;
            }
            if (!interior_boundary) {
                char *key = NULL;
                st = ap_render_sequence(ctx, flat, len, &key);
                if (st == AP_OK) {
                    keys[nkeys].key = key;
                    keys[nkeys].order = nkeys;
                    keys[nkeys].len = len;
                    keys[nkeys].seq = (ap_seg *)malloc((len + 1) * sizeof(ap_seg));
                    if (keys[nkeys].seq == NULL) {
                        free(key);
                        st = AP_ERR_OOM;
                    } else {
                        if (len > 0) {
                            memcpy(keys[nkeys].seq, flat, len * sizeof(ap_seg));
                        }
                        nkeys++;
                    }
                }
            }
            /* odometer, last fastest */
            i = nalts;
            while (i > 0) {
                i--;
                if (++odo[i] < alts[i].count) {
                    break;
                }
                odo[i] = 0;
                if (i == 0) {
                    i = nalts + 1;
                    break;
                }
            }
            if (nalts == 0 || i == nalts + 1) {
                break;
            }
        }
        free(odo);
        free(flat);
    }
    if (st == AP_OK) {
        /* dedupe on the rendered key (1.x: tuple of str, first kept), then sort
         * by the joined string, stably */
        size_t w = 0;
        qsort(keys, nkeys, sizeof(cand_key), cmp_cand);
        for (i = 0; i < nkeys; i++) {
            if (w > 0 && strcmp(keys[w - 1].key, keys[i].key) == 0) {
                free(keys[i].key);
                free(keys[i].seq);
                continue;
            }
            keys[w++] = keys[i];
        }
        nkeys = w;
        res->seqs = (ap_seg **)calloc(nkeys + 1, sizeof(ap_seg *));
        res->lengths = (size_t *)calloc(nkeys + 1, sizeof(size_t));
        if (res->seqs == NULL || res->lengths == NULL) {
            st = AP_ERR_OOM;
        } else {
            for (i = 0; i < nkeys; i++) {
                res->seqs[i] = keys[i].seq;
                res->lengths[i] = keys[i].len;
                keys[i].seq = NULL;
                free(keys[i].key);
                keys[i].key = NULL;
            }
            res->count = nkeys;
            nkeys = 0;
        }
    }
finish:
    for (i = 0; i < nkeys; i++) {
        free(keys[i].key);
        free(keys[i].seq);
    }
    free(keys);
    if (alts != NULL) {
        for (i = 0; i < length + 1; i++) {
            alt_free(&alts[i]);
        }
        free(alts);
    }
    for (i = 0; i < len_post; i++) {
        api_tok_free_children(&post_ast[i]);
    }
    free(post_ast);
    if (st != AP_OK) {
        ap_candidates_free(res);
        return st;
    }
    *out = res;
    return AP_OK;
}
