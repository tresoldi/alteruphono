/* WebAssembly adapter for alteruphono: JSON-in, JSON-out over the C99 ABI.
 *
 * Mirrors merkmal/web/merkmal_wasm.c conventions:
 * - Every entry point returning `char *` returns a caller-owned UTF-8 JSON
 *   string that JavaScript must release via alteruphono_free().
 * - alteruphono_version() returns a static string (do not free).
 * - Links cleanly with -sFILESYSTEM=0 (uses only merkmal's compiled-in cc-by
 *   descriptive table and libalteruphono's C99 core).
 * - Also testable natively with gcc/clang (tests/c/test_wasm_adapter.c).
 */

#include "alteruphono.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#else
#define EMSCRIPTEN_KEEPALIVE
#endif

EMSCRIPTEN_KEEPALIVE const char *alteruphono_version(void);
EMSCRIPTEN_KEEPALIVE void alteruphono_free(char *text);
EMSCRIPTEN_KEEPALIVE char *alteruphono_build_info(void);
EMSCRIPTEN_KEEPALIVE char *alteruphono_validate(const char *rule_text);
EMSCRIPTEN_KEEPALIVE char *alteruphono_features(const char *grapheme);
EMSCRIPTEN_KEEPALIVE char *alteruphono_distance(const char *a, const char *b);
EMSCRIPTEN_KEEPALIVE char *alteruphono_forward(const char *rule_text, const char *sequence);
EMSCRIPTEN_KEEPALIVE char *alteruphono_backward(const char *rule_text, const char *sequence);
EMSCRIPTEN_KEEPALIVE char *alteruphono_derive(const char *rules_text, const char *form);
EMSCRIPTEN_KEEPALIVE char *alteruphono_antecedents(const char *rules_text, const char *reflex,
                                                   int limit);
EMSCRIPTEN_KEEPALIVE char *alteruphono_antecedents_latent(const char *rules_text, const char *reflex,
                                                          int max_latents, int limit);
EMSCRIPTEN_KEEPALIVE char *alteruphono_check(const char *rules_text, const char *proto,
                                             const char *attested);
EMSCRIPTEN_KEEPALIVE char *alteruphono_replay_window(const char *rule_text,
                                                     const char *input_tokens,
                                                     const char *expected_tokens);
EMSCRIPTEN_KEEPALIVE char *alteruphono_diagnose_rule(const char *rule_text);

/* ---- growable JSON buffer ----------------------------------------------- */

typedef struct {
    char *data;
    size_t len;
    size_t cap;
} jbuf;

static void jb_init(jbuf *b)
{
    b->cap = 512;
    b->data = (char *)malloc(b->cap);
    b->len = 0;
    if (b->data != NULL) {
        b->data[0] = '\0';
    }
}

static void jb_grow(jbuf *b, size_t need)
{
    size_t nc;
    char *p;
    if (b->data == NULL || b->len + need < b->cap) {
        return;
    }
    nc = b->cap * 2;
    if (nc < b->len + need + 1) {
        nc = b->len + need + 1;
    }
    p = (char *)realloc(b->data, nc);
    if (p == NULL) {
        free(b->data);
        b->data = NULL;
        return;
    }
    b->data = p;
    b->cap = nc;
}

static void jb_puts(jbuf *b, const char *s)
{
    size_t n;
    if (b->data == NULL || s == NULL) {
        return;
    }
    n = strlen(s);
    jb_grow(b, n);
    if (b->data == NULL) {
        return;
    }
    memcpy(b->data + b->len, s, n + 1);
    b->len += n;
}

static void jb_putc(jbuf *b, char c)
{
    if (b->data == NULL) {
        return;
    }
    jb_grow(b, 1);
    if (b->data == NULL) {
        return;
    }
    b->data[b->len++] = c;
    b->data[b->len] = '\0';
}

static void jb_printf(jbuf *b, const char *fmt, ...)
{
    char tmp[128];
    va_list ap;
    int n;
    va_start(ap, fmt);
    n = vsnprintf(tmp, sizeof(tmp), fmt, ap);
    va_end(ap);
    if (n > 0) {
        jb_puts(b, tmp);
    }
}

