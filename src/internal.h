#ifndef AP_INTERNAL_H
#define AP_INTERNAL_H

#include "alteruphono.h"

/* merkmal 1.0's API: mk_system_segment_distance takes score options, and its
 * `descriptive` conventions are those the projection rules of context.c undo */
#if !defined(MK_VERSION_MAJOR) || MK_VERSION_MAJOR < 1
#error "alteruphono needs merkmal 1.0.0 or later"
#endif

#include <stddef.h>
#include <stdint.h>

/* ---- label sets ------------------------------------------------------- */

/* A feature set is a bitset over the context's label table. 256 labels is
 * more than twice what any merkmal system or the 1.x vocabulary needs; a
 * context that would exceed it fails with AP_ERR_LIMIT. */
#define AP_LABEL_WORDS 4
#define AP_MAX_LABELS (AP_LABEL_WORDS * 64)

typedef struct ap_labels {
    uint64_t w[AP_LABEL_WORDS];
} ap_labels;

int api_labels_empty(const ap_labels *a);
int api_labels_equal(const ap_labels *a, const ap_labels *b);
int api_labels_subset(const ap_labels *a, const ap_labels *b);    /* a <= b */
int api_labels_intersect(const ap_labels *a, const ap_labels *b);
int api_labels_has(const ap_labels *a, uint32_t label);
void api_labels_set(ap_labels *a, uint32_t label);
void api_labels_clear(ap_labels *a, uint32_t label);
uint64_t api_labels_hash(const ap_labels *a);

/* ---- string -> id map (open addressing) -------------------------------- */

typedef struct api_strmap {
    char **keys;      /* owned copies */
    uint32_t *values;
    size_t capacity;  /* power of two, 0 when empty */
    size_t count;
} api_strmap;

void api_strmap_free(api_strmap *m);
int api_strmap_get(const api_strmap *m, const char *key, uint32_t *value);
ap_status api_strmap_put(api_strmap *m, const char *key, uint32_t value);
ap_status api_strmap_copy(api_strmap *dst, const api_strmap *src);
uint64_t api_hash_bytes(const void *data, size_t len, uint64_t seed);

/* ---- segments ---------------------------------------------------------- */

typedef struct ap_segment {
    char *grapheme;      /* owned, as given (1.x keeps the atom unnormalized) */
    ap_labels labels;
    int partial;         /* a sound class used as a pattern or element */
    /* 1.x partial_match reads a feature named "-x" as "must not have x";
     * cached here: `positive` is labels minus such names, `negative` the x's */
    ap_labels positive;
    ap_labels negative;
} ap_segment;

typedef struct api_class {
    char *name;
    ap_labels labels;    /* as 1.x stores them: "-x" names included */
} api_class;

/* A universe entry: a grapheme 1.x could look up, with its projected labels
 * computed from merkmal on first use. */
typedef struct api_universe_entry {
    int resolved;
    int found;           /* merkmal resolved it and the projection is non-empty */
    ap_labels labels;
} api_universe_entry;

struct ap_context {
    const mk_system *system;
    ap_context_options options;

    /* labels */
    char **label_names;
    int *label_category;          /* index into category_names, or -1 */
    int *label_negates;           /* for a label "-x", the id of "x"; else -1 */
    size_t label_count;
    api_strmap label_index;
    char **category_names;
    size_t category_count;
    char **alias_from;
    char **alias_to;
    size_t alias_count;
    uint32_t tone_label[5];       /* falling, mid, low, high, rising */
    uint32_t vocabulary_count;    /* labels 0..n-1 are the projection's vocabulary */
    int labial_label;             /* dropped by the projection where a finer place exists */
    /* labels and categories read by the projection's convention rules
     * (docs/v2/DESIGN.md 4.1, merkmal 1.0); -1 when absent; backness is 1.x's "centrality" */
    int lab_vowel, lab_consonant, lab_voiced, lab_voiceless, lab_devoiced, lab_revoiced;
    int lab_with_frication;
    int lab_syllabic;             /* a syllabic consonant bears stress and tone (N6) */
    int cat_height, cat_backness, cat_roundedness;
    /* prosody (src/prosody.c): categories, -1 until api_prosody_init */
    int cat_stress, cat_contour;
    uint32_t lab_stress, lab_stress2;
    uint32_t lab_tone_derived[6]; /* tone, H, M, L, rising, falling */
    /* merkmal distances between segments, for the residue alignment:
     * open addressing on the unordered pair of ids (0 = empty slot) */
    uint64_t *dist_keys;
    double *dist_vals;
    size_t dist_capacity, dist_count;
    int prosody_hint;             /* how the last modifier wrote a tone: 0 not, 1 by name, 2 by number */
    /* featureless sounds a feature pattern was tested against, while
     * watched (ap_context_watch_featureless); NULL when not watched */
    struct api_flog *flog;

    /* classes */
    api_class *classes;
    size_t class_count;
    api_strmap class_index;

    /* segments; id 0 is the boundary */
    ap_segment *segs;
    size_t seg_count;
    size_t seg_capacity;
    uint32_t *seg_table;          /* open addressing over seg ids, 0 = empty slot */
    size_t seg_table_capacity;

