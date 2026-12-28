/* Rule naturalness, telescoping, and uncertainty diagnostics (ap_diagnose_rule).
 *
 * Combines merkmal feature-geometry distance, label symmetric-difference delta,
 * typological lenition/fortition directionality, phonetic telescoping detection
 * (e.g., p > h via p > f > h; k > s via k > tʃ > s; stop > deletion), and
 * optional Bayesian updating against an empirical ap_model (cms change-rate
 * pack). Reports both calibrated naturalness_prob and explicit binary Shannon
 * uncertainty H(P) in [0, 1] bits. */

#include "internal.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct diag_flags {
    int vowel;
    int consonant;
    int obstruent;
    int voiced;
    int manner;    /* -1 none, 0 stop, 1 affricate, 2 fricative, 3 approximant */
    int labial;
    int coronal;
    int velar;
    int glottal;
    int palatal;
    int sibilant;
    int rhotic;
    int is_long;
    int central;
    int nasalized;
    int aspirated;
} diag_flags;

static void inspect_seg_flags(const ap_context *ctx, ap_seg seg_id, diag_flags *f)
{
    const ap_segment *s;
    size_t i;

    memset(f, 0, sizeof(*f));
    f->manner = -1;
    if (seg_id == AP_SEG_BOUNDARY || seg_id >= ctx->seg_count) {
        return;
    }
    s = api_seg(ctx, seg_id);
    for (i = 0; i < ctx->label_count; i++) {
        const char *l;
        if (!api_labels_has(&s->labels, (uint32_t)i)) {
            continue;
        }
        l = ctx->label_names[i];
        if (strcmp(l, "vowel") == 0) f->vowel = 1;
        else if (strcmp(l, "consonant") == 0) f->consonant = 1;
        else if (strcmp(l, "voiced") == 0) f->voiced = 1;
        else if (strcmp(l, "stop") == 0) { f->obstruent = 1; if (f->manner < 0) f->manner = 0; }
        else if (strcmp(l, "affricate") == 0) { f->obstruent = 1; if (f->manner < 0) f->manner = 1; }
        else if (strcmp(l, "fricative") == 0) { f->obstruent = 1; if (f->manner < 0) f->manner = 2; }
        else if (strcmp(l, "approximant") == 0) { if (f->manner < 0) f->manner = 3; }
        else if (strcmp(l, "bilabial") == 0 || strcmp(l, "labio-dental") == 0
                 || strcmp(l, "labial") == 0) f->labial = 1;
        else if (strcmp(l, "alveolar") == 0 || strcmp(l, "dental") == 0
                 || strcmp(l, "post-alveolar") == 0 || strcmp(l, "retroflex") == 0) f->coronal = 1;
        else if (strcmp(l, "velar") == 0 || strcmp(l, "uvular") == 0) f->velar = 1;
        else if (strcmp(l, "glottal") == 0) f->glottal = 1;
        else if (strcmp(l, "palatal") == 0 || strcmp(l, "post-alveolar") == 0
                 || strcmp(l, "alveolo-palatal") == 0 || strcmp(l, "palatalized") == 0) f->palatal = 1;
        else if (strcmp(l, "sibilant") == 0) f->sibilant = 1;
        else if (strcmp(l, "tap") == 0 || strcmp(l, "trill") == 0) f->rhotic = 1;
        else if (strcmp(l, "long") == 0) f->is_long = 1;
        else if (strcmp(l, "central") == 0) f->central = 1;
        else if (strcmp(l, "nasalized") == 0) f->nasalized = 1;
        else if (strcmp(l, "aspirated") == 0) f->aspirated = 1;
    }
}

static size_t label_sym_diff(const ap_context *ctx, const ap_labels *a, const ap_labels *b)
{
    size_t i, diff = 0;
    for (i = 0; i < ctx->vocabulary_count && i < ctx->label_count; i++) {
        int ha = api_labels_has(a, (uint32_t)i);
        int hb = api_labels_has(b, (uint32_t)i);
        if (ha != hb) {
            diff++;
        }
    }
    return diff;
}

