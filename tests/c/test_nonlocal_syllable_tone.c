/* C99 tests for A1: non-local `...` contexts (Grassmann's Law, Dahl's Law,
 * liquid dissimilation, vowel harmony, morpheme-blocked `...`), syllable
 * openness/stress predicates (`_.open`, `_.closed`, `_.stressed`,
 * `_.unstressed`, `_.open.stressed`), and tonogenesis / Yin-Yang register
 * splits with trace-licensed latent backward recovery. */

#include "alteruphono.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void assert_fwd(ap_context *ctx, const char *seq_s, const char *rule_s, const char *want)
{
    ap_rule *rule = NULL;
    ap_seg in[64], out[128];
    size_t in_n = 0, out_n = 0;
    char *rendered = NULL;

    assert(ap_rule_parse(ctx, rule_s, &rule, NULL) == AP_OK);
    assert(ap_parse_sequence(ctx, seq_s, in, 64, &in_n, NULL) == AP_OK);
    assert(ap_forward(ctx, rule, in, in_n, out, 128, &out_n) == AP_OK);
    assert(ap_render_sequence(ctx, out, out_n, &rendered) == AP_OK);
    if (strcmp(rendered, want) != 0) {
        fprintf(stderr, "FWD MISMATCH on '%s' with '%s': got '%s', want '%s'\n",
                seq_s, rule_s, rendered, want);
        assert(0);
    }
    ap_free(rendered);
    ap_rule_free(rule);
}

static char *derive_str(ap_context *ctx, const ap_cascade *cas, const char *form)
{
    ap_seg in[64];
    size_t in_n = 0, out_n = 0, nst;
    ap_derivation *der = NULL;
    const ap_seg *last = NULL;
    char *rendered = NULL;

    assert(ap_parse_sequence(ctx, form, in, 64, &in_n, NULL) == AP_OK);
    assert(ap_cascade_derive(ctx, cas, in, in_n, &der) == AP_OK);
    nst = ap_derivation_stage_count(der);
    assert(ap_derivation_stage(der, nst - 1, &last, &out_n) == AP_OK);
    assert(ap_render_sequence(ctx, last, out_n, &rendered) == AP_OK);
    ap_derivation_free(der);
    return rendered;
}

static int bwd_contains(ap_context *ctx, const char *seq_s, const char *rule_s, const char *needle)
{
    ap_rule *rule = NULL;
    ap_seg in[64];
    size_t in_n = 0, i, n;
    ap_candidates *cands = NULL;
    int found = 0;

    assert(ap_rule_parse(ctx, rule_s, &rule, NULL) == AP_OK);
    assert(ap_parse_sequence(ctx, seq_s, in, 64, &in_n, NULL) == AP_OK);
    assert(ap_backward(ctx, rule, in, in_n, &cands) == AP_OK);
    n = ap_candidates_count(cands);
    for (i = 0; i < n; i++) {
        const ap_seg *s = NULL;
        size_t sl = 0;
        char *r = NULL;
        assert(ap_candidates_get(cands, i, &s, &sl) == AP_OK);
        assert(ap_render_sequence(ctx, s, sl, &r) == AP_OK);
        if (strcmp(r, needle) == 0) {
            found = 1;
        }
        ap_free(r);
    }
    ap_candidates_free(cands);
    ap_rule_free(rule);
    return found;
}

static int cascade_ant_contains(
    ap_context *ctx, const ap_cascade *cas, const char *target_s,
    size_t max_latents, const char *needle)
{
    ap_seg t[64];
    size_t tn = 0, i, n;
    ap_candidates *ants = NULL;
    int complete = 0, found = 0;

    assert(ap_parse_sequence(ctx, target_s, t, 64, &tn, NULL) == AP_OK);
    assert(ap_cascade_antecedents_latent(ctx, cas, t, tn, NULL, 0, max_latents, 64,
                                         &ants, &complete) == AP_OK);
    n = ap_candidates_count(ants);
    for (i = 0; i < n; i++) {
        const ap_seg *s = NULL;
        size_t sl = 0;
        char *r = NULL;
        assert(ap_candidates_get(ants, i, &s, &sl) == AP_OK);
        assert(ap_render_sequence(ctx, s, sl, &r) == AP_OK);
        if (strcmp(r, needle) == 0) {
            found = 1;
        }
        ap_free(r);
    }
    ap_candidates_free(ants);
    return found;
}

