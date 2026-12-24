/* Forward application.
 *
 * Fixed-length rules follow alteruphono 1.x forward.py exactly: rules apply
 * simultaneously (SPE), both contexts are matched against the input and never
 * consumed.
 *
 * Quantified rules (+, ?) follow the same simultaneous semantics, which 1.x
 * meant but did not implement (docs/v2/DESIGN.md section 2, Q1 and Q2): at
 * each position the left context is matched backwards from it, and the focus
 * and right context forwards; `+` is greedy and `?` tries zero first, as in
 * 1.x's matcher; a back-reference to a quantified token stands for the last
 * element it matched. */

#include "internal.h"

#include <stdlib.h>
#include <string.h>

typedef struct fwd {
    ap_context *ctx;
    const ap_rule *rule;
    const ap_seg *seq;
    size_t n;
    const api_role *roles;
    size_t roles_len;
    api_segbuf *out;
    /* while a focus's output is emitted: the tone-bearing sounds (vowels,
     * syllabic consonants) written by the rule as segments or set choices,
     * all of them (bearer_count), and those written without stress or tone
     * and not as "x[...]" (lit_count; their output indices in lit_pos), for
     * the prosody carry */
    size_t bearer_count;
    size_t lit_count;
    size_t lit_pos[16];
} fwd;

static ap_status push_literal(fwd *f, ap_seg seg, int stated)
{
    int pros;
    if (api_prosody_vowel(f->ctx, seg, &pros)) {
        f->bearer_count++;
        if (!pros && !stated) {
            if (f->lit_count < sizeof f->lit_pos / sizeof f->lit_pos[0]) {
                f->lit_pos[f->lit_count] = f->out->count;
            }
            f->lit_count++;
        }
    }
    return api_segbuf_push(f->out, seg);
}

/* 1 if the match token tok matched elem as a literal sound (a grapheme, or
 * "x[...]"): the rule then states that sound's stress and tone, and none is
 * carried from it. A class, a bundle, a negation or a back-reference is a
 * pattern and states only what it names. */
static int matched_literally(const ap_context *ctx, const api_tok *tok, ap_seg elem, const api_binding *b)
{
    size_t i;
    switch (tok->kind) {
    case API_TOK_SEGMENT:
        return !api_seg(ctx, tok->seg)->partial;
    case API_TOK_SET:
        if (b != NULL && b->is_set && b->set_index < tok->child_count) {
            return matched_literally(ctx, &tok->children[b->set_index], elem, NULL);
        }
        return 0;
    case API_TOK_CHOICE:
        for (i = 0; i < tok->child_count; i++) {
            api_binding scratch;
            if (api_match_one(ctx, elem, &tok->children[i], NULL, 0, 0, 0, &scratch)) {
                return matched_literally(ctx, &tok->children[i], elem, &scratch);
            }
        }
        return 0;
    case API_TOK_QUANT:
        return tok->child_count == 1 && matched_literally(ctx, &tok->children[0], elem, b);
    default:
        return 0;
    }
}

static ap_status emit_post_token(
    fwd *f, const api_tok *tok, const ap_seg *elem_for_index /* NULL = absent */, size_t *set_cursor,
    const size_t *set_values, size_t set_count, int elem_present)
{
    ap_status st;

    switch (tok->kind) {
    case API_TOK_EMPTY:
        return AP_OK;
    case API_TOK_SEGMENT:
        return push_literal(f, tok->seg, tok->stated);
    case API_TOK_SET: {
        size_t idx;
        const api_tok *choice;
        if (*set_cursor >= set_count) {
            return AP_ERR_RULE; /* 1.x: ValueError, post uses more sets than ante */
        }
        idx = set_values[(*set_cursor)++];
        if (idx >= tok->child_count) {
            return AP_ERR_RULE;
        }
        choice = &tok->children[idx];
        if (choice->kind == API_TOK_SEGMENT) {
            return push_literal(f, choice->seg, choice->stated);
        }
        return AP_OK;
    }
    case API_TOK_BACKREF: {
        ap_seg out;
        if (!elem_present) {
            return AP_OK;
        }
        if (tok->modifier != NULL) {
            st = api_apply_backref_modifier(f->ctx, *elem_for_index, tok->modifier, &out);
            if (st != AP_OK) {
                return st;
            }
            return api_segbuf_push(f->out, out);
        }
        return api_segbuf_push(f->out, *elem_for_index);
    }
    case API_TOK_BOUNDARY:
        return api_segbuf_push(f->out, AP_SEG_BOUNDARY);
    case API_TOK_CHOICE:
    case API_TOK_FOCUS:
    case API_TOK_QUANT:
    case API_TOK_SYLLABLE:
    case API_TOK_NEGATION:
        return AP_OK; /* 1.x _translate has no branch for these: nothing */
    }
    return AP_OK;
}

