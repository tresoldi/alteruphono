/* Real linguistic and simulated stress tests for:
 *  - AP_LAW_BLOCK_MORPHEME (tautomorphemic / morpheme-boundary-blocked laws)
 *  - ap_cascade_antecedents_latent (trace-licensed backward through vanished
 *    phonemes such as PIE laryngeals and fused morpheme boundaries "+ > :null:")
 *  - Syllabification domain boundaries across opaque "+"
 *  - Relative chronology of boundary-blocked laws before boundary fusion */

#include "alteruphono.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures = 0;

#define CHECK(cond, msg)                                                           \
    do {                                                                           \
        if (!(cond)) {                                                             \
            fprintf(stderr, "FAIL (%s:%d): %s\n", __FILE__, __LINE__, (msg));      \
            failures++;                                                            \
        }                                                                          \
    } while (0)

static ap_seg *parse_seq(ap_context *ctx, const char *s, size_t *len)
{
    ap_seg *buf = (ap_seg *)malloc(128 * sizeof(ap_seg));
    ap_diagnosis d;
    memset(&d, 0, sizeof(d));
    if (ap_parse_sequence(ctx, s, buf, 128, len, &d) != AP_OK) {
        free(buf);
        return NULL;
    }
    return buf;
}

static char *derive_str(ap_context *ctx, const ap_cascade *c, const char *form)
{
    size_t len = 0, out_len = 0, nst;
    ap_seg *in = parse_seq(ctx, form, &len);
    ap_derivation *der = NULL;
    const ap_seg *last = NULL;
    char *rendered = NULL;
    if (in == NULL) {
        return NULL;
    }
    if (ap_cascade_derive(ctx, c, in, len, &der) == AP_OK) {
        nst = ap_derivation_stage_count(der);
        ap_derivation_stage(der, nst - 1, &last, &out_len);
        ap_render_sequence(ctx, last, out_len, &rendered);
        ap_derivation_free(der);
    }
    free(in);
    return rendered;
}

static int cands_contain(ap_context *ctx, const ap_candidates *cands, const char *want)
{
    size_t i;
    for (i = 0; i < ap_candidates_count(cands); i++) {
        const ap_seg *s = NULL;
        size_t sl = 0;
        char *r = NULL;
        int match = 0;
        ap_candidates_get(cands, i, &s, &sl);
        if (ap_render_sequence(ctx, s, sl, &r) == AP_OK && r != NULL) {
            match = strcmp(r, want) == 0;
            ap_free(r);
        }
        if (match) {
            return 1;
        }
    }
    return 0;
}

