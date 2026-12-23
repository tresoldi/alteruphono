/* Derivations (include/alteruphono.h, "derivations"): cascades, step traces,
 * verified antecedents and the residue check. The laws are illustrative. */

#include "helpers.h"

/* a form from text (no boundaries needed); returns its length */
static size_t form(ap_context *ctx, const char *text, ap_seg *buf, size_t cap)
{
    size_t n = 0;
    if (ap_parse_sequence(ctx, text, buf, cap, &n, NULL) != AP_OK) {
        return (size_t)-1;
    }
    return n;
}

/* a form as text, graphemes joined by spaces, into buf */
static const char *text(ap_context *ctx, const ap_seg *f, size_t n, char *buf, size_t cap)
{
    size_t i, used = 0;
    buf[0] = '\0';
    for (i = 0; i < n; i++) {
        const char *g = NULL;
        ap_seg_grapheme(ctx, f[i], &g);
        used += (size_t)snprintf(buf + used, cap - used, "%s%s", i ? " " : "", g);
    }
    return buf;
}

static ap_cascade *toy(ap_context *ctx, int degemination_first)
{
    ap_cascade *c = NULL;
    CHECK(ap_cascade_new("toy", &c) == AP_OK);
    if (degemination_first) {
        CHECK(ap_cascade_add(c, ctx, "p p > p", "degemination", NULL, NULL, NULL, NULL) == AP_OK);
        CHECK(ap_cascade_add(c, ctx, "p > b / V _ V", "voicing", "Handbook", "12", "", NULL) == AP_OK);
    } else {
        CHECK(ap_cascade_add(c, ctx, "p > b / V _ V", "voicing", "Handbook", "12", "", NULL) == AP_OK);
        CHECK(ap_cascade_add(c, ctx, "p p > p", "degemination", NULL, NULL, NULL, NULL) == AP_OK);
    }
    CHECK(ap_cascade_add(c, ctx, "u > o / _ #", "final-u", NULL, NULL, NULL, NULL) == AP_OK);
    return c;
}