static int backref_matches(fwd *f, const api_tok *tok, size_t start, size_t i)
{
    ap_seg ref;
    ap_seg here = f->seq[start + i];

    if (tok->index < (long)f->rule->left_len || (size_t)tok->index >= i) {
        return 0; /* only an earlier token of the focus (so "@0" never matches) */
    }
    ref = f->seq[start + (size_t)tok->index];
    if (ref == AP_SEG_BOUNDARY || here == AP_SEG_BOUNDARY) {
        return ref == here;
    }
    if (tok->modifier != NULL) {
        ap_seg mod;
        if (api_apply_backref_modifier(f->ctx, ref, tok->modifier, &mod) != AP_OK) {
            return 0;
        }
        ref = mod;
    }
    return ref == here || strcmp(api_seg(f->ctx, ref)->grapheme, api_seg(f->ctx, here)->grapheme) == 0;
}

/* The prosody carry (docs/guide.md 2.5: N5 fusion, N6 aligned rewrites).
 * Stress and tone belong to the syllable; a rule that writes a sound
 * without them says nothing about them, so they pass from the focus sounds
 * it removes or replaces:
 *  - fusion (N5): a focus of two or more segments rewritten as fewer passes
 *    the prosody of the removed sounds to the one tone-bearing sound the
 *    rule writes, if it writes exactly one and that one without its own;
 *  - an aligned rewrite (N6): a focus rewritten as as many segments is
 *    aligned position by position, and a tone-bearing sound written there
 *    without its own prosody takes that of the sound it replaces.
 * A source is a vowel or syllabic consonant with stress or tone that no
 * back-reference continues and that the rule did not match as a literal
 * (a literal states its marks). focus[] are the focus's elements, kept[]
 * whether a back-reference continues each, literal[] whether it was
 * matched literally, out_from where the focus's output starts. */
static ap_status prosody_carry(
    fwd *f, const ap_seg *focus, const unsigned char *kept, const unsigned char *literal, size_t nfocus,
    size_t out_from)
{
    ap_seg src[8];
    size_t nsrc = 0;
    size_t n_in = 0;
    size_t n_out = 0;
    size_t i;
    ap_seg carried;
    ap_status st;

    if (f->lit_count == 0 || sizeof f->lit_pos / sizeof f->lit_pos[0] < f->lit_count) {
        return AP_OK;
    }
    for (i = 0; i < nfocus; i++) {
        if (focus[i] != AP_SEG_BOUNDARY) {
            n_in++;
        }
    }
    for (i = out_from; i < f->out->count; i++) {
        if (f->out->items[i] != AP_SEG_BOUNDARY) {
            n_out++;
        }
    }
    if (n_out == n_in) {
        /* aligned: the j-th sound written replaces the j-th of the focus */
        size_t fi = 0, oi = out_from, k;
        st = AP_OK;
        while (fi < nfocus && oi < f->out->count && st == AP_OK) {
            int pros;
            if (focus[fi] == AP_SEG_BOUNDARY) {
                fi++;
                continue;
            }
            if (f->out->items[oi] == AP_SEG_BOUNDARY) {
                oi++;
                continue;
            }
            for (k = 0; k < f->lit_count; k++) {
                if (f->lit_pos[k] == oi) {
                    break;
                }
            }
            if (k < f->lit_count && !kept[fi] && !literal[fi] && api_prosody_vowel(f->ctx, focus[fi], &pros)
                && pros) {
                st = api_prosody_carry(f->ctx, f->out->items[oi], &focus[fi], 1, &carried);
                if (st == AP_OK) {
                    f->out->items[oi] = carried;
                }
            }
            fi++;
            oi++;
        }
        return st;
    }
    if (f->lit_count != 1 || f->bearer_count != 1 || n_in < 2 || n_in < n_out) {
        return AP_OK;
    }
    for (i = 0; i < nfocus; i++) {
        int pros;
        if (focus[i] != AP_SEG_BOUNDARY && !kept[i] && !literal[i] && api_prosody_vowel(f->ctx, focus[i], &pros)
            && pros && nsrc < sizeof src / sizeof src[0]) {
            src[nsrc++] = focus[i];
        }
    }
    if (nsrc == 0) {
        return AP_OK;
    }
    st = api_prosody_carry(f->ctx, f->out->items[f->lit_pos[0]], src, nsrc, &carried);
    if (st == AP_OK) {
        f->out->items[f->lit_pos[0]] = carried;
    }
    return st;
}