static void jb_str(jbuf *b, const char *s)
{
    const unsigned char *p = (const unsigned char *)(s != NULL ? s : "");
    jb_putc(b, '"');
    while (*p) {
        if (*p == '"' || *p == '\\') {
            jb_putc(b, '\\');
            jb_putc(b, (char)*p);
        } else if (*p == '\n') {
            jb_puts(b, "\\n");
        } else if (*p == '\r') {
            jb_puts(b, "\\r");
        } else if (*p == '\t') {
            jb_puts(b, "\\t");
        } else if (*p < 0x20) {
            jb_printf(b, "\\u%04x", (unsigned)*p);
        } else {
            jb_putc(b, (char)*p);
        }
        p++;
    }
    jb_putc(b, '"');
}

static char *jb_error(const char *code, const char *msg)
{
    jbuf b;
    jb_init(&b);
    jb_puts(&b, "{\"ok\":false,\"code\":");
    jb_str(&b, code != NULL ? code : "error");
    jb_puts(&b, ",\"error\":");
    jb_str(&b, msg != NULL ? msg : "unknown error");
    jb_putc(&b, '}');
    return b.data;
}

static char *jb_finish(jbuf *b)
{
    if (b->data == NULL) {
        return jb_error("oom", "out of memory");
    }
    return b->data;
}

/* ---- lazy singleton context (single-threaded WASM) ---------------------- */

static mk_registry *g_reg = NULL;
static const mk_system *g_sys = NULL;
static ap_context *g_ctx = NULL;

static ap_context *get_ctx(void)
{
    if (g_ctx != NULL) {
        return g_ctx;
    }
    if (mk_registry_new_builtin(&g_reg) != MK_OK) {
        return NULL;
    }
    if (mk_registry_get_system(g_reg, "descriptive", &g_sys) != MK_OK) {
        mk_registry_free(g_reg);
        g_reg = NULL;
        return NULL;
    }
    if (ap_context_new(g_sys, NULL, &g_ctx, NULL) != AP_OK) {
        mk_registry_free(g_reg);
        g_reg = NULL;
        g_sys = NULL;
        return NULL;
    }
    return g_ctx;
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
    st = ap_parse_sequence(ctx, text != NULL ? text : "", buf, cap, &n, diag);
    if (st == AP_ERR_BUFFER_TOO_SMALL) {
        ap_seg *grown = (ap_seg *)realloc(buf, n * sizeof(ap_seg));
        if (grown == NULL) {
            free(buf);
            return AP_ERR_OOM;
        }
        buf = grown;
        st = ap_parse_sequence(ctx, text != NULL ? text : "", buf, n, &n, diag);
    }
    if (st != AP_OK) {
        free(buf);
        return st;
    }
    *out = buf;
    *len = n;
    return AP_OK;
}

static ap_status parse_cascade_lines(ap_context *ctx, const char *rules_text, ap_cascade **out,
                                     ap_diagnosis *diag)
{
    ap_cascade *cas = NULL;
    const char *p = rules_text != NULL ? rules_text : "";
    ap_status st = ap_cascade_new("wasm", &cas);
    size_t idx = 0;
    if (st != AP_OK) {
        return st;
    }
    while (*p != '\0') {
        const char *nl = strchr(p, '\n');
        size_t len = nl != NULL ? (size_t)(nl - p) : strlen(p);
        char *line;
        char *s;
        char idbuf[32];
        line = (char *)malloc(len + 1);
        if (line == NULL) {
            ap_cascade_free(cas);
            return AP_ERR_OOM;
        }
        memcpy(line, p, len);
        line[len] = '\0';
        while (len > 0 && (line[len - 1] == '\r' || line[len - 1] == ' ' || line[len - 1] == '\t')) {
            line[--len] = '\0';
        }
        s = line;
        while (*s == ' ' || *s == '\t') {
            s++;
        }
        if (*s != '\0' && *s != '#') {
            static const char bm_tag[] = "[block-morpheme]";
            unsigned int flags = 0u;
            if (strncmp(s, bm_tag, sizeof(bm_tag) - 1) == 0) {
                flags |= AP_LAW_BLOCK_MORPHEME;
                s += sizeof(bm_tag) - 1;
                while (*s == ' ' || *s == '\t') {
                    s++;
                }
            }
            snprintf(idbuf, sizeof(idbuf), "L%zu", ++idx);
            st = ap_cascade_add(cas, ctx, s, idbuf, "", "", "", diag);
            if (st == AP_OK && flags != 0u) {
                st = ap_cascade_set_law_flags(cas, ap_cascade_count(cas) - 1, flags);
            }
        }
        free(line);
        if (st != AP_OK) {
            ap_cascade_free(cas);
            return st;
        }
        p = nl != NULL ? nl + 1 : p + len;
    }
    *out = cas;
    return AP_OK;
}