int main(void)
{
    ap_context *ctx = test_context();
    ap_cascade *c = toy(ctx, 0), *c2 = toy(ctx, 1), *empty = NULL;
    ap_derivation *d = NULL;
    ap_candidates *cands = NULL;
    ap_check *ch = NULL;
    ap_seg in[64], at[64];
    size_t n, m, i;
    const ap_seg *f;
    size_t fl;
    char buf[256];
    int changed = -1, complete = -1;
    const char *rule, *id, *source, *locus, *note;
    ap_diagnosis diag;

    /* the cascade and its provenance */
    CHECK(ap_cascade_count(c) == 3);
    CHECK(strcmp(ap_cascade_name(c), "toy") == 0);
    CHECK(ap_cascade_law(c, 0, &rule, &id, &source, &locus, &note) == AP_OK);
    CHECK(strcmp(rule, "p > b / V _ V") == 0 && strcmp(id, "voicing") == 0);
    CHECK(strcmp(source, "Handbook") == 0 && strcmp(locus, "12") == 0 && note[0] == '\0');
    CHECK(ap_cascade_law(c, 2, NULL, &id, &source, NULL, NULL) == AP_OK && source[0] == '\0');
    CHECK(ap_cascade_law(c, 3, &rule, NULL, NULL, NULL, NULL) == AP_ERR_INVALID_ARGUMENT);
    memset(&diag, 0, sizeof(diag));
    CHECK(ap_cascade_add(c, ctx, "p b", NULL, NULL, NULL, NULL, &diag) == AP_ERR_PARSE);
    CHECK(diag.status == AP_ERR_PARSE && ap_cascade_count(c) == 3);
    CHECK(ap_cascade_add(NULL, ctx, "p > b", NULL, NULL, NULL, NULL, NULL) == AP_ERR_INVALID_ARGUMENT);
    CHECK(ap_cascade_new(NULL, &empty) == AP_OK && strcmp(ap_cascade_name(empty), "") == 0);

    /* derive: stages and the laws that changed the form */
    n = form(ctx, "l u p u", in, 64);
    CHECK(ap_cascade_derive(ctx, c, in, n, &d) == AP_OK);
    CHECK(ap_derivation_stage_count(d) == 4);
    CHECK(ap_derivation_stage(d, 0, &f, &fl) == AP_OK && strcmp(text(ctx, f, fl, buf, sizeof buf), "l u p u") == 0);
    CHECK(ap_derivation_stage(d, 3, &f, &fl) == AP_OK && strcmp(text(ctx, f, fl, buf, sizeof buf), "l u b o") == 0);
    CHECK(ap_derivation_changed(d, 0, &changed) == AP_OK && changed == 1);
    CHECK(ap_derivation_changed(d, 1, &changed) == AP_OK && changed == 0);
    CHECK(ap_derivation_changed(d, 3, &changed) == AP_ERR_INVALID_ARGUMENT);
    CHECK(ap_derivation_stage(d, 4, &f, &fl) == AP_ERR_INVALID_ARGUMENT);
    ap_derivation_free(d);

    /* boundaries in the input are dropped: the same derivation */
    n = form(ctx, "# l u p u #", in, 64);
    CHECK(ap_cascade_derive(ctx, c, in, n, &d) == AP_OK);
    CHECK(ap_derivation_stage(d, 0, &f, &fl) == AP_OK && fl == 4);
    ap_derivation_free(d);

    /* the order is the chronology: degemination first feeds voicing */
    n = form(ctx, "k u p p a", in, 64);
    CHECK(ap_cascade_derive(ctx, c, in, n, &d) == AP_OK);
    ap_derivation_stage(d, 3, &f, &fl);
    CHECK(strcmp(text(ctx, f, fl, buf, sizeof buf), "k u p a") == 0);
    ap_derivation_free(d);
    CHECK(ap_cascade_derive(ctx, c2, in, n, &d) == AP_OK);
    ap_derivation_stage(d, 3, &f, &fl);
    CHECK(strcmp(text(ctx, f, fl, buf, sizeof buf), "k u b a") == 0);
    ap_derivation_free(d);

    /* an empty form is refused; an empty cascade is the identity */
    n = form(ctx, "# #", in, 64);
    CHECK(ap_cascade_derive(ctx, c, in, n, &d) == AP_ERR_INVALID_ARGUMENT && d == NULL);
    n = form(ctx, "a", in, 64);
    CHECK(ap_cascade_derive(ctx, empty, in, n, &d) == AP_OK && ap_derivation_stage_count(d) == 1);
    ap_derivation_free(d);

    /* antecedents: every one derives the reflex; unverified proposals dropped */
    n = form(ctx, "l u b o", in, 64);
    CHECK(ap_cascade_antecedents(ctx, c, in, n, 1000, &cands, &complete) == AP_OK && complete == 1);
    CHECK(ap_candidates_count(cands) == 4);
    for (i = 0; i < ap_candidates_count(cands); i++) {
        ap_candidates_get(cands, i, &f, &fl);
        CHECK(ap_cascade_derive(ctx, c, f, fl, &d) == AP_OK);
        {
            const ap_seg *o;
            size_t ol;
            char b2[256];
            ap_derivation_stage(d, 3, &o, &ol);
            CHECK(strcmp(text(ctx, o, ol, b2, sizeof b2), "l u b o") == 0);
        }
        ap_derivation_free(d);
    }
    ap_candidates_get(cands, 0, &f, &fl);
    CHECK(strcmp(text(ctx, f, fl, buf, sizeof buf), "l u b o") == 0); /* sorted by code point */
    ap_candidates_free(cands);
    {
        ap_cascade *v = NULL;
        CHECK(ap_cascade_new("v", &v) == AP_OK);
        CHECK(ap_cascade_add(v, ctx, "p > b / V _ V", NULL, NULL, NULL, NULL, NULL) == AP_OK);
        n = form(ctx, "a p a", in, 64);
        CHECK(ap_cascade_antecedents(ctx, v, in, n, 1000, &cands, &complete) == AP_OK);
        CHECK(ap_candidates_count(cands) == 0); /* voicing turns *apa into aba */
        ap_candidates_free(cands);
        ap_cascade_free(v);
    }
    {
        ap_cascade *t = NULL;
        CHECK(ap_cascade_new("t", &t) == AP_OK);
        CHECK(ap_cascade_add(t, ctx, "t t > t", NULL, NULL, NULL, NULL, NULL) == AP_OK);
        n = form(ctx, "t a t a t a t a", in, 64);
        CHECK(ap_cascade_antecedents(ctx, t, in, n, 2, &cands, &complete) == AP_OK && complete == 0);
        CHECK(ap_candidates_count(cands) <= 2);
        ap_candidates_free(cands);
        CHECK(ap_cascade_antecedents(ctx, t, in, n, 0, &cands, &complete) == AP_ERR_INVALID_ARGUMENT);
        ap_cascade_free(t);
    }

    /* check: regular, and residue aligned by merkmal's distance */
    n = form(ctx, "l u p u", in, 64);
    m = form(ctx, "l u b o", at, 64);
    CHECK(ap_cascade_check(ctx, c, in, n, at, m, 0.55, &ch) == AP_OK && ap_check_residue_count(ch) == 0);
    CHECK(ap_derivation_stage_count(ap_check_derivation(ch)) == 4);
    ap_check_free(ch);
    n = form(ctx, "k u p p a", in, 64);
    m = form(ctx, "k o p a", at, 64);
    CHECK(ap_cascade_check(ctx, c, in, n, at, m, 0.55, &ch) == AP_OK && ap_check_residue_count(ch) == 1);
    {
        ap_residue r;
        const char *g1, *g2, *gl, *gr;
        CHECK(ap_check_residue(ch, 0, &r) == AP_OK);
        ap_seg_grapheme(ctx, r.derived, &g1);
        ap_seg_grapheme(ctx, r.attested, &g2);
        ap_seg_grapheme(ctx, r.left, &gl);
        ap_seg_grapheme(ctx, r.right, &gr);
        CHECK(r.position == 1 && strcmp(g1, "u") == 0 && strcmp(g2, "o") == 0);
        CHECK(strcmp(gl, "k") == 0 && strcmp(gr, "p") == 0);
        CHECK(ap_check_residue(ch, 1, &r) == AP_ERR_INVALID_ARGUMENT);
    }
    ap_check_free(ch);
    n = form(ctx, "l u p u", in, 64);
    m = form(ctx, "l u b o s", at, 64);
    CHECK(ap_cascade_check(ctx, c, in, n, at, m, 0.55, &ch) == AP_OK && ap_check_residue_count(ch) == 1);
    {
        ap_residue r;
        CHECK(ap_check_residue(ch, 0, &r) == AP_OK);
        CHECK(r.derived == AP_SEG_GAP && r.position == 4 && r.right == AP_SEG_BOUNDARY);
    }
    ap_check_free(ch);

    /* a clone has its own distance cache: the base's cache is filled above,
     * the clone's check grows its own, and both are then freed */
    {
        ap_context *copy = NULL;
        ap_check *cc = NULL;
        size_t k;
        CHECK(ap_context_clone(ctx, &copy) == AP_OK);
        for (k = 0; k < 40 && copy != NULL; k++) {
            static const char *const words[] = {"k u p p a", "l u b o s", "p a t a k", "m i r o n"};
            static const char *const att[] = {"k o p a", "l u p u", "b a d a ɡ", "n e l u m"};
            size_t a = form(copy, words[k % 4], in, 64);
            size_t b = form(copy, att[(k / 4) % 4], at, 64);
            CHECK(ap_cascade_check(copy, c, in, a, at, b, 0.55, &cc) == AP_OK);
            ap_check_free(cc);
            cc = NULL;
        }
        ap_context_free(copy);
        n = form(ctx, "k u p p a", in, 64);
        m = form(ctx, "k o p a", at, 64);
        CHECK(ap_cascade_check(ctx, c, in, n, at, m, 0.55, &cc) == AP_OK && ap_check_residue_count(cc) == 1);
        ap_check_free(cc);
    }
    CHECK(ap_cascade_check(ctx, c, in, n, at, m, 0.0, &ch) == AP_ERR_INVALID_ARGUMENT);

    /* the longest onset is the language's: Quechua up.ja, not u.pja */
    {
        ap_cascade *q = NULL;
        ap_rule *r = NULL;
        CHECK(ap_cascade_new("quechua", &q) == AP_OK);
        CHECK(ap_cascade_add(q, ctx, "p > x / _.coda", NULL, NULL, NULL, NULL, NULL) == AP_OK);
        n = form(ctx, "u p j a", in, 64);
        CHECK(ap_cascade_derive(ctx, q, in, n, &d) == AP_OK);
        ap_derivation_stage(d, 1, &f, &fl);
        CHECK(strcmp(text(ctx, f, fl, buf, sizeof buf), "u p j a") == 0);
        ap_derivation_free(d);
        CHECK(ap_cascade_set_max_onset(q, 1) == AP_OK);
        CHECK(ap_cascade_derive(ctx, q, in, n, &d) == AP_OK);
        ap_derivation_stage(d, 1, &f, &fl);
        CHECK(strcmp(text(ctx, f, fl, buf, sizeof buf), "u x j a") == 0);
        ap_derivation_free(d);
        /* and laws added later take it too */
        CHECK(ap_cascade_add(q, ctx, "k > u / _.coda", NULL, NULL, NULL, NULL, NULL) == AP_OK);
        n = form(ctx, "b a k n a", in, 64);
        CHECK(ap_cascade_derive(ctx, q, in, n, &d) == AP_OK);
        ap_derivation_stage(d, 2, &f, &fl);
        CHECK(strcmp(text(ctx, f, fl, buf, sizeof buf), "b a u n a") == 0);
        ap_derivation_free(d);
        CHECK(ap_cascade_set_max_onset(q, 0) == AP_ERR_INVALID_ARGUMENT);
        CHECK(ap_cascade_set_max_onset(NULL, 1) == AP_ERR_INVALID_ARGUMENT);
        CHECK(ap_rule_parse(ctx, "p > x / _.coda", &r, NULL) == AP_OK);
        CHECK(ap_rule_set_max_onset(r, 2) == AP_OK);
        CHECK(ap_rule_set_max_onset(r, 0) == AP_ERR_INVALID_ARGUMENT);
        CHECK(ap_rule_set_max_onset(NULL, 1) == AP_ERR_INVALID_ARGUMENT);
        ap_rule_free(r);
        ap_cascade_free(q);
    }

    /* N3: tag-conditioned laws, the morpheme boundary, stress and tone */
    {
        ap_cascade *q = NULL;
        const char *sg[] = {"sg"}, *verb[] = {"verb"}, *both[] = {"sg", "verb"};
        const char *const *only = NULL, *const *unless = NULL;
        size_t no = 9, nu = 9;
        CHECK(ap_cascade_new("tags", &q) == AP_OK);
        CHECK(ap_cascade_add(q, ctx, "a > e", "fronting", NULL, NULL, NULL, NULL) == AP_OK);
        CHECK(ap_cascade_set_law_tags(q, 0, sg, 1, verb, 1) == AP_OK);
        CHECK(ap_cascade_law_tags(q, 0, &only, &no, &unless, &nu) == AP_OK);
        CHECK(no == 1 && nu == 1 && strcmp(only[0], "sg") == 0 && strcmp(unless[0], "verb") == 0);
        n = form(ctx, "p a", in, 64);
        CHECK(ap_cascade_derive_tagged(ctx, q, in, n, sg, 1, &d) == AP_OK);
        ap_derivation_stage(d, 1, &f, &fl);
        CHECK(strcmp(text(ctx, f, fl, buf, sizeof buf), "p e") == 0);
        ap_derivation_free(d);
        CHECK(ap_cascade_derive_tagged(ctx, q, in, n, both, 2, &d) == AP_OK);
        ap_derivation_stage(d, 1, &f, &fl);
        CHECK(strcmp(text(ctx, f, fl, buf, sizeof buf), "p a") == 0);
        ap_derivation_free(d);
        CHECK(ap_cascade_derive(ctx, q, in, n, &d) == AP_OK); /* untagged: no "sg" */
        ap_derivation_stage(d, 1, &f, &fl);
        CHECK(strcmp(text(ctx, f, fl, buf, sizeof buf), "p a") == 0);
        ap_derivation_free(d);
        m = form(ctx, "p e", at, 64);
        CHECK(ap_cascade_antecedents_tagged(ctx, q, at, m, sg, 1, 100, &cands, &complete) == AP_OK);
        CHECK(ap_candidates_count(cands) == 2 && complete == 1);
        ap_candidates_free(cands);
        CHECK(ap_cascade_antecedents_tagged(ctx, q, at, m, verb, 1, 100, &cands, &complete) == AP_OK);
        CHECK(ap_candidates_count(cands) == 1);
        ap_candidates_free(cands);
        CHECK(ap_cascade_check_tagged(ctx, q, in, n, at, m, sg, 1, 1.0, &ch) == AP_OK);
        CHECK(ap_check_residue_count(ch) == 0);
        ap_check_free(ch);
        CHECK(ap_cascade_set_law_tags(q, 0, NULL, 0, NULL, 0) == AP_OK); /* cleared */
        CHECK(ap_cascade_law_tags(q, 0, NULL, &no, NULL, &nu) == AP_OK && no == 0 && nu == 0);
        CHECK(ap_cascade_set_law_tags(q, 1, sg, 1, NULL, 0) == AP_ERR_INVALID_ARGUMENT);
        CHECK(ap_cascade_set_law_tags(q, 0, NULL, 1, NULL, 0) == AP_ERR_INVALID_ARGUMENT);
        CHECK(ap_cascade_derive_tagged(ctx, q, in, n, NULL, 1, &d) == AP_ERR_INVALID_ARGUMENT);
        ap_cascade_free(q);

        CHECK(ap_cascade_new("juncture", &q) == AP_OK);
        CHECK(ap_cascade_add(q, ctx, "t > d / V _ V", NULL, NULL, NULL, NULL, NULL) == AP_OK);
        CHECK(ap_cascade_add(q, ctx, "a > e / + _", NULL, NULL, NULL, NULL, NULL) == AP_OK);
        CHECK(ap_cascade_add(q, ctx, "V[-stress] > @1[+stress] / # C _", NULL, NULL, NULL, NULL, NULL) == AP_OK);
        CHECK(ap_cascade_add(q, ctx, "V[+stress] ʔ > @1[tone_35] :null:", NULL, NULL, NULL, NULL, NULL) == AP_OK);
        n = form(ctx, "k a t + a ʔ", in, 64);
        CHECK(ap_cascade_derive(ctx, q, in, n, &d) == AP_OK);
        ap_derivation_stage(d, 1, &f, &fl);
        CHECK(strcmp(text(ctx, f, fl, buf, sizeof buf), "k a d + a ʔ") == 0);
        ap_derivation_stage(d, 2, &f, &fl);
        CHECK(strcmp(text(ctx, f, fl, buf, sizeof buf), "k a d + e ʔ") == 0);
        ap_derivation_stage(d, 3, &f, &fl);
        CHECK(strcmp(text(ctx, f, fl, buf, sizeof buf), "k ˈa d + e ʔ") == 0);
        ap_derivation_free(d);
        n = form(ctx, "p ˈa ʔ", in, 64);
        CHECK(ap_cascade_derive(ctx, q, in, n, &d) == AP_OK);
        ap_derivation_stage(d, 4, &f, &fl);
        CHECK(strcmp(text(ctx, f, fl, buf, sizeof buf), "p ˈa˧˥") == 0);
        ap_derivation_free(d);
        ap_cascade_free(q);
    }

    ap_cascade_free(c);
    ap_cascade_free(c2);
    ap_cascade_free(empty);
    ap_cascade_free(NULL);
    ap_derivation_free(NULL);
    ap_check_free(NULL);
    ap_context_free(ctx);
    return test_finish("derivation");
}
