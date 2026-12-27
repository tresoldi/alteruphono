/* C99 tests for A3: probabilistic, optional, and sporadic rules, uncertain
 * polymorphic input propagation (ap_cascade_derive_prob / _dist), and
 * exact posterior-scored backward reconstruction (ap_cascade_antecedents_prob). */

#include "alteruphono.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static double dist_prob_of(ap_context *ctx, const ap_form_dist *d, const char *want)
{
    size_t i, n = ap_form_dist_count(d);
    for (i = 0; i < n; i++) {
        const ap_seg *s = NULL;
        size_t sl = 0;
        double p = 0.0, lp = 0.0;
        char *r = NULL;
        assert(ap_form_dist_get(d, i, &s, &sl, &p, &lp) == AP_OK);
        assert(ap_render_sequence(ctx, s, sl, &r) == AP_OK);
        if (strcmp(r, want) == 0) {
            ap_free(r);
            return p;
        }
        ap_free(r);
    }
    return 0.0;
}

int main(void)
{
    mk_registry *reg = NULL;
    const mk_system *sys = NULL;
    ap_context *ctx = NULL;
    ap_cascade *cas = NULL;
    ap_seg in1[32], in2[32];
    size_t n1 = 0, n2 = 0;
    ap_form_dist *dist = NULL;
    int complete = 0;
    double p_b, p_p, ent;

    assert(mk_registry_new_builtin(&reg) == MK_OK);
    assert(mk_registry_get_system(reg, "descriptive", &sys) == MK_OK);
    assert(ap_context_new(sys, NULL, &ctx, NULL) == AP_OK);

    /* 1. Optional lenition (p=0.7) + sporadic liquid dissimilation (p=0.2) */
    assert(ap_cascade_new("prob-rom", &cas) == AP_OK);
    assert(ap_cascade_add(cas, ctx, "p > b / V _ V", "len", NULL, NULL, NULL, NULL) == AP_OK);
    assert(ap_cascade_set_law_flags(cas, 0, AP_LAW_OPTIONAL) == AP_OK);
    assert(ap_cascade_set_law_prob(cas, 0, 0.7) == AP_OK);
    assert(ap_cascade_add(cas, ctx, "r > l / _ ... r", "liq", NULL, NULL, NULL, NULL) == AP_OK);
    assert(ap_cascade_set_law_flags(cas, 1, AP_LAW_SPORADIC) == AP_OK);
    assert(ap_cascade_set_law_prob(cas, 1, 0.2) == AP_OK);

    assert(ap_parse_sequence(ctx, "a p a", in1, 32, &n1, NULL) == AP_OK);
    assert(ap_cascade_derive_prob(ctx, cas, in1, n1, NULL, 0, 64, &dist) == AP_OK);
    assert(ap_form_dist_count(dist) == 2);
    p_b = dist_prob_of(ctx, dist, "a b a");
    p_p = dist_prob_of(ctx, dist, "a p a");
    assert(fabs(p_b - 0.7) < 1e-9);
    assert(fabs(p_p - 0.3) < 1e-9);
    ent = ap_form_dist_entropy(dist);
    assert(ent > 0.85 && ent < 0.90); /* H(0.7) = 0.8813 bits */
    ap_form_dist_free(dist);

    /* 2. Uncertain polymorphic input distribution: 0.6 "a p a" + 0.4 "a b a" */
    assert(ap_parse_sequence(ctx, "a b a", in2, 32, &n2, NULL) == AP_OK);
    {
        const ap_seg *forms[2] = {in1, in2};
        size_t lens[2] = {n1, n2};
        double priors[2] = {0.6, 0.4};
        assert(ap_cascade_derive_dist(ctx, cas, forms, lens, priors, 2, NULL, 0, 64, &dist) == AP_OK);
        /* P(a b a) = 0.6*0.7 + 0.4*1.0 = 0.82; P(a p a) = 0.6*0.3 = 0.18 */
        assert(fabs(dist_prob_of(ctx, dist, "a b a") - 0.82) < 1e-9);
        assert(fabs(dist_prob_of(ctx, dist, "a p a") - 0.18) < 1e-9);
        ap_form_dist_free(dist);
    }

    /* 3. Posterior-scored backward on attested "a b a":
     *    lik(a b a | a b a) = 1.0, lik(a b a | a p a) = 0.7 -> posteriors 1/1.7 and 0.7/1.7 */
    assert(ap_cascade_antecedents_prob(ctx, cas, in2, n2, NULL, 0, 0, 64, &dist, &complete) == AP_OK);
    assert(complete == 1);
    assert(ap_form_dist_count(dist) == 2);
    assert(fabs(dist_prob_of(ctx, dist, "a b a") - (1.0 / 1.7)) < 1e-6);
    assert(fabs(dist_prob_of(ctx, dist, "a p a") - (0.7 / 1.7)) < 1e-6);
    assert(ap_form_dist_entropy(dist) > 0.95);
    ap_form_dist_free(dist);

    /* 4. Attested "a p a" survives under optional law (unlike deterministic backward!) */
    assert(ap_cascade_antecedents_prob(ctx, cas, in1, n1, NULL, 0, 0, 64, &dist, &complete) == AP_OK);
    assert(ap_form_dist_count(dist) == 1);
    assert(fabs(dist_prob_of(ctx, dist, "a p a") - 1.0) < 1e-9);
    assert(ap_form_dist_entropy(dist) < 1e-9);
    ap_form_dist_free(dist);

    ap_cascade_free(cas);
    ap_context_free(ctx);
    mk_registry_free(reg);
    printf("test_prob_cascade: all assertions passed\n");
    return 0;
}
