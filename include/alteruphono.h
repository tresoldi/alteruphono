#ifndef ALTERUPHONO_H
#define ALTERUPHONO_H

/* alteruphono: sound-change rules applied forwards and backwards, on merkmal
 * feature systems.
 *
 * Conventions (see docs/v2/DESIGN.md section 3):
 * - Every call returns ap_status; results come back through out-parameters,
 *   which belong to the caller only on AP_OK.
 * - Accessors return borrowed pointers valid while their owner lives.
 * - Strings are NUL-terminated UTF-8. Rule and sequence text is normalized to
 *   NFD on the way in, as alteruphono 1.x does.
 * - No global mutable state. A context is used by one thread at a time; give
 *   another thread its own context (ap_context_new or ap_context_clone).
 */

#include <stddef.h>
#include <stdint.h>

#include "merkmal.h"

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) && defined(ALTERUPHONO_SHARED)
#if defined(ALTERUPHONO_BUILDING_LIBRARY)
#define AP_API __declspec(dllexport)
#else
#define AP_API __declspec(dllimport)
#endif
#elif defined(__GNUC__) || defined(__clang__)
#define AP_API __attribute__((visibility("default")))
#else
#define AP_API
#endif

#define AP_VERSION_MAJOR 2
#define AP_VERSION_MINOR 0
#define AP_VERSION_PATCH 0
#define AP_VERSION_STRING "2.0.0"
/* Moves on any change to an exported struct layout, enum, signature or
 * ownership rule. */
#define AP_ABI_VERSION 1

typedef enum ap_status {
    AP_OK = 0,
    AP_ERR_INVALID_ARGUMENT,
    AP_ERR_OOM,
    AP_ERR_PARSE,
    AP_ERR_MERKMAL,
    AP_ERR_UNKNOWN_GRAPHEME,
    AP_ERR_UNKNOWN_FEATURE,
    AP_ERR_UNKNOWN_CLASS,
    AP_ERR_LIMIT,
    AP_ERR_BUFFER_TOO_SMALL,
    AP_ERR_MODEL_FORMAT,
    AP_ERR_INCOMPATIBLE,
    /* A rule that parses but cannot be applied to this input: a set in the
     * output with no matching set in the input, or a back-reference out of
     * range in backward. alteruphono 1.x raised ValueError or IndexError. */
    AP_ERR_RULE
} ap_status;

/* Static text. */
AP_API const char *ap_status_string(ap_status status);
AP_API const char *ap_version_string(void);
AP_API uint32_t ap_abi_version(void);

/* What this build is, for the provenance of stored results. */
typedef struct ap_build_info {
    const char *version;              /* AP_VERSION_STRING */
    uint32_t abi_version;             /* AP_ABI_VERSION */
    /* The commit the library was built from, with "-dirty" if tracked files
     * had uncommitted changes; "" when the build recorded none. setup.py
     * records it; a CMake build only if configured with -DAP_GIT_COMMIT=... */
    const char *git_commit;
    const char *merkmal_version;      /* mk_version_string() of the linked merkmal */
    const char *merkmal_data_profile; /* mk_data_profile(): "cc-by" or "full" */
    /* The `behavior_version` of merkmal's semantic fingerprint of `system`
     * ("" if the fingerprint could not be read), and the fingerprint's
     * SHA-256 (64 hex digits, "" likewise). */
    char merkmal_behavior_version[32];
    char merkmal_fingerprint[65];
} ap_build_info;

/* Fills `out`. `system` is the merkmal system to fingerprint (NULL means
 * "descriptive", the system alteruphono uses). The strings that are pointers
 * are static; the arrays are copies. Each call builds a merkmal registry, so
 * keep the result rather than calling it in a loop. Returns
 * AP_ERR_INVALID_ARGUMENT for a NULL `out`, AP_ERR_MERKMAL if merkmal cannot
 * give the fingerprint (`out` is filled all the same, the two arrays empty). */
AP_API ap_status ap_build_info_get(const char *system, ap_build_info *out);

/* Caller-owned error detail. Every parser takes one; NULL is allowed. */
typedef struct ap_diagnosis {
    ap_status status;
    size_t offset;
    char message[256];
} ap_diagnosis;

typedef struct ap_context ap_context;
typedef struct ap_rule ap_rule;
typedef struct ap_candidates ap_candidates;

/* A segment is an interned id, valid within its context (and its clones, for
 * ids interned before the clone). */
typedef uint32_t ap_seg;
#define AP_SEG_BOUNDARY ((ap_seg)0)

typedef enum ap_projection {
    /* merkmal labels restricted to alteruphono 1.x's vocabulary, with 1.x's
     * categories and its grapheme universe: the parity mode
     * (docs/v2/DESIGN.md section 4.1). */
    AP_PROJECTION_ALTERUPHONO_1 = 0,
    /* every label of the merkmal system (reserved; not implemented in 2.0.0) */
    AP_PROJECTION_NATIVE = 1
} ap_projection;