/* ---- Real Case 1: PIE laryngeals (*h₁, *h₂, *h₃) ------------------------ */
static void test_pie_laryngeals(ap_context *ctx)
{
    ap_cascade *cas = NULL;
    ap_diagnosis diag;
    ap_seg *in = NULL;
    size_t len = 0;
    ap_candidates *cands = NULL;
    int complete = 0;
    char *out = NULL;

    memset(&diag, 0, sizeof(diag));
    CHECK(ap_cascade_new("PIE-laryngeals", &cas) == AP_OK, "pie cascade_new");
    CHECK(ap_cascade_add(cas, ctx, "e > a / h₂ _", "h2-color", "", "", "", &diag) == AP_OK, "add h2-color");
    CHECK(ap_cascade_add(cas, ctx, "e > o / h₃ _", "h3-color", "", "", "", &diag) == AP_OK, "add h3-color");
    CHECK(ap_cascade_add(cas, ctx, "V > @1[+long] / _ h₁|h₂|h₃ C", "comp-len", "", "", "", &diag) == AP_OK, "add comp-len");
    CHECK(ap_cascade_add(cas, ctx, "h₁|h₂|h₃ > :null:", "laryngeal-loss", "", "", "", &diag) == AP_OK, "add loss");

    /* Forward derivations */
    out = derive_str(ctx, cas, "h₂ e k");
    CHECK(out != NULL && strcmp(out, "a k") == 0, "h₂ e k > a k");
    ap_free(out);

    out = derive_str(ctx, cas, "a h₂ t h₃ e k");
    CHECK(out != NULL && strcmp(out, "aː t o k") == 0, "a h₂ t h₃ e k > aː t o k");
    ap_free(out);

    /* Latent backward from "a k": restores h₂ e k, refuses unlicensed h₂ a k / a h₂ k */
    in = parse_seq(ctx, "a k", &len);
    CHECK(ap_cascade_antecedents_latent(ctx, cas, in, len, NULL, 0, 1, 64, &cands, &complete) == AP_OK, "latent a k");
    CHECK(cands_contain(ctx, cands, "h₂ e k"), "a k recovers h₂ e k");
    CHECK(cands_contain(ctx, cands, "a k"), "a k keeps a k");
    CHECK(!cands_contain(ctx, cands, "h₂ a k"), "no unlicensed h₂ a k");
    CHECK(!cands_contain(ctx, cands, "a h₂ k"), "no unlicensed a h₂ k");
    CHECK(!cands_contain(ctx, cands, "h₁ a k"), "no unlicensed h₁ a k");
    CHECK(!cands_contain(ctx, cands, "h₃ a k"), "no unlicensed h₃ a k");
    ap_candidates_free(cands);
    free(in);

    /* Multi-latent backward from "aː t o k" (max_latents=2): recovers a h₂ t h₃ e k */
    in = parse_seq(ctx, "aː t o k", &len);
    CHECK(ap_cascade_antecedents_latent(ctx, cas, in, len, NULL, 0, 2, 128, &cands, &complete) == AP_OK, "latent aː t o k");
    CHECK(cands_contain(ctx, cands, "a h₂ t h₃ e k"), "aː t o k recovers a h₂ t h₃ e k");
    CHECK(cands_contain(ctx, cands, "a h₁ t h₃ e k"), "aː t o k recovers a h₁ t h₃ e k");
    CHECK(cands_contain(ctx, cands, "a h₃ t h₃ e k"), "aː t o k recovers a h₃ t h₃ e k");
    ap_candidates_free(cands);
    free(in);
    ap_cascade_free(cas);

    /* No trace, no insertion: standalone deletion without earlier conditioning rule */
    CHECK(ap_cascade_new("loss-only", &cas) == AP_OK, "loss-only cascade");
    CHECK(ap_cascade_add(cas, ctx, "h₂ > :null:", "loss", "", "", "", &diag) == AP_OK, "add loss");
    in = parse_seq(ctx, "a k", &len);
    CHECK(ap_cascade_antecedents_latent(ctx, cas, in, len, NULL, 0, 2, 64, &cands, &complete) == AP_OK, "loss-only latent");
    CHECK(ap_candidates_count(cands) == 1 && cands_contain(ctx, cands, "a k"), "no trace -> no insertion");
    ap_candidates_free(cands);
    free(in);
    ap_cascade_free(cas);
}

