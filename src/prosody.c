/* Prosodic features: stress and tone (notation N3, docs/guide.md 2.5).
 *
 * merkmal describes segments; stress is a property of the syllable, which
 * merkmal leaves out on purpose, and its tone contour survives the 1.x
 * projection only for five patterns. Here both are labels of the vowel that
 * carries them, read from the written marks and kept apart from the 1.x
 * vocabulary:
 *
 *   stress, secondary_stress   ˈ ˌ before the vowel ("ˈa")
 *   tone_N, tone_NN, tone_NNN  the Chao contour (tone_51, tone_214; tone_5
 *                              the short tone a⁵, N6), one category, so
 *                              adding one replaces another
 *   tone, H, M, L, rising, falling
 *                              derived from the contour: H is a level tone
 *                              of Chao 4 or 5, M of 3, L of 1 or 2
 *
 * Tone is read from IPA diacritics as merkmal reads them (á 44, à 22, ā 33,
 * a̋ 55, ȁ 11, â 42, ǎ 24, a᷄ 35, a᷅ 13, a᷆ 31, a᷇ 53), from Chao letters
 * (a˥˩) and from superscript digits (a³¹), on vowels and syllabic
 * consonants (ŋ̍⁵⁵, N6) only: ś stays a consonant. The 1.x rendering universe never sees these labels, so a
 * sound is rendered by stripping them, rendering the rest as 1.x does, and
 * writing the marks back. */

#include "internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const derived_names[] = {"tone", "H", "M", "L", "rising", "falling"};

/* ---- UTF-8 ----------------------------------------------------------------- */

static size_t u8_decode(const unsigned char *s, size_t n, uint32_t *cp)
{
    if (n == 0) {
        return 0;
    }
    if (s[0] < 0x80) {
        *cp = s[0];
        return 1;
    }
    if ((s[0] & 0xE0) == 0xC0 && n >= 2 && (s[1] & 0xC0) == 0x80) {
        *cp = ((uint32_t)(s[0] & 0x1F) << 6) | (s[1] & 0x3F);
        return 2;
    }
    if ((s[0] & 0xF0) == 0xE0 && n >= 3 && (s[1] & 0xC0) == 0x80 && (s[2] & 0xC0) == 0x80) {
        *cp = ((uint32_t)(s[0] & 0x0F) << 12) | ((uint32_t)(s[1] & 0x3F) << 6) | (s[2] & 0x3F);
        return 3;
    }
    if ((s[0] & 0xF8) == 0xF0 && n >= 4 && (s[1] & 0xC0) == 0x80 && (s[2] & 0xC0) == 0x80
        && (s[3] & 0xC0) == 0x80) {
        *cp = ((uint32_t)(s[0] & 0x07) << 18) | ((uint32_t)(s[1] & 0x3F) << 12)
            | ((uint32_t)(s[2] & 0x3F) << 6) | (s[3] & 0x3F);
        return 4;
    }
    *cp = 0xFFFFFFFFu; /* malformed: one byte, never a mark */
    return 1;
}

