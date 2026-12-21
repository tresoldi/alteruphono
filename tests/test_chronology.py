"""Relative chronology from the evidence (alteruphono.chronology). Illustrative laws."""

import pytest

from alteruphono.chronology import infer_chronology
from alteruphono.derivation import Cascade

PROTOS = {"cup": "k u p p a", "wolf": "l u p u", "rope": "r u p p a", "foot": "p e d e"}
REFLEXES = {"cup": "k u p a", "wolf": "l u b o", "rope": "r u p a", "foot": "p e d e"}


def west(order=("degemination", "voicing", "final-u")):
    rules = {"degemination": "p p > p", "voicing": "p > b / V _ V", "final-u": "u > o / _ #"}
    c = Cascade("West")
    for k in order:
        c.add(rules[k], id=k)
    return c


def test_wrong_given_order_is_found_and_corrected():
    ch = infer_chronology(west(), PROTOS, REFLEXES)
    assert ch.exhaustive and ch.orders_evaluated == 6
    assert ch.given_score == 2 and ch.best_score == 4 and ch.total == 4
    assert ch.best_order.index("voicing") < ch.best_order.index("degemination")
    (p,) = ch.established()
    assert (p.earlier, p.later, p.margin) == ("voicing", "degemination", 2)
    assert p.support == ("cup", "rope") and p.against == ()
    assert not p.in_given_order and ch.contradicted() == [p]
    # degemination would have fed voicing: with voicing first, it counterfeeds
    assert all(kinds == ("counterfeeding",) for _, kinds in p.interactions)


def test_noninteracting_laws_are_undetermined():
    ch = infer_chronology(west(), PROTOS, REFLEXES)
    und = {(p.earlier, p.later) for p in ch.precedences if p.status == "undetermined"}
    assert und == {("degemination", "final-u"), ("voicing", "final-u")}
    assert ch.optimal_orders == 3


def test_correct_given_order_is_confirmed():
    ch = infer_chronology(west(("voicing", "degemination", "final-u")), PROTOS, REFLEXES)
    assert ch.given_score == ch.best_score == 4 and ch.contradicted() == []


def test_feeding_and_bleeding_are_named():
    # palatalisation k > tʃ / _ i, fed by e > i (raising) when raising comes first
    c = Cascade("c").add("e > i", id="raising").add("k > tʃ / _ i", id="palatal")
    ch = infer_chronology(c, {"a": "k e"}, {"a": "tʃ i"})
    (p,) = ch.established()
    assert (p.earlier, p.later) == ("raising", "palatal") and p.interactions[0][1] == ("feeding",)
    # deletion of final i bleeds palatalisation when it comes first
    c = Cascade("c").add("i > :null: / _ #", id="apocope").add("k > tʃ / _ i", id="palatal")
    ch = infer_chronology(c, {"a": "a k i"}, {"a": "a k"})
    (p,) = ch.established()
    assert (p.earlier, p.later) == ("apocope", "palatal") and "bleeding" in p.interactions[0][1]


def test_local_search_beyond_the_exhaustive_limit():
    ch = infer_chronology(west(), PROTOS, REFLEXES, max_exhaustive=2, restarts=5, seed=1)
    assert not ch.exhaustive and ch.best_score == 4


def test_guards():
    c = Cascade().add("p > b", id="x").add("t > d", id="x")
    with pytest.raises(ValueError):
        infer_chronology(c, PROTOS, REFLEXES)
    with pytest.raises(ValueError):
        infer_chronology(west(), PROTOS, {})


def test_summary():
    text = infer_chronology(west(), PROTOS, REFLEXES).summary()
    assert "voicing before degemination: established by 2 set(s)" in text
    assert "contradicts the given order" in text
