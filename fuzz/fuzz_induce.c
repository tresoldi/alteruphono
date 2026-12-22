/* Law induction (I0a): the first line is a rule of the given cascade (may be
 * empty or invalid); every later line is "proto | attested", one cognate set
 * each (at most 12). The first byte's low bits choose the held-out fraction,
 * min_support and top; bit 3 asks for an explicit split of the first set;
 * bit 6 adds insertions to the kinds proposed (I1); bits 4 and 5 both set
 * (top 4) place the candidates and re-order the first two (I4), with a second
 * law "a > e / _ i" after the given one.
 * Two tiny classes make the class options reachable. */

#include "fuzz_common.h"

#include <stdio.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size);

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    static const char *const vowels[] = { "a", "e", "i", "o", "u" };
    static const char *const stops[] = { "p", "t", "k", "b", "d", "g" };
    ap_context *ctx = fuzz_context();
    char *text = fuzz_text(data, size), *line, *next;
    ap_cascade *c = NULL;
    ap_reflex_table *t = NULL;
    ap_class_pack *pack = NULL;
    ap_induction *ind = NULL;
    ap_induce_options o;
    unsigned flags = size ? data[0] : 0;
    size_t sets = 0;
    char id[8];
    const char *first = NULL;

    if (text == NULL) {
        return 0;
    }
    if (ap_cascade_new("fuzz", &c) != AP_OK || ap_reflex_table_new(&t) != AP_OK
        || ap_class_pack_new(64, &pack) != AP_OK) {
        goto done;
    }
    ap_class_pack_add(pack, "V", vowels, 5);
    ap_class_pack_add(pack, "STOP", stops, 6);
    line = text;
    next = strchr(line, '\n');
    if (next != NULL) {
        *next++ = '\0';
    }
    ap_cascade_add(c, ctx, line, "given", NULL, NULL, NULL, NULL);
    if ((flags & 48) == 48) {
        ap_cascade_add(c, ctx, "a > e / _ i", "second", NULL, NULL, NULL, NULL);
    }
    while (next != NULL && sets < 12) {
        char *bar;
        ap_seg p[24], a[24];
        size_t pl = 0, al = 0;
        line = next;
        next = strchr(line, '\n');
        if (next != NULL) {
            *next++ = '\0';
        }
        if ((bar = strchr(line, '|')) == NULL) {
            continue;
        }
        *bar = '\0';
        if (ap_parse_sequence(ctx, line, p, 24, &pl, NULL) != AP_OK || pl > 10
            || ap_parse_sequence(ctx, bar + 1, a, 24, &al, NULL) != AP_OK || al > 10) {
            continue;
        }
        snprintf(id, sizeof id, "s%02u", (unsigned)sets);
        if (ap_reflex_table_add(t, id, p, pl, a, al) == AP_OK) {
            sets++;
        }
    }
    ap_induce_options_init(&o);
    if ((flags & 48) == 48) {
        o.place = 1;
        o.reorder_top = 2;
        o.max_reorder = 1 + (flags & 3); /* also the evaluated = 0 path */
    }
    o.held_out_fraction = (double)(flags & 3) * 0.25;
    o.min_support = 1 + ((flags >> 2) & 1);
    o.top = 1 + ((flags >> 4) & 3);
    o.seed = flags;
    if (flags & 64) {
        o.kinds |= AP_INDUCE_INSERTION;
    }
    if ((flags & 68) == 68) { /* I3: runs, with insertions and min_support 2 */
        o.kinds |= AP_INDUCE_MULTI;
    }
    if ((flags & 192) == 192) { /* I2: merged laws, with insertions and bundles */
        o.kinds |= AP_INDUCE_MERGED;
    }
    if (flags & 128) { /* I2: bundles, beside the classes or (with bit 3) alone */
        o.environments = (flags & 8) ? AP_INDUCE_ENV_BUNDLES : AP_INDUCE_ENV_CLASSES | AP_INDUCE_ENV_BUNDLES;
    }
    first = "s00";
    if (ap_induce(ctx, c, t, (flags & 8) ? &first : NULL, (flags & 8) ? 1 : 0, pack, &o, &ind) == AP_OK) {
        size_t i, n = ap_induction_candidate_count(ind);
        for (i = 0; i < n; i++) {
            ap_induce_candidate cd;
            const char *const *ids;
            size_t k, m;
            const char *s, *l, *r;
            if (ap_induction_candidate(ind, i, &cd) != AP_OK) {
                abort();
            }
            ap_induction_candidate_sets(ind, i, AP_INDUCE_SUPPORT, &ids, &m);
            ap_induction_candidate_sets(ind, i, AP_INDUCE_HELD_OUT_BROKEN, &ids, &m);
            for (k = 0; k < ap_induction_occurrence_count(ind, cd.pattern); k++) {
                if (ap_induction_occurrence(ind, cd.pattern, k, &s, &l, &r) != AP_OK) {
                    abort();
                }
            }
            if (o.place) { /* I4 invariants */
                ap_induce_placement pl;
                ap_induce_reordering ro;
                size_t nl = ap_cascade_count(c), prev = 0, pos, law, seen = 0;
                if (ap_induction_candidate_placement(ind, i, &pl) != AP_OK || pl.position > nl || pl.tied < 1
                    || pl.tied > nl + 1) {
                    abort();
                }
                for (k = 0; k < pl.tied; k++) {
                    if (ap_induction_candidate_tied_position(ind, i, k, &pos) != AP_OK || pos > nl
                        || (k && pos <= prev)) {
                        abort();
                    }
                    prev = pos;
                }
                if (prev != pl.position) {
                    abort(); /* the best is the latest tying position */
                }
                if (ap_induction_candidate_reordering(ind, i, &ro) == AP_OK) {
                    if (i >= o.reorder_top || ro.interacting > nl) {
                        abort();
                    }
                    for (k = 0; ro.evaluated && k <= nl; k++) {
                        if (ap_induction_candidate_reorder_law(ind, i, k, &law) != AP_OK || law > nl
                            || (seen >> law & 1u)) {
                            abort();
                        }
                        seen |= (size_t)1 << law;
                    }
                    if (ro.evaluated && (ro.orders < 1 || ro.tied < 1 || ro.tied > ro.orders)) {
                        abort();
                    }
                } else if (i < o.reorder_top) {
                    abort();
                }
            }
        }
        for (i = 0; i < ap_induction_uninduced_count(ind); i++) {
            const char *d, *a, *const *ids;
            size_t m;
            ap_induction_uninduced(ind, i, &d, &a, &ids, &m);
        }
        ap_induction_free(ind);
    }
done:
    ap_class_pack_free(pack);
    ap_reflex_table_free(t);
    ap_cascade_free(c);
    free(text);
    return 0;
}
