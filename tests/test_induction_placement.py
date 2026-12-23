"""I4: placing induced laws in the cascade, and re-ordering the laws they
interact with (docs/v2/INDUCTION-PLAN.md §6)."""

import pytest

from alteruphono.derivation import Cascade, Law
from alteruphono.induction import RELATIONS, induce_laws

WORDS = ["kiba", "keba", "kima", "pika", "kepa", "kito", "keto", "mika", "meka", "kipe", "sake", "saki", "toki",
         "toke", "kibu", "kebu", "pakit", "pakete", "kilu", "kelu", "nika", "neka", "tik", "tek", "make", "maki",
         "loke", "laki", "peke", "piki"]
PROTOS = {f"s{i}": " ".join(w) for i, w in enumerate(WORDS)}


def _data(true):
    return {s: " ".join(true.derive(p).output) for s, p in PROTOS.items()}


def _find(ind, rule):
    return next(c for c in ind.candidates if c.law.rule == rule)


def test_default_has_no_placement():
    true = Cascade("t", [Law("k > tʃ / _ i"), Law("e > i")])
    ind = induce_laws(Cascade("g", [Law("e > i")]), PROTOS, _data(true), held_out=0.25, seed=1)
    assert all(c.placement is None for c in ind.candidates)


def test_counterfeeding_law_found_and_placed_first():
    # palatalisation before raising: the raised e's keep their k. Scored after
    # the last law, the true law breaks those sets; placed, it breaks none.
    true = Cascade("t", [Law("k > tʃ / _ i", id="pal"), Law("e > i", id="raise"), Law("p > f", id="spir")])
    given = Cascade("g", [Law("e > i", id="raise"), Law("p > f", id="spir")])
    ind = induce_laws(given, PROTOS, _data(true), held_out=0.25, seed=1, place=True)
    c = ind.candidates[0]
    assert c.law.rule == "k > tʃ / _ i"
    assert c.train.broken  # after the last law
    p = c.placement
    assert p.position == 0 and p.tied == (0,)
    assert p.train.broken == 0 and p.held_out.broken == 0
    assert p.later["counterfeeding"] > 0  # with raise, the law after it
    assert set(p.earlier) == set(RELATIONS) and not any(p.earlier.values())  # no law before position 0


def test_last_position_matches_the_unplaced_score():
    true = Cascade("t", [Law("e > i"), Law("p > f")])
    given = Cascade("g", [Law("e > i")])
    plain = induce_laws(given, PROTOS, _data(true), held_out=0.25, seed=1)
    placed = induce_laws(given, PROTOS, _data(true), held_out=0.25, seed=1, place=True)
    a, b = plain.candidates[0], _find(placed, plain.candidates[0].law.rule)
    assert b.placement.position in b.placement.tied
    assert len(b.placement.tied) == 2  # p > f interacts with nothing: either position
    assert (b.placement.train.gained, b.placement.train.residue_removed) == (len(a.train.gained),
                                                                            a.train.residue_removed)


def test_reordering_repairs_a_misordered_cascade():
    # apocope stated before the raising it must follow; the knocked-out
    # palatalisation fits nowhere alone, but re-ordered with the two laws it
    # interacts with it derives every set. Read at the first stage, before
    # the raising, it is stated before e|i (the true law, after the raising,
    # is before i: the same change).
    true = Cascade("t", [Law("e > i", id="raise"), Law("k > tʃ / _ i", id="pal"), Law("i > :null: / _ #", id="apoc"),
                         Law("p > f", id="spir")])
    given = Cascade("g", [Law("i > :null: / _ #", id="apoc"), Law("e > i", id="raise"), Law("p > f", id="spir")])
    ind = induce_laws(given, PROTOS, _data(true), held_out=0.25, seed=1, place=True, reorder=5)
    c = ind.candidates[0]
    assert c.law.rule == "k > tʃ / _ e|i"
    r = c.placement.reordering
    assert r.evaluated and r.interacting == 2 and r.orders == 6
    assert r.improves and r.changed()
    assert r.train.broken == 0 and r.train.gained + ind.train_regular == len(ind.train_sets)
    assert r.held_out.gained + ind.held_out_regular == len(ind.held_out_sets)
    assert r.order.index("raise") < r.order.index("apoc")
    assert r.order[-1] == "spir"  # a law that interacts with nothing keeps its slot


def test_max_reorder_bounds_the_permutation():
    true = Cascade("t", [Law("e > i", id="raise"), Law("k > tʃ / _ i", id="pal"), Law("i > :null: / _ #", id="apoc")])
    given = Cascade("g", [Law("i > :null: / _ #", id="apoc"), Law("e > i", id="raise")])
    ind = induce_laws(given, PROTOS, _data(true), held_out=0.25, seed=1, place=True, reorder=5, max_reorder=2)
    r = ind.candidates[0].placement.reordering
    assert not r.evaluated and r.order is None and r.interacting == 2