static void test_nonlocal_contexts(ap_context *ctx)
{
    ap_cascade *cas = NULL;
    char *out = NULL;

    /* 1. Grassmann's Law (Greek/Sanskrit aspirate dissimilation) */
    assert_fwd(ctx, "# tʰ i tʰ eː m i #",
               "C[+aspirated] > @1[-aspirated] / _ ... C[+aspirated]",
               "# t i tʰ eː m i #");
    assert_fwd(ctx, "# tʰ eː m i #",
               "C[+aspirated] > @1[-aspirated] / _ ... C[+aspirated]",
               "# tʰ eː m i #");
    assert(bwd_contains(ctx, "# t i tʰ eː m i #",
                        "C[+aspirated] > @1[-aspirated] / _ ... C[+aspirated]",
                        "# tʰ i tʰ eː m i #"));

    /* 2. Dahl's Law (Bantu non-local voicing dissimilation) */
    assert_fwd(ctx, "# k e k a #", "k > ɣ / _ ... C[-voiced]", "# ɣ e k a #");
    assert_fwd(ctx, "# k e g a #", "k > ɣ / _ ... C[-voiced]", "# k e g a #");
    assert(bwd_contains(ctx, "# ɣ e k a #", "k > ɣ / _ ... C[-voiced]", "# k e k a #"));

    /* 3. Liquid dissimilation (Latin -> Spanish) */
    assert_fwd(ctx, "# p e r e g r i n u #", "r > l / _ ... r", "# p e l e g r i n u #");
    assert(bwd_contains(ctx, "# p e l e g r i n u #", "r > l / _ ... r", "# p e r e g r i n u #"));

    /* 4. Long-distance vowel harmony (left `...` context) */
    assert_fwd(ctx, "# e k t a #", "a > e / e ... _", "# e k t e #");
    assert(bwd_contains(ctx, "# e k t e #", "a > e / e ... _", "# e k t a #"));

    /* 5. Morpheme-boundary blocking prevents `...` from crossing `+` */
    assert(ap_cascade_new("mb-nonlocal", &cas) == AP_OK);
    assert(ap_cascade_add(cas, ctx, "r > l / _ ... r", "liq", NULL, NULL, NULL, NULL) == AP_OK);
    assert(ap_cascade_set_law_flags(cas, 0, AP_LAW_BLOCK_MORPHEME) == AP_OK);
    assert(ap_cascade_add(cas, ctx, "+ > :null:", "fuse", NULL, NULL, NULL, NULL) == AP_OK);

    out = derive_str(ctx, cas, "p e r + r i");
    assert(strcmp(out, "p e r r i") == 0);
    ap_free(out);

    out = derive_str(ctx, cas, "p e r i r i");
    assert(strcmp(out, "p e l i r i") == 0);
    ap_free(out);
    ap_cascade_free(cas);
}

