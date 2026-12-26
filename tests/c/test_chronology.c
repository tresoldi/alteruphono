/* Unit tests for C cascade audit and relative chronology (src/chronology.c). */

#include "alteruphono.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void add_reflex(ap_context *ctx, ap_reflex_table *t, const char *id,
                       const char *proto, const char *att)
{
    ap_seg p[64], a[64];
    size_t pn = 0, an = 0;
    assert(ap_parse_sequence(ctx, proto, p, 64, &pn, NULL) == AP_OK);
    assert(ap_parse_sequence(ctx, att, a, 64, &an, NULL) == AP_OK);
    assert(ap_reflex_table_add(t, id, p, pn, a, an) == AP_OK);
}

int main(void)
{
    mk_registry *reg = NULL;
    const mk_system *sys = NULL;
    ap_context *ctx = NULL;
    ap_cascade *cas = NULL;
    ap_reflex_table *tbl = NULL;
    ap_audit *audit = NULL;
    ap_chronology *chron = NULL;
    ap_precedence p;
    const size_t *best_order = NULL;
    size_t n_order = 0;
    const char *const *ids = NULL;
    size_t n_ids = 0;
    const char *sid = NULL;
    int is_reg = 0;
    size_t n_res = 0;

    assert(mk_registry_new_builtin(&reg) == MK_OK);
    assert(mk_registry_get_system(reg, "descriptive", &sys) == MK_OK);
    assert(ap_context_new(sys, NULL, &ctx, NULL) == AP_OK);

    /* Deliberately inverted order: lenition (t > d / V _ V) before palatalization (k > t / _ i),
     * while the reflexes require palatalization BEFORE lenition (feeding: a k i -> a t i -> a d i). */
    assert(ap_cascade_new("test", &cas) == AP_OK);
    assert(ap_cascade_add(cas, ctx, "t > d / V _ V", "len", "test", "", "", NULL) == AP_OK);
    assert(ap_cascade_add(cas, ctx, "k > t / _ i", "pal", "test", "", "", NULL) == AP_OK);
    assert(ap_cascade_add(cas, ctx, "p > f / # _", "idle", "test", "", "", NULL) == AP_OK);

    assert(ap_reflex_table_new(&tbl) == AP_OK);
    add_reflex(ctx, tbl, "s1", "a k i", "a d i");
    add_reflex(ctx, tbl, "s2", "a t a", "a d a");
    add_reflex(ctx, tbl, "s3", "o k i", "o d i");

    /* Audit under given (wrong) order: only s2 is regular, idle law applied 0 times */
    assert(ap_cascade_audit(ctx, cas, tbl, 1.0, &audit) == AP_OK);
    assert(ap_audit_total(audit) == 3);
    assert(ap_audit_regular_count(audit) == 1);
    assert(ap_audit_irregular_count(audit) == 2);
    assert(ap_audit_law_applied(audit, 0) == 1); /* len applied to s2 */
    assert(ap_audit_law_applied(audit, 1) == 2); /* pal applied to s1, s3 */
    assert(ap_audit_law_applied(audit, 2) == 0); /* idle */
    assert(ap_audit_entry(audit, 1, &sid, &is_reg, &n_res) == AP_OK);
    assert(strcmp(sid, "s2") == 0 && is_reg == 1 && n_res == 0);
    ap_audit_free(audit);

    /* Chronology: exhaustive over 3! = 6 orders; pal (1) must precede len (0) by margin 2 (feeding) */
    assert(ap_chronology_infer(ctx, cas, tbl, NULL, &chron) == AP_OK);
    assert(ap_chronology_total(chron) == 3);
    assert(ap_chronology_given_score(chron) == 1);
    assert(ap_chronology_best_score(chron) == 3);
    assert(ap_chronology_exhaustive(chron) == 1);
    assert(ap_chronology_orders_evaluated(chron) == 6);
    assert(ap_chronology_optimal_orders(chron) == 3); /* idle law can sit anywhere */
    assert(ap_chronology_best_order(chron, &best_order, &n_order) == AP_OK);
    assert(n_order == 3);
    assert(ap_chronology_precedence_count(chron) == 3);

    /* Pair (0, 1): established pal(1) before len(0), contradicts given order, feeding=2 */
    assert(ap_chronology_precedence(chron, 0, &p) == AP_OK);
    assert(p.established == 1);
    assert(p.earlier == 1 && p.later == 0);
    assert(p.margin == 2);
    assert(p.in_given_order == 0);
    assert(p.interactions[0] == 2); /* feeding */
    assert(ap_chronology_precedence_sets(chron, 0, 0, &ids, &n_ids) == AP_OK);
    assert(n_ids == 2);
    assert(strcmp(ids[0], "s1") == 0 && strcmp(ids[1], "s3") == 0);

    /* Pairs involving idle law (2) are undetermined */
    assert(ap_chronology_precedence(chron, 1, &p) == AP_OK && p.established == 0);
    assert(ap_chronology_precedence(chron, 2, &p) == AP_OK && p.established == 0);

    ap_chronology_free(chron);
    ap_reflex_table_free(tbl);
    ap_cascade_free(cas);
    ap_context_free(ctx);
    mk_registry_free(reg);
    printf("test_chronology: OK\n");
    return 0;
}