    /* universe */
    api_strmap universe_index;    /* grapheme -> universe position */
    api_universe_entry *universe;
    size_t universe_count;
    int reverse_built;
    uint32_t *reverse_table;      /* labels -> universe position + 1, first wins */
    size_t reverse_capacity;
};

typedef struct api_flog {
    unsigned char *seen;          /* per segment id */
    size_t seen_cap;
    ap_seg *list;                 /* first-seen order */
    size_t count, cap;
} api_flog;

/* Note a featureless sound that a feature pattern was tested against (a
 * diagnostic: no-op unless watched, and an allocation failure loses the note). */
void api_featureless_note(const ap_context *ctx, ap_seg seg);

ap_status api_context_label(ap_context *ctx, const char *name, uint32_t *out);
const char *api_resolve_alias(const ap_context *ctx, const char *name);

/* 1.x grapheme_to_features: exact universe lookup. */
ap_status api_lookup(ap_context *ctx, const char *grapheme, ap_labels *out, int *found);
/* 1.x features_to_grapheme: first universe grapheme with exactly these labels. */
ap_status api_reverse(ap_context *ctx, const ap_labels *labels, const char **out);
/* 1.x features.sound(): class, then exact lookup, then the normalized form. */
ap_status api_make_sound(ap_context *ctx, const char *atom, ap_seg *out);

/* prosody (src/prosody.c) */
int api_prosody_name(const char *name);
ap_status api_prosody_label(ap_context *ctx, const char *name, uint32_t *out);
ap_status api_prosody_init(ap_context *ctx);
int api_prosody_has(const ap_context *ctx, const ap_labels *labels);
/* 1 if the labels are a tone-bearing unit: a vowel or a syllabic consonant (N6) */
int api_prosody_bearer(const ap_context *ctx, const ap_labels *labels);
ap_status api_prosody_read(ap_context *ctx, const char *atom, ap_labels *labels);
struct api_modifier;
ap_status api_prosody_after_modifier(ap_context *ctx, const struct api_modifier *m, ap_labels *labels);
void api_prosody_strip(const ap_context *ctx, const ap_labels *in, ap_labels *out);
ap_status api_prosody_compose(
    ap_context *ctx, const char *base, const char *style_from, const ap_labels *labels, char **out);
/* fusion (docs/guide.md 2.5): 1 if seg is a vowel (not a class), and
 * *has_prosody whether it has stress or tone; the prosody of removed source
 * vowels given to a written target vowel */
int api_prosody_vowel(const ap_context *ctx, ap_seg seg, int *has_prosody);
ap_status api_prosody_carry(ap_context *ctx, ap_seg target, const ap_seg *src, size_t nsrc, ap_seg *out);
ap_status api_render_labels(
    ap_context *ctx, const char *old, const ap_labels *labels, int partial, int normalize_old, ap_seg *out);
ap_status api_modify_labels(ap_context *ctx, const struct api_modifier *m, const ap_labels *in, ap_labels *out);
ap_status api_intern_seg(
    ap_context *ctx, const char *grapheme, const ap_labels *labels, int partial, ap_seg *out);
const ap_segment *api_seg(const ap_context *ctx, ap_seg id);

/* 1.x normalize_output: g -> ɡ, ʼ -> ' ; owned. */
ap_status api_normalize_output(const char *in, char **out);
/* 1.x _normalize_grapheme: NFD plus ɡ->g, ’->ʼ, '->ʼ ; owned. */
ap_status api_normalize_lookup(const char *in, char **out);

/* ---- text -------------------------------------------------------------- */

size_t api_utf8_decode(const unsigned char *s, size_t len, uint32_t *cp);
int api_is_py_space(uint32_t cp);
/* 1.x _preprocess: NFD, Unicode whitespace runs to one space, strip,
 * "->" to ">". Owned. */
ap_status api_preprocess(const char *text, char **out);
/* Splits on single spaces (input is preprocessed); returns owned copies. */
ap_status api_split(const char *text, size_t start, size_t end, char ***parts, size_t *count);
void api_free_parts(char **parts, size_t count);
char *api_strndup(const char *s, size_t n);
char *api_strdup(const char *s);

/* ---- tokens and rules --------------------------------------------------- */

typedef enum api_tok_kind {
    API_TOK_SEGMENT,
    API_TOK_BOUNDARY,
    API_TOK_BACKREF,
    API_TOK_EMPTY,
    API_TOK_CHOICE,
    API_TOK_SET,
    API_TOK_FOCUS,
    API_TOK_QUANT,
    API_TOK_SYLLABLE,
    API_TOK_NEGATION
} api_tok_kind;

typedef unsigned int api_role;
#define API_ROLE_NONE       0u
#define API_ROLE_ONSET      (1u << 0)
#define API_ROLE_NUCLEUS    (1u << 1)
#define API_ROLE_CODA       (1u << 2)
#define API_ROLE_OPEN       (1u << 3)
#define API_ROLE_CLOSED     (1u << 4)
#define API_ROLE_STRESSED   (1u << 5)
#define API_ROLE_UNSTRESSED (1u << 6)