/* ---- exported entry points ---------------------------------------------- */

EMSCRIPTEN_KEEPALIVE const char *alteruphono_version(void)
{
    return ap_version_string();
}

EMSCRIPTEN_KEEPALIVE void alteruphono_free(char *text)
{
    free(text);
}

EMSCRIPTEN_KEEPALIVE char *alteruphono_build_info(void)
{
    ap_build_info info;
    jbuf b;
    ap_build_info_get(NULL, &info);
    jb_init(&b);
    jb_puts(&b, "{\"ok\":true,\"version\":");
    jb_str(&b, info.version);
    jb_printf(&b, ",\"abi_version\":%u,\"git_commit\":", info.abi_version);
    jb_str(&b, info.git_commit);
    jb_puts(&b, ",\"merkmal_version\":");
    jb_str(&b, info.merkmal_version);
    jb_puts(&b, ",\"merkmal_data_profile\":");
    jb_str(&b, info.merkmal_data_profile);
    jb_puts(&b, ",\"merkmal_behavior_version\":");
    jb_str(&b, info.merkmal_behavior_version);
    jb_puts(&b, ",\"merkmal_fingerprint\":");
    jb_str(&b, info.merkmal_fingerprint);
    jb_putc(&b, '}');
    return jb_finish(&b);
}

EMSCRIPTEN_KEEPALIVE char *alteruphono_validate(const char *rule_text)
{
    ap_context *ctx = get_ctx();
    ap_rule *rule = NULL;
    ap_diagnosis diag;
    ap_status st;
    jbuf b;

    if (ctx == NULL) {
        return jb_error("init", "engine init failed");
    }
    memset(&diag, 0, sizeof(diag));
    st = ap_rule_parse(ctx, rule_text != NULL ? rule_text : "", &rule, &diag);
    jb_init(&b);
    if (st == AP_OK) {
        ap_rule_free(rule);
        jb_puts(&b, "{\"ok\":true,\"valid\":true}");
    } else {
        jb_puts(&b, "{\"ok\":true,\"valid\":false,\"code\":");
        jb_str(&b, ap_status_string(st));
        jb_puts(&b, ",\"error\":");
        jb_str(&b, diag.message[0] ? diag.message : ap_status_string(st));
        jb_putc(&b, '}');
    }
    return jb_finish(&b);
}

EMSCRIPTEN_KEEPALIVE char *alteruphono_features(const char *grapheme)
{
    ap_context *ctx = get_ctx();
    ap_seg seg = 0;
    char **labels = NULL;
    size_t count = 0, i;
    int partial = 0;
    ap_status st;
    jbuf b;

    if (ctx == NULL) {
        return jb_error("init", "engine init failed");
    }
    st = ap_intern(ctx, grapheme != NULL ? grapheme : "", &seg);
    if (st == AP_OK) {
        st = ap_seg_labels(ctx, seg, &labels, &count);
        ap_seg_is_partial(ctx, seg, &partial);
    }
    if (st != AP_OK) {
        ap_strings_free(labels, count);
        return jb_error(ap_status_string(st), ap_status_string(st));
    }
    jb_init(&b);
    jb_puts(&b, "{\"ok\":true,\"grapheme\":");
    jb_str(&b, grapheme);
    jb_printf(&b, ",\"partial\":%s,\"features\":[", partial ? "true" : "false");
    for (i = 0; i < count; i++) {
        if (i > 0) {
            jb_putc(&b, ',');
        }
        jb_str(&b, labels[i]);
    }
    jb_puts(&b, "]}");
    ap_strings_free(labels, count);
    return jb_finish(&b);
}

EMSCRIPTEN_KEEPALIVE char *alteruphono_distance(const char *a, const char *b_seg)
{
    ap_context *ctx = get_ctx();
    double d = 1.0;
    int comparable = 0;
    ap_status st;
    jbuf b;

    if (ctx == NULL) {
        return jb_error("init", "engine init failed");
    }
    st = ap_segment_distance(ctx, a != NULL ? a : "", b_seg != NULL ? b_seg : "", &d, &comparable);
    if (st != AP_OK) {
        return jb_error(ap_status_string(st), ap_status_string(st));
    }
    jb_init(&b);
    jb_printf(&b, "{\"ok\":true,\"distance\":%.9f,\"comparable\":%s}", d,
              comparable ? "true" : "false");
    return jb_finish(&b);
}

