/* WebAssembly adapter for alteruphono: JSON-in, JSON-out over the C99 ABI.
 *
 * Mirrors merkmal/web/merkmal_wasm.c conventions:
 * - Every entry point returning `char *` returns a caller-owned UTF-8 JSON
 *   string that JavaScript must release via alteruphono_free().
 * - alteruphono_version() returns a static string (do not free).
 * - Links cleanly with -sFILESYSTEM=0 (uses only merkmal's compiled-in cc-by
 *   descriptive table and libalteruphono's C99 core).
 * - Also testable natively with gcc/clang (tests/c/test_wasm_adapter.c).
 *
 * Cascade text syntax accepted by derive/antecedents/check/audit/chronology:
 * - Blank lines and `# ...` comment lines are ignored.
 * - `@max_onset N` or standalone `[max-onset=N]` sets cascade max_onset (>= 1).
 * - Leading law directives (combinable in any order before a rule):
 *     [id=NAME]  [block-morpheme]  [optional]  [sporadic]  [prob=0.6]
 *     [only=tag1,tag2]  [unless=tag1,tag2]  [except=tag1,tag2]
 *   Feature bundles such as `[voiceless] > [voiced]` are never confused with
 *   directives because only the directive keywords above are consumed.
 */

#include "alteruphono.h"

#include <errno.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#else
#define EMSCRIPTEN_KEEPALIVE
#endif

#define AP_WASM_GAP_COST 0.55

EMSCRIPTEN_KEEPALIVE const char *alteruphono_version(void);
EMSCRIPTEN_KEEPALIVE void alteruphono_free(char *text);
EMSCRIPTEN_KEEPALIVE char *alteruphono_build_info(void);
EMSCRIPTEN_KEEPALIVE char *alteruphono_validate(const char *rule_text);
EMSCRIPTEN_KEEPALIVE char *alteruphono_features(const char *grapheme);
EMSCRIPTEN_KEEPALIVE char *alteruphono_distance(const char *a, const char *b);
EMSCRIPTEN_KEEPALIVE char *alteruphono_forward(const char *rule_text, const char *sequence);
EMSCRIPTEN_KEEPALIVE char *alteruphono_backward(const char *rule_text, const char *sequence);
EMSCRIPTEN_KEEPALIVE char *alteruphono_derive(const char *rules_text, const char *form);
EMSCRIPTEN_KEEPALIVE char *alteruphono_derive_tagged(const char *rules_text, const char *form,
                                                     const char *tags_text);
EMSCRIPTEN_KEEPALIVE char *alteruphono_derive_prob(const char *rules_text, const char *form,
                                                   const char *tags_text, int max_states);
EMSCRIPTEN_KEEPALIVE char *alteruphono_derive_dist(const char *rules_text, const char *forms_text,
                                                   const char *tags_text, int max_states);
EMSCRIPTEN_KEEPALIVE char *alteruphono_antecedents(const char *rules_text, const char *reflex,
                                                   int limit);
EMSCRIPTEN_KEEPALIVE char *alteruphono_antecedents_latent(const char *rules_text, const char *reflex,
                                                          int max_latents, int limit);
EMSCRIPTEN_KEEPALIVE char *alteruphono_antecedents_prob(const char *rules_text, const char *reflex,
                                                        const char *tags_text, int max_latents,
                                                        int limit);
EMSCRIPTEN_KEEPALIVE char *alteruphono_check(const char *rules_text, const char *proto,
                                             const char *attested);
EMSCRIPTEN_KEEPALIVE char *alteruphono_check_tagged(const char *rules_text, const char *proto,
                                                    const char *attested, const char *tags_text);
EMSCRIPTEN_KEEPALIVE char *alteruphono_audit(const char *rules_text, const char *pairs_text);
EMSCRIPTEN_KEEPALIVE char *alteruphono_infer_chronology(const char *rules_text,
                                                        const char *pairs_text, int max_exhaustive);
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

/* ---- small parsing helpers ---------------------------------------------- */

typedef struct {
    char **items;
    size_t count;
    size_t cap;
} strvec;

static void sv_free(strvec *v)
{
    size_t i;
    for (i = 0; i < v->count; i++) {
        free(v->items[i]);
    }
    free(v->items);
    v->items = NULL;
    v->count = 0;
    v->cap = 0;
}