/* Tries the fixed-length rule f->rule with its focus at idx. On a match the
 * focus's output is emitted and *matched set; *advance is the focus length
 * (0 for an insertion, whose position is then copied by the caller). */
static ap_status fixed_try(fwd *f, size_t idx, api_binding *b, size_t *sets, int *matched, size_t *advance)
{
    const ap_rule *r = f->rule;
    size_t len_rule = r->ante_count;
    size_t left = r->left_len;
    size_t right = r->right_len;
    size_t start;
    size_t i;
    size_t nsets = 0;
    size_t cursor = 0;
    size_t out_from;
    ap_status st = AP_OK;

    *matched = 0;
    *advance = 0;
    if (len_rule == 0 || idx < left || idx - left + len_rule > f->n) {
        return AP_OK;
    }
    start = idx - left;
    for (i = 0; i < len_rule; i++) {
        const api_tok *at = &r->ante[i];
        if (at->kind == API_TOK_BACKREF) {
            /* v2 extension: "@k" in a pattern matches what token k matched
             * (1.x never matched it); with a modifier, that, so modified */
            b[i].is_set = 0;
            b[i].set_index = 0;
            b[i].seg = f->seq[start + i];
            if (!backref_matches(f, at, start, i)) {
                return AP_OK;
            }
            continue;
        }
        if (!api_match_one(f->ctx, f->seq[start + i], at, f->roles, f->roles_len, start + i, f->n, &b[i])) {
            return AP_OK;
        }
    }
    for (i = 0; i < len_rule; i++) {
        if (b[i].is_set) {
            sets[nsets++] = b[i].set_index;
        }
    }
    /* the post's left context is not re-emitted, so its sets are not
     * consumed: start after the left context's set indices */
    for (i = 0; i < left; i++) {
        if (b[i].is_set) {
            cursor++;
        }
    }
    out_from = f->out->count;
    f->lit_count = 0;
    f->bearer_count = 0;
    for (i = left; i + right < r->post_count && st == AP_OK; i++) {
        const api_tok *t = &r->post[i];
        long k = t->index;
        int present = 0;
        ap_seg elem = AP_SEG_BOUNDARY;
        if (t->kind == API_TOK_BACKREF) {
            /* 1.x: sub_seq[index] if index < len(sub_seq); Python indexing,
             * so -1 (from "@0") is the last element */
            if (k < 0) {
                k += (long)len_rule;
            }
            if (k >= 0 && (size_t)k < len_rule) {
                present = 1;
                elem = f->seq[start + (size_t)k];
            } else if (k < 0) {
                return AP_ERR_RULE;
            }
        }
        st = emit_post_token(f, t, &elem, &cursor, sets, nsets, present);
    }
    if (st == AP_OK && f->lit_count >= 1 && len_rule - left - right >= 1) {
        size_t nfocus = len_rule - left - right;
        unsigned char small[64];
        unsigned char *kept = nfocus * 2 <= sizeof small ? small : (unsigned char *)calloc(nfocus * 2, 1);
        unsigned char *literal;
        if (kept == NULL) {
            return AP_ERR_OOM;
        }
        memset(kept, 0, nfocus * 2);
        literal = kept + nfocus;
        for (i = left; i + right < r->post_count; i++) {
            long k = r->post[i].index;
            if (r->post[i].kind != API_TOK_BACKREF) {
                continue;
            }
            if (k < 0) {
                k += (long)len_rule;
            }
            if (k >= (long)left && (size_t)k < len_rule - right) {
                kept[(size_t)k - left] = 1;
            }
        }
        for (i = 0; i < nfocus; i++) {
            literal[i] = (unsigned char)matched_literally(f->ctx, &r->ante[left + i], f->seq[start + left + i], &b[left + i]);
        }
        st = prosody_carry(f, f->seq + start + left, kept, literal, nfocus, out_from);
        if (kept != small) {
            free(kept);
        }
    }
    if (st == AP_OK) {
        *matched = 1;
        *advance = len_rule - left - right;
    }
    return st;
}

/* ---- quantified rules ---------------------------------------------------- */