EMSCRIPTEN_KEEPALIVE char *alteruphono_forward(const char *rule_text, const char *sequence)
{
    ap_context *ctx = get_ctx();
    ap_rule *rule = NULL;
    ap_seg *in = NULL, *out_buf = NULL;
    size_t in_len = 0, out_cap = 256, out_len = 0;
    char *rendered = NULL;
    ap_diagnosis diag;
    ap_status st;
    jbuf b;

    if (ctx == NULL) {
        return jb_error("init", "engine init failed");
    }
    memset(&diag, 0, sizeof(diag));
    st = ap_rule_parse(ctx, rule_text != NULL ? rule_text : "", &rule, &diag);
    if (st == AP_OK) {
        st = parse_seq(ctx, sequence, &in, &in_len, &diag);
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
        return jb_error(ap_status_string(st), diag.message[0] ? diag.message : ap_status_string(st));
    }
    jb_init(&b);
    jb_puts(&b, "{\"ok\":true,\"output\":");
    jb_str(&b, rendered);
    jb_putc(&b, '}');
    ap_free(rendered);
    return jb_finish(&b);
}

EMSCRIPTEN_KEEPALIVE char *alteruphono_backward(const char *rule_text, const char *sequence)
{
    ap_context *ctx = get_ctx();
    ap_rule *rule = NULL;
    ap_seg *in = NULL;
    size_t in_len = 0, i;
    ap_candidates *cands = NULL;
    ap_diagnosis diag;
    ap_status st;
    jbuf b;

    if (ctx == NULL) {
        return jb_error("init", "engine init failed");
    }
    memset(&diag, 0, sizeof(diag));
    st = ap_rule_parse(ctx, rule_text != NULL ? rule_text : "", &rule, &diag);
    if (st == AP_OK) {
        st = parse_seq(ctx, sequence, &in, &in_len, &diag);
    }
    if (st == AP_OK) {
        st = ap_backward(ctx, rule, in, in_len, &cands);
    }
    ap_rule_free(rule);
    free(in);
    if (st != AP_OK) {
        ap_candidates_free(cands);
        return jb_error(ap_status_string(st), diag.message[0] ? diag.message : ap_status_string(st));
    }
    jb_init(&b);
    jb_puts(&b, "{\"ok\":true,\"outputs\":[");
    for (i = 0; i < ap_candidates_count(cands); i++) {
        const ap_seg *s = NULL;
        size_t sl = 0;
        char *r = NULL;
        if (i > 0) {
            jb_putc(&b, ',');
        }
        ap_candidates_get(cands, i, &s, &sl);
        ap_render_sequence(ctx, s, sl, &r);
        jb_str(&b, r);
        ap_free(r);
    }
    jb_puts(&b, "]}");
    ap_candidates_free(cands);
    return jb_finish(&b);
}

EMSCRIPTEN_KEEPALIVE char *alteruphono_derive(const char *rules_text, const char *form)
{
    ap_context *ctx = get_ctx();
    ap_cascade *cas = NULL;
    ap_seg *in = NULL;
    size_t in_len = 0, i, nst;
    ap_derivation *der = NULL;
    ap_diagnosis diag;
    ap_status st;
    jbuf b;

    if (ctx == NULL) {
        return jb_error("init", "engine init failed");
    }
    memset(&diag, 0, sizeof(diag));
    st = parse_cascade_lines(ctx, rules_text, &cas, &diag);
    if (st == AP_OK) {
        st = parse_seq(ctx, form, &in, &in_len, &diag);
    }
    if (st == AP_OK) {
        st = ap_cascade_derive(ctx, cas, in, in_len, &der);
    }
    free(in);
    if (st != AP_OK) {
        ap_derivation_free(der);
        ap_cascade_free(cas);
        return jb_error(ap_status_string(st), diag.message[0] ? diag.message : ap_status_string(st));
    }
    nst = ap_derivation_stage_count(der);
    jb_init(&b);
    jb_puts(&b, "{\"ok\":true,\"stages\":[");
    for (i = 0; i < nst; i++) {
        const ap_seg *sf = NULL;
        size_t sl = 0;
        char *sr = NULL;
        int ch = 0;
        const char *rule = "";
        if (i > 0) {
            jb_putc(&b, ',');
            ap_derivation_changed(der, i - 1, &ch);
            ap_cascade_law(cas, i - 1, &rule, NULL, NULL, NULL, NULL);
        }
        ap_derivation_stage(der, i, &sf, &sl);
        ap_render_sequence(ctx, sf, sl, &sr);
        jb_puts(&b, "{\"form\":");
        jb_str(&b, sr);
        jb_puts(&b, ",\"rule\":");
        jb_str(&b, rule);
        jb_printf(&b, ",\"changed\":%s}", ch ? "true" : "false");
        ap_free(sr);
    }
    jb_puts(&b, "]}");
    ap_derivation_free(der);
    ap_cascade_free(cas);
    return jb_finish(&b);
}