typedef struct ap_context_options {
    ap_projection projection;
    /* Upper bound on backward candidates; beyond it ap_backward returns
     * AP_ERR_LIMIT instead of an exponential product. */
    size_t max_backward_candidates;
} ap_context_options;

AP_API void ap_context_options_init_defaults(ap_context_options *options);

/* `system` is borrowed: the merkmal registry that owns it must outlive the
 * context. NULL options means the defaults. */
AP_API ap_status ap_context_new(
    const mk_system *system,
    const ap_context_options *options,
    ap_context **out,
    ap_diagnosis *diagnosis
);
AP_API ap_status ap_context_clone(const ap_context *context, ap_context **out);
/* A diagnostic, off by default: while watched, every featureless sound (a
 * grapheme the feature system does not resolve, docs/guide.md 2.5) that a
 * feature pattern (a class such as V, a bundle such as [voiceless]) is tested
 * against is noted once. Such a test never matches, so a rule that relies on
 * it silently does nothing. ap_context_featureless_tested gives the sounds in
 * the order first noted (borrowed, valid until the next call on the context);
 * turning the watch off discards them. A clone is not watched. Matching is
 * the same watched or not. */
AP_API ap_status ap_context_watch_featureless(ap_context *context, int on);
AP_API ap_status ap_context_featureless_tested(const ap_context *context, const ap_seg **segs, size_t *count);
AP_API void ap_context_free(ap_context *context);

/* Segments. ap_intern is 1.x's features.sound(): the grapheme exactly as
 * given (no normalization), a sound class if it names one, else its features
 * from the projection, else a featureless segment. "#" is a segment here, not
 * the boundary (AP_SEG_BOUNDARY), as in 1.x. */
AP_API ap_status ap_intern(ap_context *context, const char *grapheme, ap_seg *out);
/* A segment with exactly these labels (1.x's Sound(grapheme, features, partial)).
 * Labels the context does not know are added to it (AP_ERR_LIMIT past 256). */
AP_API ap_status ap_intern_labels(
    ap_context *context, const char *grapheme, const char *const *labels, size_t count,
    int partial, ap_seg *out);
/* The features of a sound class of the context's class pack, as 1.x stores
 * them ("-x" names included). *found is 0 for a name that is not a class. */
AP_API ap_status ap_class_features(
    const ap_context *context, const char *name, char ***labels, size_t *count, int *found);
AP_API ap_status ap_seg_grapheme(const ap_context *context, ap_seg seg, const char **out);
AP_API ap_status ap_seg_is_partial(const ap_context *context, ap_seg seg, int *out);
/* Labels of a segment, sorted by code point. Free with ap_strings_free. */
AP_API ap_status ap_seg_labels(
    const ap_context *context, ap_seg seg, char ***labels, size_t *count);
AP_API void ap_strings_free(char **strings, size_t count);
AP_API void ap_free(void *pointer);

/* The 1.x feature-system calls, on the context's projection. A NULL result
 * (AP_OK with *found == 0) is 1.x's None. */
AP_API ap_status ap_grapheme_features(
    ap_context *context, const char *grapheme, char ***labels, size_t *count, int *found);
AP_API ap_status ap_features_grapheme(
    ap_context *context, const char *const *labels, size_t count, const char **out, int *found);

/* merkmal's segment dissimilarity in the context's system (0 = identical, 1 = maximal), with
 * merkmal's default score options. *comparable is 0, and *out 1.0, when merkmal cannot compare
 * the two graphemes (one is unknown to it). */
AP_API ap_status ap_segment_distance(
    ap_context *context, const char *a, const char *b, double *out, int *comparable);

/* Sequences: space-separated text, "#" for a boundary. The caller's buffer;
 * AP_ERR_BUFFER_TOO_SMALL reports the needed length in *length. */
AP_API ap_status ap_parse_sequence(
    ap_context *context, const char *text,
    ap_seg *buffer, size_t capacity, size_t *length, ap_diagnosis *diagnosis);
/* Graphemes joined by single spaces; owned, free with ap_free. */
AP_API ap_status ap_render_sequence(
    const ap_context *context, const ap_seg *sequence, size_t length, char **out);

/* Rules. */
AP_API ap_status ap_rule_parse(
    ap_context *context, const char *text, ap_rule **out, ap_diagnosis *diagnosis);
AP_API void ap_rule_free(ap_rule *rule);
/* The longest onset the syllabifier builds for this rule's "_.onset",
 * "_.nucleus" and "_.coda" (default 3, as 1.x). It is a property of the
 * language: 1 for a language without complex onsets (Quechua, Hausa), where
 * the default, which maximises onsets by sonority alone, would make "p j" or
 * "k n" an onset. Onset clusters must still rise in sonority. Word-initial
 * clusters are onsets whatever the limit. n must be at least 1. */
AP_API ap_status ap_rule_set_max_onset(ap_rule *rule, size_t n);
/* The rule's token tree as JSON (the shape of 1.x's Rule dataclass); owned. */
AP_API ap_status ap_rule_to_json(const ap_context *context, const ap_rule *rule, char **out);

