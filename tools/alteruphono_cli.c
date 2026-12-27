/* User-facing C99 command-line interface for alteruphono.
 *
 * Thin wrapper over libalteruphono (include/alteruphono.h):
 *   alteruphono --version
 *   alteruphono [--json] forward <rule> <sequence>
 *   alteruphono [--json] backward <rule> <sequence>
 *   alteruphono [--json] validate <rule>
 *   alteruphono [--json] features <grapheme>
 *   alteruphono [--json] systems
 *   alteruphono [--json] derive <rules-file> <form>
 *   alteruphono [--json] antecedents [--limit N] <rules-file> <form>
 *   alteruphono [--json] check <rules-file> <proto> <attested>
 *   alteruphono [--json] apply-file <rules-file> <sequence>
 */

#include "alteruphono.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void print_json_str(const char *s)
{
    const unsigned char *p = (const unsigned char *)(s != NULL ? s : "");
    putchar('"');
    while (*p) {
        if (*p == '"' || *p == '\\') {
            putchar('\\');
            putchar((int)*p);
        } else if (*p == '\n') {
            fputs("\\n", stdout);
        } else if (*p == '\r') {
            fputs("\\r", stdout);
        } else if (*p == '\t') {
            fputs("\\t", stdout);
        } else if (*p < 0x20) {
            printf("\\u%04x", (unsigned)*p);
        } else {
            putchar((int)*p);
        }
        p++;
    }
    putchar('"');
}

static void print_usage(FILE *out)
{
    fputs(
        "Usage: alteruphono [--version] [--json] <command> [args...]\n\n"
        "Commands:\n"
        "  forward <rule> <sequence>              Apply a rule forward\n"
        "  backward <rule> <sequence>             Reconstruct backward candidates\n"
        "  validate <rule>                        Validate a rule\n"
        "  features <grapheme>                    Show projected features\n"
        "  systems                                List available feature systems\n"
        "  derive <rules-file> <form>             Run a cascade with step trace\n"
        "  antecedents [--limit N] [--latents N] <file> <form>\n"
        "                                         Verified backward cascade search\n"
        "  check <rules-file> <proto> <attested>  Derive and align residue\n"
        "  diagnose <rule> [--model <pack>]       Diagnose naturalness, telescoping & uncertainty\n"
        "  apply-file <rules-file> <sequence>     Apply rules from a file in order\n",
        out);
}

static const char *strip_law_flags(const char *s, unsigned int *flags)
{
    static const char tag[] = "[block-morpheme]";
    *flags = 0u;
    while (*s == ' ' || *s == '\t') {
        s++;
    }
    if (strncmp(s, tag, sizeof(tag) - 1) == 0) {
        *flags |= AP_LAW_BLOCK_MORPHEME;
        s += sizeof(tag) - 1;
        while (*s == ' ' || *s == '\t') {
            s++;
        }
    }
    return s;
}

static ap_status load_cascade_file(ap_context *ctx, const char *path, ap_cascade **out,
                                   ap_diagnosis *diag)
{
    FILE *fp = fopen(path, "r");
    ap_cascade *cas = NULL;
    char line[4096];
    ap_status st;
    size_t idx = 0;

    if (fp == NULL) {
        return AP_ERR_INVALID_ARGUMENT;
    }
    st = ap_cascade_new(path, &cas);
    if (st != AP_OK) {
        fclose(fp);
        return st;
    }
    while (fgets(line, (int)sizeof(line), fp) != NULL) {
        size_t len = strlen(line);
        char *p = line;
        char *tab;
        char idbuf[64];
        unsigned int flags = 0u;
        const char *rule_str;
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[--len] = '\0';
        }
        while (*p == ' ' || *p == '\t') {
            p++;
        }
        if (*p == '\0' || *p == '#') {
            continue;
        }
        /* Support TSV (ID\tRULE or RULE as second column) or one rule per line */
        tab = strchr(p, '\t');
        if (tab != NULL) {
            char *r = tab + 1;
            char *tab2 = strchr(r, '\t');
            if (tab2 != NULL) {
                *tab2 = '\0';
            }
            *tab = '\0';
            if (strcmp(r, "RULE") == 0 || strcmp(p, "ID") == 0) {
                continue;
            }
            rule_str = strip_law_flags(r, &flags);
            st = ap_cascade_add(cas, ctx, rule_str, p, path, "", "", diag);
        } else {
            snprintf(idbuf, sizeof(idbuf), "L%zu", ++idx);
            rule_str = strip_law_flags(p, &flags);
            st = ap_cascade_add(cas, ctx, rule_str, idbuf, path, "", "", diag);
        }
        if (st == AP_OK && flags != 0u) {
            st = ap_cascade_set_law_flags(cas, ap_cascade_count(cas) - 1, flags);
        }
        if (st != AP_OK) {
            ap_cascade_free(cas);
            fclose(fp);
            return st;
        }
    }
    fclose(fp);
    *out = cas;
    return AP_OK;
}