EMSCRIPTEN_KEEPALIVE char *alteruphono_antecedents(const char *rules_text, const char *reflex,
                                                   int limit)
{
    return alteruphono_antecedents_latent(rules_text, reflex, 0, limit);
}

EMSCRIPTEN_KEEPALIVE char *alteruphono_antecedents_latent(const char *rules_text, const char *reflex,
                                                          int max_latents, int limit)
{
    ap_context *ctx = get_ctx();
    ap_cascade *cas = NULL;
    ap_seg *in = NULL;
    size_t in_len = 0, i;
    ap_candidates *cands = NULL;
    int complete = 0;
    ap_diagnosis diag;
    ap_status st;
    jbuf b;

    if (ctx == NULL) {
        return jb_error("init", "engine init failed");
    }
    memset(&diag, 0, sizeof(diag));
    st = parse_cascade_lines(ctx, rules_text, &cas, &diag);
    if (st == AP_OK) {
        st = parse_seq(ctx, reflex, &in, &in_len, &diag);
    }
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
        return jb_error(ap_status_string(st), diag.message[0] ? diag.message : ap_status_string(st));
    }
    jb_init(&b);
    jb_printf(&b, "{\"ok\":true,\"complete\":%s,\"antecedents\":[", complete ? "true" : "false");
    for (i = 0; i < ap_candidates_count(cands); i++) {
        const ap_seg *s = NULL;
        size_t sl = 0;
        char *r = NULL;
        if (i > 0) {
            jb_putc(&b, ',');
        }
        ap_candidates_get(cands, i, &s, &sl);
        ap_render_sequence(ctx, s, sl, &r);
        jb_str(&b, r);
        ap_free(r);
    }
    jb_puts(&b, "]}");
    ap_candidates_free(cands);
    return jb_finish(&b);
}

EMSCRIPTEN_KEEPALIVE char *alteruphono_check(const char *rules_text, const char *proto,
                                             const char *attested)
{
    ap_context *ctx = get_ctx();
    ap_cascade *cas = NULL;
    ap_seg *p = NULL, *a = NULL;
    size_t plen = 0, alen = 0, i, nres;
    ap_check *ch = NULL;
    ap_diagnosis diag;
    ap_status st;
    jbuf b;

    if (ctx == NULL) {
        return jb_error("init", "engine init failed");
    }
    memset(&diag, 0, sizeof(diag));
    st = parse_cascade_lines(ctx, rules_text, &cas, &diag);
    if (st == AP_OK) {
        st = parse_seq(ctx, proto, &p, &plen, &diag);
    }
    if (st == AP_OK) {
        st = parse_seq(ctx, attested, &a, &alen, &diag);
    }
    if (st == AP_OK) {
        st = ap_cascade_check(ctx, cas, p, plen, a, alen, 1.0, &ch);
    }
    free(p);
    free(a);
    ap_cascade_free(cas);
    if (st != AP_OK) {
        ap_check_free(ch);
        return jb_error(ap_status_string(st), diag.message[0] ? diag.message : ap_status_string(st));
    }
    {
        const ap_derivation *der = ap_check_derivation(ch);
        const ap_seg *df = NULL;
        size_t dlen = 0;
        char *dstr = NULL;
        ap_derivation_stage(der, ap_derivation_stage_count(der) - 1, &df, &dlen);
        ap_render_sequence(ctx, df, dlen, &dstr);
        nres = ap_check_residue_count(ch);
        jb_init(&b);
        jb_printf(&b, "{\"ok\":true,\"regular\":%s,\"derived\":", nres == 0 ? "true" : "false");
        jb_str(&b, dstr);
        jb_puts(&b, ",\"residue\":[");
        for (i = 0; i < nres; i++) {
            ap_residue r;
            const char *dg = "-", *ag = "-";
            if (i > 0) {
                jb_putc(&b, ',');
            }
            ap_check_residue(ch, i, &r);
            if (r.derived != AP_SEG_GAP) {
                ap_seg_grapheme(ctx, r.derived, &dg);
            }
            if (r.attested != AP_SEG_GAP) {
                ap_seg_grapheme(ctx, r.attested, &ag);
            }
            jb_printf(&b, "{\"position\":%zu,\"derived\":", r.position);
            jb_str(&b, dg);
            jb_puts(&b, ",\"attested\":");
            jb_str(&b, ag);
            jb_putc(&b, '}');
        }
        jb_puts(&b, "]}");
        ap_free(dstr);
    }
    ap_check_free(ch);
    return jb_finish(&b);
}

