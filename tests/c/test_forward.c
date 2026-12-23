/* Forward application. The simultaneous cases are the regression tests of
 * tresoldi/alteruphono#1 (upstream tests/test_simultaneous.py and blindrec's
 * tests/test_alteruphono_simultaneous.py). */

#include "helpers.h"

int main(void)
{
    ap_context *ctx = test_context();

    /* simultaneous (SPE) application: contexts are matched, never consumed */
    CHECK_FWD(ctx, "p > b / V _ V", "# a p a p a #", "# a b a b a #");
    CHECK_FWD(ctx, "S > @1[+voiced] / V _ V", "# k i t a p e k #", "# k i d a b e k #");
    CHECK_FWD(ctx, "{p|t} > {b|d} / V _ V", "# a p a t a #", "# a b a d a #");
    CHECK_FWD(ctx, "t > :null: / t _", "# a t t t a #", "# a t a #");
    CHECK_FWD(ctx, "V s > @1 z @1 / # p|b r _ t|d", "# p r e s t o #", "# p r e z e t o #");

    /* the simple cases */
    CHECK_FWD(ctx, "p > b", "# p a p #", "# b a b #");
    CHECK_FWD(ctx, "C > :null: / _ #", "# a d j a\xcb\x90 d #", "# a d j a\xcb\x90 #");
    CHECK_FWD(ctx, "S > @1[-voiced,+voiceless] / _ #", "# a d #", "# a t #");
    CHECK_FWD(ctx, "N > m / _ #", "# a k u n #", "# a k u m #");
    CHECK_FWD(ctx, "s > h / # _", "# s a s #", "# h a s #");
    CHECK_FWD(ctx, "p > b", "", "");
    CHECK_FWD(ctx, "p > b", "# #", "# #");

    /* quantified rules: simultaneous semantics (fixes Q1 and Q2) */
    CHECK_FWD(ctx, "p > b / V _ V?", "# a p a p a #", "# a b a b a #");
    CHECK_FWD(ctx, "C? p > @1 b / V _", "# a p a p a #", "# a b a b a #");
    CHECK_FWD(ctx, "t > :null: / t+ _", "# a t t t a #", "# a t a #");
    CHECK_FWD(ctx, "C+ > :null: / _ #", "# a s t #", "# a #");
    /* N4: "*" is zero or more */
    CHECK_FWD(ctx, "a > e / # C* _", "# a t a #", "# e t a #");
    CHECK_FWD(ctx, "a > e / # C* _", "# s t r a #", "# s t r e #");
    CHECK_FWD(ctx, "C* > :null: / V _ #", "# p a n t #", "# p a #");
    CHECK_FWD(ctx, "V+ > @1 / _ #", "# p a e i #", "# p i #");

    /* back-references */
    CHECK_FWD(ctx, "p > @0", "# a p a #", "# a p a #");       /* 1.x: @0 is the last element */
    CHECK_FWD(ctx, "p > @9", "# a p a #", "# a a #");         /* out of range: nothing */
    CHECK_FWD(ctx, "t > @1[+bogus]", "# a t a #", "# a t a #"); /* no grapheme: keep it */

    /* sets: an index past the output set is an error, as 1.x's ValueError */
    CHECK_FWD(ctx, "{p|t|k} > {b|d}", "# a k a #", "ERR rule cannot be applied to this input");
    CHECK_FWD(ctx, "{p|t|k} > {b|d}", "# a t a #", "# a d a #");

    /* negation and boundaries */
    CHECK_FWD(ctx, "!V > x / # _", "# t a #", "# x a #");
    CHECK_FWD(ctx, "a > # / _ a", "# a a #", "# # a #");

    /* N5: a fusion keeps stress and tone. A focus of two or more segments
     * rewritten as fewer passes the stress and tone of the vowels it removes
     * to the one vowel the rule writes without them. */
    CHECK_FWD(ctx, "j V > y", "# k j u˥ #", "# k y˥ #");
    CHECK_FWD(ctx, "j V[close,back,rounded] > y", "# k j u˥˩ #", "# k y˥˩ #");
    CHECK_FWD(ctx, "j V > y", "# k j ú #", "# k y\xcc\x81 #");          /* in the source's style */
    CHECK_FWD(ctx, "j V > y", "# k j u³⁵ #", "# k y³⁵ #");
    CHECK_FWD(ctx, "V V > e", "# p ˈa i #", "# p ˈe #");               /* stress */
    CHECK_FWD(ctx, "V V > e", "# p á ì #", "# p e\xcc\x81 #");          /* the nucleus: the more open */
    CHECK_FWD(ctx, "V V > e", "# p á ˈì #", "# p ˈe\xcc\x80 #");         /* the nucleus: the stressed */
    CHECK_FWD(ctx, "V C > o", "# p á n #", "# p o\xcc\x81 #");
    CHECK_FWD(ctx, "j V > ý", "# k j u˥˩ #", "# k y\xcc\x81 #");        /* the rule's own tone wins */
    CHECK_FWD(ctx, "j V > @2[front]", "# k j u˥ #", "# k y˥ #");       /* a back-reference keeps it */
    CHECK_FWD(ctx, "V > e", "# p á #", "# p e #");                     /* equal length: as written */
    CHECK_FWD(ctx, "V > y / j _", "# j u˥ #", "# j y #");
    CHECK_FWD(ctx, "j V > w", "# k j u˥ #", "# k w #");                /* no vowel written: lost */
    CHECK_FWD(ctx, "V V > e o", "# p á i u #", "# p e o u #");         /* two written vowels: none chosen */
    CHECK_FWD(ctx, "j V+ > y / _ #", "# k j u˥ #", "# k y˥ #");        /* quantified */
    CHECK_FWD(ctx, "V V > e", "# p a i #", "# p e #");                 /* nothing to carry */

    /* N5: simultaneous laws take quantified rules; at each position the
     * first rule that matches rewrites, its focus as long as it matched */
    {
        static const char *const cases[][3] = {
            {"a > e / # C* _ ; o > u", "# s t a o #", "# s t e u #"},
            {"C+ > :null: / _ # ; a > e", "# p a s t #", "# p e #"},
            {"V? > :null: / t _ # ; t > d", "# a t a #", "# a d #"},
            {"a > e ; C+ > x / _ #", "# p a s t #", "# p e x #"},
        };
        size_t c;
        for (c = 0; c < sizeof cases / sizeof cases[0]; c++) {
            char **parts = NULL;
            size_t np = 0, i, n = 0, w = 0;
            ap_rule *rules[4] = {NULL, NULL, NULL, NULL};
            ap_seg in[32], out[64];
            char *got = NULL;
            CHECK(ap_law_split(cases[c][0], &parts, &np) == AP_OK && np <= 4);
            for (i = 0; i < np && i < 4; i++) {
                CHECK(ap_rule_parse(ctx, parts[i], &rules[i], NULL) == AP_OK);
            }
            CHECK(ap_parse_sequence(ctx, cases[c][1], in, 32, &n, NULL) == AP_OK);
            CHECK(ap_forward_group(ctx, (const ap_rule *const *)rules, np, in, n, out, 64, &w) == AP_OK);
            CHECK(ap_render_sequence(ctx, out, w, &got) == AP_OK);
            if (got == NULL || strcmp(got, cases[c][2]) != 0) {
                fprintf(stderr, "group %s on %s: got \"%s\", expected \"%s\"\n", cases[c][0], cases[c][1],
                    got == NULL ? "(null)" : got, cases[c][2]);
                failures++;
            }
            ap_free(got);
            for (i = 0; i < np && i < 4; i++) {
                ap_rule_free(rules[i]);
            }
            ap_strings_free(parts, np);
        }
    }

    /* the buffer contract */
    {
        ap_rule *r = NULL;
        ap_seg in[8];
        ap_seg out[2];
        size_t n = 0;
        size_t w = 0;
        CHECK(ap_rule_parse(ctx, "a > b", &r, NULL) == AP_OK);
        CHECK(ap_parse_sequence(ctx, "# a a #", in, 8, &n, NULL) == AP_OK);
        CHECK(ap_forward(ctx, r, in, n, out, 2, &w) == AP_ERR_BUFFER_TOO_SMALL && w == 4);
        in[1] = 1000000;
        CHECK(ap_forward(ctx, r, in, n, out, 2, &w) == AP_ERR_INVALID_ARGUMENT);
        ap_rule_free(r);
    }

    ap_context_free(ctx);
    return test_finish("forward");
}