def test_reorder_only_for_the_first_candidates():
    true = Cascade("t", [Law("k > tʃ / _ i"), Law("e > i")])
    ind = induce_laws(Cascade("g", [Law("e > i")]), PROTOS, _data(true), held_out=0.25, seed=1, place=True,
                      reorder=1)
    assert ind.candidates[0].placement.reordering is not None
    assert all(c.placement.reordering is None for c in ind.candidates[1:])


@pytest.mark.parametrize("kw", [dict(reorder=1), dict(place=True, reorder=-1), dict(place=True, max_reorder=0),
                                dict(place=True, max_reorder=11)])
def test_options_checked(kw):
    with pytest.raises(ValueError):
        induce_laws(Cascade("g", [Law("e > i")]), PROTOS, _data(Cascade("t", [Law("e > i")])), **kw)


def test_reordering_moves_the_interaction_closure():
    # a > e / _ # feeds the raising, the raising feeds the palatalisation; the
    # given cascade has the first two swapped. The palatalisation interacts
    # with the raising only, so the final-a law moves as part of the closure.
    # The misorder leaves final e unraised, so the residue shows k : tʃ before
    # e as well, and the candidate's environment is e|i. Words with k before
    # a non-final a, o and u rule out the broader readings (before V, or
    # before a|e|i, from the final a read at the first stage).
    protos = dict(PROTOS, x1="k a b a", x2="k o t o", x3="k u m a", x4="t a k a b", x5="m o k u")
    true = Cascade("t", [Law("a > e / _ #", id="fin"), Law("e > i", id="raise"), Law("k > tʃ / _ i", id="pal")])
    given = Cascade("g", [Law("e > i", id="raise"), Law("a > e / _ #", id="fin")])
    refl = {s: " ".join(true.derive(p).output) for s, p in protos.items()}
    ind = induce_laws(given, protos, refl, held_out=0.25, seed=1, place=True, reorder=5)
    c = _find(ind, "k > tʃ / _ e|i")
    r = c.placement.reordering
    assert r.evaluated and r.direct == 1 and r.interacting == 2 and r.orders == 6
    assert r.improves and r.order == ("fin", "raise", "*")
    assert r.train.broken == 0 and r.train.gained > c.placement.train.gained
    # with the plan's direct rule the final-a law could not have moved: the
    # candidates whose closure is the candidate alone keep the given order
    assert ind.candidates[1].placement.reordering.order == ("raise", "fin", "*")


def test_environment_read_at_an_earlier_stage():
    # k > tʃ before e, then e > i: after the last law no e is left, so the
    # environment can be read only at the stage before the raising
    true = Cascade("t", [Law("k > tʃ / _ e", id="pal"), Law("e > i", id="raise"), Law("p > f", id="spir")])
    given = Cascade("g", [Law("e > i", id="raise"), Law("p > f", id="spir")])
    plain = induce_laws(given, PROTOS, _data(true), held_out=0.25, seed=1)
    assert not any(c.right == "e" for c in plain.candidates)
    ind = induce_laws(given, PROTOS, _data(true), held_out=0.25, seed=1, place=True)
    c = ind.candidates[0]
    assert c.law.rule == "k > tʃ / _ e" and c.train.residue_removed == 0  # nothing after the last law
    assert c.placement.position == 0 and c.placement.tied == (0,)
    assert c.placement.train.broken == 0 and c.placement.train.gained + ind.train_regular == len(ind.train_sets)
    assert c.placement.later["counterbleeding"] > 0  # the raising, first, would have bled it


def test_insertion_environment_read_at_an_earlier_stage():
    # an epenthetic vowel between t and r, then t > d: the inserted vowel's
    # left neighbour is t only before the voicing. An original dr (adra)
    # looks the same as a voiced tr after the last law, and other clusters
    # (pakla) rule out C _ C.
    words = ["atra", "itro", "putri", "matre", "tetru", "kitra", "latro", "sotri", "nutra", "bitre", "pata", "tira",
             "adra", "odru", "idre", "pakla", "sokli", "mapra"]
    protos = {f"w{i}": " ".join(w) for i, w in enumerate(words)}
    true = Cascade("t", [Law(":null: > ə / t _ r", id="epen"), Law("t > d / V _", id="voice")])
    given = Cascade("g", [Law("t > d / V _", id="voice")])
    refl = {s: " ".join(true.derive(p).output) for s, p in protos.items()}
    ind = induce_laws(given, protos, refl, held_out=0.0, place=True, kinds=("substitution", "deletion", "insertion"))
    plain = induce_laws(given, protos, refl, held_out=0.0, kinds=("substitution", "deletion", "insertion"))
    assert all(c.train.broken for c in plain.best("insertion"))  # d _ r also catches adra
    best = ind.best("insertion")[0]
    assert best.left == "t"  # a neighbour seen only before the voicing (the right slot ties: r or C)
    assert best.placement.position == 0 and best.placement.train.broken == 0