static int eval_direction(const diag_flags *a, const diag_flags *b)
{
    int pos = 0, neg = 0;

    if (a->obstruent && b->obstruent && a->voiced != b->voiced) {
        if (b->voiced) pos = 1; else neg = 1;
    }
    if (a->manner >= 0 && b->manner >= 0 && a->manner != b->manner && !a->rhotic && !b->rhotic) {
        if (b->manner > a->manner) pos = 1; else neg = 1;
    }
    if (a->consonant && b->consonant && a->glottal != b->glottal) {
        if (b->glottal) pos = 1; else neg = 1;
    }
    if (a->is_long != b->is_long) {
        if (!b->is_long) pos = 1; else neg = 1;
    }
    if (a->palatal != b->palatal) {
        if (b->palatal) pos = 1; else neg = 1;
    }
    if (a->aspirated != b->aspirated && a->obstruent && b->obstruent) {
        if (!b->aspirated) pos = 1; else neg = 1;
    }
    if (a->vowel && b->vowel) {
        if (a->central != b->central) {
            if (b->central) pos = 1; else neg = 1;
        }
        if (a->nasalized != b->nasalized) {
            if (b->nasalized) pos = 1; else neg = 1;
        }
    }
    if (pos && !neg) return 1;
    if (neg && !pos) return -1;
    return 0;
}

static double sigmoid(double x)
{
    if (x >= 20.0) return 1.0 / (1.0 + exp(-20.0));
    if (x <= -20.0) return 1.0 / (1.0 + exp(20.0));
    return 1.0 / (1.0 + exp(-x));
}

static double binary_entropy(double p)
{
    if (p <= 1e-12 || p >= 1.0 - 1e-12) {
        return 0.0;
    }
    return -(p * log2(p) + (1.0 - p) * log2(1.0 - p));
}

static void copy_trunc(char *dst, size_t cap, const char *src)
{
    size_t n;
    if (cap == 0) return;
    if (src == NULL) {
        dst[0] = '\0';
        return;
    }
    n = strlen(src);
    if (n >= cap) n = cap - 1;
    memcpy(dst, src, n);
    dst[n] = '\0';
}

static const api_tok *first_concrete_tok(const api_tok *t)
{
    if (t == NULL) return NULL;
    if (t->kind == API_TOK_SEGMENT) return t;
    if ((t->kind == API_TOK_SET || t->kind == API_TOK_CHOICE) && t->child_count > 0) {
        return first_concrete_tok(&t->children[0]);
    }
    return NULL;
}

static const char *ctx_seg_name(const ap_context *ctx, const api_tok *t)
{
    const api_tok *c;
    if (t == NULL) return "#";
    if (t->kind == API_TOK_BOUNDARY) return "#";
    c = first_concrete_tok(t);
    if (c != NULL && c->kind == API_TOK_SEGMENT && c->seg != AP_SEG_BOUNDARY) {
        const ap_segment *si = api_seg(ctx, c->seg);
        if (!si->partial) {
            return si->grapheme;
        }
        /* Map common phonological class contexts to canonical representative
         * segments so empirical ap_model_eta captures intervocalic/consonantal
         * conditioning rather than collapsing class contexts to "#". */
        if (strcmp(si->grapheme, "V") == 0 || strcmp(si->grapheme, "VL") == 0) return "a";
        if (strcmp(si->grapheme, "VN") == 0) return "a\xcc\x83";
        if (strcmp(si->grapheme, "C") == 0 || strcmp(si->grapheme, "S") == 0
            || strcmp(si->grapheme, "SVL") == 0) return "t";
        if (strcmp(si->grapheme, "SV") == 0) return "d";
        if (strcmp(si->grapheme, "N") == 0) return "n";
        if (strcmp(si->grapheme, "F") == 0) return "s";
        if (strcmp(si->grapheme, "L") == 0) return "l";
        if (strcmp(si->grapheme, "R") == 0) return "r";
        if (strcmp(si->grapheme, "K") == 0) return "k";
        if (strcmp(si->grapheme, "H") == 0) return "h";
        {
            diag_flags f;
            inspect_seg_flags(ctx, c->seg, &f);
            if (f.vowel) return "a";
            if (f.manner == 2) return f.voiced ? "z" : "s";
            if (f.consonant) return f.voiced ? "d" : "t";
        }
    }
    return "#";
}

