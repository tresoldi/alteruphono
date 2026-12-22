/* Up to three rules, one per line, then a form and an attested form: build a
 * cascade, derive, run it backward (small limit) and check. An odd first byte
 * conditions the first law on the tag "a" and derives with that tag (N3). */

#include "fuzz_common.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size);

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    ap_context *ctx = fuzz_context();
    char *text = fuzz_text(data, size);
    char *lines[5];
    size_t nlines = 0, i;
    ap_cascade *c = NULL;
    ap_seg in[48], at[48];
    size_t n = 0, m = 0;

    if (text == NULL) {
        return 0;
    }
    lines[nlines++] = text;
    for (i = 0; text[i] != '\0' && nlines < 5; i++) {
        if (text[i] == '\n') {
            text[i] = '\0';
            lines[nlines++] = text + i + 1;
        }
    }
    if (nlines >= 3 && ap_cascade_new("fuzz", &c) == AP_OK) {
        static const char *const tag[] = {"a"};
        int tagged = (text[0] & 1) != 0;
        for (i = 0; i + 2 < nlines; i++) {
            ap_cascade_add(c, ctx, lines[i], "x", NULL, NULL, NULL, NULL);
        }
        if (tagged && ap_cascade_count(c) > 0) {
            ap_cascade_set_law_tags(c, 0, tag, 1, tag + (text[0] & 2 ? 0 : 1), text[0] & 2 ? 1 : 0);
        }
        if (ap_parse_sequence(ctx, lines[nlines - 2], in, 48, &n, NULL) == AP_OK && n <= 12
            && ap_parse_sequence(ctx, lines[nlines - 1], at, 48, &m, NULL) == AP_OK) {
            ap_derivation *d = NULL;
            ap_candidates *cands = NULL;
            ap_check *ch = NULL;
            int complete = 0;
            if (ap_cascade_derive_tagged(ctx, c, in, n, tag, (size_t)tagged, &d) == AP_OK) {
                ap_derivation_free(d);
            }
            if (ap_cascade_antecedents_tagged(ctx, c, in, n, tag, (size_t)tagged, 8, &cands, &complete) == AP_OK) {
                ap_candidates_free(cands);
            }
            if (ap_cascade_check_tagged(ctx, c, in, n, at, m, tag, (size_t)tagged, 0.55, &ch) == AP_OK) {
                ap_check_free(ch);
            }
        }
        ap_cascade_free(c);
    }
    free(text);
    return 0;
}
