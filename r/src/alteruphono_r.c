/* Thin R .Call bindings to libalteruphono (include/alteruphono.h). */

#include <R.h>
#include <Rinternals.h>

#include "alteruphono.h"

#include <stdlib.h>
#include <string.h>

static mk_registry *g_reg = NULL;
static const mk_system *g_sys = NULL;
static ap_context *g_ctx = NULL;

static ap_context *get_ctx(void)
{
    if (g_ctx != NULL) {
        return g_ctx;
    }
    if (mk_registry_new_builtin(&g_reg) != MK_OK
        || mk_registry_get_system(g_reg, "descriptive", &g_sys) != MK_OK
        || ap_context_new(g_sys, NULL, &g_ctx, NULL) != AP_OK) {
        Rf_error("alteruphono: failed to initialize C engine");
    }
    return g_ctx;
}

static const char *check_str(SEXP x, const char *arg)
{
    if (!Rf_isString(x) || Rf_length(x) != 1 || STRING_ELT(x, 0) == NA_STRING) {
        Rf_error("alteruphono: '%s' must be a single non-NA character string", arg);
    }
    return CHAR(STRING_ELT(x, 0));
}

static ap_status parse_seq(ap_context *ctx, const char *text, ap_seg **out, size_t *len,
                           ap_diagnosis *diag)
{
    size_t cap = 64, n = 0;
    ap_seg *buf = (ap_seg *)malloc(cap * sizeof(ap_seg));
    ap_status st;
    if (buf == NULL) {
        return AP_ERR_OOM;
    }
    st = ap_parse_sequence(ctx, text, buf, cap, &n, diag);
    if (st == AP_ERR_BUFFER_TOO_SMALL) {
        ap_seg *grown = (ap_seg *)realloc(buf, n * sizeof(ap_seg));
        if (grown == NULL) {
            free(buf);
            return AP_ERR_OOM;
        }
        buf = grown;
        st = ap_parse_sequence(ctx, text, buf, n, &n, diag);
    }
    if (st != AP_OK) {
        free(buf);
        return st;
    }
    *out = buf;
    *len = n;
    return AP_OK;
}

static ap_cascade *build_cascade(ap_context *ctx, SEXP rules_sexp)
{
    R_xlen_t n, i;
    ap_cascade *cas = NULL;
    ap_diagnosis diag;
    if (!Rf_isString(rules_sexp)) {
        Rf_error("alteruphono: 'rules' must be a character vector");
    }
    if (ap_cascade_new("r", &cas) != AP_OK) {
        Rf_error("alteruphono: out of memory creating cascade");
    }
    n = Rf_xlength(rules_sexp);
    for (i = 0; i < n; i++) {
        char idbuf[32];
        const char *rule;
        ap_status st;
        if (STRING_ELT(rules_sexp, i) == NA_STRING) {
            ap_cascade_free(cas);
            Rf_error("alteruphono: rule %lld is NA", (long long)(i + 1));
        }
        rule = CHAR(STRING_ELT(rules_sexp, i));
        {
            static const char bm_tag[] = "[block-morpheme]";
            unsigned int flags = 0u;
            while (*rule == ' ' || *rule == '\t') {
                rule++;
            }
            if (strncmp(rule, bm_tag, sizeof(bm_tag) - 1) == 0) {
                flags |= AP_LAW_BLOCK_MORPHEME;
                rule += sizeof(bm_tag) - 1;
                while (*rule == ' ' || *rule == '\t') {
                    rule++;
                }
            }
            snprintf(idbuf, sizeof(idbuf), "L%lld", (long long)(i + 1));
            memset(&diag, 0, sizeof(diag));
            st = ap_cascade_add(cas, ctx, rule, idbuf, "", "", "", &diag);
            if (st == AP_OK && flags != 0u) {
                st = ap_cascade_set_law_flags(cas, ap_cascade_count(cas) - 1, flags);
            }
        }
        if (st != AP_OK) {
            ap_cascade_free(cas);
            Rf_error("alteruphono: %s", diag.message[0] ? diag.message : ap_status_string(st));
        }
    }
    return cas;
}

