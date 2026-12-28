/* Native C test exercising every WebAssembly adapter entry point directly. */

#include <assert.h>
#include <stdio.h>
#include <string.h>

extern const char *alteruphono_version(void);
extern void alteruphono_free(char *text);
extern char *alteruphono_build_info(void);
extern char *alteruphono_validate(const char *rule_text);
extern char *alteruphono_features(const char *grapheme);
extern char *alteruphono_distance(const char *a, const char *b);
extern char *alteruphono_forward(const char *rule_text, const char *sequence);
extern char *alteruphono_backward(const char *rule_text, const char *sequence);
extern char *alteruphono_derive(const char *rules_text, const char *form);
extern char *alteruphono_derive_tagged(const char *rules_text, const char *form,
                                       const char *tags_text);
extern char *alteruphono_derive_prob(const char *rules_text, const char *form,
                                     const char *tags_text, int max_states);
extern char *alteruphono_derive_dist(const char *rules_text, const char *forms_text,
                                     const char *tags_text, int max_states);
extern char *alteruphono_antecedents(const char *rules_text, const char *reflex, int limit);
extern char *alteruphono_antecedents_latent(const char *rules_text, const char *reflex,
                                            int max_latents, int limit);
extern char *alteruphono_antecedents_prob(const char *rules_text, const char *reflex,
                                          const char *tags_text, int max_latents, int limit);
extern char *alteruphono_check(const char *rules_text, const char *proto, const char *attested);
extern char *alteruphono_check_tagged(const char *rules_text, const char *proto,
                                      const char *attested, const char *tags_text);
extern char *alteruphono_audit(const char *rules_text, const char *pairs_text);
extern char *alteruphono_infer_chronology(const char *rules_text, const char *pairs_text,
                                          int max_exhaustive);
extern char *alteruphono_replay_window(const char *rule_text, const char *input_tokens,
                                       const char *expected_tokens);
extern char *alteruphono_diagnose_rule(const char *rule_text);