/* Application. Output goes to the caller's buffer, as for ap_parse_sequence. */
AP_API ap_status ap_forward(
    ap_context *context, const ap_rule *rule,
    const ap_seg *input, size_t length,
    ap_seg *output, size_t capacity, size_t *written);
/* Several rules applied simultaneously, as one change: at each position the
 * first rule (in the order given) that matches rewrites, every rule reads the
 * input, never another rule's output, and the rewritten focus is skipped. A
 * quantified rule (C+, C*, V?) takes part like any other: its focus is as
 * long as what it matched at that position. One rule is ap_forward. */
AP_API ap_status ap_forward_group(
    ap_context *context, const ap_rule *const *rules, size_t count,
    const ap_seg *input, size_t length,
    ap_seg *output, size_t capacity, size_t *written);
/* A law's text as the rules it stands for (owned; free with
 * ap_strings_free). Rules separated by ";" are one simultaneous change; a set
 * whose alternatives are sequences ("{n k|š k} > {h k|s k}") stands for one
 * rule per alternative, applied simultaneously. Sets of sequences in one rule
 * must have the same number of alternatives (AP_ERR_PARSE otherwise). Any
 * other text is one rule, unchanged. */
AP_API ap_status ap_law_split(const char *text, char ***rules, size_t *count);

AP_API ap_status ap_backward(
    ap_context *context, const ap_rule *rule,
    const ap_seg *input, size_t length, ap_candidates **out);
AP_API size_t ap_candidates_count(const ap_candidates *candidates);
AP_API ap_status ap_candidates_get(
    const ap_candidates *candidates, size_t index, const ap_seg **sequence, size_t *length);
AP_API void ap_candidates_free(ap_candidates *candidates);


/* ---- derivations (docs/ROADMAP.md, milestone C1) ----------------------------
 *
 * A cascade is the ordered laws of one line of descent, each a rule with its
 * provenance (id, source, locus, note: strings, NULL or "" for none); the
 * order is the relative chronology. Its rules are parsed in, and only valid
 * with, the context given to ap_cascade_add.
 *
 * Forms. The functions here take and return *forms*: segments without word
 * boundaries. A form is normalised as its written text: boundaries, "#"
 * segments and empty graphemes are dropped, and the rest re-parsed as
 * "# g1 g2 ... #", exactly as ap_parse_sequence reads it; every law sees that
 * wrapped sequence, and its output is normalised again before the next law.
 * Two forms are the same form when their graphemes are.
 *
 * ap_cascade_derive records every stage: stage 0 is the input, stage i the
 * form after law i-1. ap_cascade_antecedents runs the cascade backward,
 * undoing laws from last to first and keeping a proposal of ap_backward only
 * if the law maps it back onto the current form; each stage keeps at most
 * `limit` forms (>= 1), and *complete is 0 when a stage was cut short (the
 * forms returned are then verified but not exhaustive). They come sorted by
 * grapheme code points. ap_cascade_check derives a proto-form and aligns the
 * output with an attested form (substitution: ap_segment_distance; a gap:
 * `gap`); the residue is every aligned position where they differ. */

typedef struct ap_cascade ap_cascade;
typedef struct ap_derivation ap_derivation;
typedef struct ap_check ap_check;

/* a gap in a residue (a segment one side has and the other lacks) */
#define AP_SEG_GAP ((ap_seg)0xFFFFFFFFu)

typedef struct ap_residue {
    size_t position;  /* index in the derived form (where the attested-only segment would go) */
    ap_seg derived;   /* AP_SEG_GAP when only the attested form has a segment here */
    ap_seg attested;  /* AP_SEG_GAP when only the derived form has one */
    ap_seg left;      /* the derived form's neighbours; AP_SEG_BOUNDARY at an edge */
    ap_seg right;
} ap_residue;

AP_API ap_status ap_cascade_new(const char *name, ap_cascade **out);
AP_API void ap_cascade_free(ap_cascade *cascade);
AP_API ap_status ap_cascade_add(
    ap_cascade *cascade, ap_context *context, const char *rule,
    const char *id, const char *source, const char *locus, const char *note,
    ap_diagnosis *diagnosis);
/* The longest syllable onset for every law of the cascade, those already
 * added and those added later (see ap_rule_set_max_onset). */
AP_API ap_status ap_cascade_set_max_onset(ap_cascade *cascade, size_t n);
/* Morphological conditioning (notation N3): law `index` applies only to a
 * form carrying one of the `only` tags (to every form if there are none) and
 * none of the `except` tags; the tags of a form are given to the _tagged
 * calls below (a form given to the untagged calls has none). Replaces the
 * law's earlier tags; strings are copied. */
AP_API ap_status ap_cascade_set_law_tags(
    ap_cascade *cascade, size_t index, const char *const *only, size_t only_count,
    const char *const *except, size_t except_count);