SEXP r_ap_version(void)
{
    return Rf_mkString(ap_version_string());
}

SEXP r_ap_build_info(void)
{
    ap_build_info info;
    SEXP out = PROTECT(Rf_allocVector(VECSXP, 7));
    SEXP names = PROTECT(Rf_allocVector(STRSXP, 7));
    ap_build_info_get(NULL, &info);
    SET_STRING_ELT(names, 0, Rf_mkChar("version"));
    SET_VECTOR_ELT(out, 0, Rf_mkString(info.version));
    SET_STRING_ELT(names, 1, Rf_mkChar("abi_version"));
    SET_VECTOR_ELT(out, 1, Rf_ScalarInteger((int)info.abi_version));
    SET_STRING_ELT(names, 2, Rf_mkChar("git_commit"));
    SET_VECTOR_ELT(out, 2, Rf_mkString(info.git_commit));
    SET_STRING_ELT(names, 3, Rf_mkChar("merkmal_version"));
    SET_VECTOR_ELT(out, 3, Rf_mkString(info.merkmal_version));
    SET_STRING_ELT(names, 4, Rf_mkChar("merkmal_data_profile"));
    SET_VECTOR_ELT(out, 4, Rf_mkString(info.merkmal_data_profile));
    SET_STRING_ELT(names, 5, Rf_mkChar("merkmal_behavior_version"));
    SET_VECTOR_ELT(out, 5, Rf_mkString(info.merkmal_behavior_version));
    SET_STRING_ELT(names, 6, Rf_mkChar("merkmal_fingerprint"));
    SET_VECTOR_ELT(out, 6, Rf_mkString(info.merkmal_fingerprint));
    Rf_setAttrib(out, R_NamesSymbol, names);
    UNPROTECT(2);
    return out;
}

SEXP r_ap_validate(SEXP rule_sexp)
{
    ap_context *ctx = get_ctx();
    const char *rule_text = check_str(rule_sexp, "rule");
    ap_rule *rule = NULL;
    ap_status st = ap_rule_parse(ctx, rule_text, &rule, NULL);
    ap_rule_free(rule);
    return Rf_ScalarLogical(st == AP_OK ? 1 : 0);
}

SEXP r_ap_features(SEXP grapheme_sexp)
{
    ap_context *ctx = get_ctx();
    const char *g = check_str(grapheme_sexp, "grapheme");
    ap_seg seg = 0;
    char **labels = NULL;
    size_t count = 0, i;
    SEXP out;
    if (ap_intern(ctx, g, &seg) != AP_OK || ap_seg_labels(ctx, seg, &labels, &count) != AP_OK) {
        Rf_error("alteruphono: failed to read features");
    }
    out = PROTECT(Rf_allocVector(STRSXP, (R_xlen_t)count));
    for (i = 0; i < count; i++) {
        SET_STRING_ELT(out, (R_xlen_t)i, Rf_mkCharCE(labels[i], CE_UTF8));
    }
    ap_strings_free(labels, count);
    UNPROTECT(1);
    return out;
}

SEXP r_ap_distance(SEXP a_sexp, SEXP b_sexp)
{
    ap_context *ctx = get_ctx();
    const char *a = check_str(a_sexp, "a");
    const char *b = check_str(b_sexp, "b");
    double d = 1.0;
    int comparable = 0;
    if (ap_segment_distance(ctx, a, b, &d, &comparable) != AP_OK) {
        Rf_error("alteruphono: distance failed");
    }
    if (!comparable) {
        return Rf_ScalarReal(NA_REAL);
    }
    return Rf_ScalarReal(d);
}

