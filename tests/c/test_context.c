/* Context, segments and the alteruphono-1 projection (docs/v2/DESIGN.md 4.1). */

#include "helpers.h"

static int has_label(ap_context *ctx, ap_seg s, const char *label)
{
    char **labels = NULL;
    size_t n = 0;
    size_t i;
    int found = 0;

    if (ap_seg_labels(ctx, s, &labels, &n) != AP_OK) {
        return -1;
    }
    for (i = 0; i < n; i++) {
        if (strcmp(labels[i], label) == 0) {
            found = 1;
        }
    }
    ap_strings_free(labels, n);
    return found;
}

int main(void)
{
    ap_context *ctx = test_context();
    ap_context *clone = NULL;
    ap_seg p;
    ap_seg p2;
    ap_seg v;
    ap_seg unknown;
    ap_seg ts;
    ap_seg tone;
    const char *g = NULL;
    int partial = -1;
    int found = -1;
    char **labels = NULL;
    size_t n = 0;

    CHECK(ap_abi_version() == AP_ABI_VERSION);
    CHECK(strcmp(ap_version_string(), AP_VERSION_STRING) == 0);
    CHECK(strcmp(ap_status_string(AP_OK), "ok") == 0);
    CHECK(strcmp(ap_status_string((ap_status)999), "unknown status") == 0);

    /* build info: versions, the recorded commit, merkmal's fingerprint */
    {
        ap_build_info info;
        CHECK(ap_build_info_get(NULL, NULL) == AP_ERR_INVALID_ARGUMENT);
        CHECK(ap_build_info_get(NULL, &info) == AP_OK);
        CHECK(strcmp(info.version, AP_VERSION_STRING) == 0);
        CHECK(info.abi_version == AP_ABI_VERSION);
        CHECK(info.git_commit != NULL); /* "" unless the build recorded one */
        CHECK(strcmp(info.merkmal_version, mk_version_string()) == 0);
        CHECK(strcmp(info.merkmal_data_profile, mk_data_profile()) == 0);
        CHECK(strlen(info.merkmal_behavior_version) > 0);
        CHECK(strlen(info.merkmal_fingerprint) == 64);
        CHECK(ap_build_info_get("descriptive", &info) == AP_OK);
        CHECK(ap_build_info_get("no such system", &info) == AP_ERR_MERKMAL);
        CHECK(info.merkmal_behavior_version[0] == '\0' && info.merkmal_fingerprint[0] == '\0');
        CHECK(strcmp(info.merkmal_version, mk_version_string()) == 0); /* filled all the same */
    }

    /* labels come from merkmal, restricted to the 1.x vocabulary */
    CHECK(ap_intern(ctx, "p", &p) == AP_OK);
    CHECK(ap_seg_labels(ctx, p, &labels, &n) == AP_OK);
    CHECK(n == 4);
    if (n == 4) {
        CHECK(strcmp(labels[0], "bilabial") == 0);
        CHECK(strcmp(labels[1], "consonant") == 0);
        CHECK(strcmp(labels[2], "stop") == 0);
        CHECK(strcmp(labels[3], "voiceless") == 0);
    }
    ap_strings_free(labels, n);
    CHECK(has_label(ctx, p, "labial") == 0); /* dropped by the projection */

    /* interning: same grapheme, same id */
    CHECK(ap_intern(ctx, "p", &p2) == AP_OK && p2 == p);
    CHECK(ap_intern(ctx, "#", &p2) == AP_OK && p2 != AP_SEG_BOUNDARY); /* 1.x: Sound("#") */
    {
        const char *const lab[] = { "voiced", "x-new-label" };
        ap_seg h;
        int f = -1;
        CHECK(ap_intern_labels(ctx, "q", lab, 2, 0, &h) == AP_OK);
        CHECK(has_label(ctx, h, "x-new-label") == 1);
        CHECK(ap_class_features(ctx, "R", &labels, &n, &f) == AP_OK && f == 1 && n == 2);
        if (n == 2) {
            CHECK(strcmp(labels[0], "-stop") == 0 && strcmp(labels[1], "consonant") == 0);
        }
        ap_strings_free(labels, n);
        CHECK(ap_class_features(ctx, "p", &labels, &n, &f) == AP_OK && f == 0);
    }

    /* a class is a partial segment with the class's features */
    CHECK(ap_intern(ctx, "V", &v) == AP_OK);
    CHECK(ap_seg_is_partial(ctx, v, &partial) == AP_OK && partial == 1);
    CHECK(has_label(ctx, v, "vowel") == 1);

    /* an unknown grapheme keeps its text and has no features, as in 1.x */
    CHECK(ap_intern(ctx, "qq\xcc\x83", &unknown) == AP_OK);
    CHECK(ap_seg_labels(ctx, unknown, &labels, &n) == AP_OK && n == 0);
    ap_strings_free(labels, n);

    /* D1 cases: merkmal's values win */
    CHECK(ap_intern(ctx, "\xca\x88\xca\x82\xcb\x90", &ts) == AP_OK);   /* ʈʂː */
    CHECK(has_label(ctx, ts, "voiceless") == 1);
    CHECK(has_label(ctx, ts, "voiced") == 0);
    CHECK(ap_intern(ctx, "a\xcc\x82", &tone) == AP_OK);               /* â, NFD */
    CHECK(has_label(ctx, tone, "with_falling_tone") == 1);
    {   /* merkmal 1.0 corrections, kept under D1 */
        ap_seg s;
        CHECK(ap_intern(ctx, "\xc3\xa7", &s) == AP_OK);                /* ç */
        CHECK(has_label(ctx, s, "sibilant") == 0);
        CHECK(ap_intern(ctx, "\xc7\x81", &s) == AP_OK);                /* ǁ */
        CHECK(has_label(ctx, s, "alveolar") == 1);
    }

    /* merkmal 1.0 conventions that the projection restores to 1.x's (context.c) */
    {
        ap_seg s;
        CHECK(ap_intern(ctx, "a", &s) == AP_OK);                         /* no voicing on vowels */
        CHECK(has_label(ctx, s, "voiced") == 0 && has_label(ctx, s, "vowel") == 1);
        CHECK(ap_intern(ctx, "w", &s) == AP_OK);                         /* no vowel qualities on glides */
        CHECK(has_label(ctx, s, "back") == 0 && has_label(ctx, s, "close") == 0);
        CHECK(has_label(ctx, s, "rounded") == 0 && has_label(ctx, s, "labio-velar") == 1);
        CHECK(ap_intern(ctx, "j", &s) == AP_OK);
        CHECK(has_label(ctx, s, "front") == 0 && has_label(ctx, s, "palatal") == 1);
        CHECK(ap_intern(ctx, "b\xcc\xa5", &s) == AP_OK);                /* b̥: base voicing kept */
        CHECK(has_label(ctx, s, "devoiced") == 1 && has_label(ctx, s, "voiced") == 1);
        CHECK(ap_intern(ctx, "t\xcc\xac", &s) == AP_OK);                /* t̬ */
        CHECK(has_label(ctx, s, "revoiced") == 1 && has_label(ctx, s, "voiceless") == 1);
        CHECK(ap_intern(ctx, "a\xcc\xa5", &s) == AP_OK);                /* ḁ: a vowel, no voicing */
        CHECK(has_label(ctx, s, "devoiced") == 1 && has_label(ctx, s, "voiced") == 0);
        CHECK(ap_intern(ctx, "\xc9\xbf", &s) == AP_OK);                /* ɿ: with-friction renamed */
        CHECK(has_label(ctx, s, "with-frication") == 1);
    }

    /* ASCII g is a key of the 1.x universe; IPA ɡ (U+0261) is not, but a miss
     * is retried through the lookup normalisation (6e3497e), so it resolves to
     * the same labels as g */
    {
        char **g_labels = NULL;
        size_t g_n = 0;
        size_t k;
        CHECK(ap_grapheme_features(ctx, "g", &g_labels, &g_n, &found) == AP_OK && found == 1);
        CHECK(ap_grapheme_features(ctx, "\xc9\xa1", &labels, &n, &found) == AP_OK && found == 1);
        CHECK(n == g_n);
        for (k = 0; k < n && k < g_n; k++) {
            CHECK(strcmp(labels[k], g_labels[k]) == 0);
        }
        ap_strings_free(labels, n);
        ap_strings_free(g_labels, g_n);
    }

    /* reverse lookup, first match in 1.x file order */
    {
        const char *const b_labels[] = { "bilabial", "consonant", "stop", "voiced" };
        const char *const none[] = { "bilabial", "nonsense-label" };
        CHECK(ap_features_grapheme(ctx, b_labels, 4, &g, &found) == AP_OK && found == 1);
        CHECK(found == 1 && strcmp(g, "b") == 0);
        CHECK(ap_features_grapheme(ctx, none, 2, &g, &found) == AP_OK && found == 0);
    }

    /* a clone answers the same, and is independent */
    CHECK(ap_context_clone(ctx, &clone) == AP_OK);
    CHECK(ap_seg_grapheme(clone, p, &g) == AP_OK && strcmp(g, "p") == 0);
    CHECK(ap_intern(clone, "p", &p2) == AP_OK && p2 == p);
    CHECK(ap_intern(clone, "zz", &p2) == AP_OK);
    CHECK(ap_seg_grapheme(ctx, p2, &g) == AP_ERR_INVALID_ARGUMENT); /* not in the original */
    ap_context_free(clone);

    /* argument checks */
    CHECK(ap_context_new(NULL, NULL, &clone, NULL) == AP_ERR_INVALID_ARGUMENT);
    CHECK(ap_intern(NULL, "p", &p2) == AP_ERR_INVALID_ARGUMENT);
    CHECK(ap_seg_grapheme(ctx, 999999, &g) == AP_ERR_INVALID_ARGUMENT);
    {
        ap_context_options o;
        ap_diagnosis d;
        const mk_system *sys = NULL;
        ap_context_options_init_defaults(&o);
        o.projection = AP_PROJECTION_NATIVE;
        mk_registry_get_system(test_registry, "descriptive", &sys);
        memset(&d, 0, sizeof(d));
        CHECK(ap_context_new(sys, &o, &clone, &d) == AP_ERR_INVALID_ARGUMENT);
        CHECK(clone == NULL && d.status == AP_ERR_INVALID_ARGUMENT);
    }

    /* merkmal's segment distance */
    {
        double d = -1.0;
        int cmp = -1;
        CHECK(ap_segment_distance(NULL, "p", "b", &d, &cmp) == AP_ERR_INVALID_ARGUMENT);
        CHECK(ap_segment_distance(ctx, "p", "p", &d, &cmp) == AP_OK && d == 0.0 && cmp == 1);
        CHECK(ap_segment_distance(ctx, "p", "b", &d, &cmp) == AP_OK && cmp == 1 && d > 0.1 && d < 0.2);
        {
            double d2 = -1.0;
            CHECK(ap_segment_distance(ctx, "b", "p", &d2, &cmp) == AP_OK && d2 == d);
        }
        CHECK(ap_segment_distance(ctx, "p", "o", &d, &cmp) == AP_OK && cmp == 1 && d > 0.9);
        CHECK(ap_segment_distance(ctx, "p", "\xe2\x98\x83", &d, &cmp) == AP_OK && cmp == 0 && d == 1.0);
    }

    /* N5: the Sinological spellings of the retroflex affricates, t or d
     * before ʂ ʐ, have the features of ʈʂ ʈʂʰ ɖʐ (the grapheme kept) */
    {
        static const char *const pairs[][2] = {
            {"tʂ", "ʈʂ"}, {"tʂʰ", "ʈʂʰ"}, {"dʐ", "ɖʐ"}, {"t͡ʂ", "ʈʂ"}, {"tʂʷ", "ʈʂʷ"}, {"tʂː", "ʈʂː"},
        };
        size_t i;
        for (i = 0; i < sizeof pairs / sizeof pairs[0]; i++) {
            ap_seg a = 0, b = 0;
            char **la = NULL, **lb = NULL;
            size_t na = 0, nb = 0, k;
            const char *gr = NULL;
            int same;
            CHECK(ap_intern(ctx, pairs[i][0], &a) == AP_OK && ap_intern(ctx, pairs[i][1], &b) == AP_OK);
            CHECK(ap_seg_labels(ctx, a, &la, &na) == AP_OK && ap_seg_labels(ctx, b, &lb, &nb) == AP_OK);
            same = na == nb && na > 0;
            for (k = 0; same && k < na; k++) {
                same = strcmp(la[k], lb[k]) == 0;
            }
            if (!same) {
                fprintf(stderr, "%s: not the features of %s\n", pairs[i][0], pairs[i][1]);
                failures++;
            }
            CHECK(ap_seg_grapheme(ctx, a, &gr) == AP_OK && strcmp(gr, pairs[i][0]) == 0);
            ap_strings_free(la, na);
            ap_strings_free(lb, nb);
        }
        {
            ap_seg s = 0;
            CHECK(ap_intern(ctx, "tʐ", &s) == AP_OK && !has_label(ctx, s, "affricate")); /* voicing differs */
            CHECK(ap_intern(ctx, "kʂ", &s) == AP_OK && !has_label(ctx, s, "affricate"));
        }
    }

    /* N5: watching featureless sounds tested by a feature pattern */
    {
        const ap_seg *segs = NULL;
        size_t count = 9;
        ap_seg unk = 0;
        ap_context *copy = NULL;
        CHECK(ap_context_featureless_tested(ctx, &segs, &count) == AP_OK && count == 0);
        CHECK_FWD(ctx, "[voiceless] > x", "# Hq a #", "# Hq a #"); /* not watched: nothing noted */
        CHECK(ap_context_featureless_tested(ctx, &segs, &count) == AP_OK && count == 0);
        CHECK(ap_context_watch_featureless(ctx, 1) == AP_OK);
        CHECK_FWD(ctx, "[voiceless] > x", "# Hq a Hq p #", "# Hq a Hq x #"); /* matching unchanged */
        CHECK_FWD(ctx, "Hq > y", "# Hq #", "# y #");                   /* a literal is not a feature test */
        CHECK(ap_intern(ctx, "Hq", &unk) == AP_OK);
        CHECK(ap_context_featureless_tested(ctx, &segs, &count) == AP_OK && count == 1 && segs[0] == unk);
        CHECK(ap_context_clone(ctx, &copy) == AP_OK);
        CHECK(ap_context_featureless_tested(copy, &segs, &count) == AP_OK && count == 0);
        ap_context_free(copy);
        CHECK(ap_context_watch_featureless(ctx, 0) == AP_OK);
        CHECK(ap_context_featureless_tested(ctx, &segs, &count) == AP_OK && count == 0);
        CHECK(ap_context_watch_featureless(NULL, 1) == AP_ERR_INVALID_ARGUMENT);
    }

    ap_context_free(ctx);
    return test_finish("context");
}