/* Law flags (ap_cascade_set_law_flags):
 * AP_LAW_BLOCK_MORPHEME: the law treats "+" as an opaque morpheme boundary
 * rather than seeing through it (tautomorphemic / boundary-blocked change).
 * AP_LAW_OPTIONAL: variable/optional rule (e.g. dialectal variation or lexical
 * diffusion); defaults to prob=0.5 when prob is still 1.0.
 * AP_LAW_SPORADIC: sporadic change (metathesis, dissimilation, haplology);
 * defaults to prob=0.15 when prob is still 1.0. */
#define AP_LAW_BLOCK_MORPHEME 1u
#define AP_LAW_OPTIONAL       2u
#define AP_LAW_SPORADIC       4u

AP_API ap_status ap_cascade_set_law_flags(ap_cascade *cascade, size_t index, unsigned int flags);
AP_API ap_status ap_cascade_law_flags(const ap_cascade *cascade, size_t index, unsigned int *flags);
AP_API ap_status ap_cascade_set_law_prob(ap_cascade *cascade, size_t index, double prob);
AP_API ap_status ap_cascade_law_prob(const ap_cascade *cascade, size_t index, double *prob);
/* Borrowed, valid until the law's tags are set again or the cascade freed. */
AP_API ap_status ap_cascade_law_tags(
    const ap_cascade *cascade, size_t index, const char *const **only, size_t *only_count,
    const char *const **except, size_t *except_count);
AP_API size_t ap_cascade_count(const ap_cascade *cascade);
AP_API const char *ap_cascade_name(const ap_cascade *cascade);
/* Borrowed strings, valid while the cascade lives; "" for an absent field. */
AP_API ap_status ap_cascade_law(
    const ap_cascade *cascade, size_t index, const char **rule, const char **id,
    const char **source, const char **locus, const char **note);

AP_API ap_status ap_cascade_derive(
    ap_context *context, const ap_cascade *cascade,
    const ap_seg *form, size_t length, ap_derivation **out);
AP_API ap_status ap_cascade_derive_tagged(
    ap_context *context, const ap_cascade *cascade,
    const ap_seg *form, size_t length, const char *const *tags, size_t tag_count,
    ap_derivation **out);
AP_API size_t ap_derivation_stage_count(const ap_derivation *derivation);
AP_API ap_status ap_derivation_stage(
    const ap_derivation *derivation, size_t index, const ap_seg **form, size_t *length);
/* whether law `index` changed the form */
AP_API ap_status ap_derivation_changed(const ap_derivation *derivation, size_t index, int *changed);
AP_API void ap_derivation_free(ap_derivation *derivation);

AP_API ap_status ap_cascade_antecedents(
    ap_context *context, const ap_cascade *cascade,
    const ap_seg *reflex, size_t length, size_t limit,
    ap_candidates **out, int *complete);
AP_API ap_status ap_cascade_antecedents_tagged(
    ap_context *context, const ap_cascade *cascade,
    const ap_seg *reflex, size_t length, const char *const *tags, size_t tag_count,
    size_t limit, ap_candidates **out, int *complete);
/* Trace-licensed backward search through a cascade containing context-free
 * deletions (e.g. vanished phonemes such as laryngeals "h₂ > :null:" or
 * fused morpheme boundaries "+ > :null:"). Up to `max_latents` deleted
 * symbols may be restored per form, and only where an earlier law in the
 * cascade counterfactually licenses each insertion (triggering a change or
 * blocking a boundary-blocked law). Every returned candidate is verified
 * forward against `reflex`. */
AP_API ap_status ap_cascade_antecedents_latent(
    ap_context *context, const ap_cascade *cascade,
    const ap_seg *reflex, size_t length, const char *const *tags, size_t tag_count,
    size_t max_latents, size_t limit, ap_candidates **out, int *complete);

/* ---- probabilistic forward distributions & posterior-scored antecedents ----
 *
 * Propagates single forms or uncertain polymorphic input distributions through
 * cascades containing optional/sporadic/probabilistic laws (prob in (0, 1]),
 * and scores forward-verified antecedents by exact cascade likelihood
 * P(reflex | antecedent, cascade), returning normalized posteriors and
 * Shannon entropy H = -sum p log2 p (bits). */

typedef struct ap_form_dist ap_form_dist;

AP_API void ap_form_dist_free(ap_form_dist *dist);
AP_API size_t ap_form_dist_count(const ap_form_dist *dist);
AP_API ap_status ap_form_dist_get(
    const ap_form_dist *dist, size_t index,
    const ap_seg **form, size_t *length, double *prob, double *log_prob);
AP_API double ap_form_dist_entropy(const ap_form_dist *dist);
AP_API double ap_form_dist_total_mass(const ap_form_dist *dist);

AP_API ap_status ap_cascade_derive_prob(
    ap_context *context, const ap_cascade *cascade,
    const ap_seg *form, size_t length,
    const char *const *tags, size_t tag_count,
    size_t max_states, ap_form_dist **out);

AP_API ap_status ap_cascade_derive_dist(
    ap_context *context, const ap_cascade *cascade,
    const ap_seg *const *forms, const size_t *lengths, const double *priors, size_t form_count,
    const char *const *tags, size_t tag_count,
    size_t max_states, ap_form_dist **out);