SEXP r_ap_forward(SEXP rule_sexp, SEXP seq_sexp)
{
    ap_context *ctx = get_ctx();
    const char *rule_text = check_str(rule_sexp, "rule");
    const char *seq_text = check_str(seq_sexp, "sequence");
    ap_rule *rule = NULL;
    ap_seg *in = NULL, *out_buf = NULL;
    size_t in_len = 0, out_cap = 256, out_len = 0;
    char *rendered = NULL;
    ap_diagnosis diag;
    ap_status st;
    SEXP res;

    memset(&diag, 0, sizeof(diag));
    st = ap_rule_parse(ctx, rule_text, &rule, &diag);
    if (st == AP_OK) {
        st = parse_seq(ctx, seq_text, &in, &in_len, &diag);
    }
    if (st == AP_OK) {
        out_buf = (ap_seg *)malloc(out_cap * sizeof(ap_seg));
        st = out_buf == NULL ? AP_ERR_OOM : ap_forward(ctx, rule, in, in_len, out_buf, out_cap, &out_len);
        if (st == AP_ERR_BUFFER_TOO_SMALL) {
            ap_seg *grown = (ap_seg *)realloc(out_buf, out_len * sizeof(ap_seg));
            if (grown == NULL) {
                st = AP_ERR_OOM;
            } else {
                out_buf = grown;
                st = ap_forward(ctx, rule, in, in_len, out_buf, out_len, &out_len);
            }
        }
    }
    if (st == AP_OK) {
        st = ap_render_sequence(ctx, out_buf, out_len, &rendered);
    }
    ap_rule_free(rule);
    free(in);
    free(out_buf);
    if (st != AP_OK) {
        ap_free(rendered);
        Rf_error("alteruphono: %s", diag.message[0] ? diag.message : ap_status_string(st));
    }
    res = PROTECT(Rf_ScalarString(Rf_mkCharCE(rendered, CE_UTF8)));
    ap_free(rendered);
    UNPROTECT(1);
    return res;
}

SEXP r_ap_backward(SEXP rule_sexp, SEXP seq_sexp)
{
    ap_context *ctx = get_ctx();
    const char *rule_text = check_str(rule_sexp, "rule");
    const char *seq_text = check_str(seq_sexp, "sequence");
    ap_rule *rule = NULL;
    ap_seg *in = NULL;
    size_t in_len = 0, i, n;
    ap_candidates *cands = NULL;
    ap_diagnosis diag;
    ap_status st;
    SEXP out;

    memset(&diag, 0, sizeof(diag));
    st = ap_rule_parse(ctx, rule_text, &rule, &diag);
    if (st == AP_OK) {
        st = parse_seq(ctx, seq_text, &in, &in_len, &diag);
    }
    if (st == AP_OK) {
        st = ap_backward(ctx, rule, in, in_len, &cands);
    }
    ap_rule_free(rule);
    free(in);
    if (st != AP_OK) {
        ap_candidates_free(cands);
        Rf_error("alteruphono: %s", diag.message[0] ? diag.message : ap_status_string(st));
    }
    n = ap_candidates_count(cands);
    out = PROTECT(Rf_allocVector(STRSXP, (R_xlen_t)n));
    for (i = 0; i < n; i++) {
        const ap_seg *s = NULL;
        size_t sl = 0;
        char *r = NULL;
        ap_candidates_get(cands, i, &s, &sl);
        ap_render_sequence(ctx, s, sl, &r);
        SET_STRING_ELT(out, (R_xlen_t)i, Rf_mkCharCE(r, CE_UTF8));
        ap_free(r);
    }
    ap_candidates_free(cands);
    UNPROTECT(1);
    return out;
}

