/* Law induction (include/alteruphono.h, "law induction from residue"): the
 * reflex table, the class pack, splits, candidates and their scores. The
 * laws are illustrative; tests/test_induction_parity.py checks the C search
 * against the Python reference on random tables. */

#include <stddef.h>

#include "helpers.h"

static size_t form(ap_context *ctx, const char *text, ap_seg *buf, size_t cap)
{
    size_t n = 0;
    if (ap_parse_sequence(ctx, text, buf, cap, &n, NULL) != AP_OK) {
        return (size_t)-1;
    }
    return n;
}

static void add(ap_context *ctx, ap_reflex_table *t, const char *id, const char *proto, const char *refl)
{
    ap_seg p[32], a[32];
    size_t pl = form(ctx, proto, p, 32), al = form(ctx, refl, a, 32);
    CHECK(ap_reflex_table_add(t, id, p, pl, a, al) == AP_OK);
}

static int has(const char *const *ids, size_t n, const char *id)
{
    size_t i;
    for (i = 0; i < n; i++) {
        if (strcmp(ids[i], id) == 0) {
            return 1;
        }
    }
    return 0;
}

int main(void)
{
    ap_context *ctx = test_context();
    ap_cascade *given = NULL, *empty = NULL;
    ap_reflex_table *t = NULL, *t2 = NULL;
    ap_class_pack *pack = NULL;
    ap_induction *ind = NULL, *again = NULL;
    ap_induce_options o;
    ap_induce_candidate c;
    const char *vowels[] = { "a", "e", "i", "o", "u" };
    const char *cons[] = { "p", "t", "k", "b", "l", "m", "n", "r", "s" };
    const char *held[] = { "s01", "s05", "s09", "s11" };
    const char *const *ids, *const *ids2;
    const char *d, *a, *sid, *left, *right;
    size_t n, n2, i;
    ap_seg buf[8];

    /* truth: p > b / V _ V, u > o / _ #; the given cascade lacks the first */
    CHECK(ap_cascade_new("West", &given) == AP_OK);
    CHECK(ap_cascade_add(given, ctx, "u > o / _ #", "final-u", NULL, NULL, NULL, NULL) == AP_OK);
    CHECK(ap_reflex_table_new(&t) == AP_OK);
    add(ctx, t, "s00", "l u p u", "l u b o");
    add(ctx, t, "s01", "a p a", "a b a");
    add(ctx, t, "s02", "k a p i", "k a b i");
    add(ctx, t, "s03", "t i p e", "t i b e");
    add(ctx, t, "s04", "p a t a", "p a t a");
    add(ctx, t, "s05", "s u p a", "s u b a");
    add(ctx, t, "s06", "m e p o", "m e b o");
    add(ctx, t, "s07", "p i k u", "p i k o");
    add(ctx, t, "s08", "n a p u", "n a b o");
    add(ctx, t, "s09", "r o p e", "r o b e");
    add(ctx, t, "s10", "p u l a", "p u l a");
    add(ctx, t, "s11", "k i p a", "k i b a");
    CHECK(ap_reflex_table_count(t) == 12);

    /* the table refuses a repeated id and an empty reflex */
    n = form(ctx, "a", buf, 8);
    CHECK(ap_reflex_table_add(t, "s00", buf, n, buf, n) == AP_ERR_INVALID_ARGUMENT);
    CHECK(ap_reflex_table_add(t, "x", buf, n, buf, 0) == AP_ERR_INVALID_ARGUMENT);
    CHECK(ap_reflex_table_add(t, "", buf, n, buf, n) == AP_ERR_INVALID_ARGUMENT);

    CHECK(ap_class_pack_new(100, &pack) == AP_OK);
    CHECK(ap_class_pack_add(pack, "V", vowels, 5) == AP_OK);
    CHECK(ap_class_pack_add(pack, "C", cons, 9) == AP_OK);
    CHECK(ap_class_pack_add(pack, "V", vowels, 5) == AP_ERR_INVALID_ARGUMENT);
    CHECK(ap_class_pack_add(pack, "EMPTY", NULL, 0) == AP_OK); /* ignored */

    /* explicit held-out sets */
    CHECK(ap_induce(ctx, given, t, held, 4, pack, NULL, &ind) == AP_OK);
    CHECK(ap_induction_sets(ind, AP_INDUCE_TRAIN_SETS, &ids, &n) == AP_OK && n == 8);
    CHECK(ap_induction_sets(ind, AP_INDUCE_HELD_OUT_SETS, &ids2, &n2) == AP_OK && n2 == 4);
    CHECK(strcmp(ids2[0], "s01") == 0 && strcmp(ids2[3], "s11") == 0);
    for (i = 0; i < n; i++) {
        CHECK(!has(ids2, n2, ids[i]));
    }
    CHECK(ap_induction_regular(ind, 0) == 3 && ap_induction_regular(ind, 1) == 0);
    CHECK(ap_induction_examined(ind) > 0);
    CHECK(ap_induction_candidate_count(ind) >= 1);
    CHECK(ap_induction_candidate(ind, 0, &c) == AP_OK);
    CHECK(strcmp(c.derived, "p") == 0 && strcmp(c.attested, "b") == 0);
    CHECK(strcmp(c.left, "V") == 0);
    CHECK(c.train.broken == 0 && c.train.residue_created == 0 && c.train.gained == 5);
    CHECK(c.has_held_out && c.held_out.gained == 4 && c.held_out.broken == 0);
    CHECK(c.tied > 1); /* "V _" and "V _ V" cannot be told apart here */
    CHECK(ap_induction_candidate_sets(ind, 0, AP_INDUCE_SUPPORT, &ids, &n) == AP_OK && n == 5);
    CHECK(ap_induction_candidate_sets(ind, 0, AP_INDUCE_HELD_OUT_GAINED, &ids, &n) == AP_OK && n == 4);
    CHECK(ap_induction_occurrence_count(ind, c.pattern) == 5);
    CHECK(ap_induction_occurrence(ind, c.pattern, 0, &sid, &left, &right) == AP_OK);
    CHECK(strcmp(sid, "s00") == 0 && strcmp(left, "u") == 0 && strcmp(right, "o") == 0); /* after u > o */
    for (i = 0; i < ap_induction_candidate_count(ind); i++) {
        CHECK(ap_induction_candidate(ind, i, &c) == AP_OK);
        CHECK(strcmp(c.rule, "p > b") != 0); /* breaks initial p (pata, pula) */
    }
    CHECK(ap_induction_candidate(ind, 999, &c) == AP_ERR_INVALID_ARGUMENT);
    CHECK(ap_induction_candidate_sets(ind, 0, AP_INDUCE_TRAIN_SETS, &ids, &n) == AP_ERR_INVALID_ARGUMENT);
    ap_induction_free(ind);
    ind = NULL;

    /* the seeded split is reproducible, and a fraction of 0 holds out nothing */
    ap_induce_options_init(&o);
    CHECK(o.min_support == 2 && o.top == 3);
    o.seed = 7;
    CHECK(ap_induce(ctx, given, t, NULL, 0, pack, &o, &ind) == AP_OK);
    CHECK(ap_induce(ctx, given, t, NULL, 0, pack, &o, &again) == AP_OK);
    CHECK(ap_induction_sets(ind, AP_INDUCE_HELD_OUT_SETS, &ids, &n) == AP_OK);
    CHECK(ap_induction_sets(again, AP_INDUCE_HELD_OUT_SETS, &ids2, &n2) == AP_OK);
    CHECK(n == 4 && n2 == 4); /* round(0.3 * 12) */
    for (i = 0; i < n; i++) {
        CHECK(strcmp(ids[i], ids2[i]) == 0);
    }
    ap_induction_free(ind);
    ap_induction_free(again);
    ind = again = NULL;
    o.held_out_fraction = 0.0;
    CHECK(ap_induce(ctx, given, t, NULL, 0, pack, &o, &ind) == AP_OK);
    CHECK(ap_induction_candidate(ind, 0, &c) == AP_OK && !c.has_held_out);
    ap_induction_free(ind);
    ind = NULL;

    /* I2: bundles alone. The left neighbours are all vowels and share no
     * feature beyond the vowel class, so the bundle is V itself; and no
     * class of the pack is offered */
    ap_induce_options_init(&o);
    CHECK(o.environments == AP_INDUCE_ENV_CLASSES);
    o.environments = AP_INDUCE_ENV_BUNDLES;
    CHECK(ap_induce(ctx, given, t, held, 4, pack, &o, &ind) == AP_OK);
    CHECK(ap_induction_candidate(ind, 0, &c) == AP_OK);
    CHECK(strcmp(c.derived, "p") == 0 && strcmp(c.left, "V") == 0);
    for (i = 0; i < ap_induction_candidate_count(ind); i++) {
        CHECK(ap_induction_candidate(ind, i, &c) == AP_OK);
        CHECK(strcmp(c.left, "C") != 0 && strcmp(c.right, "C") != 0);
    }
    ap_induction_free(ind);
    ind = NULL;
    o.environments = 0;
    CHECK(ap_induce(ctx, given, t, held, 4, pack, &o, &ind) == AP_ERR_INVALID_ARGUMENT);
    o.environments = 4;
    CHECK(ap_induce(ctx, given, t, held, 4, pack, &o, &ind) == AP_ERR_INVALID_ARGUMENT);
    /* a struct ending before environments keeps the classes */
    o.environments = 0;
    o.struct_size = offsetof(ap_induce_options, environments);
    CHECK(ap_induce(ctx, given, t, held, 4, pack, &o, &ind) == AP_OK);
    ap_induction_free(ind);
    ind = NULL;

    /* I2: a merged law, X[...] > @1[...], beside its parts, with each
     * member's gains */
    {
        ap_reflex_table *t3 = NULL;
        ap_cascade *none = NULL;
        int merged = 0;
        const char *md, *ma;
        size_t mt, mh;
        CHECK(ap_cascade_new("M", &none) == AP_OK);
        CHECK(ap_reflex_table_new(&t3) == AP_OK);
        add(ctx, t3, "m0", "a p a", "a b a");
        add(ctx, t3, "m1", "o t e", "o d e");
        add(ctx, t3, "m2", "u k i", "u ɡ i");
        add(ctx, t3, "m3", "e p o", "e b o");
        add(ctx, t3, "m4", "i t a", "i d a");
        add(ctx, t3, "m5", "o k u", "o ɡ u");
        add(ctx, t3, "m6", "p a t", "p a t");
        add(ctx, t3, "m7", "k u p", "k u p");
        ap_induce_options_init(&o);
        o.held_out_fraction = 0.0;
        o.kinds = AP_INDUCE_SUBSTITUTION | AP_INDUCE_MERGED;
        CHECK(ap_induce(ctx, none, t3, NULL, 0, pack, &o, &ind) == AP_OK);
        for (i = 0; i < ap_induction_candidate_count(ind); i++) {
            CHECK(ap_induction_candidate(ind, i, &c) == AP_OK);
            if (ap_induction_candidate_kind(ind, i) == AP_INDUCE_MERGED) {
                CHECK(ap_induction_candidate_member_count(ind, i) == 3);
                CHECK(strcmp(c.derived, "k|p|t") == 0 && strcmp(c.attested, "ɡ|b|d") == 0);
                CHECK(strstr(c.rule, "> @1[+voiced]") != NULL);
                CHECK(ap_induction_candidate_member(ind, i, 1, &md, &ma, &mt, &mh) == AP_OK);
                CHECK(strcmp(md, "p") == 0 && strcmp(ma, "b") == 0 && mh == 0);
                CHECK(ap_induction_candidate_member(ind, i, 3, &md, &ma, &mt, &mh) == AP_ERR_INVALID_ARGUMENT);
                merged |= c.train.gained == 6 && c.train.broken == 0 && mt == 2;
            } else {
                CHECK(ap_induction_candidate_member_count(ind, i) == 0);
                CHECK(ap_induction_candidate_kind(ind, i) == AP_INDUCE_SUBSTITUTION);
            }
        }
        CHECK(merged);
        CHECK(ap_induction_candidate_kind(ind, 999) == 0);
        ap_induction_free(ind);
        ind = NULL;
        o.kinds = 32;
        CHECK(ap_induce(ctx, none, t3, NULL, 0, pack, &o, &ind) == AP_ERR_INVALID_ARGUMENT);
        ap_reflex_table_free(t3);
        ap_cascade_free(none);
    }

    /* I3: a run of adjacent residue, here a metathesis, as one law beside its parts */
    {
        ap_reflex_table *t4 = NULL;
        ap_cascade *none4 = NULL;
        int found = 0;
        CHECK(ap_cascade_new("M", &none4) == AP_OK);
        CHECK(ap_reflex_table_new(&t4) == AP_OK);
        add(ctx, t4, "r0", "t a r k a", "t r a k a");
        add(ctx, t4, "r1", "p a r t a", "p r a t a");
        add(ctx, t4, "r2", "k a r p o", "k r a p o");
        add(ctx, t4, "r3", "m a r i", "m r a i");
        add(ctx, t4, "r4", "t a k a", "t a k a");
        ap_induce_options_init(&o);
        o.held_out_fraction = 0.0;
        o.kinds = AP_INDUCE_SUBSTITUTION | AP_INDUCE_MULTI;
        CHECK(ap_induce(ctx, none4, t4, NULL, 0, pack, &o, &ind) == AP_OK);
        for (i = 0; i < ap_induction_candidate_count(ind); i++) {
            CHECK(ap_induction_candidate(ind, i, &c) == AP_OK);
            if (ap_induction_candidate_kind(ind, i) == AP_INDUCE_MULTI) {
                CHECK(strcmp(c.derived, "a r") == 0 && strcmp(c.attested, "r a") == 0);
                CHECK(strstr(c.rule, "a r > @2 @1") == c.rule);
                found |= c.train.gained == 4 && c.train.broken == 0;
            }
        }
        CHECK(found);
        CHECK(i == 0 || ap_induction_candidate_count(ind) > 1); /* the parts are there too */
        /* rivals: of another kind, symmetric, in range */
        for (i = 0; i < ap_induction_candidate_count(ind); i++) {
            size_t r, other = 0, back, nb;
            int seen;
            for (r = 0; r < ap_induction_candidate_rival_count(ind, i); r++) {
                CHECK(ap_induction_candidate_rival(ind, i, r, &other) == AP_OK);
                CHECK(other < ap_induction_candidate_count(ind) && other != i);
                CHECK(ap_induction_candidate_kind(ind, other) != ap_induction_candidate_kind(ind, i));
                nb = ap_induction_candidate_rival_count(ind, other);
                seen = 0;
                for (back = 0; back < nb; back++) {
                    size_t x = 0;
                    CHECK(ap_induction_candidate_rival(ind, other, back, &x) == AP_OK);
                    seen |= x == i;
                }
                CHECK(seen);
            }
            CHECK(ap_induction_candidate_rival(ind, i, r, &other) == AP_ERR_INVALID_ARGUMENT);
        }
        CHECK(ap_induction_candidate_rival_count(ind, ap_induction_candidate_count(ind)) == 0);
        ap_induction_free(ind);
        ind = NULL;
        /* without the kind, the run is not formed: C3's candidates only */
        o.kinds = AP_INDUCE_SUBSTITUTION;
        CHECK(ap_induce(ctx, none4, t4, NULL, 0, pack, &o, &ind) == AP_OK);
        for (i = 0; i < ap_induction_candidate_count(ind); i++) {
            CHECK(ap_induction_candidate_kind(ind, i) == AP_INDUCE_SUBSTITUTION);
        }
        ap_induction_free(ind);
        ind = NULL;
        ap_reflex_table_free(t4);
        ap_cascade_free(none4);
    }

    /* I4: placement before a counterfeeding law, and re-ordering */
    {
        ap_reflex_table *t5 = NULL;
        ap_cascade *g5 = NULL;
        ap_induce_placement pl;
        ap_induce_reordering ro;
        size_t pos, law;
        CHECK(ap_cascade_new("P", &g5) == AP_OK);
        CHECK(ap_cascade_add(g5, ctx, "e > i", "raise", NULL, NULL, NULL, NULL) == AP_OK);
        CHECK(ap_reflex_table_new(&t5) == AP_OK);
        /* k > tʃ / _ i, then e > i: the raised e keeps its k */
        add(ctx, t5, "q0", "k i b a", "tʃ i b a");
        add(ctx, t5, "q1", "k e b a", "k i b a");
        add(ctx, t5, "q2", "k i m a", "tʃ i m a");
        add(ctx, t5, "q3", "k e t o", "k i t o");
        add(ctx, t5, "q4", "s a k i", "s a tʃ i");
        add(ctx, t5, "q5", "s a k e", "s a k i");
        add(ctx, t5, "q6", "m i k a", "m i k a");
        ap_induce_options_init(&o);
        o.held_out_fraction = 0.0;
        CHECK(ap_induction_candidate_placement(NULL, 0, &pl) == AP_ERR_INVALID_ARGUMENT);
        CHECK(ap_induce(ctx, g5, t5, NULL, 0, pack, &o, &ind) == AP_OK);
        CHECK(ap_induction_candidate_count(ind) > 0);
        CHECK(ap_induction_candidate_placement(ind, 0, &pl) == AP_ERR_INVALID_ARGUMENT); /* not asked */
        ap_induction_free(ind);
        ind = NULL;
        o.place = 1;
        o.reorder_top = 1;
        CHECK(ap_induce(ctx, g5, t5, NULL, 0, pack, &o, &ind) == AP_OK);
        CHECK(ap_induction_candidate(ind, 0, &c) == AP_OK);
        CHECK(strcmp(c.rule, "k > tʃ / _ i") == 0);
        CHECK(c.train.broken == 3); /* after the last law: q1, q3, q5 */
        CHECK(ap_induction_candidate_placement(ind, 0, &pl) == AP_OK);
        CHECK(pl.position == 0 && pl.tied == 1 && pl.train.broken == 0 && pl.train.gained == 3);
        CHECK(pl.later[2] == 3 && pl.earlier[2] == 0); /* counterfeeding with raise, on the same three */
        CHECK(ap_induction_candidate_tied_position(ind, 0, 0, &pos) == AP_OK && pos == 0);
        CHECK(ap_induction_candidate_tied_position(ind, 0, 1, &pos) == AP_ERR_INVALID_ARGUMENT);
        CHECK(ap_induction_candidate_reordering(ind, 0, &ro) == AP_OK);
        CHECK(ro.evaluated && ro.interacting == 1 && ro.orders == 2 && !ro.improves);
        CHECK(ap_induction_candidate_reorder_law(ind, 0, 0, &law) == AP_OK && law == 1); /* the candidate */
        CHECK(ap_induction_candidate_reorder_law(ind, 0, 1, &law) == AP_OK && law == 0);
        CHECK(ap_induction_candidate_reorder_law(ind, 0, 2, &law) == AP_ERR_INVALID_ARGUMENT);
        if (ap_induction_candidate_count(ind) > 1) {
            CHECK(ap_induction_candidate_reordering(ind, 1, &ro) == AP_ERR_INVALID_ARGUMENT); /* past reorder_top */
        }
        ap_induction_free(ind);
        ind = NULL;
        o.place = 0; /* re-ordering needs placement */
        CHECK(ap_induce(ctx, g5, t5, NULL, 0, pack, &o, &ind) == AP_ERR_INVALID_ARGUMENT);
        o.place = 1;
        o.max_reorder = 11;
        CHECK(ap_induce(ctx, g5, t5, NULL, 0, pack, &o, &ind) == AP_ERR_INVALID_ARGUMENT);
        ap_reflex_table_free(t5);
        ap_cascade_free(g5);
    }

    /* I4: a focus read at an earlier stage. lː > ʎ, then degemination: the
     * residue after the last law is l : ʎ, and the law is found on lː */
    {
        ap_reflex_table *t6 = NULL;
        ap_cascade *g6 = NULL;
        ap_induce_placement pl;
        size_t pos6 = 0;
        CHECK(ap_cascade_new("G", &g6) == AP_OK);
        CHECK(ap_cascade_add(g6, ctx, "C[+long] > @1[-long]", "degem", NULL, NULL, NULL, NULL) == AP_OK);
        CHECK(ap_reflex_table_new(&t6) == AP_OK);
        add(ctx, t6, "r0", "b e lː a", "b e ʎ a");
        add(ctx, t6, "r1", "k a lː o", "k a ʎ o");
        add(ctx, t6, "r2", "o lː a", "o ʎ a");
        add(ctx, t6, "r3", "k a l a", "k a l a");
        add(ctx, t6, "r4", "p i l a", "p i l a");
        add(ctx, t6, "r5", "k a pː a", "k a p a");
        ap_induce_options_init(&o);
        o.held_out_fraction = 0.0;
        CHECK(ap_induce(ctx, g6, t6, NULL, 0, pack, &o, &ind) == AP_OK);
        CHECK(ap_induction_candidate(ind, 0, &c) == AP_OK);
        CHECK(strncmp(c.rule, "l > ʎ", strlen("l > ʎ")) == 0); /* without placement: on l */
        ap_induction_free(ind);
        ind = NULL;
        o.place = 1;
        CHECK(ap_induce(ctx, g6, t6, NULL, 0, pack, &o, &ind) == AP_OK);
        CHECK(ap_induction_candidate(ind, 0, &c) == AP_OK);
        CHECK(strcmp(c.rule, "lː > ʎ") == 0 && strcmp(c.derived, "lː") == 0);
        CHECK(c.train.gained == 0); /* no lː is left after the last law */
        CHECK(ap_induction_candidate_placement(ind, 0, &pl) == AP_OK);
        CHECK(pl.position == 0 && pl.train.broken == 0 && pl.train.gained == 3);
        CHECK(pl.end_rule == NULL && pl.alt_rule == NULL && pl.alt_tied == 0); /* no later law changes the output */
        ap_induction_free(ind);
        ind = NULL;
        /* with ʎ > j after the degemination, the output is read where it
         * applied, and the rule as read after the last law is kept */
        CHECK(ap_cascade_add(g6, ctx, "ʎ > j", "delat", NULL, NULL, NULL, NULL) == AP_OK);
        {
            ap_reflex_table *t7 = NULL;
            CHECK(ap_reflex_table_new(&t7) == AP_OK);
            add(ctx, t7, "r0", "b e lː a", "b e j a");
            add(ctx, t7, "r1", "k a lː o", "k a j o");
            add(ctx, t7, "r2", "o lː a", "o j a");
            add(ctx, t7, "r3", "k a l a", "k a l a");
            add(ctx, t7, "r4", "p i l a", "p i l a");
            add(ctx, t7, "r5", "k a pː a", "k a p a");
            CHECK(ap_induce(ctx, g6, t7, NULL, 0, pack, &o, &ind) == AP_OK);
            CHECK(ap_induction_candidate(ind, 0, &c) == AP_OK);
            CHECK(strcmp(c.rule, "lː > j") == 0); /* both fit: the end reading is kept */
            CHECK(ap_induction_candidate_placement(ind, 0, &pl) == AP_OK);
            CHECK(pl.end_rule == NULL && pl.alt_rule != NULL && strcmp(pl.alt_rule, "lː > ʎ") == 0);
            CHECK(pl.alt_tied == 1 && ap_induction_candidate_alt_tied_position(ind, 0, 0, &pos6) == AP_OK
                  && pos6 == 0);
            CHECK(ap_induction_candidate_alt_tied_position(ind, 0, 1, &pos6) == AP_ERR_INVALID_ARGUMENT);
            CHECK(pl.position == 0 && pl.train.broken == 0 && pl.train.gained == 3);
            ap_induction_free(ind);
            ind = NULL;
            ap_reflex_table_free(t7);
        }
        ap_reflex_table_free(t6);
        ap_cascade_free(g6);
    }

    /* deletions are induced, insertions listed */
    CHECK(ap_cascade_new("D", &empty) == AP_OK);
    CHECK(ap_reflex_table_new(&t2) == AP_OK);
    add(ctx, t2, "a", "k a t", "k a");
    add(ctx, t2, "b", "p o t", "p o");
    add(ctx, t2, "c", "t a k", "t a k");
    add(ctx, t2, "d", "m i s a", "m i s a");
    add(ctx, t2, "e", "s e", "s e t");
    add(ctx, t2, "f", "n o", "n o t");
    add(ctx, t2, "g", "a t a", "a t a");
    ap_induce_options_init(&o);
    o.held_out_fraction = 0.0;
    CHECK(ap_induce(ctx, empty, t2, NULL, 0, pack, &o, &ind) == AP_OK);
    CHECK(ap_induction_candidate(ind, 0, &c) == AP_OK);
    CHECK(strcmp(c.rule, "t > :null: / _ #") == 0 && strcmp(c.attested, "-") == 0);
    CHECK(ap_induction_uninduced_count(ind) == 1);
    CHECK(ap_induction_uninduced(ind, 0, &d, &a, &ids, &n) == AP_OK);
    CHECK(strcmp(d, "-") == 0 && strcmp(a, "t") == 0 && n == 2);
    CHECK(strcmp(ids[0], "e") == 0 && strcmp(ids[1], "f") == 0);
    ap_induction_free(ind);
    ind = NULL;

    /* I1: with insertions asked for, the word-final t is induced, never
     * with both slots unconditioned, and nothing is left uninduced */
    o.kinds = AP_INDUCE_SUBSTITUTION | AP_INDUCE_DELETION | AP_INDUCE_INSERTION;
    CHECK(ap_induce(ctx, empty, t2, NULL, 0, pack, &o, &ind) == AP_OK);
    CHECK(ap_induction_uninduced_count(ind) == 0);
    {
        int found = 0;
        for (i = 0; i < ap_induction_candidate_count(ind); i++) {
            CHECK(ap_induction_candidate(ind, i, &c) == AP_OK);
            if (strcmp(c.derived, "-") == 0) {
                CHECK(c.left[0] != '\0' || c.right[0] != '\0');
                CHECK(strncmp(c.rule, ":null: > t / ", 13) == 0);
                found |= strcmp(c.rule, ":null: > t / e|o _ #") == 0 && c.train.gained == 2 && c.train.broken == 0;
            }
        }
        CHECK(found);
    }
    ap_induction_free(ind);
    ind = NULL;
    /* insertions alone: the deletion is now the one listed */
    o.kinds = AP_INDUCE_INSERTION;
    CHECK(ap_induce(ctx, empty, t2, NULL, 0, pack, &o, &ind) == AP_OK);
    CHECK(ap_induction_uninduced_count(ind) == 1);
    CHECK(ap_induction_uninduced(ind, 0, &d, &a, &ids, &n) == AP_OK && strcmp(a, "-") == 0);
    ap_induction_free(ind);
    ind = NULL;
    o.kinds = 0;
    CHECK(ap_induce(ctx, empty, t2, NULL, 0, pack, &o, &ind) == AP_ERR_INVALID_ARGUMENT);
    o.kinds = 32;
    CHECK(ap_induce(ctx, empty, t2, NULL, 0, pack, &o, &ind) == AP_ERR_INVALID_ARGUMENT);
    /* a caller's struct from before kinds existed gets the default */
    o.kinds = 0;
    o.struct_size = offsetof(ap_induce_options, kinds);
    CHECK(ap_induce(ctx, empty, t2, NULL, 0, pack, &o, &ind) == AP_OK);
    CHECK(ap_induction_uninduced_count(ind) == 1);
    ap_induction_free(ind);
    ind = NULL;
    ap_induce_options_init(&o);
    o.held_out_fraction = 0.0;
    CHECK(o.kinds == (AP_INDUCE_SUBSTITUTION | AP_INDUCE_DELETION));

    /* min_support: a correspondence in one set needs min_support 1 */
    o.min_support = 3;
    CHECK(ap_induce(ctx, empty, t2, NULL, 0, pack, &o, &ind) == AP_OK);
    CHECK(ap_induction_candidate_count(ind) == 0 && ap_induction_uninduced_count(ind) == 0);
    ap_induction_free(ind);
    ind = NULL;

    /* guards */
    ap_induce_options_init(&o);
    o.top = 0;
    CHECK(ap_induce(ctx, given, t, NULL, 0, pack, &o, &ind) == AP_ERR_INVALID_ARGUMENT && ind == NULL);
    ap_induce_options_init(&o);
    o.held_out_fraction = 1.0;
    CHECK(ap_induce(ctx, given, t, NULL, 0, pack, &o, &ind) == AP_ERR_INVALID_ARGUMENT);
    {
        const char *unknown[] = { "nope" };
        const char *everything[] = { "s00", "s01", "s02", "s03", "s04", "s05",
                                     "s06", "s07", "s08", "s09", "s10", "s11" };
        CHECK(ap_induce(ctx, given, t, unknown, 1, pack, NULL, &ind) == AP_ERR_INVALID_ARGUMENT);
        CHECK(ap_induce(ctx, given, t, everything, 12, pack, NULL, &ind) == AP_ERR_INVALID_ARGUMENT);
    }
    ap_induce_options_init(&o);
    o.struct_size = 4;
    CHECK(ap_induce(ctx, given, t, NULL, 0, pack, &o, &ind) == AP_ERR_INVALID_ARGUMENT);
    CHECK(ap_induce(ctx, given, t, held, 4, NULL, NULL, &ind) == AP_ERR_INVALID_ARGUMENT);
    CHECK(ap_induce(NULL, given, t, held, 4, pack, NULL, &ind) == AP_ERR_INVALID_ARGUMENT);
    ap_induction_free(NULL);
    ap_reflex_table_free(NULL);
    ap_class_pack_free(NULL);

    ap_class_pack_free(pack);
    ap_reflex_table_free(t);
    ap_reflex_table_free(t2);
    ap_cascade_free(given);
    ap_cascade_free(empty);
    ap_context_free(ctx);
    return test_finish("induction");
}