AP_API ap_status ap_cascade_antecedents_prob(
    ap_context *context, const ap_cascade *cascade,
    const ap_seg *reflex, size_t length,
    const char *const *tags, size_t tag_count,
    size_t max_latents, size_t limit,
    ap_form_dist **out, int *complete);

AP_API ap_status ap_cascade_check(
    ap_context *context, const ap_cascade *cascade,
    const ap_seg *proto, size_t proto_length,
    const ap_seg *attested, size_t attested_length,
    double gap, ap_check **out);
AP_API ap_status ap_cascade_check_tagged(
    ap_context *context, const ap_cascade *cascade,
    const ap_seg *proto, size_t proto_length,
    const ap_seg *attested, size_t attested_length,
    const char *const *tags, size_t tag_count,
    double gap, ap_check **out);
AP_API const ap_derivation *ap_check_derivation(const ap_check *check);
/* the attested form, normalised */
AP_API ap_status ap_check_attested(const ap_check *check, const ap_seg **form, size_t *length);
AP_API size_t ap_check_residue_count(const ap_check *check);
AP_API ap_status ap_check_residue(const ap_check *check, size_t index, ap_residue *out);
AP_API void ap_check_free(ap_check *check);


/* ---- law induction from residue (ROADMAP C3; docs/v2/INDUCTION-PLAN.md) ----
 *
 * ap_induce proposes laws for what a cascade leaves unexplained in one
 * daughter, keeping fitting and testing apart, as alteruphono.induction
 * describes. The reflex table holds each cognate set's proto-form and the
 * daughter's attested reflex (a set without a reflex is left out of the
 * table). The class pack holds the sound classes an environment may be
 * generalised to, each with its member graphemes, and the size of the
 * grapheme universe (an unconditioned slot's generality is that size + 1).
 *
 * The held-out sets are given by id (held_out non-NULL; count may be 0), or
 * drawn from the table with the options' fraction and seed (held_out NULL).
 * The seeded draw is SplitMix64 with a Fisher-Yates shuffle of the sorted
 * ids; it is not Python's random.shuffle, so the Python wrapper passes ids.
 *
 * Every string an induction returns is owned by it and lives until
 * ap_induction_free. A pattern's sides are graphemes, "-" for a gap; an
 * environment slot is "" when unconditioned. */

typedef struct ap_reflex_table ap_reflex_table;
typedef struct ap_class_pack ap_class_pack;
typedef struct ap_induction ap_induction;

AP_API ap_status ap_reflex_table_new(ap_reflex_table **out);
AP_API void ap_reflex_table_free(ap_reflex_table *table);
/* A duplicate set id, an empty id or an empty attested form is
 * AP_ERR_INVALID_ARGUMENT. */
AP_API ap_status ap_reflex_table_add(
    ap_reflex_table *table, const char *set_id,
    const ap_seg *proto, size_t proto_length, const ap_seg *attested, size_t attested_length);
AP_API size_t ap_reflex_table_count(const ap_reflex_table *table);
AP_API ap_status ap_reflex_table_get(
    const ap_reflex_table *table, size_t index, const char **set_id,
    const ap_seg **proto, size_t *proto_length,
    const ap_seg **attested, size_t *attested_length);

AP_API ap_status ap_class_pack_new(size_t universe_size, ap_class_pack **out);
AP_API void ap_class_pack_free(ap_class_pack *pack);
/* A class without members is ignored; a duplicate name is AP_ERR_INVALID_ARGUMENT. */
AP_API ap_status ap_class_pack_add(
    ap_class_pack *pack, const char *name, const char *const *members, size_t count);

typedef struct ap_induce_options {
    size_t struct_size;       /* sizeof(ap_induce_options) */
    size_t min_support;       /* training sets a correspondence needs (default 2) */
    size_t top;               /* candidates kept per correspondence (default 3) */
    double held_out_fraction; /* with held_out NULL: in [0, 1) (default 0.3) */
    uint64_t seed;            /* with held_out NULL (default 0) */
    unsigned kinds;           /* AP_INDUCE_* bits proposed (default substitution | deletion,
                                 C3's); a callers' struct ending before it gets the default */
    unsigned environments;    /* AP_INDUCE_ENV_* bits: the slot options beside "", "#" and the
                                 observed neighbours (default classes, C3's) */
    int place;                /* I4: try each candidate at every position of the cascade, and
                                 read one-segment environments at every stage too (default 0:
                                 scored after the last law, environments from the derived forms) */
    size_t reorder_top;       /* I4, with place: re-order the laws interacting with the first
                                 reorder_top candidates (default 0) */
    size_t max_reorder;       /* I4: the most laws, the candidate included, permuted
                                 exhaustively (default 8, at most 10); beyond it, no re-ordering */
} ap_induce_options;

/* the kinds of law ap_induce proposes (docs/v2/INDUCTION-PLAN.md, I1); a
 * correspondence of a kind not asked for is listed as uninduced */
