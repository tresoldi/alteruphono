"""I3: runs of adjacent residue induced as one law (docs/v2/INDUCTION-PLAN.md §5)."""

import random

import pytest

from alteruphono.derivation import Cascade
from alteruphono.induction import DEFAULT_KINDS, induce_laws

MULTI = ("substitution", "deletion", "insertion", "multi-segment")


def _table(truth, seed=4, n=400):
    rnd = random.Random(seed)

    def word():
        s = [rnd.choice("ptkmnlrs"), rnd.choice("aeiou")]
        for _ in range(rnd.randint(1, 2)):
            s += [rnd.choice("ptkmnlrs"), rnd.choice("aeiou")]
        if rnd.random() < 0.3:
            s.insert(2, rnd.choice("rl"))
        return " ".join(s)

    protos = {f"s{i:03d}": word() for i in range(n)}
    law = Cascade("truth").add(truth)
    return protos, {s: " ".join(law.derive(f).output) for s, f in protos.items()}


@pytest.mark.parametrize(("truth", "rule"), [
    ("a r > @2 @1", "a r > @2 @1"),  # metathesis
    ("a i > e", "a i > e"),          # fusion
    ("o > w a", "o > w a"),          # fission (o > w o is an insertion of w)
    ("n t > l d", "n t > l d"),      # two to two
])
def test_runs_recover_the_law(truth, rule):
    protos, reflexes = _table(truth)
    if truth == "a i > e" or truth == "n t > l d":
        # put the sequence in the forms
        rnd = random.Random(9)
        seq = truth.split(" > ")[0]
        protos = {s: (f + " " + seq + " " + rnd.choice("aeiou")) if rnd.random() < 0.4 else f
                  for s, f in protos.items()}
        law = Cascade("truth").add(truth)
        reflexes = {s: " ".join(law.derive(f).output) for s, f in protos.items()}
    ind = induce_laws(Cascade("given"), protos, reflexes, seed=1, kinds=MULTI)
    top = ind.best("multi-segment")[0]
    assert top.law.rule.split(" / ")[0] == rule
    assert top.kind == "multi-segment" and not top.train.broken and not top.held_out.broken
    # the restored cascade derives every set
    restored = Cascade("restored", [top.law])
    assert all(" ".join(restored.derive(protos[s]).output) == reflexes[s] for s in protos)


def test_run_beats_its_parts():
    """Fission o > w a: the one-segment parts (o > w, or an insertion of a)
    each leave residue; the run removes it."""
    protos, reflexes = _table("o > w a / _ C")
    ind = induce_laws(Cascade("given"), protos, reflexes, seed=1, kinds=MULTI)
    assert ind.candidates[0].kind == "multi-segment"
    parts = [c for c in ind.candidates if c.kind != "multi-segment"]
    assert parts and all(c.train.net < ind.candidates[0].train.net for c in parts)


def test_alignment_ties_are_one_pattern():
    """A fission aligns as substitution + insertion either way round; the
    run's sides drop the gaps, so both alignments give one pattern."""
    protos, reflexes = _table("o > w a")
    ind = induce_laws(Cascade("given"), protos, reflexes, seed=1, kinds=MULTI)
    runs = {c.pattern for c in ind.candidates if c.kind == "multi-segment"}
    assert ("o", "w a") in runs
    assert len({p for p in runs if p[0] == "o"}) == 1


def test_same_change_twice_is_not_a_run():
    """a > e at adjacent positions (a a > e e) is two changes, not a run."""
    protos, reflexes = _table("a > e")
    protos = {s: f.replace("a", "a a", 1) for s, f in protos.items()}
    law = Cascade("truth").add("a > e")
    reflexes = {s: " ".join(law.derive(f).output) for s, f in protos.items()}
    ind = induce_laws(Cascade("given"), protos, reflexes, seed=1, kinds=MULTI)
    assert not any(c.pattern == ("a a", "e e") for c in ind.candidates)
    assert ind.candidates[0].law.rule == "a > e"


def test_default_kinds_unchanged():
    protos, reflexes = _table("a r > @2 @1")
    a = induce_laws(Cascade("given"), protos, reflexes, seed=1)
    b = induce_laws(Cascade("given"), protos, reflexes, seed=1, kinds=DEFAULT_KINDS)
    assert [c.law.rule for c in a.candidates] == [c.law.rule for c in b.candidates]
    assert not any(c.kind == "multi-segment" for c in a.candidates)


def _cv_table(truth, seed=2, n=400):
    rnd = random.Random(seed)

    def word():
        s = []
        for _ in range(rnd.randint(2, 3)):
            s += [rnd.choice("ptkmnlrsh"), rnd.choice("aeiou")]
        return " ".join(s)

    protos = {f"s{i:03d}": word() for i in range(n)}
    law = Cascade("truth").add(truth)
    return protos, {s: " ".join(law.derive(f).output) for s, f in protos.items()}


def test_tied_alignment_read_as_metathesis():
    """t a k a > t a a k aligns as an insertion and a deletion two apart
    (the vowel moved past equals its other neighbour); it is read back as the
    swap k a > a k, and the law restores those sets too."""
    protos = {"s1": "t a k a", "s2": "m a k a", "s3": "p o k a", "s4": "l u k a", "s5": "n i k o"}
    law = Cascade("truth").add("k a > @2 @1 / _ #")
    reflexes = {s: " ".join(law.derive(f).output) for s, f in protos.items()}
    ind = induce_laws(Cascade("given"), protos, reflexes, held_out=0, seed=1, kinds=MULTI)
    (top,) = [c for c in ind.best("multi-segment") if c.pattern == ("k a", "a k")]
    assert set(top.support) == {"s1", "s2", "s3", "s4"}  # s1, s2 tied; s3, s4 aligned as a swap
    assert len(top.train.gained) == 4 and not top.train.broken


def test_class_metathesis_merges():
    """Rotuman's incomplete phase as a sound change: a final consonant and
    vowel swap, for any pair. Runs give one law per pair; with merged laws
    asked for, the pairs are grouped over each position's bundle."""
    protos, reflexes = _cv_table("C V > @2 @1 / _ #")
    ind = induce_laws(Cascade("given"), protos, reflexes, seed=1, kinds=MULTI + ("merged",),
                      environments=("classes", "bundles"))
    top = ind.candidates[0]
    assert top.law.rule == "C V > @2 @1 / _ #" and top.kind == "merged"
    assert len(top.train.gained) == len(ind.train_sets) and not top.held_out.broken
    # its rivals are the one-pair metatheses: other kind, each accounting for some of its sets
    assert top.rivals and all(ind.candidates[r].kind == "multi-segment" for r in top.rivals)
    assert all(0 in ind.candidates[r].rivals for r in top.rivals)
    # without merged laws, the best is one pair's metathesis, outranked by a part
    plain = induce_laws(Cascade("given"), protos, reflexes, seed=1, kinds=MULTI)
    assert all(c.law.rule != "C V > @2 @1 / _ #" for c in plain.candidates)
