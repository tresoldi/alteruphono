"""Rival hypotheses side by side (alteruphono.hypotheses). Illustrative data."""

import pytest

from alteruphono.derivation import Cascade
from alteruphono.hypotheses import Hypothesis, compare_hypotheses

REFLEXES = {
    "s1": {"West": "a b a", "East": "a p a"},
    "s2": {"West": "p a", "East": "p a"},
    "s3": {"West": "a b a", "East": "a b a"},
    "s4": {"West": "t a", "East": None},
}

# A: *p, lenited between vowels in West
A = Hypothesis("A", {"s1": "a p a", "s2": "p a", "s3": "a b a", "s4": "t a"},
               {"West": Cascade("West").add("p > b / V _ V", id="lenition"), "East": Cascade("East")},
               source="lenition")
# B: *b, devoiced between vowels in East; an idle law in West; no s4
B = Hypothesis("B", {"s1": "a b a", "s2": "p a", "s3": "a b a"},
               {"West": Cascade("West").add("s > h / # _", id="debuccalisation"),
                "East": Cascade("East").add("b > p / V _ V", id="devoicing")},
               source="devoicing")


def test_reflex_groups():
    c = compare_hypotheses([A, B], REFLEXES)
    assert len(c.reflexes) == 7 and c.sets() == ("s1", "s2", "s3", "s4")
    assert c.only("A") == (("s3", "East"), ("s4", "West"))
    assert c.only("B") == () and c.neither() == ()
    assert set(c.shared()) == {("s1", "East"), ("s1", "West"), ("s2", "East"), ("s2", "West"), ("s3", "West")}
    assert c.sets_explained("A") == ("s1", "s2", "s3", "s4")
    assert c.sets_explained("B") == ("s1", "s2")


def test_unreached_is_not_irregular():
    c = compare_hypotheses([A, B], REFLEXES)
    assert c.unreached["B"] == frozenset({("s4", "West")}) and c.unreached["A"] == frozenset()
    assert c.residue("B", ("s4", "West")) is None
    (r,) = c.residue("B", ("s3", "East"))
    assert r.pattern == ("p", "b")


def test_laws_needed():
    c = compare_hypotheses([A, B], REFLEXES)
    assert c.needs["A"][("West", "lenition")] == (("s1", "West"),)
    assert c.needs["B"][("East", "devoicing")] == (("s1", "East"),)
    assert c.unneeded_laws("B") == [("West", "debuccalisation")]
    assert c.laws == {"A": 1, "B": 2}
    s = c.summary()
    assert "only A: 2" in s and "debuccalisation (West)" in s and "(lenition)" in s


def test_duplicate_law_labels_stay_apart():
    h = Hypothesis("C", {"s2": "p a"}, {"West": Cascade("W").add("p > p").add("p > p"), "East": Cascade("E")})
    c = compare_hypotheses([A, h], REFLEXES)
    assert len(c.needs["C"]) == 2


def test_guards():
    with pytest.raises(ValueError):
        compare_hypotheses([A], REFLEXES)
    with pytest.raises(ValueError):
        compare_hypotheses([A, A], REFLEXES)
    with pytest.raises(ValueError):
        compare_hypotheses([A, B], {"s1": {"West": None}})