static ap_status sv_push_n(strvec *v, const char *s, size_t n)
{
    char *copy;
    if (n == 0) {
        return AP_OK;
    }
    if (v->count == v->cap) {
        size_t nc = v->cap == 0 ? 4 : v->cap * 2;
        char **grown = (char **)realloc(v->items, nc * sizeof(char *));
        if (grown == NULL) {
            return AP_ERR_OOM;
        }
        v->items = grown;
        v->cap = nc;
    }
    copy = (char *)malloc(n + 1);
    if (copy == NULL) {
        return AP_ERR_OOM;
    }
    memcpy(copy, s, n);
    copy[n] = '\0';
    v->items[v->count++] = copy;
    return AP_OK;
}

static ap_status parse_tag_list(const char *text, strvec *out)
{
    const char *p = text != NULL ? text : "";
    while (*p != '\0') {
        const char *start;
        const char *end;
        while (*p == ' ' || *p == '\t' || *p == ',' || *p == ';') {
            p++;
        }
        if (*p == '\0') {
            break;
        }
        start = p;
        while (*p != '\0' && *p != ',' && *p != ';' && *p != ' ' && *p != '\t') {
            p++;
        }
        end = p;
        if (end > start) {
            ap_status st = sv_push_n(out, start, (size_t)(end - start));
            if (st != AP_OK) {
                return st;
            }
        }
    }
    return AP_OK;
}

static int parse_positive_size(const char *s, size_t *out)
{
    char *end = NULL;
    unsigned long val;
    if (s == NULL || *s == '\0' || *s == '-') {
        return 0;
    }
    errno = 0;
    val = strtoul(s, &end, 10);
    if (errno != 0 || end == s || *end != '\0' || val == 0) {
        return 0;
    }
    *out = (size_t)val;
    return 1;
}

static int parse_prob_value(const char *s, double *out)
{
    char *end = NULL;
    double val;
    if (s == NULL || *s == '\0') {
        return 0;
    }
    errno = 0;
    val = strtod(s, &end);
    if (errno != 0 || end == s || *end != '\0' || !isfinite(val) || val <= 0.0 || val > 1.0) {
        return 0;
    }
    *out = val;
    return 1;
}