/* ---- Real Case 2: Morphology-blocked voicing + boundary fusion ---------- */
static void test_morphology_blocked_voicing(ap_context *ctx)
{
    ap_cascade *cas = NULL;
    ap_diagnosis diag;
    ap_seg *in = NULL;
    size_t len = 0;
    ap_candidates *cands = NULL;
    int complete = 0;
    unsigned int flags = 0;
    char *out = NULL;

    memset(&diag, 0, sizeof(diag));
    CHECK(ap_cascade_new("morph-block", &cas) == AP_OK, "morph-block cascade");
    CHECK(ap_cascade_add(cas, ctx, "p > b / V _ V", "voicing", "", "", "", &diag) == AP_OK, "add voicing");
    CHECK(ap_cascade_set_law_flags(cas, 0, AP_LAW_BLOCK_MORPHEME) == AP_OK, "set block_morpheme");
    CHECK(ap_cascade_law_flags(cas, 0, &flags) == AP_OK && flags == AP_LAW_BLOCK_MORPHEME, "get block_morpheme");
    CHECK(ap_cascade_add(cas, ctx, "+ > :null:", "fusion", "", "", "", &diag) == AP_OK, "add fusion");

    /* Forward: + protects p from voicing, then + fuses; intra-morphemic p still voices */
    out = derive_str(ctx, cas, "r e + p u t a");
    CHECK(out != NULL && strcmp(out, "r e p u t a") == 0, "re+puta > reputa (p blocked by +)");
    ap_free(out);

    out = derive_str(ctx, cas, "r e + p a p a");
    CHECK(out != NULL && strcmp(out, "r e p a b a") == 0, "re+papa > repaba (1st blocked, 2nd voiced)");
    ap_free(out);

    out = derive_str(ctx, cas, "l u p u");
    CHECK(out != NULL && strcmp(out, "l u b u") == 0, "lupu > lubu");
    ap_free(out);

    /* Trace-licensed backward from "r e p u t a": ONLY a vanished "+" licenses voiceless p! */
    in = parse_seq(ctx, "r e p u t a", &len);
    CHECK(ap_cascade_antecedents_latent(ctx, cas, in, len, NULL, 0, 1, 64, &cands, &complete) == AP_OK, "latent reputa");
    CHECK(cands_contain(ctx, cands, "r e + p u t a"), "reputa recovers vanished + before p");
    CHECK(cands_contain(ctx, cands, "r e p + u t a"), "reputa recovers vanished + after p");
    CHECK(!cands_contain(ctx, cands, "r e p u t a"), "bare reputa cannot derive reputa");
    CHECK(!cands_contain(ctx, cands, "r + e p u t a"), "unlicensed + elsewhere rejected");
    ap_candidates_free(cands);
    free(in);

    /* From "l u b u": voicing fired, so NO spurious "+" is invented */
    in = parse_seq(ctx, "l u b u", &len);
    CHECK(ap_cascade_antecedents_latent(ctx, cas, in, len, NULL, 0, 1, 64, &cands, &complete) == AP_OK, "latent lubu");
    CHECK(cands_contain(ctx, cands, "l u p u"), "lubu recovers lupu");
    CHECK(cands_contain(ctx, cands, "l u b u"), "lubu keeps lubu");
    CHECK(!cands_contain(ctx, cands, "l u + b u"), "lubu rejects spurious +");
    ap_candidates_free(cands);
    free(in);

    /* Relative chronology: voicing (0) MUST precede fusion (1) on {reputa, lupu} */
    {
        ap_reflex_table *tab = NULL;
        ap_chronology *ch = NULL;
        ap_seg *p1 = parse_seq(ctx, "r e + p u t a", &len);
        size_t l1 = len, l2 = 0, l3 = 0, l4 = 0;
        ap_seg *r1 = parse_seq(ctx, "r e p u t a", &l2);
        ap_seg *p2 = parse_seq(ctx, "l u p u", &l3);
        ap_seg *r2 = parse_seq(ctx, "l u b u", &l4);
        ap_precedence pr;
        CHECK(ap_reflex_table_new(&tab) == AP_OK, "reflex_table_new");
        CHECK(ap_reflex_table_add(tab, "reputa", p1, l1, r1, l2) == AP_OK, "add reputa");
        CHECK(ap_reflex_table_add(tab, "lupu", p2, l3, r2, l4) == AP_OK, "add lupu");
        CHECK(ap_chronology_infer(ctx, cas, tab, NULL, &ch) == AP_OK, "chronology_infer");
        CHECK(ap_chronology_given_score(ch) == 2 && ap_chronology_best_score(ch) == 2, "given order optimal (2/2)");
        CHECK(ap_chronology_precedence_count(ch) == 1, "1 pair");
        CHECK(ap_chronology_precedence(ch, 0, &pr) == AP_OK, "prec get");
        CHECK(pr.established == 1 && pr.earlier == 0 && pr.later == 1 && pr.margin == 1 && pr.in_given_order == 1,
              "voicing strictly precedes fusion (counterbleeding/counterfeeding)");
        ap_chronology_free(ch);
        ap_reflex_table_free(tab);
        free(p1);
        free(r1);
        free(p2);
        free(r2);
    }
    ap_cascade_free(cas);
}

/* ---- Real Case 3: Syllabification domain across opaque "+" -------------- */
static void test_syllable_opaque_morpheme(ap_context *ctx)
{
    ap_cascade *c_trans = NULL, *c_block = NULL;
    ap_diagnosis diag;
    char *out = NULL;

    memset(&diag, 0, sizeof(diag));
    CHECK(ap_cascade_new("trans", &c_trans) == AP_OK, "trans cascade");
    CHECK(ap_cascade_add(c_trans, ctx, "b > p / _.coda", "devoice", "", "", "", &diag) == AP_OK, "add devoice trans");
    out = derive_str(ctx, c_trans, "s u b + a r k");
    CHECK(out != NULL && strcmp(out, "s u b + a r k") == 0, "transparent + resyllabifies b as onset (su.bark)");
    ap_free(out);
    ap_cascade_free(c_trans);

    CHECK(ap_cascade_new("block", &c_block) == AP_OK, "block cascade");
    CHECK(ap_cascade_add(c_block, ctx, "b > p / _.coda", "devoice", "", "", "", &diag) == AP_OK, "add devoice block");
    CHECK(ap_cascade_set_law_flags(c_block, 0, AP_LAW_BLOCK_MORPHEME) == AP_OK, "set block_morpheme on coda");
    out = derive_str(ctx, c_block, "s u b + a r k");
    CHECK(out != NULL && strcmp(out, "s u p + a r k") == 0, "opaque + keeps b in coda (sub.ark > sup+ark)");
    ap_free(out);
    ap_cascade_free(c_block);
}