ap_status ap_diagnose_rule(
    ap_context *ctx, const char *rule_text, ap_model *optional_model,
    ap_rule_diagnosis *out)
{
    ap_rule *rule = NULL;
    ap_status st;
    size_t f_ante_n, f_post_n;
    const api_tok *ante_tok = NULL;
    const api_tok *post_tok = NULL;
    const api_tok *src_c = NULL;
    const api_tok *dst_c = NULL;
    ap_seg src_seg = AP_SEG_BOUNDARY;
    ap_seg dst_seg = AP_SEG_BOUNDARY;
    int has_concrete_src = 0, has_concrete_dst = 0;
    double logit = 0.25;

    if (ctx == NULL || rule_text == NULL || out == NULL) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    memset(out, 0, sizeof(*out));
    out->merkmal_distance = -1.0;

    st = ap_rule_parse(ctx, rule_text, &rule, NULL);
    if (st != AP_OK) {
        return st;
    }

    out->valid = 1;
    out->has_context = (rule->left_len > 0 || rule->right_len > 0 || rule->has_syllable) ? 1 : 0;
    f_ante_n = rule->ante_count > rule->left_len + rule->right_len
        ? rule->ante_count - rule->left_len - rule->right_len : 0;
    f_post_n = rule->post_count > rule->left_len + rule->right_len
        ? rule->post_count - rule->left_len - rule->right_len : 0;

    if (f_ante_n > 0) {
        ante_tok = &rule->ante[rule->left_len];
    }
    if (f_post_n > 0) {
        post_tok = &rule->post[rule->left_len];
    }

    if (ante_tok != NULL && ante_tok->kind == API_TOK_EMPTY) {
        out->is_insertion = 1;
        copy_trunc(out->source_seg, sizeof(out->source_seg), ":null:");
    }
    if (post_tok != NULL && post_tok->kind == API_TOK_EMPTY) {
        out->is_deletion = 1;
        copy_trunc(out->target_seg, sizeof(out->target_seg), ":null:");
    }
    if (ante_tok != NULL
        && (ante_tok->kind == API_TOK_SET || ante_tok->kind == API_TOK_CHOICE
            || (ante_tok->kind == API_TOK_SEGMENT && ante_tok->seg != AP_SEG_BOUNDARY
                && api_seg(ctx, ante_tok->seg)->partial))) {
        out->is_class_rule = 1;
    }

    src_c = first_concrete_tok(ante_tok);
    dst_c = first_concrete_tok(post_tok);
    if (src_c != NULL && src_c->seg != AP_SEG_BOUNDARY && !api_seg(ctx, src_c->seg)->partial) {
        src_seg = src_c->seg;
        has_concrete_src = 1;
        copy_trunc(out->source_seg, sizeof(out->source_seg), api_seg(ctx, src_seg)->grapheme);
    } else if (ante_tok != NULL && ante_tok->kind == API_TOK_SEGMENT && ante_tok->seg != AP_SEG_BOUNDARY) {
        copy_trunc(out->source_seg, sizeof(out->source_seg), api_seg(ctx, ante_tok->seg)->grapheme);
    }

    if (dst_c != NULL && dst_c->seg != AP_SEG_BOUNDARY && !api_seg(ctx, dst_c->seg)->partial) {
        dst_seg = dst_c->seg;
        has_concrete_dst = 1;
        copy_trunc(out->target_seg, sizeof(out->target_seg), api_seg(ctx, dst_seg)->grapheme);
    } else if (post_tok != NULL && post_tok->kind == API_TOK_BACKREF && has_concrete_src
               && post_tok->modifier != NULL) {
        ap_seg derived = AP_SEG_BOUNDARY;
        if (api_apply_backref_modifier(ctx, src_seg, post_tok->modifier, &derived) == AP_OK
            && derived != AP_SEG_BOUNDARY && !api_seg(ctx, derived)->partial) {
            dst_seg = derived;
            has_concrete_dst = 1;
            copy_trunc(out->target_seg, sizeof(out->target_seg), api_seg(ctx, dst_seg)->grapheme);
        }
    }

    if (has_concrete_src && has_concrete_dst) {
        diag_flags fa, fb;
        double d = 0.0;
        int cmp = 0;

        inspect_seg_flags(ctx, src_seg, &fa);
        inspect_seg_flags(ctx, dst_seg, &fb);
        out->feature_delta = label_sym_diff(ctx, &api_seg(ctx, src_seg)->labels,
                                            &api_seg(ctx, dst_seg)->labels);
        if (ap_segment_distance(ctx, out->source_seg, out->target_seg, &d, &cmp) == AP_OK && cmp) {
            out->merkmal_distance = d;
        }
        out->direction = eval_direction(&fa, &fb);

        /* Telescoping detection via orthogonal phonetic dimensions */
        if (fa.manner == 0 && fb.glottal && fb.manner == 2) {
            /* Oral stop -> glottal fricative h (skipping oral fricative) */
            out->likely_telescoped = 1;
            if (fa.labial) {
                snprintf(out->suggested_intermediate, sizeof(out->suggested_intermediate),
                         "%s > f > %s", out->source_seg, out->target_seg);
            } else if (fa.velar) {
                snprintf(out->suggested_intermediate, sizeof(out->suggested_intermediate),
                         "%s > x > %s", out->source_seg, out->target_seg);
            } else {
                snprintf(out->suggested_intermediate, sizeof(out->suggested_intermediate),
                         "%s > θ/s > %s", out->source_seg, out->target_seg);
            }
        } else if (fa.velar && fa.manner == 0 && fb.coronal && fb.manner == 2) {
            /* Velar stop -> coronal sibilant/fricative (skipping affricate) */
            out->likely_telescoped = 1;
            snprintf(out->suggested_intermediate, sizeof(out->suggested_intermediate),
                     "%s > %s > %s", out->source_seg,
                     fa.voiced ? "dʒ" : "tʃ", out->target_seg);
        } else if (fa.manner == 0 && !fa.voiced && fb.manner >= 2 && fb.voiced && !fb.glottal) {
            /* Voiceless stop -> voiced fricative/approximant (voicing + spirantization combined) */
            out->likely_telescoped = 1;
            if (fa.labial) {
                snprintf(out->suggested_intermediate, sizeof(out->suggested_intermediate),
                         "%s > b/f > %s", out->source_seg, out->target_seg);
            } else if (fa.coronal) {
                snprintf(out->suggested_intermediate, sizeof(out->suggested_intermediate),
                         "%s > d/θ > %s", out->source_seg, out->target_seg);
            } else {
                snprintf(out->suggested_intermediate, sizeof(out->suggested_intermediate),
                         "%s > g/x > %s", out->source_seg, out->target_seg);
            }
        } else if (out->merkmal_distance >= 0.45 && out->feature_delta >= 4) {
            out->likely_telescoped = 1;
            copy_trunc(out->suggested_intermediate, sizeof(out->suggested_intermediate),
                       "multi-step (high feature delta)");
        }

        /* Calibrated typological prior logit */
        logit = 0.80;
        if (out->merkmal_distance >= 0.0) {
            logit -= 2.4 * out->merkmal_distance;
        }
        if (out->feature_delta > 2) {
            logit -= 0.25 * (double)(out->feature_delta - 2);
        }
        if (out->direction > 0) {
            logit += 0.90;
        } else if (out->direction < 0) {
            logit -= 1.20;
        }
        if (out->has_context) {
            logit += 0.45;
        }
        if (out->likely_telescoped) {
            logit -= 1.40;
        }
    } else if (out->is_deletion && has_concrete_src) {
        diag_flags fa;
        inspect_seg_flags(ctx, src_seg, &fa);
        out->direction = 1; /* loss is directionally natural */
        if (fa.manner == 0 && !fa.voiced && !fa.glottal) {
            /* Direct voiceless oral stop deletion without lenition stage */
            out->likely_telescoped = 1;
            snprintf(out->suggested_intermediate, sizeof(out->suggested_intermediate),
                     "%s > lenited > :null:", out->source_seg);
            logit = -0.35 + (out->has_context ? 0.40 : 0.0);
        } else {
            /* Glottal/fricative/resonant/vowel loss is natural single-step */
            logit = 1.05 + (out->has_context ? 0.35 : 0.0);
        }
    } else if (out->is_insertion) {
        out->direction = -1;
        logit = -0.20 + (out->has_context ? 0.65 : 0.0);
    } else if (out->is_class_rule) {
        /* Natural-class rule without single concrete pair: moderate prior with explicit uncertainty */
        logit = 0.55 + (out->has_context ? 0.45 : 0.0);
    }

    /* Optional Bayesian update from empirical change-rate model (cms pack) */
    if (optional_model != NULL && has_concrete_src && (has_concrete_dst || out->is_deletion)) {
        const char *lctx = rule->left_len > 0 ? ctx_seg_name(ctx, &rule->ante[rule->left_len - 1]) : "#";
        const char *rctx = rule->right_len > 0
            ? ctx_seg_name(ctx, &rule->ante[rule->ante_count - rule->right_len]) : "#";
        const char *target_str = out->is_deletion ? "-" : out->target_seg;
        const char *cands[3];
        double etas[3] = {0.0, 0.0, 0.0};
        double logps[3] = {0.0, 0.0, 0.0};
        size_t nc = 0;
        size_t target_idx = 0;

        cands[nc++] = out->source_seg;
        if (strcmp(target_str, out->source_seg) != 0) {
            target_idx = nc;
            cands[nc++] = target_str;
        }
        if (strcmp(target_str, "-") != 0) {
            cands[nc++] = "-";
        }
        if (ap_model_eta(optional_model, ctx, out->source_seg, lctx, rctx, cands, nc, 0.0, etas) == AP_OK
            && ap_model_logprob(optional_model, ctx, out->source_seg, lctx, rctx, cands, nc, 0.0, logps) == AP_OK) {
            out->has_empirical = 1;
            out->empirical_eta = etas[target_idx];
            out->empirical_logprob = logps[target_idx];
            /* Shrink empirical eta conservatively into prior logit */
            logit += 0.35 * out->empirical_eta;
        }
    }

    out->naturalness_prob = sigmoid(logit);
    out->uncertainty = binary_entropy(out->naturalness_prob);

    snprintf(out->summary, sizeof(out->summary),
             "%s > %s: P(natural)=%.2f (H=%.2f bits), dir=%+d, delta=%zu%s%s",
             out->source_seg[0] ? out->source_seg : "*",
             out->target_seg[0] ? out->target_seg : "*",
             out->naturalness_prob, out->uncertainty, out->direction, out->feature_delta,
             out->likely_telescoped ? ", likely telescoped" : "",
             out->has_empirical ? ", cms-updated" : "");

    ap_rule_free(rule);
    return AP_OK;
}