static void set_diag_msg(ap_diagnosis *diag, ap_status st, const char *msg)
{
    if (diag != NULL) {
        diag->status = st;
        diag->offset = 0;
        snprintf(diag->message, sizeof(diag->message), "%s", msg != NULL ? msg : "");
    }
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
        if (*s == '\0' || *s == '#') {
            free(line);
            p = nl != NULL ? nl + 1 : p + len;
            continue;
        }
        /* Cascade-level directive: @max_onset N or standalone [max-onset=N] */
        if (strncmp(s, "@max_onset", 10) == 0 && (s[10] == ' ' || s[10] == '\t' || s[10] == '=')) {
            const char *arg = s + 10;
            size_t mo = 0;
            while (*arg == ' ' || *arg == '\t' || *arg == '=') {
                arg++;
            }
            if (!parse_positive_size(arg, &mo)) {
                set_diag_msg(diag, AP_ERR_PARSE, "invalid @max_onset value (must be integer >= 1)");
                st = AP_ERR_PARSE;
            } else {
                st = ap_cascade_set_max_onset(cas, mo);
            }
            free(line);
            if (st != AP_OK) {
                ap_cascade_free(cas);
                return st;
            }
            p = nl != NULL ? nl + 1 : p + len;
            continue;
        }
        {
            unsigned int flags = 0u;
            int has_prob = 0;
            double prob = 1.0;
            char idbuf[64];
            int has_id = 0;
            strvec only_tags = {NULL, 0, 0};
            strvec except_tags = {NULL, 0, 0};
            int consumed_max_onset = 0;

            idbuf[0] = '\0';
            while (*s == '[') {
                char *rb = strchr(s, ']');
                size_t dlen;
                if (rb == NULL) {
                    break;
                }
                dlen = (size_t)(rb - (s + 1));
                if (dlen == 14 && strncmp(s + 1, "block-morpheme", 14) == 0) {
                    flags |= AP_LAW_BLOCK_MORPHEME;
                } else if (dlen == 8 && strncmp(s + 1, "optional", 8) == 0) {
                    flags |= AP_LAW_OPTIONAL;
                } else if (dlen == 8 && strncmp(s + 1, "sporadic", 8) == 0) {
                    flags |= AP_LAW_SPORADIC;
                } else if (dlen > 5 && strncmp(s + 1, "prob=", 5) == 0) {
                    char tmp[64];
                    if (dlen - 5 >= sizeof(tmp)) {
                        set_diag_msg(diag, AP_ERR_PARSE, "prob directive too long");
                        st = AP_ERR_PARSE;
                        break;
                    }
                    memcpy(tmp, s + 6, dlen - 5);
                    tmp[dlen - 5] = '\0';
                    if (!parse_prob_value(tmp, &prob)) {
                        set_diag_msg(diag, AP_ERR_PARSE, "invalid [prob=...] value (expected in (0, 1])");
                        st = AP_ERR_PARSE;
                        break;
                    }
                    has_prob = 1;
                } else if (dlen > 3 && strncmp(s + 1, "id=", 3) == 0) {
                    size_t idl = dlen - 3;
                    if (idl == 0 || idl >= sizeof(idbuf)) {
                        set_diag_msg(diag, AP_ERR_PARSE, "invalid [id=...] directive");
                        st = AP_ERR_PARSE;
                        break;
                    }
                    memcpy(idbuf, s + 4, idl);
                    idbuf[idl] = '\0';
                    has_id = 1;
                } else if (dlen > 5 && strncmp(s + 1, "only=", 5) == 0) {
                    char *tmp = (char *)malloc(dlen - 4);
                    if (tmp == NULL) {
                        st = AP_ERR_OOM;
                        break;
                    }
                    memcpy(tmp, s + 6, dlen - 5);
                    tmp[dlen - 5] = '\0';
                    st = parse_tag_list(tmp, &only_tags);
                    free(tmp);
                    if (st != AP_OK) {
                        break;
                    }
                } else if ((dlen > 7 && strncmp(s + 1, "unless=", 7) == 0)
                           || (dlen > 7 && strncmp(s + 1, "except=", 7) == 0)) {
                    char *tmp = (char *)malloc(dlen - 6);
                    if (tmp == NULL) {
                        st = AP_ERR_OOM;
                        break;
                    }
                    memcpy(tmp, s + 8, dlen - 7);
                    tmp[dlen - 7] = '\0';
                    st = parse_tag_list(tmp, &except_tags);
                    free(tmp);
                    if (st != AP_OK) {
                        break;
                    }
                } else if (dlen > 10 && strncmp(s + 1, "max-onset=", 10) == 0) {
                    char tmp[32];
                    size_t mo = 0;
                    if (dlen - 10 >= sizeof(tmp)) {
                        set_diag_msg(diag, AP_ERR_PARSE, "invalid [max-onset=...] value");
                        st = AP_ERR_PARSE;
                        break;
                    }
                    memcpy(tmp, s + 11, dlen - 10);
                    tmp[dlen - 10] = '\0';
                    if (!parse_positive_size(tmp, &mo)) {
                        set_diag_msg(diag, AP_ERR_PARSE, "invalid [max-onset=...] value (must be >= 1)");
                        st = AP_ERR_PARSE;
                        break;
                    }
                    st = ap_cascade_set_max_onset(cas, mo);
                    if (st != AP_OK) {
                        break;
                    }
                    consumed_max_onset = 1;
                } else {
                    /* Not a directive: treat as start of rule (e.g. feature bundle `[voiceless]`) */
                    break;
                }
                s = rb + 1;
                while (*s == ' ' || *s == '\t') {
                    s++;
                }
            }
            if (st == AP_OK && *s == '\0') {
                if (!consumed_max_onset) {
                    set_diag_msg(diag, AP_ERR_PARSE, "directive line has no rule");
                    st = AP_ERR_PARSE;
                }
            } else if (st == AP_OK) {
                if (!has_id) {
                    snprintf(idbuf, sizeof(idbuf), "L%zu", ++idx);
                } else {
                    ++idx;
                }
                st = ap_cascade_add(cas, ctx, s, idbuf, "", "", "", diag);
                if (st == AP_OK && flags != 0u) {
                    st = ap_cascade_set_law_flags(cas, ap_cascade_count(cas) - 1, flags);
                }
                if (st == AP_OK && has_prob) {
                    st = ap_cascade_set_law_prob(cas, ap_cascade_count(cas) - 1, prob);
                }
                if (st == AP_OK && (only_tags.count > 0 || except_tags.count > 0)) {
                    st = ap_cascade_set_law_tags(
                        cas, ap_cascade_count(cas) - 1,
                        (const char *const *)only_tags.items, only_tags.count,
                        (const char *const *)except_tags.items, except_tags.count);
                }
            }
            sv_free(&only_tags);
            sv_free(&except_tags);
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

/* Parse tab-separated reflex pairs: `id\tproto\tattested` or `proto\tattested`. */
static ap_status parse_reflex_pairs(ap_context *ctx, const char *pairs_text,
                                    ap_reflex_table **out, ap_diagnosis *diag)
{
    ap_reflex_table *tbl = NULL;
    const char *p = pairs_text != NULL ? pairs_text : "";
    ap_status st = ap_reflex_table_new(&tbl);
    size_t row = 0;
    if (st != AP_OK) {
        return st;
    }
    while (*p != '\0') {
        const char *nl = strchr(p, '\n');
        size_t len = nl != NULL ? (size_t)(nl - p) : strlen(p);
        char *line = (char *)malloc(len + 1);
        char *s;
        if (line == NULL) {
            ap_reflex_table_free(tbl);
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
            char *t1 = strchr(s, '\t');
            char *t2 = t1 != NULL ? strchr(t1 + 1, '\t') : NULL;
            char idbuf[32];
            const char *sid;
            const char *proto_str;
            const char *att_str;
            ap_seg *ps = NULL, *as = NULL;
            size_t plen = 0, alen = 0;

            if (t1 == NULL) {
                set_diag_msg(diag, AP_ERR_PARSE,
                             "expected tab-separated `id\\tproto\\tattested` or `proto\\tattested`");
                free(line);
                ap_reflex_table_free(tbl);
                return AP_ERR_PARSE;
            }
            *t1 = '\0';
            if (t2 != NULL) {
                *t2 = '\0';
                sid = s;
                proto_str = t1 + 1;
                att_str = t2 + 1;
            } else {
                snprintf(idbuf, sizeof(idbuf), "S%zu", ++row);
                sid = idbuf;
                proto_str = s;
                att_str = t1 + 1;
            }
            st = parse_seq(ctx, proto_str, &ps, &plen, diag);
            if (st == AP_OK) {
                st = parse_seq(ctx, att_str, &as, &alen, diag);
            }
            if (st == AP_OK) {
                st = ap_reflex_table_add(tbl, sid, ps, plen, as, alen);
            }
            free(ps);
            free(as);
            if (st != AP_OK) {
                free(line);
                ap_reflex_table_free(tbl);
                return st;
            }
        }
        free(line);
        p = nl != NULL ? nl + 1 : p + len;
    }
    *out = tbl;
    return AP_OK;
}

static void jb_append_dist(jbuf *b, ap_context *ctx, const ap_form_dist *dist)
{
    size_t i, n = ap_form_dist_count(dist);
    jb_printf(b, "\"entropy_bits\":%.6f,\"total_mass\":%.6f,\"entries\":[",
              ap_form_dist_entropy(dist), ap_form_dist_total_mass(dist));
    for (i = 0; i < n; i++) {
        const ap_seg *s = NULL;
        size_t sl = 0;
        double pr = 0.0, lp = 0.0;
        char *r = NULL;
        if (i > 0) {
            jb_putc(b, ',');
        }
        ap_form_dist_get(dist, i, &s, &sl, &pr, &lp);
        ap_render_sequence(ctx, s, sl, &r);
        jb_puts(b, "{\"form\":");
        jb_str(b, r);
        jb_printf(b, ",\"prob\":%.6f,\"log_prob\":%.6f}", pr, lp);
        ap_free(r);
    }
    jb_putc(b, ']');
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

EMSCRIPTEN_KEEPALIVE char *alteruphono_derive_tagged(const char *rules_text, const char *form,
                                                     const char *tags_text)
{
    ap_context *ctx = get_ctx();
    ap_cascade *cas = NULL;
    ap_seg *in = NULL;
    size_t in_len = 0, i, nst;
    strvec tags = {NULL, 0, 0};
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
        st = parse_tag_list(tags_text, &tags);
    }
    if (st == AP_OK) {
        st = ap_cascade_derive_tagged(
            ctx, cas, in, in_len, (const char *const *)tags.items, tags.count, &der);
    }
    free(in);
    sv_free(&tags);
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
        const char *lid = "";
        if (i > 0) {
            jb_putc(&b, ',');
            ap_derivation_changed(der, i - 1, &ch);
            ap_cascade_law(cas, i - 1, &rule, &lid, NULL, NULL, NULL);
        }
        ap_derivation_stage(der, i, &sf, &sl);
        ap_render_sequence(ctx, sf, sl, &sr);
        jb_puts(&b, "{\"id\":");
        jb_str(&b, lid);
        jb_puts(&b, ",\"form\":");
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

EMSCRIPTEN_KEEPALIVE char *alteruphono_derive(const char *rules_text, const char *form)
{
    return alteruphono_derive_tagged(rules_text, form, NULL);
}

EMSCRIPTEN_KEEPALIVE char *alteruphono_derive_prob(const char *rules_text, const char *form,
                                                   const char *tags_text, int max_states)
{
    ap_context *ctx = get_ctx();
    ap_cascade *cas = NULL;
    ap_seg *in = NULL;
    size_t in_len = 0;
    strvec tags = {NULL, 0, 0};
    ap_form_dist *dist = NULL;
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
        st = parse_tag_list(tags_text, &tags);
    }
    if (st == AP_OK) {
        size_t ms = max_states > 0 ? (size_t)max_states : 256;
        st = ap_cascade_derive_prob(
            ctx, cas, in, in_len, (const char *const *)tags.items, tags.count, ms, &dist);
    }
    free(in);
    sv_free(&tags);
    ap_cascade_free(cas);
    if (st != AP_OK) {
        ap_form_dist_free(dist);
        return jb_error(ap_status_string(st), diag.message[0] ? diag.message : ap_status_string(st));
    }
    jb_init(&b);
    jb_puts(&b, "{\"ok\":true,");
    jb_append_dist(&b, ctx, dist);
    jb_putc(&b, '}');
    ap_form_dist_free(dist);
    return jb_finish(&b);
}

/* forms_text: newline-separated `form\tweight` (or `form` with weight 1.0). */
EMSCRIPTEN_KEEPALIVE char *alteruphono_derive_dist(const char *rules_text, const char *forms_text,
                                                   const char *tags_text, int max_states)
{
    ap_context *ctx = get_ctx();
    ap_cascade *cas = NULL;
    strvec tags = {NULL, 0, 0};
    ap_seg **forms = NULL;
    size_t *lengths = NULL;
    double *priors = NULL;
    size_t fcount = 0, fcap = 0, i;
    ap_form_dist *dist = NULL;
    ap_diagnosis diag;
    ap_status st;
    jbuf b;

    if (ctx == NULL) {
        return jb_error("init", "engine init failed");
    }
    memset(&diag, 0, sizeof(diag));
    st = parse_cascade_lines(ctx, rules_text, &cas, &diag);
    if (st == AP_OK) {
        st = parse_tag_list(tags_text, &tags);
    }
    if (st == AP_OK) {
        const char *p = forms_text != NULL ? forms_text : "";
        while (*p != '\0' && st == AP_OK) {
            const char *nl = strchr(p, '\n');
            size_t len = nl != NULL ? (size_t)(nl - p) : strlen(p);
            char *line = (char *)malloc(len + 1);
            char *s;
            if (line == NULL) {
                st = AP_ERR_OOM;
                break;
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
                char *tab = strchr(s, '\t');
                double w = 1.0;
                ap_seg *seq = NULL;
                size_t slen = 0;
                if (tab != NULL) {
                    char *end = NULL;
                    *tab = '\0';
                    errno = 0;
                    w = strtod(tab + 1, &end);
                    if (errno != 0 || end == tab + 1 || !isfinite(w) || w <= 0.0) {
                        set_diag_msg(&diag, AP_ERR_PARSE, "invalid prior weight (must be > 0)");
                        st = AP_ERR_PARSE;
                    }
                }
                if (st == AP_OK) {
                    st = parse_seq(ctx, s, &seq, &slen, &diag);
                }
                if (st == AP_OK) {
                    if (fcount == fcap) {
                        size_t nc = fcap == 0 ? 8 : fcap * 2;
                        ap_seg **nf = (ap_seg **)realloc(forms, nc * sizeof(ap_seg *));
                        size_t *nlens = (size_t *)realloc(lengths, nc * sizeof(size_t));
                        double *np = (double *)realloc(priors, nc * sizeof(double));
                        if (nf == NULL || nlens == NULL || np == NULL) {
                            free(nf != NULL ? nf : forms);
                            free(nlens != NULL ? nlens : lengths);
                            free(np != NULL ? np : priors);
                            forms = NULL;
                            lengths = NULL;
                            priors = NULL;
                            free(seq);
                            st = AP_ERR_OOM;
                        } else {
                            forms = nf;
                            lengths = nlens;
                            priors = np;
                            fcap = nc;
                        }
                    }
                    if (st == AP_OK) {
                        forms[fcount] = seq;
                        lengths[fcount] = slen;
                        priors[fcount] = w;
                        fcount++;
                    }
                }
            }
            free(line);
            p = nl != NULL ? nl + 1 : p + len;
        }
    }
    if (st == AP_OK && fcount == 0) {
        set_diag_msg(&diag, AP_ERR_INVALID_ARGUMENT, "no input forms provided");
        st = AP_ERR_INVALID_ARGUMENT;
    }
    if (st == AP_OK) {
        size_t ms = max_states > 0 ? (size_t)max_states : 256;
        st = ap_cascade_derive_dist(
            ctx, cas, (const ap_seg *const *)forms, lengths, priors, fcount,
            (const char *const *)tags.items, tags.count, ms, &dist);
    }
    for (i = 0; i < fcount; i++) {
        free(forms[i]);
    }
    free(forms);
    free(lengths);
    free(priors);
    sv_free(&tags);
    ap_cascade_free(cas);
    if (st != AP_OK) {
        ap_form_dist_free(dist);
        return jb_error(ap_status_string(st), diag.message[0] ? diag.message : ap_status_string(st));
    }
    jb_init(&b);
    jb_puts(&b, "{\"ok\":true,");
    jb_append_dist(&b, ctx, dist);
    jb_putc(&b, '}');
    ap_form_dist_free(dist);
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

EMSCRIPTEN_KEEPALIVE char *alteruphono_antecedents_prob(const char *rules_text, const char *reflex,
                                                        const char *tags_text, int max_latents,
                                                        int limit)
{
    ap_context *ctx = get_ctx();
    ap_cascade *cas = NULL;
    ap_seg *in = NULL;
    size_t in_len = 0;
    strvec tags = {NULL, 0, 0};
    ap_form_dist *dist = NULL;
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
        st = parse_tag_list(tags_text, &tags);
    }
    if (st == AP_OK) {
        size_t lim = limit > 0 ? (size_t)limit : 64;
        size_t ml = max_latents > 0 ? (size_t)max_latents : 0;
        st = ap_cascade_antecedents_prob(
            ctx, cas, in, in_len, (const char *const *)tags.items, tags.count, ml, lim, &dist,
            &complete);
    }
    free(in);
    sv_free(&tags);
    ap_cascade_free(cas);
    if (st != AP_OK) {
        ap_form_dist_free(dist);
        return jb_error(ap_status_string(st), diag.message[0] ? diag.message : ap_status_string(st));
    }
    jb_init(&b);
    jb_printf(&b, "{\"ok\":true,\"complete\":%s,", complete ? "true" : "false");
    jb_append_dist(&b, ctx, dist);
    jb_putc(&b, '}');
    ap_form_dist_free(dist);
    return jb_finish(&b);
}

EMSCRIPTEN_KEEPALIVE char *alteruphono_check_tagged(const char *rules_text, const char *proto,
                                                    const char *attested, const char *tags_text)
{
    ap_context *ctx = get_ctx();
    ap_cascade *cas = NULL;
    ap_seg *p = NULL, *a = NULL;
    size_t plen = 0, alen = 0, i, nres;
    strvec tags = {NULL, 0, 0};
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
        st = parse_tag_list(tags_text, &tags);
    }
    if (st == AP_OK) {
        st = ap_cascade_check_tagged(
            ctx, cas, p, plen, a, alen, (const char *const *)tags.items, tags.count,
            AP_WASM_GAP_COST, &ch);
    }
    free(p);
    free(a);
    sv_free(&tags);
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
        jb_printf(&b, "{\"ok\":true,\"regular\":%s,\"gap\":%.2f,\"derived\":",
                  nres == 0 ? "true" : "false", AP_WASM_GAP_COST);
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

EMSCRIPTEN_KEEPALIVE char *alteruphono_check(const char *rules_text, const char *proto,
                                             const char *attested)
{
    return alteruphono_check_tagged(rules_text, proto, attested, NULL);
}

EMSCRIPTEN_KEEPALIVE char *alteruphono_audit(const char *rules_text, const char *pairs_text)
{
    ap_context *ctx = get_ctx();
    ap_cascade *cas = NULL;
    ap_reflex_table *tbl = NULL;
    ap_audit *aud = NULL;
    ap_diagnosis diag;
    ap_status st;
    size_t i, nlaws, nent;
    jbuf b;

    if (ctx == NULL) {
        return jb_error("init", "engine init failed");
    }
    memset(&diag, 0, sizeof(diag));
    st = parse_cascade_lines(ctx, rules_text, &cas, &diag);
    if (st == AP_OK) {
        st = parse_reflex_pairs(ctx, pairs_text, &tbl, &diag);
    }
    if (st == AP_OK) {
        st = ap_cascade_audit(ctx, cas, tbl, AP_WASM_GAP_COST, &aud);
    }
    if (st != AP_OK) {
        ap_audit_free(aud);
        ap_reflex_table_free(tbl);
        ap_cascade_free(cas);
        return jb_error(ap_status_string(st), diag.message[0] ? diag.message : ap_status_string(st));
    }
    jb_init(&b);
    jb_printf(&b, "{\"ok\":true,\"total\":%zu,\"regular\":%zu,\"irregular\":%zu,\"laws\":[",
              ap_audit_total(aud), ap_audit_regular_count(aud), ap_audit_irregular_count(aud));
    nlaws = ap_cascade_count(cas);
    for (i = 0; i < nlaws; i++) {
        const char *rule = "", *lid = "";
        size_t applied = ap_audit_law_applied(aud, i);
        if (i > 0) {
            jb_putc(&b, ',');
        }
        ap_cascade_law(cas, i, &rule, &lid, NULL, NULL, NULL);
        jb_puts(&b, "{\"id\":");
        jb_str(&b, lid);
        jb_puts(&b, ",\"rule\":");
        jb_str(&b, rule);
        jb_printf(&b, ",\"applied\":%zu,\"idle\":%s}", applied, applied == 0 ? "true" : "false");
    }
    jb_puts(&b, "],\"entries\":[");
    nent = ap_audit_total(aud);
    for (i = 0; i < nent; i++) {
        const char *sid = "";
        int reg = 0;
        size_t rcnt = 0;
        if (i > 0) {
            jb_putc(&b, ',');
        }
        ap_audit_entry(aud, i, &sid, &reg, &rcnt);
        jb_puts(&b, "{\"id\":");
        jb_str(&b, sid);
        jb_printf(&b, ",\"regular\":%s,\"residue_count\":%zu}", reg ? "true" : "false", rcnt);
    }
    jb_puts(&b, "]}");
    ap_audit_free(aud);
    ap_reflex_table_free(tbl);
    ap_cascade_free(cas);
    return jb_finish(&b);
}

EMSCRIPTEN_KEEPALIVE char *alteruphono_infer_chronology(const char *rules_text,
                                                        const char *pairs_text, int max_exhaustive)
{
    ap_context *ctx = get_ctx();
    ap_cascade *cas = NULL;
    ap_reflex_table *tbl = NULL;
    ap_chronology *chron = NULL;
    ap_chronology_options opts;
    ap_diagnosis diag;
    ap_status st;
    const size_t *best = NULL;
    size_t best_n = 0, np, i;
    jbuf b;

    if (ctx == NULL) {
        return jb_error("init", "engine init failed");
    }
    memset(&diag, 0, sizeof(diag));
    st = parse_cascade_lines(ctx, rules_text, &cas, &diag);
    if (st == AP_OK) {
        st = parse_reflex_pairs(ctx, pairs_text, &tbl, &diag);
    }
    if (st == AP_OK) {
        ap_chronology_options_init(&opts);
        if (max_exhaustive > 0) {
            opts.max_exhaustive = (size_t)max_exhaustive;
        }
        st = ap_chronology_infer(ctx, cas, tbl, &opts, &chron);
    }
    if (st != AP_OK) {
        ap_chronology_free(chron);
        ap_reflex_table_free(tbl);
        ap_cascade_free(cas);
        return jb_error(ap_status_string(st), diag.message[0] ? diag.message : ap_status_string(st));
    }
    ap_chronology_best_order(chron, &best, &best_n);
    jb_init(&b);
    jb_printf(&b,
              "{\"ok\":true,\"total\":%zu,\"given_score\":%zu,\"best_score\":%zu,"
              "\"optimal_orders\":%zu,\"orders_evaluated\":%zu,\"exhaustive\":%s,\"best_order\":[",
              ap_chronology_total(chron), ap_chronology_given_score(chron),
              ap_chronology_best_score(chron), ap_chronology_optimal_orders(chron),
              ap_chronology_orders_evaluated(chron),
              ap_chronology_exhaustive(chron) ? "true" : "false");
    for (i = 0; i < best_n; i++) {
        const char *rule = "", *lid = "";
        if (i > 0) {
            jb_putc(&b, ',');
        }
        ap_cascade_law(cas, best[i], &rule, &lid, NULL, NULL, NULL);
        jb_printf(&b, "{\"index\":%zu,\"id\":", best[i]);
        jb_str(&b, lid);
        jb_puts(&b, ",\"rule\":");
        jb_str(&b, rule);
        jb_putc(&b, '}');
    }
    jb_puts(&b, "],\"precedences\":[");
    np = ap_chronology_precedence_count(chron);
    for (i = 0; i < np; i++) {
        ap_precedence pr;
        const char *erule = "", *eid = "";
        const char *lrule = "", *lid = "";
        const char *const *sup = NULL;
        const char *const *opp = NULL;
        size_t nsup = 0, nopp = 0, j;
        if (i > 0) {
            jb_putc(&b, ',');
        }
        ap_chronology_precedence(chron, i, &pr);
        ap_cascade_law(cas, pr.earlier, &erule, &eid, NULL, NULL, NULL);
        ap_cascade_law(cas, pr.later, &lrule, &lid, NULL, NULL, NULL);
        ap_chronology_precedence_sets(chron, i, 0, &sup, &nsup);
        ap_chronology_precedence_sets(chron, i, 1, &opp, &nopp);
        jb_printf(&b, "{\"earlier\":%zu,\"earlier_id\":", pr.earlier);
        jb_str(&b, eid);
        jb_puts(&b, ",\"earlier_rule\":");
        jb_str(&b, erule);
        jb_printf(&b, ",\"later\":%zu,\"later_id\":", pr.later);
        jb_str(&b, lid);
        jb_puts(&b, ",\"later_rule\":");
        jb_str(&b, lrule);
        jb_printf(&b,
                  ",\"established\":%s,\"margin\":%zu,\"in_given_order\":%s,"
                  "\"interactions\":{\"feeding\":%zu,\"bleeding\":%zu,"
                  "\"counterfeeding\":%zu,\"counterbleeding\":%zu},\"supporting\":[",
                  pr.established ? "true" : "false", pr.margin,
                  pr.in_given_order ? "true" : "false", pr.interactions[0], pr.interactions[1],
                  pr.interactions[2], pr.interactions[3]);
        for (j = 0; j < nsup; j++) {
            if (j > 0) {
                jb_putc(&b, ',');
            }
            jb_str(&b, sup[j]);
        }
        jb_puts(&b, "],\"opposing\":[");
        for (j = 0; j < nopp; j++) {
            if (j > 0) {
                jb_putc(&b, ',');
            }
            jb_str(&b, opp[j]);
        }
        jb_puts(&b, "]}");
    }
    jb_puts(&b, "]}");
    ap_chronology_free(chron);
    ap_reflex_table_free(tbl);
    ap_cascade_free(cas);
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
    jb_printf(&b,
              "{\"ok\":true,\"valid\":%s,\"is_deletion\":%s,\"is_insertion\":%s,"
              "\"is_class_rule\":%s,\"has_context\":%s,\"merkmal_distance\":",
              rd.valid ? "true" : "false", rd.is_deletion ? "true" : "false",
              rd.is_insertion ? "true" : "false", rd.is_class_rule ? "true" : "false",
              rd.has_context ? "true" : "false");
    if (rd.merkmal_distance >= 0.0) {
        jb_printf(&b, "%.4f", rd.merkmal_distance);
    } else {
        jb_puts(&b, "null");
    }
    jb_puts(&b, ",\"source_seg\":");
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