int main(void)
{
    char *s;

    assert(alteruphono_version() != NULL && strlen(alteruphono_version()) > 0);

    s = alteruphono_build_info();
    assert(s != NULL && strstr(s, "\"ok\":true") != NULL
           && strstr(s, "\"merkmal_data_profile\":\"cc-by\"") != NULL);
    alteruphono_free(s);

    s = alteruphono_validate("p > b / V _ V");
    assert(s != NULL && strstr(s, "\"valid\":true") != NULL);
    alteruphono_free(s);

    s = alteruphono_validate("not a rule");
    assert(s != NULL && strstr(s, "\"valid\":false") != NULL);
    alteruphono_free(s);

    s = alteruphono_features("p");
    assert(s != NULL && strstr(s, "\"bilabial\"") != NULL && strstr(s, "\"stop\"") != NULL);
    alteruphono_free(s);

    s = alteruphono_distance("p", "b");
    assert(s != NULL && strstr(s, "\"comparable\":true") != NULL);
    alteruphono_free(s);

    s = alteruphono_forward("p > b / V _ V", "# a p a #");
    assert(s != NULL && strstr(s, "\"output\":\"# a b a #\"") != NULL);
    alteruphono_free(s);

    s = alteruphono_backward("p > b / V _ V", "# a b a #");
    assert(s != NULL && strstr(s, "# a p a #") != NULL);
    alteruphono_free(s);

    /* Feature bundle rule starting with `[` must NOT be confused with a directive */
    s = alteruphono_derive("[voiceless,bilabial,stop] > b / V _ V", "a p a");
    assert(s != NULL && strstr(s, "\"ok\":true") != NULL && strstr(s, "\"form\":\"a b a\"") != NULL);
    alteruphono_free(s);

    /* max_onset directive (Cusco Quechua coda weakening) */
    s = alteruphono_derive("@max_onset 1\np > ɸ / _.coda\n", "a p j a");
    assert(s != NULL && strstr(s, "\"ok\":true") != NULL && strstr(s, "\"form\":\"a ɸ j a\"") != NULL);
    alteruphono_free(s);

    s = alteruphono_derive("[max-onset=1]\np > ɸ / _.coda\n", "a p j a");
    assert(s != NULL && strstr(s, "\"ok\":true") != NULL && strstr(s, "\"form\":\"a ɸ j a\"") != NULL);
    alteruphono_free(s);

    /* Morphological tags: [only=...] and [unless=...] */
    s = alteruphono_derive_tagged("[only=literary] p > f / _ u\n[unless=learned] t > d / V _ V\n",
                                  "p u t a", "literary");
    assert(s != NULL && strstr(s, "\"ok\":true") != NULL && strstr(s, "\"form\":\"f u d a\"") != NULL);
    alteruphono_free(s);

    s = alteruphono_derive_tagged("[only=literary] p > f / _ u\n[unless=learned] t > d / V _ V\n",
                                  "p u t a", "learned");
    assert(s != NULL && strstr(s, "\"ok\":true") != NULL && strstr(s, "\"form\":\"p u t a\"") != NULL);
    alteruphono_free(s);

    /* Probabilistic forward derivation ([optional][prob=0.6]) */
    s = alteruphono_derive_prob("[optional][prob=0.6] p > f / _ u\n", "p u", "", 64);
    assert(s != NULL && strstr(s, "\"ok\":true") != NULL
           && strstr(s, "\"form\":\"f u\",\"prob\":0.600000") != NULL
           && strstr(s, "\"form\":\"p u\",\"prob\":0.400000") != NULL
           && strstr(s, "\"entropy_bits\":0.970951") != NULL);
    alteruphono_free(s);

    /* Uncertain input distribution propagation (derive_dist) */
    s = alteruphono_derive_dist("k > ʔ\nt > k\n", "k a i\t0.5\nt a p u\t0.5\n", "", 64);
    assert(s != NULL && strstr(s, "\"ok\":true") != NULL
           && strstr(s, "\"form\":\"ʔ a i\",\"prob\":0.500000") != NULL
           && strstr(s, "\"form\":\"k a p u\",\"prob\":0.500000") != NULL
           && strstr(s, "\"entropy_bits\":1.000000") != NULL);
    alteruphono_free(s);

    /* Antecedents (deterministic, latent, and probabilistic posterior) */
    s = alteruphono_antecedents("p > b / V _ V", "a b a", 16);
    assert(s != NULL && strstr(s, "\"complete\":true") != NULL && strstr(s, "\"a p a\"") != NULL);
    alteruphono_free(s);

    s = alteruphono_antecedents_latent("e > a / h₂ _\nh₂ > :null:\n", "a k", 1, 32);
    assert(s != NULL && strstr(s, "\"ok\":true") != NULL && strstr(s, "\"h₂ e k\"") != NULL);
    alteruphono_free(s);

    s = alteruphono_antecedents_latent("[block-morpheme] p > b / V _ V\n+ > :null:\n",
                                       "r e p u t a", 1, 32);
    assert(s != NULL && strstr(s, "\"ok\":true") != NULL && strstr(s, "\"r e + p u t a\"") != NULL
           && strstr(s, "\"r e p u t a\"") == NULL);
    alteruphono_free(s);

    s = alteruphono_antecedents_prob("e > a / h₂ _\nh₂ > :null:\n", "a k", "", 1, 32);
    assert(s != NULL && strstr(s, "\"ok\":true") != NULL
           && strstr(s, "\"complete\":true") != NULL
           && strstr(s, "\"form\":\"h₂ e k\",\"prob\":0.500000") != NULL
           && strstr(s, "\"entropy_bits\":1.000000") != NULL);
    alteruphono_free(s);

    /* Check & check_tagged (gap=0.55) */
    s = alteruphono_check("p > b / V _ V", "a p a", "a b a");
    assert(s != NULL && strstr(s, "\"regular\":true") != NULL
           && strstr(s, "\"gap\":0.55") != NULL);
    alteruphono_free(s);

    s = alteruphono_check_tagged("[unless=learned] p > b / V _ V", "a p a", "a p a", "learned");
    assert(s != NULL && strstr(s, "\"regular\":true") != NULL);
    alteruphono_free(s);

    /* Cascade audit */
    s = alteruphono_audit("[id=len] p > b / V _ V\n[id=idle] q > χ\n",
                          "w1\ta p a\ta b a\nw2\ta k a\ta g a\n");
    assert(s != NULL && strstr(s, "\"ok\":true") != NULL
           && strstr(s, "\"regular\":1,\"irregular\":1") != NULL
           && strstr(s, "\"id\":\"idle\",\"rule\":\"q > χ\",\"applied\":0,\"idle\":true") != NULL);
    alteruphono_free(s);

    /* Relative chronology inference (PPN -> Hawaiian chain shift k > ʔ < t > k) */
    s = alteruphono_infer_chronology(
        "[id=k-glottal] k > ʔ\n[id=t-velar] t > k\n",
        "eat\tk a i\tʔ a i\neye\tm a t a\tm a k a\nlouse\tk u t u\tʔ u k u\n", 8);
    assert(s != NULL && strstr(s, "\"ok\":true") != NULL
           && strstr(s, "\"best_score\":3") != NULL
           && strstr(s, "\"earlier_id\":\"k-glottal\"") != NULL
           && strstr(s, "\"later_id\":\"t-velar\"") != NULL
           && strstr(s, "\"established\":true") != NULL);
    alteruphono_free(s);

    s = alteruphono_replay_window("k t > tː", "# o k t o #", "# o tː o #");
    assert(s != NULL && strstr(s, "\"matches_expected\":true") != NULL
           && strstr(s, "\"full_word_derivation\":false") != NULL);
    alteruphono_free(s);

    s = alteruphono_diagnose_rule("p > h");
    assert(s != NULL && strstr(s, "\"ok\":true") != NULL
           && strstr(s, "\"valid\":true") != NULL
           && strstr(s, "\"merkmal_distance\":") != NULL
           && strstr(s, "\"likely_telescoped\":true") != NULL);
    alteruphono_free(s);

    /* Error path on invalid directive */
    s = alteruphono_derive("[prob=2.5] p > b", "a p a");
    assert(s != NULL && strstr(s, "\"ok\":false") != NULL);
    alteruphono_free(s);

    printf("test_wasm_adapter: OK\n");
    return 0;
}