static ap_status parse_seq_alloc(ap_context *ctx, const char *text, ap_seg **out, size_t *len,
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

int main(int argc, char **argv)
{
    int json = 0;
    int argi = 1;
    const char *cmd = NULL;
    mk_registry *reg = NULL;
    const mk_system *sys = NULL;
    ap_context *ctx = NULL;
    ap_diagnosis diag;
    int exit_code = 0;

    memset(&diag, 0, sizeof(diag));
    while (argi < argc && argv[argi][0] == '-') {
        if (strcmp(argv[argi], "--json") == 0) {
            json = 1;
            argi++;
        } else if (strcmp(argv[argi], "--version") == 0 || strcmp(argv[argi], "-V") == 0) {
            ap_build_info info;
            ap_build_info_get(NULL, &info);
            if (json) {
                fputs("{\"version\":", stdout);
                print_json_str(info.version);
                printf(",\"abi_version\":%u,\"git_commit\":", info.abi_version);
                print_json_str(info.git_commit);
                fputs(",\"merkmal_version\":", stdout);
                print_json_str(info.merkmal_version);
                fputs(",\"merkmal_data_profile\":", stdout);
                print_json_str(info.merkmal_data_profile);
                fputs(",\"merkmal_behavior_version\":", stdout);
                print_json_str(info.merkmal_behavior_version);
                fputs(",\"merkmal_fingerprint\":", stdout);
                print_json_str(info.merkmal_fingerprint);
                fputs("}\n", stdout);
            } else {
                printf("alteruphono %s (C ABI %u, merkmal %s %s)\n",
                       info.version, info.abi_version,
                       info.merkmal_version, info.merkmal_data_profile);
            }
            return 0;
        } else if (strcmp(argv[argi], "--help") == 0 || strcmp(argv[argi], "-h") == 0) {
            print_usage(stdout);
            return 0;
        } else {
            fprintf(stderr, "alteruphono: unknown option %s\n", argv[argi]);
            print_usage(stderr);
            return 2;
        }
    }
    if (argi >= argc) {
        print_usage(stdout);
        return 0;
    }
    cmd = argv[argi++];
    /* Allow --json after subcommand too */
    if (argi < argc && strcmp(argv[argi], "--json") == 0) {
        json = 1;
        argi++;
    }

    if (strcmp(cmd, "systems") == 0) {
        if (json) {
            fputs("[\"ipa\"]\n", stdout);
        } else {
            fputs("ipa\n", stdout);
        }
        return 0;
    }

    if (mk_registry_new_builtin(&reg) != MK_OK
        || mk_registry_get_system(reg, "descriptive", &sys) != MK_OK
        || ap_context_new(sys, NULL, &ctx, &diag) != AP_OK) {
        fprintf(stderr, "alteruphono: failed to initialize engine: %s\n", diag.message);
        mk_registry_free(reg);
        return 2;
    }

    if (strcmp(cmd, "validate") == 0) {
        ap_rule *rule = NULL;
        ap_status st;
        if (argi >= argc) {
            fprintf(stderr, "alteruphono validate: missing <rule>\n");
            exit_code = 2;
        } else {
            st = ap_rule_parse(ctx, argv[argi], &rule, &diag);
            if (st == AP_OK) {
                if (json) {
                    fputs("{\"rule\":", stdout);
                    print_json_str(argv[argi]);
                    fputs(",\"valid\":true}\n", stdout);
                } else {
                    printf("Valid rule: %s\n", argv[argi]);
                }
                ap_rule_free(rule);
            } else {
                if (json) {
                    fputs("{\"rule\":", stdout);
                    print_json_str(argv[argi]);
                    fputs(",\"valid\":false,\"error\":", stdout);
                    print_json_str(diag.message[0] ? diag.message : ap_status_string(st));
                    fputs("}\n", stdout);
                } else {
                    printf("Invalid rule: %s\n", diag.message[0] ? diag.message : ap_status_string(st));
                }
                exit_code = 1;
            }
        }
    } else if (strcmp(cmd, "features") == 0) {
        if (argi >= argc) {
            fprintf(stderr, "alteruphono features: missing <grapheme>\n");
            exit_code = 2;
        } else {
            ap_seg seg = 0;
            char **labels = NULL;
            size_t count = 0, i;
            int partial = 0;
            ap_status st = ap_intern(ctx, argv[argi], &seg);
            if (st == AP_OK) {
                st = ap_seg_labels(ctx, seg, &labels, &count);
                ap_seg_is_partial(ctx, seg, &partial);
            }
            if (st != AP_OK) {
                fprintf(stderr, "alteruphono features: %s\n", ap_status_string(st));
                exit_code = 1;
            } else if (json) {
                fputs("{\"grapheme\":", stdout);
                print_json_str(argv[argi]);
                printf(",\"partial\":%s,\"features\":[", partial ? "true" : "false");
                for (i = 0; i < count; i++) {
                    if (i > 0) {
                        putchar(',');
                    }
                    print_json_str(labels[i]);
                }
                fputs("]}\n", stdout);
            } else {
                printf("Grapheme: %s\nPartial: %s\nFeatures: ", argv[argi], partial ? "true" : "false");
                if (count == 0) {
                    fputs("(none)\n", stdout);
                } else {
                    for (i = 0; i < count; i++) {
                        if (i > 0) {
                            fputs(", ", stdout);
                        }
                        fputs(labels[i], stdout);
                    }
                    putchar('\n');
                }
            }
            ap_strings_free(labels, count);
        }
    } else if (strcmp(cmd, "forward") == 0) {
        if (argi + 1 >= argc) {
            fprintf(stderr, "alteruphono forward: expected <rule> <sequence>\n");
            exit_code = 2;
        } else {
            ap_rule *rule = NULL;
            ap_seg *in = NULL;
            size_t in_len = 0, out_cap = 256, out_len = 0;
            ap_seg *out_buf = (ap_seg *)malloc(out_cap * sizeof(ap_seg));
            char *rendered = NULL;
            ap_status st = out_buf == NULL ? AP_ERR_OOM : ap_rule_parse(ctx, argv[argi], &rule, &diag);
            if (st == AP_OK) {
                st = parse_seq_alloc(ctx, argv[argi + 1], &in, &in_len, &diag);
            }
            if (st == AP_OK) {
                st = ap_forward(ctx, rule, in, in_len, out_buf, out_cap, &out_len);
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
            if (st != AP_OK) {
                fprintf(stderr, "alteruphono forward: %s\n",
                        diag.message[0] ? diag.message : ap_status_string(st));
                exit_code = 1;
            } else if (json) {
                char *in_rendered = NULL;
                ap_render_sequence(ctx, in, in_len, &in_rendered);
                fputs("{\"rule\":", stdout);
                print_json_str(argv[argi]);
                fputs(",\"input\":", stdout);
                print_json_str(in_rendered);
                fputs(",\"output\":", stdout);
                print_json_str(rendered);
                fputs("}\n", stdout);
                ap_free(in_rendered);
            } else {
                printf("%s\n", rendered);
            }
            ap_free(rendered);
            free(in);
            free(out_buf);
            ap_rule_free(rule);
        }
    } else if (strcmp(cmd, "backward") == 0) {
        if (argi + 1 >= argc) {
            fprintf(stderr, "alteruphono backward: expected <rule> <sequence>\n");
            exit_code = 2;
        } else {
            ap_rule *rule = NULL;
            ap_seg *in = NULL;
            size_t in_len = 0, i;
            ap_candidates *cands = NULL;
            ap_status st = ap_rule_parse(ctx, argv[argi], &rule, &diag);
            if (st == AP_OK) {
                st = parse_seq_alloc(ctx, argv[argi + 1], &in, &in_len, &diag);
            }
            if (st == AP_OK) {
                st = ap_backward(ctx, rule, in, in_len, &cands);
            }
            if (st != AP_OK) {
                fprintf(stderr, "alteruphono backward: %s\n",
                        diag.message[0] ? diag.message : ap_status_string(st));
                exit_code = 1;
            } else if (json) {
                char *in_rendered = NULL;
                ap_render_sequence(ctx, in, in_len, &in_rendered);
                fputs("{\"rule\":", stdout);
                print_json_str(argv[argi]);
                fputs(",\"input\":", stdout);
                print_json_str(in_rendered);
                fputs(",\"outputs\":[", stdout);
                for (i = 0; i < ap_candidates_count(cands); i++) {
                    const ap_seg *s = NULL;
                    size_t sl = 0;
                    char *r = NULL;
                    if (i > 0) {
                        putchar(',');
                    }
                    ap_candidates_get(cands, i, &s, &sl);
                    ap_render_sequence(ctx, s, sl, &r);
                    print_json_str(r);
                    ap_free(r);
                }
                fputs("]}\n", stdout);
                ap_free(in_rendered);
            } else {
                for (i = 0; i < ap_candidates_count(cands); i++) {
                    const ap_seg *s = NULL;
                    size_t sl = 0;
                    char *r = NULL;
                    ap_candidates_get(cands, i, &s, &sl);
                    ap_render_sequence(ctx, s, sl, &r);
                    printf("%s\n", r);
                    ap_free(r);
                }
            }
            ap_candidates_free(cands);
            free(in);
            ap_rule_free(rule);
        }
    } else if (strcmp(cmd, "derive") == 0 || strcmp(cmd, "apply-file") == 0) {
        if (argi + 1 >= argc) {
            fprintf(stderr, "alteruphono %s: expected <rules-file> <form>\n", cmd);
            exit_code = 2;
        } else {
            ap_cascade *cas = NULL;
            ap_seg *in = NULL;
            size_t in_len = 0, i;
            ap_derivation *der = NULL;
            ap_status st = load_cascade_file(ctx, argv[argi], &cas, &diag);
            if (st == AP_OK) {
                st = parse_seq_alloc(ctx, argv[argi + 1], &in, &in_len, &diag);
            }
            if (st == AP_OK) {
                st = ap_cascade_derive(ctx, cas, in, in_len, &der);
            }
            if (st != AP_OK) {
                fprintf(stderr, "alteruphono %s: %s\n", cmd,
                        diag.message[0] ? diag.message : ap_status_string(st));
                exit_code = 1;
            } else {
                size_t nst = ap_derivation_stage_count(der);
                const ap_seg *last = NULL;
                size_t last_len = 0;
                char *last_str = NULL;
                ap_derivation_stage(der, nst - 1, &last, &last_len);
                ap_render_sequence(ctx, last, last_len, &last_str);
                if (strcmp(cmd, "apply-file") == 0) {
                    if (json) {
                        fputs("{\"output\":", stdout);
                        print_json_str(last_str);
                        fputs("}\n", stdout);
                    } else {
                        printf("%s\n", last_str);
                    }
                } else if (json) {
                    fputs("{\"output\":", stdout);
                    print_json_str(last_str);
                    fputs(",\"stages\":[", stdout);
                    for (i = 0; i < nst; i++) {
                        const ap_seg *sf = NULL;
                        size_t sl = 0;
                        char *sr = NULL;
                        if (i > 0) {
                            putchar(',');
                        }
                        ap_derivation_stage(der, i, &sf, &sl);
                        ap_render_sequence(ctx, sf, sl, &sr);
                        print_json_str(sr);
                        ap_free(sr);
                    }
                    fputs("]}\n", stdout);
                } else {
                    for (i = 0; i < nst; i++) {
                        const ap_seg *sf = NULL;
                        size_t sl = 0;
                        char *sr = NULL;
                        const char *rule = "", *id = "";
                        ap_derivation_stage(der, i, &sf, &sl);
                        ap_render_sequence(ctx, sf, sl, &sr);
                        if (i == 0) {
                            printf("0\t%s\n", sr);
                        } else {
                            int ch = 0;
                            ap_cascade_law(cas, i - 1, &rule, &id, NULL, NULL, NULL);
                            ap_derivation_changed(der, i - 1, &ch);
                            printf("%zu\t%s\t%s\t%s\n", i, ch ? "*" : " ", id[0] ? id : rule, sr);
                        }
                        ap_free(sr);
                    }
                }
                ap_free(last_str);
            }
            ap_derivation_free(der);
            free(in);
            ap_cascade_free(cas);
        }
    } else if (strcmp(cmd, "antecedents") == 0) {
        size_t limit = 64, max_latents = 0;
        while (argi + 1 < argc && (strcmp(argv[argi], "--limit") == 0 || strcmp(argv[argi], "--latents") == 0)) {
            if (strcmp(argv[argi], "--limit") == 0) {
                limit = (size_t)strtoull(argv[argi + 1], NULL, 10);
                if (limit == 0) {
                    limit = 1;
                }
            } else {
                max_latents = (size_t)strtoull(argv[argi + 1], NULL, 10);
            }
            argi += 2;
        }
        if (argi + 1 >= argc) {
            fprintf(stderr, "alteruphono antecedents: expected <rules-file> <form>\n");
            exit_code = 2;
        } else {
            ap_cascade *cas = NULL;
            ap_seg *in = NULL;
            size_t in_len = 0, i;
            ap_candidates *cands = NULL;
            int complete = 0;
            ap_status st = load_cascade_file(ctx, argv[argi], &cas, &diag);
            if (st == AP_OK) {
                st = parse_seq_alloc(ctx, argv[argi + 1], &in, &in_len, &diag);
            }
            if (st == AP_OK) {
                if (max_latents > 0) {
                    st = ap_cascade_antecedents_latent(ctx, cas, in, in_len, NULL, 0, max_latents, limit, &cands, &complete);
                } else {
                    st = ap_cascade_antecedents(ctx, cas, in, in_len, limit, &cands, &complete);
                }
            }
            if (st != AP_OK) {
                fprintf(stderr, "alteruphono antecedents: %s\n",
                        diag.message[0] ? diag.message : ap_status_string(st));
                exit_code = 1;
            } else if (json) {
                printf("{\"complete\":%s,\"antecedents\":[", complete ? "true" : "false");
                for (i = 0; i < ap_candidates_count(cands); i++) {
                    const ap_seg *s = NULL;
                    size_t sl = 0;
                    char *r = NULL;
                    if (i > 0) {
                        putchar(',');
                    }
                    ap_candidates_get(cands, i, &s, &sl);
                    ap_render_sequence(ctx, s, sl, &r);
                    print_json_str(r);
                    ap_free(r);
                }
                fputs("]}\n", stdout);
            } else {
                for (i = 0; i < ap_candidates_count(cands); i++) {
                    const ap_seg *s = NULL;
                    size_t sl = 0;
                    char *r = NULL;
                    ap_candidates_get(cands, i, &s, &sl);
                    ap_render_sequence(ctx, s, sl, &r);
                    printf("%s\n", r);
                    ap_free(r);
                }
            }
            ap_candidates_free(cands);
            free(in);
            ap_cascade_free(cas);
        }
    } else if (strcmp(cmd, "check") == 0) {
        if (argi + 2 >= argc) {
            fprintf(stderr, "alteruphono check: expected <rules-file> <proto> <attested>\n");
            exit_code = 2;
        } else {
            ap_cascade *cas = NULL;
            ap_seg *p = NULL, *a = NULL;
            size_t plen = 0, alen = 0, i;
            ap_check *ch = NULL;
            ap_status st = load_cascade_file(ctx, argv[argi], &cas, &diag);
            if (st == AP_OK) {
                st = parse_seq_alloc(ctx, argv[argi + 1], &p, &plen, &diag);
            }
            if (st == AP_OK) {
                st = parse_seq_alloc(ctx, argv[argi + 2], &a, &alen, &diag);
            }
            if (st == AP_OK) {
                st = ap_cascade_check(ctx, cas, p, plen, a, alen, 1.0, &ch);
            }
            if (st != AP_OK) {
                fprintf(stderr, "alteruphono check: %s\n",
                        diag.message[0] ? diag.message : ap_status_string(st));
                exit_code = 1;
            } else {
                const ap_derivation *der = ap_check_derivation(ch);
                const ap_seg *df = NULL;
                size_t dlen = 0, nres = ap_check_residue_count(ch);
                char *dstr = NULL;
                ap_derivation_stage(der, ap_derivation_stage_count(der) - 1, &df, &dlen);
                ap_render_sequence(ctx, df, dlen, &dstr);
                if (json) {
                    printf("{\"regular\":%s,\"derived\":", nres == 0 ? "true" : "false");
                    print_json_str(dstr);
                    printf(",\"residue_count\":%zu}\n", nres);
                } else {
                    printf("regular: %s\nderived: %s\nresidue: %zu\n",
                           nres == 0 ? "yes" : "no", dstr, nres);
                    for (i = 0; i < nres; i++) {
                        ap_residue res;
                        const char *dg = "-", *ag = "-";
                        ap_check_residue(ch, i, &res);
                        if (res.derived != AP_SEG_GAP) {
                            ap_seg_grapheme(ctx, res.derived, &dg);
                        }
                        if (res.attested != AP_SEG_GAP) {
                            ap_seg_grapheme(ctx, res.attested, &ag);
                        }
                        printf("  pos %zu: %s vs %s\n", res.position, dg, ag);
                    }
                }
                ap_free(dstr);
            }
            ap_check_free(ch);
            free(p);
            free(a);
            ap_cascade_free(cas);
        }
    } else if (strcmp(cmd, "diagnose") == 0) {
        if (argi >= argc) {
            fprintf(stderr, "alteruphono diagnose: expected <rule> [--model <pack>]\n");
            exit_code = 2;
        } else {
            const char *rule_s = argv[argi];
            const char *model_path = NULL;
            ap_model *mod = NULL;
            ap_rule_diagnosis rd;
            ap_status st = AP_OK;
            int k;
            for (k = argi + 1; k < argc; k++) {
                if (strcmp(argv[k], "--model") == 0 && k + 1 < argc) {
                    model_path = argv[++k];
                }
            }
            if (model_path != NULL) {
                FILE *mf = fopen(model_path, "rb");
                if (mf == NULL) {
                    fprintf(stderr, "alteruphono diagnose: cannot open model %s\n", model_path);
                    st = AP_ERR_INVALID_ARGUMENT;
                } else {
                    char *buf = NULL;
                    long sz;
                    fseek(mf, 0, SEEK_END);
                    sz = ftell(mf);
                    fseek(mf, 0, SEEK_SET);
                    if (sz > 0) {
                        buf = (char *)malloc((size_t)sz + 1);
                        if (buf != NULL && fread(buf, 1, (size_t)sz, mf) == (size_t)sz) {
                            buf[sz] = '\0';
                            st = ap_model_load(ctx, buf, (size_t)sz, &mod, &diag);
                        } else {
                            st = AP_ERR_OOM;
                        }
                        free(buf);
                    }
                    fclose(mf);
                }
            }
            if (st == AP_OK) {
                st = ap_diagnose_rule(ctx, rule_s, mod, &rd);
            }
            if (st != AP_OK) {
                fprintf(stderr, "alteruphono diagnose: %s\n",
                        diag.message[0] ? diag.message : ap_status_string(st));
                exit_code = 1;
            } else if (json) {
                printf("{\"valid\":%s,\"source_seg\":", rd.valid ? "true" : "false");
                print_json_str(rd.source_seg);
                printf(",\"target_seg\":");
                print_json_str(rd.target_seg);
                printf(",\"feature_delta\":%zu,\"merkmal_distance\":", rd.feature_delta);
                if (rd.merkmal_distance >= 0.0) printf("%.4f", rd.merkmal_distance);
                else fputs("null", stdout);
                printf(",\"direction\":%d,\"likely_telescoped\":%s,"
                       "\"naturalness_prob\":%.4f,\"uncertainty\":%.4f,"
                       "\"has_empirical\":%s,\"empirical_eta\":%.4f,"
                       "\"suggested_intermediate\":",
                       rd.direction, rd.likely_telescoped ? "true" : "false",
                       rd.naturalness_prob, rd.uncertainty,
                       rd.has_empirical ? "true" : "false", rd.empirical_eta);
                print_json_str(rd.suggested_intermediate);
                printf(",\"summary\":");
                print_json_str(rd.summary);
                fputs("}\n", stdout);
            } else {
                printf("%s\n", rd.summary);
                if (rd.suggested_intermediate[0] != '\0') {
                    printf("  suggested intermediate: %s\n", rd.suggested_intermediate);
                }
            }
            ap_model_free(mod);
        }
    } else {
        fprintf(stderr, "alteruphono: unknown command %s\n", cmd);
        print_usage(stderr);
        exit_code = 2;
    }

    ap_context_free(ctx);
    mk_registry_free(reg);
    return exit_code;
}
