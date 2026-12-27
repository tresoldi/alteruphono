/* C99 tests for A2: ap_diagnose_rule (naturalness probability, binary entropy
 * uncertainty, telescoping detection, and optional empirical model updating). */

#include "alteruphono.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    mk_registry *reg = NULL;
    const mk_system *sys = NULL;
    ap_context *ctx = NULL;
    ap_rule_diagnosis d_len, d_fort, d_tele_ph, d_tele_ks, d_del_h, d_del_p, d_uncond;

    assert(mk_registry_new_builtin(&reg) == MK_OK);
    assert(mk_registry_get_system(reg, "descriptive", &sys) == MK_OK);
    assert(ap_context_new(sys, NULL, &ctx, NULL) == AP_OK);

    /* 1. Single-step conditioned lenition: high P(natural), not telescoped */
    assert(ap_diagnose_rule(ctx, "p > b / V _ V", NULL, &d_len) == AP_OK);
    assert(d_len.valid == 1);
    assert(d_len.has_context == 1);
    assert(d_len.direction == 1);
    assert(d_len.likely_telescoped == 0);
    assert(d_len.naturalness_prob > 0.70);
    assert(d_len.uncertainty >= 0.0 && d_len.uncertainty <= 1.0);

    /* 2. Reverse fortition (v > p): unnatural, lower probability than lenition */
    assert(ap_diagnose_rule(ctx, "v > p", NULL, &d_fort) == AP_OK);
    assert(d_fort.direction == -1);
    assert(d_fort.naturalness_prob < d_len.naturalness_prob);
    assert(d_fort.naturalness_prob < 0.45);

    /* 3. Telescoped changes: p > h (suggests p > f > h) and k > s (suggests k > tʃ > s) */
    assert(ap_diagnose_rule(ctx, "p > h", NULL, &d_tele_ph) == AP_OK);
    assert(d_tele_ph.likely_telescoped == 1);
    assert(strstr(d_tele_ph.suggested_intermediate, "f") != NULL);
    assert(d_tele_ph.naturalness_prob < d_len.naturalness_prob);

    assert(ap_diagnose_rule(ctx, "k > s / _ i", NULL, &d_tele_ks) == AP_OK);
    assert(d_tele_ks.likely_telescoped == 1);
    assert(strstr(d_tele_ks.suggested_intermediate, "tʃ") != NULL);

    /* 4. Deletion: glottal h > :null: natural single-step vs stop p > :null: telescoped */
    assert(ap_diagnose_rule(ctx, "h > :null:", NULL, &d_del_h) == AP_OK);
    assert(d_del_h.is_deletion == 1);
    assert(d_del_h.likely_telescoped == 0);
    assert(d_del_h.naturalness_prob > 0.65);

    assert(ap_diagnose_rule(ctx, "p > :null:", NULL, &d_del_p) == AP_OK);
    assert(d_del_p.is_deletion == 1);
    assert(d_del_p.likely_telescoped == 1);
    assert(d_del_p.naturalness_prob < d_del_h.naturalness_prob);

    /* 5. Neutral unconditioned shift: carries explicit high uncertainty */
    assert(ap_diagnose_rule(ctx, "e > a", NULL, &d_uncond) == AP_OK);
    assert(d_uncond.direction == 0);
    assert(d_uncond.uncertainty > 0.70);

    ap_context_free(ctx);
    mk_registry_free(reg);
    printf("test_diagnose: all assertions passed\n");
    return 0;
}