typedef struct qmatch {
    fwd *f;
    size_t total;
    size_t left;
    size_t focus;          /* where the focus starts: the forward phase begins here */
    size_t *tok_start;     /* per ante token: first element matched */
    size_t *tok_count;     /* per ante token: elements matched */
    api_binding *elem_b;   /* per sequence position */
    size_t steps;
} qmatch;

#define Q_MAX_STEPS 1000000u

static int qm_one(qmatch *q, size_t pos, const api_tok *tok)
{
    return api_match_one(q->f->ctx, q->f->seq[pos], tok, q->f->roles, q->f->roles_len, pos, q->f->n, &q->elem_b[pos]);
}

/* Left phase: token ti (counting down), elements end before `edge`.
 * Forward phase: token ti (counting up), elements start at `edge`.
 * Returns 1 on success, 0 on failure, -1 when the step budget is spent. */
static int qm_rec(qmatch *q, int forward_phase, long ti, size_t edge)
{
    const api_tok *tok;
    const api_tok *inner;
    size_t avail;

    if (++q->steps > Q_MAX_STEPS) {
        return -1;
    }
    if (!forward_phase && ti < 0) {
        return qm_rec(q, 1, (long)q->left, q->focus);
    }
    if (forward_phase && (size_t)ti >= q->total) {
        return 1;
    }
    tok = &q->f->rule->ante[ti];
    avail = forward_phase ? q->f->n - edge : edge;
    inner = tok->kind == API_TOK_QUANT ? &tok->children[0] : tok;

    if (tok->kind == API_TOK_QUANT) {
        size_t k = 0;
        size_t take;
        int r;
        while (k < avail && qm_one(q, forward_phase ? edge + k : edge - 1 - k, inner)) {
            k++;
        }
        if (tok->quantifier == '?') {
            /* zero first, as 1.x's matcher */
            q->tok_count[ti] = 0;
            q->tok_start[ti] = edge;
            r = qm_rec(q, forward_phase, forward_phase ? ti + 1 : ti - 1, edge);
            if (r != 0) {
                return r;
            }
            if (k >= 1) {
                size_t p = forward_phase ? edge : edge - 1;
                qm_one(q, p, inner);
                q->tok_count[ti] = 1;
                q->tok_start[ti] = p;
                return qm_rec(q, forward_phase, forward_phase ? ti + 1 : ti - 1, forward_phase ? edge + 1 : edge - 1);
            }
            return 0;
        }
        for (take = k; take >= 1; take--) {
            size_t j;
            size_t start = forward_phase ? edge : edge - take;
            for (j = 0; j < take; j++) {
                qm_one(q, start + j, inner); /* re-establish bindings */
            }
            q->tok_count[ti] = take;
            q->tok_start[ti] = start;
            r = qm_rec(q, forward_phase, forward_phase ? ti + 1 : ti - 1, forward_phase ? edge + take : edge - take);
            if (r != 0) {
                return r;
            }
        }
        if (tok->quantifier == '*') { /* greedy, then none (N4) */
            q->tok_count[ti] = 0;
            q->tok_start[ti] = edge;
            return qm_rec(q, forward_phase, forward_phase ? ti + 1 : ti - 1, edge);
        }
        return 0;
    }
    if (avail == 0) {
        return 0;
    }
    {
        size_t p = forward_phase ? edge : edge - 1;
        if (!qm_one(q, p, tok)) {
            return 0;
        }
        q->tok_count[ti] = 1;
        q->tok_start[ti] = p;
        return qm_rec(q, forward_phase, forward_phase ? ti + 1 : ti - 1, forward_phase ? edge + 1 : edge - 1);
    }
}

static void qm_free(qmatch *q)
{
    free(q->tok_start);
    free(q->tok_count);
    free(q->elem_b);
    q->tok_start = NULL;
    q->tok_count = NULL;
    q->elem_b = NULL;
}

static ap_status qm_init(qmatch *q, fwd *f, const ap_rule *r)
{
    memset(q, 0, sizeof(*q));
    q->f = f;
    q->total = r->ante_count;
    q->left = r->left_len;
    q->tok_start = (size_t *)calloc(q->total + 1, sizeof(size_t));
    q->tok_count = (size_t *)calloc(q->total + 1, sizeof(size_t));
    q->elem_b = (api_binding *)calloc(f->n + 1, sizeof(api_binding));
    if (q->tok_start == NULL || q->tok_count == NULL || q->elem_b == NULL) {
        qm_free(q);
        return AP_ERR_OOM;
    }
    return AP_OK;
}