static size_t u8_encode(uint32_t cp, char *out)
{
    if (cp < 0x80) {
        out[0] = (char)cp;
        return 1;
    }
    if (cp < 0x800) {
        out[0] = (char)(0xC0 | (cp >> 6));
        out[1] = (char)(0x80 | (cp & 0x3F));
        return 2;
    }
    if (cp < 0x10000) {
        out[0] = (char)(0xE0 | (cp >> 12));
        out[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
        out[2] = (char)(0x80 | (cp & 0x3F));
        return 3;
    }
    out[0] = (char)(0xF0 | (cp >> 18));
    out[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
    out[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
    out[3] = (char)(0x80 | (cp & 0x3F));
    return 4;
}

/* ---- the marks --------------------------------------------------------------- */

typedef struct tone_mark {
    uint32_t cp;
    const char *digits;
} tone_mark;

static const tone_mark diacritics[] = {
    {0x0301, "44"}, {0x0300, "22"}, {0x0304, "33"}, {0x030B, "55"}, {0x030F, "11"},
    {0x0302, "42"}, {0x030C, "24"}, {0x1DC4, "35"}, {0x1DC5, "13"}, {0x1DC6, "31"},
    {0x1DC7, "53"},
};
#define N_DIACRITICS (sizeof(diacritics) / sizeof(diacritics[0]))

static const char *diacritic_digits(uint32_t cp)
{
    size_t i;
    for (i = 0; i < N_DIACRITICS; i++) {
        if (diacritics[i].cp == cp) {
            return diacritics[i].digits;
        }
    }
    return NULL;
}

/* a Chao tone letter ˥˦˧˨˩ (5..1) or superscript digit ¹..⁵; 0 if neither */
static int level_digit(uint32_t cp)
{
    switch (cp) {
    case 0x02E5: return 5;
    case 0x02E6: return 4;
    case 0x02E7: return 3;
    case 0x02E8: return 2;
    case 0x02E9: return 1;
    case 0x00B9: return 1;
    case 0x00B2: return 2;
    case 0x00B3: return 3;
    case 0x2074: return 4;
    case 0x2075: return 5;
    default: return 0;
    }
}

static int is_stress_mark(uint32_t cp)
{
    return cp == 0x02C8 || cp == 0x02CC;
}

/* Canonical contour: runs collapsed; one level written twice ("44");
 * a three-point contour kept only if it is not monotone (214, 242);
 * longer ones reduced to their first and last level. "" if none. With
 * short set, a single level written once is kept as one digit: Chao's
 * short (checked) tone, "5" beside "55" (N6). */
static void canonical_contour_short(const char *raw, char *out, int short_ok)
{
    char c[16];
    size_t n = 0, i;

    for (i = 0; raw[i] != '\0' && n < sizeof(c) - 1; i++) {
        if (n == 0 || c[n - 1] != raw[i]) {
            c[n++] = raw[i];
        }
    }
    c[n] = '\0';
    if (n == 0) {
        out[0] = '\0';
    } else if (n == 1 && short_ok && raw[1] == '\0') {
        out[0] = c[0];
        out[1] = '\0';
    } else if (n == 1) {
        out[0] = c[0];
        out[1] = c[0];
        out[2] = '\0';
    } else if (n == 2) {
        memcpy(out, c, 3);
    } else if (n == 3 && ((c[1] < c[0] && c[1] < c[2]) || (c[1] > c[0] && c[1] > c[2]))) {
        memcpy(out, c, 4);
    } else {
        out[0] = c[0];
        out[1] = c[n - 1];
        out[2] = '\0';
    }
}

/* ---- labels ------------------------------------------------------------------ */

static ap_status label_in(ap_context *ctx, const char *name, int category, uint32_t *out)
{
    ap_status st;
    if (api_strmap_get(&ctx->label_index, name, out)) {
        return AP_OK;
    }
    st = api_context_label(ctx, name, out);
    if (st == AP_OK) {
        ctx->label_category[*out] = category;
    }
    return st;
}

/* "tone_" and anything after it is a contour name (N6): a name of that
 * shape that is not a valid contour is a parse error wherever a feature is
 * written, never a label a modifier silently adds. */
static int is_contour_name(const char *name)
{
    return strncmp(name, "tone_", 5) == 0;
}

/* The canonical contour a tone name stands for, or 0 if it is not one:
 * tone_NN or tone_NNN in canonical form (tone_44, tone_51, tone_214), or
 * tone_N, the short level tone that a written "a⁵" is (N6), which is not
 * tone_NN. */
static int contour_of_name(const char *name, char *canon)
{
    size_t n, i;
    const char *d = name + 5;
    n = strlen(d);
    if (n < 1 || n > 3) {
        return 0;
    }
    for (i = 0; i < n; i++) {
        if (d[i] < '1' || d[i] > '5') {
            return 0;
        }
    }
    canonical_contour_short(d, canon, 1);
    if (strcmp(canon, d) != 0) {
        return 0; /* tone_44, not tone_444; tone_51, not tone_551 */
    }
    return 1;
}

int api_prosody_name(const char *name)
{
    size_t i;
    if (strcmp(name, "stress") == 0 || strcmp(name, "secondary_stress") == 0 || is_contour_name(name)) {
        return 1;
    }
    for (i = 0; i < sizeof(derived_names) / sizeof(derived_names[0]); i++) {
        if (strcmp(name, derived_names[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

ap_status api_prosody_label(ap_context *ctx, const char *name, uint32_t *out)
{
    if (is_contour_name(name)) {
        char canon[8];
        char full[16];
        if (!contour_of_name(name, canon)) {
            return AP_ERR_PARSE; /* tone_44 or tone_4, not tone_444 or tone_6 */
        }
        snprintf(full, sizeof full, "tone_%s", canon);
        return label_in(ctx, full, ctx->cat_contour, out);
    }
    if (strcmp(name, "stress") == 0 || strcmp(name, "secondary_stress") == 0) {
        return label_in(ctx, name, ctx->cat_stress, out);
    }
    if (api_prosody_name(name)) {
        return label_in(ctx, name, -1, out);
    }
    return AP_ERR_PARSE;
}

ap_status api_prosody_init(ap_context *ctx)
{
    size_t i;
    uint32_t id;
    ap_status st;
    static const char *const cats[] = {"stress", "tone_contour"};
    int *slots[] = {&ctx->cat_stress, &ctx->cat_contour};

    for (i = 0; i < 2; i++) {
        size_t j;
        char **grown;
        for (j = 0; j < ctx->category_count; j++) {
            if (strcmp(ctx->category_names[j], cats[i]) == 0) {
                break;
            }
        }
        if (j == ctx->category_count) {
            grown = (char **)realloc(ctx->category_names, (ctx->category_count + 1) * sizeof(char *));
            if (grown == NULL) {
                return AP_ERR_OOM;
            }
            ctx->category_names = grown;
            grown[ctx->category_count] = api_strdup(cats[i]);
            if (grown[ctx->category_count] == NULL) {
                return AP_ERR_OOM;
            }
            ctx->category_count++;
        }
        *slots[i] = (int)j;
    }
    if ((st = api_prosody_label(ctx, "stress", &id)) != AP_OK) {
        return st;
    }
    ctx->lab_stress = id;
    if ((st = api_prosody_label(ctx, "secondary_stress", &id)) != AP_OK) {
        return st;
    }
    ctx->lab_stress2 = id;
    for (i = 0; i < 6; i++) {
        if ((st = api_prosody_label(ctx, derived_names[i], &id)) != AP_OK) {
            return st;
        }
        ctx->lab_tone_derived[i] = id;
    }
    {
        static const char *const pre[] = {"tone_11", "tone_22", "tone_33", "tone_44", "tone_55", "tone_42", "tone_24"};
        for (i = 0; i < sizeof pre / sizeof pre[0]; i++) {
            if ((st = api_prosody_label(ctx, pre[i], &id)) != AP_OK) {
                return st;
            }
        }
    }
    return AP_OK;
}

/* 1.x's five tone names, as contours: falling, mid, low, high, rising */
static const char *const tone1x[] = {"42", "33", "22", "44", "24"};

/* the contour of a label set, "" if toneless; a sound rendered from the 1.x
 * universe carries only the 1.x name, which is read as its contour */
static void contour_of(const ap_context *ctx, const ap_labels *l, char *out)
{
    uint32_t j;
    size_t i;
    out[0] = '\0';
    for (j = 0; j < ctx->label_count; j++) {
        if (ctx->label_category[j] == ctx->cat_contour && api_labels_has(l, j)) {
            strcpy(out, ctx->label_names[j] + 5);
            return;
        }
    }
    for (i = 0; i < 5; i++) {
        if (api_labels_has(l, ctx->tone_label[i])) {
            strcpy(out, tone1x[i]);
            return;
        }
    }
}

static void clear_tone(const ap_context *ctx, ap_labels *l)
{
    uint32_t j;
    size_t i;
    for (j = 0; j < ctx->label_count; j++) {
        if (ctx->label_category[j] == ctx->cat_contour) {
            api_labels_clear(l, j);
        }
    }
    for (i = 0; i < 6; i++) {
        api_labels_clear(l, ctx->lab_tone_derived[i]);
    }
    for (i = 0; i < 5; i++) {
        api_labels_clear(l, ctx->tone_label[i]);
    }
}

/* Set the tone of l to a canonical contour (or none): the contour label, the
 * derived labels, and the 1.x tone name where the contour is one of 1.x's
 * five, so that 1.x's labels never contradict the contour. */
static ap_status set_tone(ap_context *ctx, ap_labels *l, const char *contour)
{
    char name[16];
    uint32_t id;
    ap_status st;
    size_t n = strlen(contour);
    char a, b;

    clear_tone(ctx, l);
    if (n == 0) {
        return AP_OK;
    }
    snprintf(name, sizeof name, "tone_%s", contour);
    if ((st = label_in(ctx, name, ctx->cat_contour, &id)) != AP_OK) {
        return st;
    }
    api_labels_set(l, id);
    api_labels_set(l, ctx->lab_tone_derived[0]);
    a = contour[0];
    b = contour[n - 1];
    if (n <= 2 && a == b) {
        api_labels_set(l, ctx->lab_tone_derived[a >= '4' ? 1 : a == '3' ? 2 : 3]);
    } else if (b > a) {
        api_labels_set(l, ctx->lab_tone_derived[4]);
    } else if (b < a) {
        api_labels_set(l, ctx->lab_tone_derived[5]);
    }
    /* 1.x: falling 432, mid 333, low 222, high 444, rising 234 */
    {
        size_t i;
        for (i = 0; i < 5; i++) {
            if (strcmp(contour, tone1x[i]) == 0) {
                api_labels_set(l, ctx->tone_label[i]);
            }
        }
    }
    return AP_OK;
}

int api_prosody_bearer(const ap_context *ctx, const ap_labels *l)
{
    return (ctx->lab_vowel >= 0 && api_labels_has(l, (uint32_t)ctx->lab_vowel))
        || (ctx->lab_syllabic >= 0 && api_labels_has(l, (uint32_t)ctx->lab_syllabic));
}

int api_prosody_has(const ap_context *ctx, const ap_labels *l)
{
    uint32_t j;
    if (ctx->cat_contour < 0) {
        return 0;
    }
    if (api_labels_has(l, ctx->lab_stress) || api_labels_has(l, ctx->lab_stress2)
        || api_labels_has(l, ctx->lab_tone_derived[0])) {
        return 1;
    }
    for (j = 0; j < ctx->label_count; j++) {
        if (ctx->label_category[j] == ctx->cat_contour && api_labels_has(l, j)) {
            return 1;
        }
    }
    return 0;
}

/* Read the marks of a written sound. *stress is 0, 1 (ˈ) or 2 (ˌ); contour
 * is canonical or "". If base is not NULL it receives the text without the
 * marks (owned). */
enum { STYLE_NONE, STYLE_DIACRITIC, STYLE_LETTERS, STYLE_DIGITS };

static ap_status read_marks(const char *atom, int *stress, char *contour, char **base, int *style)
{
    const unsigned char *s = (const unsigned char *)atom;
    size_t n = strlen(atom), i = 0, w = 0;
    char raw[32];
    size_t r = 0;
    char *b = NULL;
    int digits_only = 1; /* every tone mark a superscript digit */

    *stress = 0;
    if (style != NULL) {
        *style = STYLE_NONE;
    }
    if (base != NULL) {
        b = (char *)malloc(n + 1);
        if (b == NULL) {
            return AP_ERR_OOM;
        }
    }
    while (i < n) {
        uint32_t cp;
        size_t k = u8_decode(s + i, n - i, &cp);
        const char *d;
        int lv;
        if (is_stress_mark(cp) && *stress == 0) {
            *stress = cp == 0x02C8 ? 1 : 2;
        } else if ((d = diacritic_digits(cp)) != NULL) {
            size_t m = strlen(d);
            digits_only = 0;
            if (style != NULL) {
                *style = STYLE_DIACRITIC;
            }
            if (r + m < sizeof raw) {
                memcpy(raw + r, d, m);
                r += m;
            }
        } else if ((lv = level_digit(cp)) > 0) {
            if (cp >= 0x02E5 && cp <= 0x02E9) {
                digits_only = 0; /* one Chao letter is a level tone, ˥ = 55 */
            }
            if (style != NULL) {
                *style = cp >= 0x02E5 && cp <= 0x02E9 ? STYLE_LETTERS : STYLE_DIGITS;
            }
            if (r + 1 < sizeof raw) {
                raw[r++] = (char)('0' + lv);
            }
        } else if (b != NULL) {
            memcpy(b + w, s + i, k);
            w += k;
        }
        i += k;
    }
    raw[r] = '\0';
    canonical_contour_short(raw, contour, digits_only);
    if (b != NULL) {
        b[w] = '\0';
        *base = b;
    }
    return AP_OK;
}

/* Add the prosodic labels of a written sound to its labels (a vowel or a
 * syllabic consonant, N6). */
ap_status api_prosody_read(ap_context *ctx, const char *atom, ap_labels *labels)
{
    int stress;
    char contour[8];
    ap_status st;

    if (ctx->cat_contour < 0 || !api_prosody_bearer(ctx, labels)) {
        return AP_OK;
    }
    if ((st = read_marks(atom, &stress, contour, NULL, NULL)) != AP_OK) {
        return st;
    }
    if (stress == 1) {
        api_labels_set(labels, ctx->lab_stress);
    } else if (stress == 2) {
        api_labels_set(labels, ctx->lab_stress2);
    }
    if (contour[0] != '\0') {
        return set_tone(ctx, labels, contour);
    }
    return AP_OK;
}

/* After a modifier: a written H, M, L, rising or falling sets the contour
 * (44, 33, 22, 24, 42); a subtracted "tone" removes the tone; the derived
 * labels are then recomputed from the contour. */
ap_status api_prosody_after_modifier(ap_context *ctx, const api_modifier *m, ap_labels *l)
{
    static const char *const set_by[] = {NULL, "44", "33", "22", "24", "42"};
    char contour[8];
    size_t i, k;

    if (ctx->cat_contour < 0) {
        return AP_OK;
    }
    contour_of(ctx, l, contour);
    for (i = 0; i < m->add_count; i++) {
        for (k = 0; k < 5; k++) {
            if (m->adds[i] == ctx->tone_label[k]) {
                strcpy(contour, tone1x[k]);
                ctx->prosody_hint = 1;
            }
        }
        for (k = 1; k < 6; k++) {
            if (m->adds[i] == ctx->lab_tone_derived[k]) {
                strcpy(contour, set_by[k]);
                ctx->prosody_hint = 1;
            }
        }
        if (ctx->label_category[m->adds[i]] == ctx->cat_contour) {
            strcpy(contour, ctx->label_names[m->adds[i]] + 5);
            ctx->prosody_hint = 2;
        }
    }
    for (i = 0; i < m->sub_count; i++) {
        /* "-tone" removes any tone; "-H", "-tone_51" or "-with_high_tone" the
         * tone, if it is that one */
        if (m->subs[i] == ctx->lab_tone_derived[0]) {
            contour[0] = '\0';
        }
    }
    if (contour[0] != '\0') {
        ap_labels probe;
        ap_status st;
        memset(&probe, 0, sizeof probe);
        st = set_tone(ctx, &probe, contour);
        if (st != AP_OK) {
            return st;
        }
        for (i = 0; i < m->sub_count; i++) {
            if (api_labels_has(&probe, m->subs[i])) {
                contour[0] = '\0';
            }
        }
    }
    {
        ap_status st = set_tone(ctx, l, contour);
        uint32_t j;
        if (st != AP_OK) {
            return st;
        }
        /* a class "V[-tone]" or "V[-stress]" carried through "@1[tone_35]" or
         * "@1[+stress]" (backward) no longer excludes what it now has */
        for (j = 0; j < ctx->label_count; j++) {
            int pos = ctx->label_negates[j];
            if (pos >= 0 && api_labels_has(l, j) && api_labels_has(l, (uint32_t)pos)
                && api_prosody_name(ctx->label_names[pos])) {
                api_labels_clear(l, j);
            }
        }
        if (api_labels_has(l, ctx->lab_tone_derived[0])) {
            uint32_t neg;
            if (api_strmap_get(&ctx->label_index, "-tone", &neg)) {
                api_labels_clear(l, neg);
            }
        }
        return AP_OK;
    }
}

/* The labels without the prosodic ones, and without 1.x's tone names. */
void api_prosody_strip(const ap_context *ctx, const ap_labels *in, ap_labels *out)
{
    *out = *in;
    if (ctx->cat_contour < 0) {
        return;
    }
    clear_tone(ctx, out);
    api_labels_clear(out, ctx->lab_stress);
    api_labels_clear(out, ctx->lab_stress2);
}

/* Write a sound with the prosody of `labels`: base is a written sound (its
 * own marks are replaced). Tone is written as the base wrote it (diacritic,
 * Chao letters, superscript digits). On a base without tone, a tone the rule
 * gave by number ("tone_35") is written in Chao letters, and one given by
 * name ("H", "falling") with one of the seven common diacritics (á à ā a̋ ȁ
 * â ǎ) where one fits, Chao letters otherwise. The result is owned. */
ap_status api_prosody_compose(
    ap_context *ctx, const char *base, const char *style_from, const ap_labels *labels, char **out)
{
    static const uint32_t superscript[] = {0, 0x00B9, 0x00B2, 0x00B3, 0x2074, 0x2075};
    static const char *const common[] = {"44", "22", "33", "55", "11", "42", "24"};
    int stress, style;
    char contour[8], want[8];
    char *bare = NULL;
    char *buf;
    size_t n, w = 0, i, m;
    ap_status st;
    uint32_t mark = 0;

    st = read_marks(base, &stress, contour, &bare, &style);
    if (st == AP_OK && style == STYLE_NONE && style_from != NULL) {
        char *ignored = NULL;
        int s2, st2;
        char c2[8];
        st = read_marks(style_from, &s2, c2, &ignored, &st2);
        free(ignored);
        style = st2;
    }
    if (st != AP_OK) {
        free(bare);
        return st;
    }
    contour_of(ctx, labels, want);
    m = strlen(want);
    if (m == 1) {
        style = STYLE_DIGITS; /* a short tone: neither letters nor diacritics write it (N6) */
    }
    if (style == STYLE_NONE && m > 0 && ctx->prosody_hint == 2) {
        style = STYLE_LETTERS; /* a contour given by number ("@1[tone_35]") */
    }
    if (style == STYLE_NONE && m > 0) {
        style = STYLE_LETTERS;
        for (i = 0; i < sizeof common / sizeof common[0]; i++) {
            if (strcmp(common[i], want) == 0) {
                style = STYLE_DIACRITIC;
            }
        }
    }
    if (style == STYLE_DIACRITIC && m > 0) {
        for (i = 0; i < N_DIACRITICS; i++) {
            if (strcmp(diacritics[i].digits, want) == 0) {
                mark = diacritics[i].cp;
                break;
            }
        }
        if (mark == 0) {
            style = STYLE_LETTERS; /* no diacritic for this contour */
        }
    }
    n = strlen(bare);
    buf = (char *)malloc(n + 32);
    if (buf == NULL) {
        free(bare);
        return AP_ERR_OOM;
    }
    if (api_labels_has(labels, ctx->lab_stress)) {
        w += u8_encode(0x02C8, buf + w);
    } else if (api_labels_has(labels, ctx->lab_stress2)) {
        w += u8_encode(0x02CC, buf + w);
    }
    if (mark != 0 && n > 0) {
        /* the diacritic goes on the first letter */
        uint32_t cp;
        size_t k = u8_decode((const unsigned char *)bare, n, &cp);
        memcpy(buf + w, bare, k);
        w += k;
        w += u8_encode(mark, buf + w);
        memcpy(buf + w, bare + k, n - k);
        w += n - k;
    } else {
        size_t j;
        memcpy(buf + w, bare, n);
        w += n;
        if (m > 0 && style == STYLE_DIGITS) {
            for (j = 0; j < m; j++) {
                w += u8_encode(superscript[want[j] - '0'], buf + w);
            }
        } else if (m > 0) {
            /* Chao letters: one for a level tone, one per point otherwise */
            if (m == 2 && want[0] == want[1]) {
                m = 1;
            }
            for (j = 0; j < m; j++) {
                w += u8_encode(0x02E5 + (uint32_t)('5' - want[j]), buf + w);
            }
        }
    }
    buf[w] = '\0';
    free(bare);
    *out = buf;
    return AP_OK;
}

/* ---- fusion: the prosody of the vowels a rewrite removes --------------- */

/* Height rank of a vowel, open highest, 0 if unknown. */
static int vowel_openness(const ap_context *ctx, const ap_labels *l)
{
    static const char *const heights[] = {"close", "near-close", "close-mid", "mid", "open-mid", "near-open", "open"};
    size_t i;
    for (i = 0; i < sizeof heights / sizeof heights[0]; i++) {
        uint32_t id;
        if (api_strmap_get(&ctx->label_index, heights[i], &id) && api_labels_has(l, id)) {
            return (int)i + 1;
        }
    }
    return 0;
}

int api_prosody_vowel(const ap_context *ctx, ap_seg seg, int *has_prosody)
{
    const ap_segment *s;
    *has_prosody = 0;
    if (seg == AP_SEG_BOUNDARY || ctx->cat_contour < 0 || ctx->lab_vowel < 0) {
        return 0;
    }
    s = api_seg(ctx, seg);
    if (s->partial || !api_prosody_bearer(ctx, &s->labels)) {
        return 0;
    }
    *has_prosody = api_prosody_has(ctx, &s->labels);
    return 1;
}

/* The target vowel (written by the rule, without stress or tone) given the
 * stress and tone of the source vowels (removed by the rule): the strongest
 * stress among them, and the tone of the nucleus among the toned ones, which
 * is the stressed one (primary before secondary), else the most open, else
 * the first. The tone is written in the nucleus's style. */
ap_status api_prosody_carry(ap_context *ctx, ap_seg target, const ap_seg *src, size_t nsrc, ap_seg *out)
{
    ap_labels l;
    const ap_segment *nucleus = NULL;
    int best = -1;
    int stress = 0;
    size_t i;
    char contour[8];
    char *g = NULL;
    char *base;
    ap_status st;

    *out = target;
    for (i = 0; i < nsrc; i++) {
        const ap_segment *s = api_seg(ctx, src[i]);
        int rank;
        char c[8];
        int st_here = api_labels_has(&s->labels, ctx->lab_stress) ? 2
            : api_labels_has(&s->labels, ctx->lab_stress2) ? 1 : 0;
        if (st_here > stress) {
            stress = st_here;
        }
        contour_of(ctx, &s->labels, c);
        if (c[0] == '\0') {
            continue;
        }
        rank = st_here * 16 + vowel_openness(ctx, &s->labels);
        if (rank > best) {
            best = rank;
            nucleus = s;
        }
    }
    if (stress == 0 && nucleus == NULL) {
        return AP_OK;
    }
    l = api_seg(ctx, target)->labels;
    if (stress == 2) {
        api_labels_set(&l, ctx->lab_stress);
    } else if (stress == 1) {
        api_labels_set(&l, ctx->lab_stress2);
    }
    if (nucleus != NULL) {
        contour_of(ctx, &nucleus->labels, contour);
        if ((st = set_tone(ctx, &l, contour)) != AP_OK) {
            return st;
        }
    }
    base = api_strdup(api_seg(ctx, target)->grapheme);
    if (base == NULL) {
        return AP_ERR_OOM;
    }
    {
        char *style = nucleus != NULL ? api_strdup(nucleus->grapheme) : NULL;
        if (nucleus != NULL && style == NULL) {
            free(base);
            return AP_ERR_OOM;
        }
        ctx->prosody_hint = 0;
        st = api_prosody_compose(ctx, base, style, &l, &g);
        free(style);
    }
    free(base);
    if (st != AP_OK) {
        return st;
    }
    st = api_intern_seg(ctx, g, &l, 0, out);
    free(g);
    return st;
}