/* ---- Real Case 4: Germanic opaque umlaut + final -i loss ---------------- */
static void test_opaque_umlaut(ap_context *ctx)
{
    ap_cascade *cas = NULL;
    ap_diagnosis diag;
    ap_seg *in = NULL;
    size_t len = 0;
    ap_candidates *cands = NULL;
    int complete = 0;
    char *out = NULL;

    memset(&diag, 0, sizeof(diag));
    CHECK(ap_cascade_new("umlaut", &cas) == AP_OK, "umlaut cascade");
    CHECK(ap_cascade_add(cas, ctx, "u > y / _ C C i", "umlaut", "", "", "", &diag) == AP_OK, "add umlaut");
    CHECK(ap_cascade_add(cas, ctx, "i > :null: / _ #", "apocope", "", "", "", &diag) == AP_OK, "add apocope");

    out = derive_str(ctx, cas, "g u s t i");
    CHECK(out != NULL && strcmp(out, "g y s t") == 0, "gusti > gyst");
    ap_free(out);

    in = parse_seq(ctx, "g y s t", &len);
    CHECK(ap_cascade_antecedents_latent(ctx, cas, in, len, NULL, 0, 1, 64, &cands, &complete) == AP_OK, "umlaut backward");
    CHECK(cands_contain(ctx, cands, "g u s t i"), "gyst restores lost trigger gusti");
    ap_candidates_free(cands);
    free(in);
    ap_cascade_free(cas);
}