#define AP_INDUCE_SUBSTITUTION 1u /* x > y */
#define AP_INDUCE_DELETION 2u     /* x > :null: */
#define AP_INDUCE_INSERTION 4u    /* :null: > y / L _ R, at least one slot conditioned */
#define AP_INDUCE_MERGED 8u       /* one feature change shared by several substitutions, as one
                                     law, X[...] > @1[...] (I2); proposed beside its parts */
#define AP_INDUCE_MULTI 16u       /* a run of adjacent residue as one law (I3): x1 x2 > y1 y2,
                                     fusion x1 x2 > y, fission x > y1 y2, metathesis
                                     x1 x2 > @2 @1; proposed beside its one-segment parts */

/* the environment options of a slot (INDUCTION-PLAN.md, I2) */
#define AP_INDUCE_ENV_CLASSES 1u  /* the class pack's classes holding an observed neighbour */
#define AP_INDUCE_ENV_BUNDLES 2u  /* the features all observed neighbours share, C[...], V[...]
                                     or [...], and each relaxation of it by one feature */

AP_API void ap_induce_options_init(ap_induce_options *options);

AP_API ap_status ap_induce(
    ap_context *context, const ap_cascade *cascade, const ap_reflex_table *table,
    const char *const *held_out, size_t held_out_count, const ap_class_pack *classes,
    const ap_induce_options *options, ap_induction **out);
AP_API void ap_induction_free(ap_induction *induction);

typedef enum ap_induce_list {
    AP_INDUCE_TRAIN_SETS = 0,  /* of the induction: the training set ids, sorted */
    AP_INDUCE_HELD_OUT_SETS,   /* of the induction: the held-out set ids, sorted */
    AP_INDUCE_SUPPORT,         /* of a candidate: training sets showing its correspondence */
    AP_INDUCE_TRAIN_GAINED,    /* of a candidate: sets it makes regular */
    AP_INDUCE_TRAIN_BROKEN,    /* of a candidate: regular sets it breaks */
    AP_INDUCE_HELD_OUT_GAINED,
    AP_INDUCE_HELD_OUT_BROKEN
} ap_induce_list;

typedef struct ap_induce_score {
    size_t sets, gained, broken, residue_removed, residue_created;
} ap_induce_score;

typedef struct ap_induce_candidate {
    const char *rule;      /* the law, in alteruphono notation */
    const char *derived;   /* the correspondence: derived : attested */
    const char *attested;
    const char *left;      /* environment slots as written in the rule */
    const char *right;
    size_t generality;     /* product of the slots' generalities */
    size_t tied;           /* environments tying with the best on training */
    size_t pattern;        /* index of its correspondence (ap_induction_occurrence) */
    ap_induce_score train;
    ap_induce_score held_out;
    int has_held_out;      /* 0 when nothing is held out */
} ap_induce_candidate;

AP_API size_t ap_induction_regular(const ap_induction *induction, int held_out);
AP_API size_t ap_induction_examined(const ap_induction *induction);
/* AP_INDUCE_TRAIN_SETS or _HELD_OUT_SETS */
AP_API ap_status ap_induction_sets(
    const ap_induction *induction, ap_induce_list list, const char *const **ids, size_t *count);
/* Candidates, the best per correspondence first and then ranked by training. */
AP_API size_t ap_induction_candidate_count(const ap_induction *induction);
AP_API ap_status ap_induction_candidate(
    const ap_induction *induction, size_t index, ap_induce_candidate *out);
AP_API ap_status ap_induction_candidate_sets(
    const ap_induction *induction, size_t index, ap_induce_list list,
    const char *const **ids, size_t *count);
/* A candidate's kind, one AP_INDUCE_* bit; 0 for an index out of range. */
AP_API unsigned ap_induction_candidate_kind(const ap_induction *induction, size_t index);
/* A merged candidate's members, the correspondences it groups (0 for other kinds):
 * each with the sets it gains, among the training and held-out sets showing that
 * member. A merged law whose held-out gain comes from one member only is no
 * better evidence than that member's own law. */
AP_API size_t ap_induction_candidate_member_count(const ap_induction *induction, size_t index);
AP_API ap_status ap_induction_candidate_member(
    const ap_induction *induction, size_t index, size_t member, const char **derived,
    const char **attested, size_t *train_gained, size_t *held_out_gained);
/* I4, placement (with options.place): the candidate inserted before law
 * `position` of the cascade (the cascade's count: after the last law).
 * Positions with the same training score tie; `position` is the latest of
 * them. The relations count training sets, classified as chronology does on
 * the form entering the earlier law's slot: with the law before the
 * candidate (earlier) and the law after it (later), each [feeding, bleeding,
 * counterfeeding, counterbleeding]. */
