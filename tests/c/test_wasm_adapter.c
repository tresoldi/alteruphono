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
extern char *alteruphono_antecedents(const char *rules_text, const char *reflex, int limit);
extern char *alteruphono_antecedents_latent(const char *rules_text, const char *reflex,
                                            int max_latents, int limit);
extern char *alteruphono_check(const char *rules_text, const char *proto, const char *attested);
extern char *alteruphono_replay_window(const char *rule_text, const char *input_tokens,
                                       const char *expected_tokens);
extern char *alteruphono_diagnose_rule(const char *rule_text);

int main(void)
{
    char *s;

    assert(alteruphono_version() != NULL && strlen(alteruphono_version()) > 0);

    s = alteruphono_build_info();
    assert(s != NULL && strstr(s, "\"ok\":true") != NULL && strstr(s, "\"merkmal_data_profile\":\"cc-by\"") != NULL);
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

    s = alteruphono_derive("k > t / _ i\nt > d / V _ V", "a k i");
    assert(s != NULL && strstr(s, "\"form\":\"a d i\"") != NULL);
    alteruphono_free(s);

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

    s = alteruphono_check("p > b / V _ V", "a p a", "a b a");
    assert(s != NULL && strstr(s, "\"regular\":true") != NULL);
    alteruphono_free(s);

    s = alteruphono_replay_window("k t > tː", "# o k t o #", "# o tː o #");
    assert(s != NULL && strstr(s, "\"matches_expected\":true") != NULL
           && strstr(s, "\"full_word_derivation\":false") != NULL);
    alteruphono_free(s);

    s = alteruphono_diagnose_rule("p > h");
    assert(s != NULL && strstr(s, "\"ok\":true") != NULL
           && strstr(s, "\"likely_telescoped\":true") != NULL);
    alteruphono_free(s);

    printf("test_wasm_adapter: OK\n");
    return 0;
}