SEXP r_ap_derive(SEXP rules_sexp, SEXP form_sexp)
{
    ap_context *ctx = get_ctx();
    const char *form_text = check_str(form_sexp, "form");
    ap_cascade *cas = build_cascade(ctx, rules_sexp);
    ap_seg *in = NULL;
    size_t in_len = 0, i, nst;
    ap_derivation *der = NULL;
    ap_diagnosis diag;
    ap_status st;
    SEXP stages;

    memset(&diag, 0, sizeof(diag));
    st = parse_seq(ctx, form_text, &in, &in_len, &diag);
    if (st == AP_OK) {
        st = ap_cascade_derive(ctx, cas, in, in_len, &der);
    }
    free(in);
    ap_cascade_free(cas);
    if (st != AP_OK) {
        ap_derivation_free(der);
        Rf_error("alteruphono: %s", diag.message[0] ? diag.message : ap_status_string(st));
    }
    nst = ap_derivation_stage_count(der);
    stages = PROTECT(Rf_allocVector(STRSXP, (R_xlen_t)nst));
    for (i = 0; i < nst; i++) {
        const ap_seg *sf = NULL;
        size_t sl = 0;
        char *sr = NULL;
        ap_derivation_stage(der, i, &sf, &sl);
        ap_render_sequence(ctx, sf, sl, &sr);
        SET_STRING_ELT(stages, (R_xlen_t)i, Rf_mkCharCE(sr, CE_UTF8));
        ap_free(sr);
    }
    ap_derivation_free(der);
    UNPROTECT(1);
    return stages;
}

SEXP r_ap_antecedents(SEXP rules_sexp, SEXP reflex_sexp, SEXP limit_sexp, SEXP max_latents_sexp)
{
    ap_context *ctx = get_ctx();
    const char *reflex_text = check_str(reflex_sexp, "reflex");
    int limit = Rf_asInteger(limit_sexp);
    int max_latents = Rf_asInteger(max_latents_sexp);
    ap_cascade *cas = build_cascade(ctx, rules_sexp);
    ap_seg *in = NULL;
    size_t in_len = 0, i, n;
    ap_candidates *cands = NULL;
    int complete = 0;
    ap_diagnosis diag;
    ap_status st;
    SEXP out, names, forms;

    memset(&diag, 0, sizeof(diag));
    st = parse_seq(ctx, reflex_text, &in, &in_len, &diag);
    if (st == AP_OK) {
        size_t lim = limit > 0 ? (size_t)limit : 64;
        if (max_latents > 0) {
            st = ap_cascade_antecedents_latent(ctx, cas, in, in_len, NULL, 0,
                                               (size_t)max_latents, lim, &cands, &complete);
        } else {
            st = ap_cascade_antecedents(ctx, cas, in, in_len, lim, &cands, &complete);
        }
    }
    free(in);
    ap_cascade_free(cas);
    if (st != AP_OK) {
        ap_candidates_free(cands);
        Rf_error("alteruphono: %s", diag.message[0] ? diag.message : ap_status_string(st));
    }
    n = ap_candidates_count(cands);
    out = PROTECT(Rf_allocVector(VECSXP, 2));
    names = PROTECT(Rf_allocVector(STRSXP, 2));
    forms = PROTECT(Rf_allocVector(STRSXP, (R_xlen_t)n));
    for (i = 0; i < n; i++) {
        const ap_seg *s = NULL;
        size_t sl = 0;
        char *r = NULL;
        ap_candidates_get(cands, i, &s, &sl);
        ap_render_sequence(ctx, s, sl, &r);
        SET_STRING_ELT(forms, (R_xlen_t)i, Rf_mkCharCE(r, CE_UTF8));
        ap_free(r);
    }
    ap_candidates_free(cands);
    SET_STRING_ELT(names, 0, Rf_mkChar("complete"));
    SET_VECTOR_ELT(out, 0, Rf_ScalarLogical(complete));
    SET_STRING_ELT(names, 1, Rf_mkChar("antecedents"));
    SET_VECTOR_ELT(out, 1, forms);
    Rf_setAttrib(out, R_NamesSymbol, names);
    UNPROTECT(3);
    return out;
}