typedef struct ap_induce_placement {
    size_t position;
    size_t tied;              /* positions tying, the best included */
    ap_induce_score train;
    ap_induce_score held_out; /* at `position` */
    int has_held_out;
    size_t earlier[4];        /* with law position-1 (zeros at position 0) */
    size_t later[4];          /* with law position (zeros after the last law) */
    const char *end_rule;     /* the rule with its output as read after the last law, where an
                                 output read at an earlier stage scored better and was taken
                                 (else NULL) */
    const char *alt_rule;     /* an output read at an earlier stage that scores as well: an
                                 alternative reading the data do not decide against (else NULL) */
    size_t alt_tied;          /* its tying positions (ap_induction_candidate_alt_tied_position) */
} ap_induce_placement;
/* AP_ERR_INVALID_ARGUMENT when the candidate was not placed */
AP_API ap_status ap_induction_candidate_placement(
    const ap_induction *induction, size_t index, ap_induce_placement *out);
AP_API ap_status ap_induction_candidate_tied_position(
    const ap_induction *induction, size_t index, size_t tie, size_t *position);

/* I4, re-ordering (with options.reorder_top): at the best position, the laws
 * that interact with the candidate on the training forms, the laws that
 * interact with those, and so on (the transitive closure), are permuted
 * together with it, in the slots they hold, the others keeping their order.
 * A proposal about the chronology, never applied to the cascade. */
typedef struct ap_induce_reordering {
    int evaluated;            /* 0: more interacting laws than max_reorder allows */
    size_t interacting;       /* laws in the candidate's interaction closure (when not evaluated:
                                 at least this many) */
    size_t orders;            /* orders evaluated */
    size_t tied;              /* orders reaching the best training score */
    int improves;             /* the best order scores better than the placement */
    ap_induce_score train;    /* the best order's */
    ap_induce_score held_out; /* the best order's, computed once */
    int has_held_out;
    size_t direct;            /* of them, interacting with the candidate itself */
} ap_induce_reordering;
/* Rivals: candidates of another kind that derive in full one of the same
 * training sets as this one (at their placements when placed, else after the
 * last law), so that each alone accounts for that set's residue. Kinds are
 * never ranked against each other; this links them. Indices into the
 * candidate list, ascending. */
AP_API size_t ap_induction_candidate_rival_count(const ap_induction *induction, size_t index);
AP_API ap_status ap_induction_candidate_rival(
    const ap_induction *induction, size_t index, size_t rival, size_t *other);
/* Tying position `tie` (0..alt_tied-1) of the candidate's alternative reading. */
AP_API ap_status ap_induction_candidate_alt_tied_position(
    const ap_induction *induction, size_t index, size_t tie, size_t *position);
AP_API ap_status ap_induction_candidate_reordering(
    const ap_induction *induction, size_t index, ap_induce_reordering *out);
/* law `slot` (0..count) of the best order: a law index of the cascade, or the
 * cascade's count for the candidate */
AP_API ap_status ap_induction_candidate_reorder_law(
    const ap_induction *induction, size_t index, size_t slot, size_t *law);

/* Correspondences with enough support that no candidate grammar covers
 * (a kind not asked for), in the order of support. */
AP_API size_t ap_induction_uninduced_count(const ap_induction *induction);
AP_API ap_status ap_induction_uninduced(
    const ap_induction *induction, size_t index, const char **derived, const char **attested,
    const char *const **support, size_t *count);
/* A correspondence's training occurrences: set id and the derived form's
 * neighbours ("#" at an edge), in set order then position. */
AP_API size_t ap_induction_occurrence_count(const ap_induction *induction, size_t pattern);
AP_API ap_status ap_induction_occurrence(
    const ap_induction *induction, size_t pattern, size_t index,
    const char **set_id, const char **left, const char **right);

/* ---- the change model (docs/v2/DESIGN.md 6; docs/v2/CALIBRATION_M4b.md) ----
 *
 * A pack is text: a version line, the merkmal system and its feature-vector
 * labels (checked against the context's system at load), the parameters, and
 * the catalogue rules with their weights (compiled in the context). Packs
 * built from Index Diachronica carry its rules verbatim and are never
 * committed (DESIGN D6).
 *
 * The model caches feature vectors, distances and per-environment catalogue
 * reflexes, so it is used by one thread at a time, like its context, and only
 * with the context it was loaded into.
 *
 * eta(y) is the model's linear predictor for each candidate reflex (0 for the
 * source itself, which is "no change"); "-" is deletion; left and right are
 * proto-neighbours or "#". branch_offset is added to every change (0 = the
 * population mean). Relative rates, for a consumer that sets its own overall
 * rate, are exp(eta) over the candidates other than the source. */

typedef struct ap_model ap_model;

AP_API ap_status ap_model_load(
    ap_context *context, const char *text, size_t length, ap_model **out, ap_diagnosis *diagnosis);
AP_API void ap_model_free(ap_model *model);
AP_API ap_status ap_model_eta(
    ap_model *model, ap_context *context, const char *source, const char *left, const char *right,
    const char *const *candidates, size_t count, double branch_offset, double *eta);
AP_API ap_status ap_model_logprob(
    ap_model *model, ap_context *context, const char *source, const char *left, const char *right,
    const char *const *candidates, size_t count, double branch_offset, double *logp);