/* Tries the quantified rule f->rule with its focus at idx, as fixed_try:
 * *advance is the number of elements the focus matched (0 when it matched
 * none, whose position is then copied by the caller). sets has room for
 * f->n entries. */
static ap_status quant_try(fwd *f, qmatch *q, size_t idx, size_t *sets, int *matched, size_t *advance)
{
    const ap_rule *r = f->rule;
    size_t focus_count = 0;
    size_t nsets = 0;
    size_t cursor = 0;
    size_t out_from;
    size_t t;
    size_t i;
    int m;
    ap_status st = AP_OK;

    *matched = 0;
    *advance = 0;
    q->f = f;
    q->steps = 0;
    q->focus = idx;
    m = qm_rec(q, q->left == 0, q->left == 0 ? 0 : (long)q->left - 1, idx);
    if (m < 0) {
        return AP_ERR_LIMIT;
    }
    if (m == 0) {
        return AP_OK;
    }
    for (t = q->left; t + r->right_len < q->total; t++) {
        focus_count += q->tok_count[t];
    }
    for (t = 0; t < q->total; t++) {
        for (i = 0; i < q->tok_count[t]; i++) {
            const api_binding *b = &q->elem_b[q->tok_start[t] + i];
            if (b->is_set) {
                sets[nsets++] = b->set_index;
                if (t < q->left) {
                    cursor++; /* left context: not re-emitted (see fixed_try) */
                }
            }
        }
    }
    out_from = f->out->count;
    f->lit_count = 0;
    f->bearer_count = 0;
    for (i = r->left_len; i + r->right_len < r->post_count && st == AP_OK; i++) {
        const api_tok *tok = &r->post[i];
        int present = 0;
        ap_seg elem = AP_SEG_BOUNDARY;
        if (tok->kind == API_TOK_BACKREF && tok->index >= 0 && (size_t)tok->index < q->total
            && q->tok_count[tok->index] > 0) {
            present = 1;
            elem = f->seq[q->tok_start[tok->index] + q->tok_count[tok->index] - 1];
        }
        st = emit_post_token(f, tok, &elem, &cursor, sets, nsets, present);
    }
    if (st == AP_OK && f->lit_count >= 1 && focus_count >= 1) {
        /* the focus elements are contiguous from idx; a back-reference to a
         * quantified token continues the last element it matched */
        unsigned char *kept = (unsigned char *)calloc(focus_count * 2, 1);
        unsigned char *literal;
        if (kept == NULL) {
            return AP_ERR_OOM;
        }
        literal = kept + focus_count;
        for (i = r->left_len; i + r->right_len < r->post_count; i++) {
            const api_tok *tok = &r->post[i];
            if (tok->kind == API_TOK_BACKREF && tok->index >= (long)q->left
                && (size_t)tok->index + r->right_len < q->total && q->tok_count[tok->index] > 0) {
                size_t at = q->tok_start[tok->index] + q->tok_count[tok->index] - 1;
                if (at >= idx && at < idx + focus_count) {
                    kept[at - idx] = 1;
                }
            }
        }
        for (t = q->left; t + r->right_len < q->total; t++) {
            for (i = 0; i < q->tok_count[t]; i++) {
                size_t at = q->tok_start[t] + i;
                if (at >= idx && at < idx + focus_count) {
                    literal[at - idx] = (unsigned char)matched_literally(
                        f->ctx, &r->ante[t], f->seq[at], &q->elem_b[at]);
                }
            }
        }
        st = prosody_carry(f, f->seq + idx, kept, literal, focus_count, out_from);
        free(kept);
    }
    if (st == AP_OK) {
        *matched = 1;
        *advance = focus_count;
    }
    return st;
}

/* Rules, one or several applied simultaneously: at each position the first
 * rule (in order) that matches rewrites, every context is read against the
 * input, and a rewritten focus is skipped. A quantified rule's focus is as
 * long as what it matched there (a focus that matched nothing rewrites
 * nothing: its position is copied, as for an insertion). One fixed-length
 * rule is exactly 1.x forward. */
