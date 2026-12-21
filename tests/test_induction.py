"""Law induction from residue (alteruphono.induction). Illustrative laws."""

import math

import pytest

from alteruphono.derivation import Cascade
from alteruphono.induction import induce_laws

TRUTH = Cascade("truth").add("p > b / V _ V").add("u > o / _ #")
WORDS = ["l u p u", "a p a", "k a p i", "t i p e", "p a t a", "s u p a",
         "m e p o", "p i k u", "n a p u", "r o p e", "p u l a", "k i p a"]
PROTOS = {f"s{i:02d}": w for i, w in enumerate(WORDS)}
REFLEXES = {s: " ".join(TRUTH.derive(w).output) for s, w in PROTOS.items()}


def given():
    return Cascade("West").add("u > o / _ #", id="final-u")


def test_missing_law_is_induced_and_holds_out():
    ind = induce_laws(given(), PROTOS, REFLEXES, held_out=0.33, seed=1)
    assert len(ind.train_sets) == 8 and len(ind.held_out_sets) == 4
    assert not set(ind.train_sets) & set(ind.held_out_sets)
    (best,) = ind.best()
    assert best.pattern == ("p", "b") and best.left == "V"
    assert best.train.broken == () and best.train.residue_created == 0
    assert len(best.train.gained) == len(best.support) == 6
    # the held-out sets were not used to find it, and it explains them all
    assert best.held_out.broken == () and ind.held_out_regular + len(best.held_out.gained) == 4
    # "V _" and "V _ V" are indistinguishable here: reported, not hidden
    assert best.tied > 1 and "tie on training" in ind.summary()
    # unconditioned p > b would break initial p (pata, pula): ranked below
    assert all(c.law.rule != "p > b" for c in ind.candidates)


def test_split_is_seeded_and_reproducible():
    a = induce_laws(given(), PROTOS, REFLEXES, seed=7)
    b = induce_laws(given(), PROTOS, REFLEXES, seed=7)
    assert a.held_out_sets == b.held_out_sets
    assert [c.law.rule for c in a.candidates] == [c.law.rule for c in b.candidates]


def test_overfit_candidate_fails_on_held_out():
    # p : f in two training sets after a; the held-out sets keep p there
    protos = {"t1": "a p a", "t2": "a p o", "h1": "a p e", "h2": "a p i", "t3": "k a"}
    refl = {"t1": "a f a", "t2": "a f o", "h1": "a p e", "h2": "a p i", "t3": "k a"}
    ind = induce_laws(Cascade("D"), protos, refl, held_out=["h1", "h2"])
    best = ind.best()[0]
    assert best.pattern == ("p", "f") and best.train.gained == ("t1", "t2")
    assert best.held_out.broken == ("h1", "h2") and best.held_out.net < 0


def test_deletion_is_induced_insertion_is_listed():
    protos = {"a": "k a t", "b": "p o t", "c": "t a k", "d": "m i s a", "e": "s e"}
    refl = {"a": "k a", "b": "p o", "c": "t a k", "d": "m i s a", "e": "s e t"}
    protos.update({"f": "n o", "g": "a t a"})  # ata keeps medial t: rules out "V _"
    refl.update({"f": "n o t", "g": "a t a"})
    ind = induce_laws(Cascade("D"), protos, refl, held_out=0)
    best = {c.pattern: c for c in ind.best()}
    law = best[("t", "-")]
    assert law.law.rule == "t > :null: / _ #" and law.held_out is None
    assert law.train.gained == ("a", "b") and law.train.broken == ()
    assert ind.uninduced == [(("-", "t"), ("e", "f"))]


def test_min_support():
    protos = {"a": "a p a", "b": "a t a"}
    refl = {"a": "a f a", "b": "a t a"}
    assert induce_laws(Cascade("D"), protos, refl, held_out=0).candidates == []
    assert induce_laws(Cascade("D"), protos, refl, held_out=0, min_support=1).candidates


class StubModel:
    """Prefers voicing to devoicing, whatever the environment."""

    def logprob(self, source, left, right, candidates):
        w = {("p", "b"): 0.8, ("b", "p"): 0.2}
        p = w[(source, candidates[1])]
        return [math.log(1 - p), math.log(p)]


def test_direction_is_reported_apart():
    plain = induce_laws(given(), PROTOS, REFLEXES, seed=1)
    ind = induce_laws(given(), PROTOS, REFLEXES, seed=1, model=StubModel())
    assert [c.law.rule for c in ind.candidates] == [c.law.rule for c in plain.candidates]
    fwd, rev = ind.best()[0].direction
    assert fwd == pytest.approx(math.log(0.8)) and rev == pytest.approx(math.log(0.2))
    assert plain.best()[0].direction is None and "change model" in ind.summary()


def test_guards():
    with pytest.raises(ValueError):
        induce_laws(given(), PROTOS, {})
    with pytest.raises(ValueError):
        induce_laws(given(), PROTOS, REFLEXES, held_out=1.0)
    with pytest.raises(ValueError):
        induce_laws(given(), PROTOS, REFLEXES, held_out=["nope"])
    with pytest.raises(ValueError):
        induce_laws(given(), PROTOS, REFLEXES, top=0)