/* ---- rule naturalness, telescoping, and uncertainty diagnostics ------------
 *
 * Evaluates a sound-change rule against merkmal feature geometry, typological
 * directionality, telescoping heuristics, and (optionally) an empirical
 * ap_model (e.g. exported from cms). Always reports both a calibrated
 * naturalness probability and explicit binary entropy uncertainty in [0, 1]. */

typedef struct ap_rule_diagnosis {
    int valid;
    int is_deletion;
    int is_insertion;
    int is_class_rule;
    int has_context;
    size_t feature_delta;
    double merkmal_distance;          /* [0, 1], or -1.0 when not applicable */
    int direction;                    /* +1 natural, -1 unnatural, 0 neutral */
    int likely_telescoped;            /* 1 if likely multi-step telescoped change */
    double naturalness_prob;          /* calibrated P(natural single-step) in (0, 1) */
    double uncertainty;               /* binary entropy H(P) in [0, 1] bits */
    int has_empirical;                /* 1 when optional_model scored this rule */
    double empirical_eta;             /* ap_model_eta(dst | src, L, R) */
    double empirical_logprob;         /* ap_model_logprob(dst | src, L, R) */
    char source_seg[32];
    char target_seg[32];
    char suggested_intermediate[96];
    char summary[256];
} ap_rule_diagnosis;

AP_API ap_status ap_diagnose_rule(
    ap_context *context, const char *rule_text, ap_model *optional_model,
    ap_rule_diagnosis *out);

/* ---- cascade audit and relative chronology (ROADMAP C1, C2) ----------------
 *
 * ap_cascade_audit evaluates every entry of a reflex table through a cascade,
 * counting regular vs irregular reflexes, residue counts, and how many forms
 * each law changes (0 = idle law).
 *
 * ap_chronology_infer evaluates orderings of a cascade's laws against a reflex
 * table (exhaustive up to max_exhaustive, default 8; seeded local search
 * beyond) and reports which pairwise precedences are established by the data
 * vs undetermined, with margins, supporting/opposing set ids, and feeding /
 * bleeding / counterfeeding / counterbleeding classifications. */

typedef struct ap_audit ap_audit;
typedef struct ap_chronology ap_chronology;

AP_API ap_status ap_cascade_audit(
    ap_context *context, const ap_cascade *cascade, const ap_reflex_table *table,
    double gap, ap_audit **out);
AP_API void ap_audit_free(ap_audit *audit);
AP_API size_t ap_audit_total(const ap_audit *audit);
AP_API size_t ap_audit_regular_count(const ap_audit *audit);
AP_API size_t ap_audit_irregular_count(const ap_audit *audit);
AP_API size_t ap_audit_law_applied(const ap_audit *audit, size_t law_index);
AP_API ap_status ap_audit_entry(
    const ap_audit *audit, size_t index, const char **set_id, int *regular, size_t *residue_count);

typedef struct ap_chronology_options {
    size_t struct_size;    /* sizeof(ap_chronology_options) */
    size_t max_exhaustive; /* default 8 */
    size_t restarts;       /* local search restarts when law_count > max_exhaustive (default 20) */
    uint64_t seed;         /* SplitMix64 seed for local search (default 0) */
} ap_chronology_options;

typedef struct ap_precedence {
    size_t earlier;        /* index of earlier law in cascade */
    size_t later;          /* index of later law in cascade */
    int established;       /* 1 = established, 0 = undetermined */
    size_t margin;         /* sets lost by best order with reverse precedence (0 if undetermined) */
    int in_given_order;    /* 1 if earlier < later in the given cascade */
    size_t interactions[4]; /* counts over supporting sets: [feeding, bleeding, counterfeeding, counterbleeding] */
} ap_precedence;

AP_API void ap_chronology_options_init(ap_chronology_options *options);
AP_API ap_status ap_chronology_infer(
    ap_context *context, const ap_cascade *cascade, const ap_reflex_table *table,
    const ap_chronology_options *options, ap_chronology **out);
AP_API void ap_chronology_free(ap_chronology *chron);
AP_API size_t ap_chronology_total(const ap_chronology *chron);
AP_API size_t ap_chronology_given_score(const ap_chronology *chron);
AP_API size_t ap_chronology_best_score(const ap_chronology *chron);
AP_API size_t ap_chronology_optimal_orders(const ap_chronology *chron);
AP_API size_t ap_chronology_orders_evaluated(const ap_chronology *chron);
AP_API int ap_chronology_exhaustive(const ap_chronology *chron);
AP_API ap_status ap_chronology_best_order(
    const ap_chronology *chron, const size_t **order, size_t *count);
AP_API size_t ap_chronology_precedence_count(const ap_chronology *chron);
AP_API ap_status ap_chronology_precedence(
    const ap_chronology *chron, size_t index, ap_precedence *out);
AP_API ap_status ap_chronology_precedence_sets(
    const ap_chronology *chron, size_t index, int against,
    const char *const **ids, size_t *count);

#ifdef __cplusplus
}
#endif

#endif