static ap_status forward_group(fwd *f, const ap_rule *const *rules, size_t nrules)
{
    size_t idx = 0;
    size_t maxlen = 1;
    size_t k;
    api_binding *b;
    size_t *sets;
    qmatch *qs;
    ap_status st = AP_OK;

    for (k = 0; k < nrules; k++) {
        if (rules[k]->ante_count > maxlen) {
            maxlen = rules[k]->ante_count;
        }
    }
    if (f->n > maxlen) {
        maxlen = f->n;
    }
    b = (api_binding *)malloc((maxlen + 1) * sizeof(api_binding));
    sets = (size_t *)malloc((maxlen + 1) * sizeof(size_t));
    qs = (qmatch *)calloc(nrules, sizeof(qmatch));
    if (b == NULL || sets == NULL || qs == NULL) {
        free(b);
        free(sets);
        free(qs);
        return AP_ERR_OOM;
    }
    for (k = 0; k < nrules && st == AP_OK; k++) {
        if (rules[k]->has_quantifiers) {
            st = qm_init(&qs[k], f, rules[k]);
        }
    }
    while (idx < f->n && st == AP_OK) {
        int matched = 0;
        size_t advance = 0;
        for (k = 0; k < nrules && !matched && st == AP_OK; k++) {
            f->rule = rules[k];
            if (rules[k]->has_quantifiers) {
                st = quant_try(f, &qs[k], idx, sets, &matched, &advance);
            } else {
                st = fixed_try(f, idx, b, sets, &matched, &advance);
            }
        }
        if (st != AP_OK) {
            break;
        }
        if (matched && advance > 0) {
            idx += advance;
            continue;
        }
        st = api_segbuf_push(f->out, f->seq[idx]);
        idx++;
    }
    for (k = 0; k < nrules; k++) {
        qm_free(&qs[k]);
    }
    free(qs);
    free(b);
    free(sets);
    return st;
}

static ap_status forward_rules(
    ap_context *ctx, const ap_rule *const *rules, size_t nrules, const ap_seg *input, size_t length,
    ap_seg *output, size_t capacity, size_t *written)
{
    fwd f;
    api_segbuf out = { NULL, 0, 0 };
    api_role *roles = NULL;
    ap_status st;
    size_t i;
    int syllable = 0;
    int any = 0;

    if (ctx == NULL || rules == NULL || nrules == 0 || written == NULL || (input == NULL && length > 0)
        || (output == NULL && capacity > 0)) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    *written = 0;
    for (i = 0; i < nrules; i++) {
        if (rules[i] == NULL) {
            return AP_ERR_INVALID_ARGUMENT;
        }
        syllable |= rules[i]->has_syllable;
        any |= rules[i]->ante_count > 0;
    }
    for (i = 0; i < length; i++) {
        if (input[i] >= ctx->seg_count) {
            return AP_ERR_INVALID_ARGUMENT;
        }
    }
    if (!any || length == 0) {
        if (length > capacity) {
            *written = length;
            return AP_ERR_BUFFER_TOO_SMALL;
        }
        if (length > 0) {
            memmove(output, input, length * sizeof(ap_seg));
        }
        *written = length;
        return AP_OK;
    }
    if (syllable) {
        roles = (api_role *)malloc(length * sizeof(api_role));
        if (roles == NULL) {
            return AP_ERR_OOM;
        }
        st = api_syllable_roles(ctx, input, length, rules[0]->max_onset, roles);
        if (st != AP_OK) {
            free(roles);
            return st;
        }
    }
    f.ctx = ctx;
    f.rule = rules[0];
    f.seq = input;
    f.n = length;
    f.roles = roles;
    f.roles_len = roles != NULL ? length : 0;
    f.out = &out;
    f.lit_count = 0;
    f.bearer_count = 0;
    st = forward_group(&f, rules, nrules);
    free(roles);
    if (st == AP_OK) {
        if (out.count > capacity) {
            *written = out.count;
            st = AP_ERR_BUFFER_TOO_SMALL;
        } else {
            if (out.count > 0) {
                memcpy(output, out.items, out.count * sizeof(ap_seg));
            }
            *written = out.count;
        }
    }
    api_segbuf_free(&out);
    return st;
}

ap_status ap_forward(
    ap_context *ctx, const ap_rule *rule, const ap_seg *input, size_t length,
    ap_seg *output, size_t capacity, size_t *written)
{
    if (rule == NULL) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    return forward_rules(ctx, &rule, 1, input, length, output, capacity, written);
}

ap_status ap_forward_group(
    ap_context *ctx, const ap_rule *const *rules, size_t count, const ap_seg *input, size_t length,
    ap_seg *output, size_t capacity, size_t *written)
{
    return forward_rules(ctx, rules, count, input, length, output, capacity, written);
}