/* ---- Simulated Stress Test: 120 random proto-forms across 4 cascades ---- */
static uint64_t sm64(uint64_t *state)
{
    uint64_t z = (*state += 0x9E3779B97F4A7C15ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}

static void test_simulated_cascades(ap_context *ctx)
{
    static const char *const cons[] = { "p", "t", "k", "m", "n", "s", "l", "r" };
    static const char *const vows[] = { "a", "e", "i", "o", "u" };
    uint64_t rng = 0x20261226A1B2C3D4ull;
    size_t total_tested = 0, total_sound = 0, total_cands = 0, recovered_laryngeal = 0, recovered_morph = 0;
    size_t trial;
    ap_diagnosis diag;
    ap_cascade *c_lar = NULL, *c_mor = NULL;

    memset(&diag, 0, sizeof(diag));
    /* Simulated Cascade A: laryngeal coloring + lengthening + loss */
    CHECK(ap_cascade_new("sim-lar", &c_lar) == AP_OK, "sim-lar new");
    CHECK(ap_cascade_add(c_lar, ctx, "e > a / h₂ _", "c2", "", "", "", &diag) == AP_OK, "sim c2");
    CHECK(ap_cascade_add(c_lar, ctx, "e > o / h₃ _", "c3", "", "", "", &diag) == AP_OK, "sim c3");
    CHECK(ap_cascade_add(c_lar, ctx, "h₂|h₃ > :null:", "loss", "", "", "", &diag) == AP_OK, "sim loss");

    /* Simulated Cascade B: boundary-blocked intervocalic voicing + fusion */
    CHECK(ap_cascade_new("sim-mor", &c_mor) == AP_OK, "sim-mor new");
    CHECK(ap_cascade_add(c_mor, ctx, "p > b / V _ V", "v", "", "", "", &diag) == AP_OK, "sim v");
    CHECK(ap_cascade_set_law_flags(c_mor, 0, AP_LAW_BLOCK_MORPHEME) == AP_OK, "sim block");
    CHECK(ap_cascade_add(c_mor, ctx, "+ > :null:", "f", "", "", "", &diag) == AP_OK, "sim f");

    /* 60 simulated laryngeal words: h₂/h₃ + e + C + V (+ C) */
    for (trial = 0; trial < 60; trial++) {
        char proto[128];
        const char *lar = (sm64(&rng) & 1u) ? "h₂" : "h₃";
        const char *c1 = cons[sm64(&rng) % 8];
        const char *v2 = vows[sm64(&rng) % 5];
        const char *c2 = cons[sm64(&rng) % 8];
        char *daughter;
        ap_seg *dseg;
        size_t dlen = 0, ci;
        ap_candidates *cands = NULL;
        int complete = 0;

        snprintf(proto, sizeof(proto), "%s e %s %s %s", lar, c1, v2, c2);
        daughter = derive_str(ctx, c_lar, proto);
        CHECK(daughter != NULL, "sim-lar derive");
        dseg = parse_seq(ctx, daughter, &dlen);
        CHECK(ap_cascade_antecedents_latent(ctx, c_lar, dseg, dlen, NULL, 0, 1, 64, &cands, &complete) == AP_OK,
              "sim-lar latent");
        total_tested++;
        if (cands_contain(ctx, cands, proto)) {
            recovered_laryngeal++;
        }
        /* Verify 100% forward soundness of every single candidate */
        for (ci = 0; ci < ap_candidates_count(cands); ci++) {
            const ap_seg *cs = NULL;
            size_t cl = 0;
            char *crend = NULL, *re_d = NULL;
            ap_candidates_get(cands, ci, &cs, &cl);
            ap_render_sequence(ctx, cs, cl, &crend);
            re_d = derive_str(ctx, c_lar, crend);
            total_cands++;
            if (re_d != NULL && strcmp(re_d, daughter) == 0) {
                total_sound++;
            } else {
                CHECK(0, "sim-lar candidate failed forward soundness");
            }
            ap_free(re_d);
            ap_free(crend);
        }
        ap_candidates_free(cands);
        free(dseg);
        ap_free(daughter);
    }

    /* 60 simulated morphology-blocked words: C V + p V C */
    for (trial = 0; trial < 60; trial++) {
        char proto[128];
        const char *c1 = cons[sm64(&rng) % 8];
        const char *v1 = vows[sm64(&rng) % 5];
        const char *v2 = vows[sm64(&rng) % 5];
        const char *c2 = cons[sm64(&rng) % 8];
        char *daughter;
        ap_seg *dseg;
        size_t dlen = 0, ci;
        ap_candidates *cands = NULL;
        int complete = 0;

        snprintf(proto, sizeof(proto), "%s %s + p %s %s", c1, v1, v2, c2);
        daughter = derive_str(ctx, c_mor, proto);
        CHECK(daughter != NULL, "sim-mor derive");
        dseg = parse_seq(ctx, daughter, &dlen);
        CHECK(ap_cascade_antecedents_latent(ctx, c_mor, dseg, dlen, NULL, 0, 1, 64, &cands, &complete) == AP_OK,
              "sim-mor latent");
        total_tested++;
        if (cands_contain(ctx, cands, proto)) {
            recovered_morph++;
        }
        for (ci = 0; ci < ap_candidates_count(cands); ci++) {
            const ap_seg *cs = NULL;
            size_t cl = 0;
            char *crend = NULL, *re_d = NULL;
            ap_candidates_get(cands, ci, &cs, &cl);
            ap_render_sequence(ctx, cs, cl, &crend);
            re_d = derive_str(ctx, c_mor, crend);
            total_cands++;
            if (re_d != NULL && strcmp(re_d, daughter) == 0) {
                total_sound++;
            } else {
                CHECK(0, "sim-mor candidate failed forward soundness");
            }
            ap_free(re_d);
            ap_free(crend);
        }
        ap_candidates_free(cands);
        free(dseg);
        ap_free(daughter);
    }

    CHECK(total_tested == 120, "120 simulated forms tested");
    CHECK(total_sound == total_cands && total_cands > 0, "100% candidate forward soundness");
    CHECK(recovered_laryngeal == 60, "60/60 simulated laryngeal protos recovered");
    CHECK(recovered_morph == 60, "60/60 simulated boundary-blocked protos recovered");

    ap_cascade_free(c_lar);
    ap_cascade_free(c_mor);
}

int main(void)
{
    mk_registry *reg = NULL;
    const mk_system *sys = NULL;
    ap_context *ctx = NULL;
    if (mk_registry_new_builtin(&reg) != MK_OK
        || mk_registry_get_system(reg, "descriptive", &sys) != MK_OK
        || ap_context_new(sys, NULL, &ctx, NULL) != AP_OK) {
        fprintf(stderr, "failed to create context\n");
        mk_registry_free(reg);
        return 1;
    }
    test_pie_laryngeals(ctx);
    test_morphology_blocked_voicing(ctx);
    test_syllable_opaque_morpheme(ctx);
    test_opaque_umlaut(ctx);
    test_simulated_cascades(ctx);
    ap_context_free(ctx);
    mk_registry_free(reg);
    if (failures > 0) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("test_latents_morphology: ok\n");
    return 0;
}
