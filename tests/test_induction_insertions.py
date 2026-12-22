"""I1: insertions in law induction (docs/v2/INDUCTION-PLAN.md §3).

The plan's four known shapes, each a table whose reflexes a hidden
insertion produced: prothesis before #sC, anaptyxis in a cluster, Arabana
prestopping (casebook ``arabana-prestopping``: a homorganic stop before n
and l at the second-syllable onset), and English intrusive r (casebook
``intrusive-r``: r inserted after a low vowel before a vowel of the next
word). With insertions asked for, an insertion candidate must restore
held-out sets without breaking any; with the default kinds, C3's, the
correspondence is listed as uninduced and nothing else changes.
"""

import random

import pytest

from alteruphono.derivation import Cascade
from alteruphono.induction import DEFAULT_KINDS, induce_laws

ALL = ("substitution", "deletion", "insertion")


def _words(seed, n, shape):
    rnd = random.Random(seed)
    return {f"s{i:02d}": shape(rnd) for i in range(n)}


def _prothesis(rnd):
    onset = ["s", rnd.choice("ptk")] if rnd.random() < 0.5 else [rnd.choice("ptkmnlr")]
    return " ".join(onset + [rnd.choice("aeiou"), rnd.choice("ptkmnlrs"), rnd.choice("aeiou")])


def _anaptyxis(rnd):
    c1 = rnd.choice("ptkbdg")
    mid = [c1, "r"] if rnd.random() < 0.5 else [rnd.choice("mnls")]
    return " ".join([rnd.choice("ptkmn"), rnd.choice("aeiou"), *mid, rnd.choice("aeiou")])


def _arabana(rnd):
    son = rnd.choice(["n", "l", "m", "r"])
    return " ".join([rnd.choice("ptk"), rnd.choice("aiu"), son, rnd.choice("aiu")])


def _phrase(rnd):
    first = rnd.choice(["l ɔː", "s ɔː", "ʃ ɑː", "k ɑː t", "b aɪ", "s iː"])
    second = rnd.choice(["ə n", "ɪ t", "ɒ n", "ə v", "t uː", "m iː"])
    return f"{first} # {second}"


WIDE = pytest.mark.xfail(strict=True, reason=(
    "the condition is two segments away, past the word boundary (_ # V); C3's slots are "
    "one segment wide, so the best candidate, {ɑː|ɔː} _ #, also inserts before consonants "
    "(INDUCTION-PLAN.md §3, finding)"))
SHAPES = [
    ("prothesis", _prothesis, ":null: > e / # _ s C", "e"),
    ("anaptyxis", _anaptyxis, ":null: > a / C _ r", "a"),
    ("arabana", _arabana, ":null: > d / # C V _ {n|l}", "d"),
    pytest.param("intrusive-r", _phrase, ":null: > ɹ / {ɔː|ɑː} _ # V", "ɹ", marks=WIDE, id="intrusive-r"),
]
IDS = ["prothesis", "anaptyxis", "arabana", "intrusive-r"]


def _table(shape, truth, seed=7, n=60):
    protos = _words(seed, n, shape)
    law = Cascade("truth").add(truth)
    return protos, {s: " ".join(law.derive(f).output) for s, f in protos.items()}


@pytest.mark.parametrize("name,shape,truth,segment", SHAPES, ids=IDS)
def test_insertion_recovered(name, shape, truth, segment):
    protos, reflexes = _table(shape, truth)
    assert sum(protos[s] != reflexes[s] for s in protos) >= 6, "the shape must do work"
    ind = induce_laws(Cascade("given"), protos, reflexes, seed=3, kinds=ALL)
    ins = ind.best("insertion")
    assert [c.pattern for c in ins] == [("-", segment)]
    top = ins[0]
    assert top.law.rule.startswith(f":null: > {segment} / ")
    assert top.left or top.right  # never both unconditioned
    assert top.held_out.gained and not top.held_out.broken, top.law.rule
    assert not ind.uninduced


@pytest.mark.parametrize("name,shape,truth,segment", [getattr(s, "values", s) for s in SHAPES], ids=IDS)
def test_default_kinds_list_the_insertion(name, shape, truth, segment):
    protos, reflexes = _table(shape, truth)
    ind = induce_laws(Cascade("given"), protos, reflexes, seed=3)
    assert DEFAULT_KINDS == ("substitution", "deletion")
    assert not ind.best("insertion")
    assert [p for p, _ in ind.uninduced] == [("-", segment)]


def test_insertion_environment_underdetermined():
    """A word-final e after t, in a table where every t is final: the data
    cannot tell "after t" from "after a sibilant, word-finally", so the most
    general environment ranks first and the tie is reported, not hidden."""
    protos = {f"s{i}": w for i, w in enumerate(
        ["p a t", "k o t", "m i t", "s u t", "n a t", "l e t", "p a s", "k o n"])}
    reflexes = {s: (f + " e" if f.endswith("t") else f) for s, f in protos.items()}
    ind = induce_laws(Cascade("given"), protos, reflexes, held_out=0, kinds=ALL)
    top = ind.best("insertion")[0]
    assert top.law.rule == ":null: > e / t _" and top.tied > 1
    assert ":null: > e / S _ #" in [c.law.rule for c in ind.candidates]
    assert {c.kind for c in ind.best()} == {"insertion"}


def test_kinds_are_checked():
    protos, reflexes = _table(_prothesis, ":null: > e / # _ s C")
    for bad in ((), ("epenthesis",)):
        with pytest.raises(ValueError):
            induce_laws(Cascade("given"), protos, reflexes, kinds=bad)


def test_insertions_off_is_c3():
    """With the default kinds, a table without insertions gives the same
    induction whether insertions are asked for or not."""
    protos = _words(11, 40, lambda r: " ".join(r.choice("ptkaeiou") for _ in range(4)))
    law = Cascade("truth").add("p > b / V _ V")
    reflexes = {s: " ".join(law.derive(f).output) for s, f in protos.items()}
    a = induce_laws(Cascade("given"), protos, reflexes, seed=1)
    b = induce_laws(Cascade("given"), protos, reflexes, seed=1, kinds=ALL)
    assert [c.law.rule for c in a.candidates] == [c.law.rule for c in b.candidates]