typedef struct api_modifier {
    char *text;           /* as written, for 1.x invert_modifiers */
    uint32_t *adds;       /* alias-resolved labels, in written order */
    size_t add_count;
    uint32_t *subs;       /* raw labels */
    size_t sub_count;
} api_modifier;

typedef struct api_tok {
    api_tok_kind kind;
    ap_seg seg;                 /* SEGMENT */
    long index;                 /* BACKREF: 0-based, may be negative (1.x "@0");
                                 * BOUNDARY: 1 for "##", a pause (the form's edges only) */
    api_modifier *modifier;     /* BACKREF, or NULL */
    int stated;                 /* SEGMENT written "x[...]" (N6): the sound x
                                 * so modified, matched by its features
                                 * (any spelling), its prosody stated */
    char quantifier;            /* QUANT: '+', '*' (zero or more, N4) or '?' */
    api_role role;              /* SYLLABLE */
    struct api_tok *children;   /* CHOICE, SET: n children; QUANT, NEGATION: 1 */
    size_t child_count;
} api_tok;

struct ap_rule {
    char *source;
    api_tok *ante;
    size_t ante_count;
    api_tok *post;
    size_t post_count;
    size_t left_len;
    size_t right_len;
    int has_quantifiers;        /* at top level of ante, as 1.x checks */
    int has_syllable;
    size_t max_onset;           /* longest onset the syllabifier builds; 0 = 1.x's 3 */
};

void api_tok_free_children(api_tok *tok);
ap_status api_tok_copy(const api_tok *src, api_tok *dst);
ap_status api_modifier_parse(ap_context *ctx, const char *text, api_modifier **out);
/* A feature bundle, "[f,g]" or "CLASS[f,g]", as the rule parser reads it (I2). */
ap_status api_parse_bundle(ap_context *ctx, const char *text, ap_seg *out);
/* run laws[k] of cascades[k], k < n, untagged, on a form (I4) */
ap_status api_run_laws(ap_context *ctx, const ap_cascade *const *cascades, const size_t *laws, size_t n,
                       const ap_seg *form, size_t length, ap_seg **out, size_t *out_length);
void api_modifier_free(api_modifier *m);
/* 1.x apply_modifiers over the context's categories. */
void api_apply_modifier(const ap_context *ctx, const api_modifier *m, const ap_labels *in, ap_labels *out);
/* 1.x invert_modifiers. */
ap_status api_modifier_invert(ap_context *ctx, const api_modifier *m, api_modifier **out);

/* ---- matching ----------------------------------------------------------- */

/* A binding is an element (segment id) or a set index. */
typedef struct api_binding {
    int is_set;
    ap_seg seg;
    size_t set_index;
} api_binding;

/* 1.x _match_one: returns 1 on a match and fills `out`. */
int api_match_one(
    const ap_context *ctx, ap_seg elem, const api_tok *tok,
    const api_role *roles, size_t roles_len, size_t position, size_t seq_len, api_binding *out);

/* 1.x build_syllable_map over a sequence: roles[i] for every position. */
ap_status api_syllable_roles(
    ap_context *ctx, const ap_seg *seq, size_t n, size_t max_onset, api_role *roles);

/* Candidate sequences (backward, and a cascade's antecedents): each owned. */
struct ap_candidates {
    ap_seg **seqs;
    size_t *lengths;
    size_t count;
};

/* Growable segment buffer. */
typedef struct api_segbuf {
    ap_seg *items;
    size_t count;
    size_t capacity;
} api_segbuf;

ap_status api_segbuf_push(api_segbuf *b, ap_seg s);
ap_status api_segbuf_extend(api_segbuf *b, const ap_seg *s, size_t n);
void api_segbuf_free(api_segbuf *b);

/* 1.x match_pattern for backward: matches `pattern` against `seq` (a window
 * of exactly n elements), fixed or variable as 1.x decides from the top-level
 * tokens. Bindings are flat, in sequence order, as 1.x's MatchResult. */
ap_status api_match_pattern(
    const ap_context *ctx, const ap_seg *seq, size_t n,
    const api_tok *pattern, size_t pattern_len,
    int *matched, api_binding **bindings, size_t *binding_count);

/* Match a context token sequence (may contain quantifiers *, +, ? including ...)
 * forwards starting at `edge` (forward_dir=1) or backwards ending before `edge`
 * (forward_dir=0). Returns 1 if matched, 0 if not, -1 on step-budget overflow. */
int api_match_ctx_span(
    const ap_context *ctx, const ap_seg *seq, size_t n,
    const api_tok *toks, size_t ntoks, size_t edge, int forward_dir);

/* forward application, and the modifier step it shares with backward */
ap_status api_apply_backref_modifier(
    ap_context *ctx, ap_seg elem, const api_modifier *m, ap_seg *out);

void api_diag(ap_diagnosis *d, ap_status status, size_t offset, const char *fmt, ...);

#endif