def test_focus_read_at_an_earlier_stage():
    # lː > ʎ, then degemination: after the last law the residue is l : ʎ, and
    # any law on l also catches the original single l. The focus has to be
    # read where it was still long.
    words = ["bella", "kallo", "olla", "pulla", "sella", "malla", "kala", "pila", "mola", "tela", "lago", "kappa",
             "rotta"]
    protos = {f"w{i}": " ".join(w).replace("l l", "lː").replace("p p", "pː").replace("t t", "tː") for i, w in
              enumerate(words)}
    true = Cascade("t", [Law("lː > ʎ", id="pal"), Law("C[+long] > @1[-long]", id="degem")])
    given = Cascade("g", [Law("C[+long] > @1[-long]", id="degem")])
    refl = {s: " ".join(true.derive(p).output) for s, p in protos.items()}
    plain = induce_laws(given, protos, refl, held_out=0.0, place=False)
    assert all(c.law.rule.startswith("l > ʎ") for c in plain.candidates)
    ind = induce_laws(given, protos, refl, held_out=0.0, place=True)
    c = ind.candidates[0]
    assert c.law.rule == "lː > ʎ" and c.pattern == ("lː", "ʎ")
    assert c.placement.position == 0 and c.placement.train.broken == 0
    assert c.placement.train.gained + ind.train_regular == len(ind.train_sets)


def test_output_read_at_an_earlier_stage():
    # lː > ʎ, then degemination, then ʎ > j: read after the last law the law is
    # lː > j. lː > ʎ fits as well, so the data do not choose: the end reading
    # is kept and the earlier one reported beside it, with its positions
    words = ["bella", "kallo", "olla", "pulla", "sella", "malla", "kala", "pila", "mola", "tela", "lago", "kappa",
             "rotta", "aʎo", "meʎa"]
    protos = {f"w{i}": " ".join(w).replace("l l", "lː").replace("p p", "pː").replace("t t", "tː") for i, w in
              enumerate(words)}
    true = Cascade("t", [Law("lː > ʎ", id="pal"), Law("C[+long] > @1[-long]", id="degem"), Law("ʎ > j", id="delat")])
    given = Cascade("g", [Law("C[+long] > @1[-long]", id="degem"), Law("ʎ > j", id="delat")])
    refl = {s: " ".join(true.derive(p).output) for s, p in protos.items()}
    ind = induce_laws(given, protos, refl, held_out=0.0, place=True)
    c = ind.candidates[0]
    assert c.law.rule == "lː > j" and c.placement.end_rule is None
    assert c.placement.alt_rule == "lː > ʎ" and c.placement.alt_tied == (0,)
    assert c.placement.position == 0 and c.placement.train.broken == 0
    assert c.placement.train.gained + ind.train_regular == len(ind.train_sets)


def test_output_taken_where_it_scores_better():
    # with the later law conditioned (ʎ > j before a only), lː > ʎ explains
    # both the j before a and the ʎ elsewhere; lː > j explains only the first
    words = ["bella", "kallo", "olla", "pulla", "sello", "mallu", "kala", "pila", "mola", "tela", "lago", "kappa"]
    protos = {f"w{i}": " ".join(w).replace("l l", "lː").replace("p p", "pː") for i, w in enumerate(words)}
    true = Cascade("t", [Law("lː > ʎ", id="pal"), Law("C[+long] > @1[-long]", id="degem"),
                         Law("ʎ > j / _ a", id="delat")])
    given = Cascade("g", [Law("C[+long] > @1[-long]", id="degem"), Law("ʎ > j / _ a", id="delat")])
    refl = {s: " ".join(true.derive(p).output) for s, p in protos.items()}
    ind = induce_laws(given, protos, refl, held_out=0.0, place=True)
    c = next(x for x in ind.candidates if x.pattern == ("lː", "j"))
    assert c.law.rule.startswith("lː > ʎ") and c.placement.end_rule.startswith("lː > j")
    assert c.placement.alt_rule is None
    assert c.placement.train.broken == 0 and c.placement.train.gained + ind.train_regular == len(ind.train_sets)


def test_output_kept_where_several_segments_fit():
    # two later laws turn ʎ and ʝ into j: the earlier output is not fixed by
    # the data, and the law stays as read after the last law
    words = ["bella", "kallo", "olla", "pulla", "sella", "malla", "kala", "pila", "mola", "tela", "aʎo", "meʝa"]
    protos = {f"w{i}": " ".join(w).replace("l l", "lː") for i, w in enumerate(words)}
    true = Cascade("t", [Law("lː > ʎ", id="pal"), Law("ʎ > j", id="delat"), Law("ʝ > j", id="deaf")])
    given = Cascade("g", [Law("ʎ > j", id="delat"), Law("ʝ > j", id="deaf")])
    refl = {s: " ".join(true.derive(p).output) for s, p in protos.items()}
    ind = induce_laws(given, protos, refl, held_out=0.0, place=True)
    c = ind.candidates[0]
    assert c.law.rule == "lː > j" and c.placement.end_rule is None and c.placement.alt_rule is None