SEXP r_ap_check(SEXP rules_sexp, SEXP proto_sexp, SEXP attested_sexp)
{
    ap_context *ctx = get_ctx();
    const char *proto_text = check_str(proto_sexp, "proto");
    const char *att_text = check_str(attested_sexp, "attested");
    ap_cascade *cas = build_cascade(ctx, rules_sexp);
    ap_seg *p = NULL, *a = NULL;
    size_t plen = 0, alen = 0, nres;
    ap_check *ch = NULL;
    ap_diagnosis diag;
    ap_status st;
    SEXP out, names;
    char *dstr = NULL;

    memset(&diag, 0, sizeof(diag));
    st = parse_seq(ctx, proto_text, &p, &plen, &diag);
    if (st == AP_OK) {
        st = parse_seq(ctx, att_text, &a, &alen, &diag);
    }
    if (st == AP_OK) {
        st = ap_cascade_check(ctx, cas, p, plen, a, alen, 1.0, &ch);
    }
    free(p);
    free(a);
    ap_cascade_free(cas);
    if (st != AP_OK) {
        ap_check_free(ch);
        Rf_error("alteruphono: %s", diag.message[0] ? diag.message : ap_status_string(st));
    }
    {
        const ap_derivation *der = ap_check_derivation(ch);
        const ap_seg *df = NULL;
        size_t dlen = 0;
        ap_derivation_stage(der, ap_derivation_stage_count(der) - 1, &df, &dlen);
        ap_render_sequence(ctx, df, dlen, &dstr);
        nres = ap_check_residue_count(ch);
    }
    ap_check_free(ch);
    out = PROTECT(Rf_allocVector(VECSXP, 3));
    names = PROTECT(Rf_allocVector(STRSXP, 3));
    SET_STRING_ELT(names, 0, Rf_mkChar("regular"));
    SET_VECTOR_ELT(out, 0, Rf_ScalarLogical(nres == 0));
    SET_STRING_ELT(names, 1, Rf_mkChar("derived"));
    SET_VECTOR_ELT(out, 1, Rf_ScalarString(Rf_mkCharCE(dstr, CE_UTF8)));
    SET_STRING_ELT(names, 2, Rf_mkChar("residue_count"));
    SET_VECTOR_ELT(out, 2, Rf_ScalarInteger((int)nres));
    Rf_setAttrib(out, R_NamesSymbol, names);
    ap_free(dstr);
    UNPROTECT(2);
    return out;
}

SEXP r_ap_replay_window(SEXP rule_sexp, SEXP input_sexp, SEXP expected_sexp)
{
    SEXP output = PROTECT(r_ap_forward(rule_sexp, input_sexp));
    int matches = 1;
    if (expected_sexp != R_NilValue) {
        const char *exp_text = check_str(expected_sexp, "expected_tokens");
        const char *out_text = CHAR(STRING_ELT(output, 0));
        char *no = NULL, *ne = NULL;
        if (mk_unicode_normalize(out_text, MK_NFD, &no) == MK_OK
            && mk_unicode_normalize(exp_text, MK_NFD, &ne) == MK_OK) {
            matches = strcmp(no, ne) == 0 ? 1 : 0;
        } else {
            matches = strcmp(out_text, exp_text) == 0 ? 1 : 0;
        }
        mk_string_free(no);
        mk_string_free(ne);
    }
    SEXP out = PROTECT(Rf_allocVector(VECSXP, 3));
    SEXP names = PROTECT(Rf_allocVector(STRSXP, 3));
    SET_STRING_ELT(names, 0, Rf_mkChar("output"));
    SET_VECTOR_ELT(out, 0, output);
    SET_STRING_ELT(names, 1, Rf_mkChar("matches_expected"));
    SET_VECTOR_ELT(out, 1, Rf_ScalarLogical(matches));
    SET_STRING_ELT(names, 2, Rf_mkChar("full_word_derivation"));
    SET_VECTOR_ELT(out, 2, Rf_ScalarLogical(0));
    Rf_setAttrib(out, R_NamesSymbol, names);
    UNPROTECT(3);
    return out;
}