static void test_syllable_open_closed_stressed(ap_context *ctx)
{
    ap_cascade *cas = NULL;

    /* Italian open-stressed diphthongization: ˈɛ > j ˈe in open stressed syllable only */
    assert_fwd(ctx, "# p ˈɛ d e #", "ˈɛ > j ˈe / _.open.stressed", "# p j ˈe d e #");
    assert_fwd(ctx, "# f ˈɛ r r o #", "ˈɛ > j ˈe / _.open.stressed", "# f ˈɛ r r o #");
    assert_fwd(ctx, "# p ɛ d ˈaː l e #", "V[+open-mid,+front,-rounded] > j e / _.open.stressed",
               "# p ɛ d ˈaː l e #");
    assert_fwd(ctx, "# p ˈɛ d e #", "V[+open-mid,+front,-rounded] > j e / _.open.stressed",
               "# p j e d e #");

    /* Closed syllable shortening: aː > a / _.closed */
    assert_fwd(ctx, "# k aː r t a #", "aː > a / _.closed", "# k a r t a #");
    assert_fwd(ctx, "# k aː r a #", "aː > a / _.closed", "# k aː r a #");

    /* Unstressed vowel reduction: a > ə / _.unstressed */
    assert_fwd(ctx, "# ˈa m a #", "V[+open] > ə / _.unstressed", "# ˈa m ə #");

    /* Verified backward on open-stressed diphthongization */
    assert(ap_cascade_new("it-diph", &cas) == AP_OK);
    assert(ap_cascade_add(cas, ctx, "ˈɛ > j ˈe / _.open.stressed", "diph", NULL, NULL, NULL, NULL) == AP_OK);
    assert(cascade_ant_contains(ctx, cas, "p j ˈe d e", 0, "p ˈɛ d e"));
    ap_cascade_free(cas);
}

static void test_tonogenesis_and_register_split(ap_context *ctx)
{
    ap_cascade *cas = NULL;
    char *out = NULL;

    /* Classic Asian tonogenesis + Yin/Yang voicing register split */
    assert(ap_cascade_new("sinitic-tono", &cas) == AP_OK);
    assert(ap_cascade_add(cas, ctx, "V[+tone_55] > @1[+tone_21] / C[+voiced] _", "yang-reg",
                          NULL, NULL, NULL, NULL) == AP_OK);
    assert(ap_cascade_add(cas, ctx, "{b|d|g} > {p|t|k}", "devoice", NULL, NULL, NULL, NULL) == AP_OK);
    assert(ap_cascade_add(cas, ctx, "V > @1[+rising] / _ ʔ", "glottal-rise", NULL, NULL, NULL, NULL) == AP_OK);
    assert(ap_cascade_add(cas, ctx, "V > @1[+falling] / _ h", "fric-fall", NULL, NULL, NULL, NULL) == AP_OK);
    assert(ap_cascade_add(cas, ctx, "ʔ|h > :null:", "coda-loss", NULL, NULL, NULL, NULL) == AP_OK);

    out = derive_str(ctx, cas, "b a⁵⁵");
    assert(strcmp(out, "p a²¹") == 0);
    ap_free(out);

    out = derive_str(ctx, cas, "p a⁵⁵");
    assert(strcmp(out, "p a⁵⁵") == 0);
    ap_free(out);

    /* Backward recovers voiced initial b a⁵⁵ from devoiced p a²¹ */
    assert(cascade_ant_contains(ctx, cas, "p a²¹", 0, "b a⁵⁵"));

    /* Trace-licensed latent backward recovers vanished coda ʔ from rising ǎ and h from falling â */
    assert(cascade_ant_contains(ctx, cas, "p ǎ", 1, "p a ʔ"));
    assert(cascade_ant_contains(ctx, cas, "p â", 1, "p a h"));

    ap_cascade_free(cas);
}

int main(void)
{
    mk_registry *reg = NULL;
    const mk_system *sys = NULL;
    ap_context *ctx = NULL;
    assert(mk_registry_new_builtin(&reg) == MK_OK);
    assert(mk_registry_get_system(reg, "descriptive", &sys) == MK_OK);
    assert(ap_context_new(sys, NULL, &ctx, NULL) == AP_OK);
    test_nonlocal_contexts(ctx);
    test_syllable_open_closed_stressed(ctx);
    test_tonogenesis_and_register_split(ctx);
    ap_context_free(ctx);
    mk_registry_free(reg);
    printf("test_nonlocal_syllable_tone: all assertions passed\n");
    return 0;
}