/* Bounded local-window replay helper for cms-catalogue-v1 reviewed windows.
 * Executes a single reviewed rule on space-separated tokens, checks against
 * expected_tokens (if non-NULL and non-empty), and reports build provenance. */
EMSCRIPTEN_KEEPALIVE char *alteruphono_replay_window(const char *rule_text,
                                                     const char *input_tokens,
                                                     const char *expected_tokens)
{
    ap_context *ctx = get_ctx();
    ap_rule *rule = NULL;
    ap_seg *in = NULL, *out_buf = NULL;
    size_t in_len = 0, out_cap = 256, out_len = 0;
    char *rendered = NULL;
    ap_diagnosis diag;
    ap_status st;
    int matches = 1;
    jbuf b;

    if (ctx == NULL) {
        return jb_error("init", "engine init failed");
    }
    memset(&diag, 0, sizeof(diag));
    st = ap_rule_parse(ctx, rule_text != NULL ? rule_text : "", &rule, &diag);
    if (st == AP_OK) {
        st = parse_seq(ctx, input_tokens, &in, &in_len, &diag);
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
        return jb_error(ap_status_string(st), diag.message[0] ? diag.message : ap_status_string(st));
    }
    if (expected_tokens != NULL && expected_tokens[0] != '\0') {
        char *norm_out = NULL, *norm_exp = NULL;
        if (mk_unicode_normalize(rendered, MK_NFD, &norm_out) == MK_OK
            && mk_unicode_normalize(expected_tokens, MK_NFD, &norm_exp) == MK_OK) {
            matches = strcmp(norm_out, norm_exp) == 0 ? 1 : 0;
        } else {
            matches = strcmp(rendered, expected_tokens) == 0 ? 1 : 0;
        }
        mk_string_free(norm_out);
        mk_string_free(norm_exp);
    }
    jb_init(&b);
    jb_puts(&b, "{\"ok\":true,\"output\":");
    jb_str(&b, rendered);
    jb_printf(&b, ",\"matches_expected\":%s,\"full_word_derivation\":false}",
              matches ? "true" : "false");
    ap_free(rendered);
    return jb_finish(&b);
}

EMSCRIPTEN_KEEPALIVE char *alteruphono_diagnose_rule(const char *rule_text)
{
    ap_context *ctx = get_ctx();
    ap_rule_diagnosis rd;
    ap_status st;
    jbuf b;

    if (ctx == NULL) {
        return jb_error("init", "engine init failed");
    }
    st = ap_diagnose_rule(ctx, rule_text != NULL ? rule_text : "", NULL, &rd);
    if (st != AP_OK) {
        return jb_error(ap_status_string(st), ap_status_string(st));
    }
    jb_init(&b);
    jb_puts(&b, "{\"ok\":true,\"source_seg\":");
    jb_str(&b, rd.source_seg);
    jb_puts(&b, ",\"target_seg\":");
    jb_str(&b, rd.target_seg);
    jb_printf(&b, ",\"feature_delta\":%zu,\"direction\":%d,\"likely_telescoped\":%s,"
                  "\"naturalness_prob\":%.4f,\"uncertainty\":%.4f,\"suggested_intermediate\":",
              rd.feature_delta, rd.direction, rd.likely_telescoped ? "true" : "false",
              rd.naturalness_prob, rd.uncertainty);
    jb_str(&b, rd.suggested_intermediate);
    jb_puts(&b, ",\"summary\":");
    jb_str(&b, rd.summary);
    jb_putc(&b, '}');
    return jb_finish(&b);
}
