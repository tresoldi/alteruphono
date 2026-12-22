"""I2: merged laws (INDUCTION-PLAN.md §4).

Substitutions that differ by the same label change (p:b, t:d, k:g) are
grouped into one law, ``X[...] > @1[...]``: its focus the members' minimal
bundle, its environment from the members' pooled neighbours. It is proposed
beside its parts, and each member's gains are reported, so a merged law
carried by one member shows as such.
"""

import random

import pytest

from alteruphono.derivation import Cascade
from alteruphono.induction import induce_laws

MERGED = ("substitution", "deletion", "merged")
BOTH = ("classes", "bundles")


def _table(truth, seed, onset="ptkmnlr", medial="ptkmnlr", n=400):
    rnd = random.Random(seed)

    def word():
        tail = [rnd.choice("mnr")] if rnd.random() < 0.4 else []
        return " ".join([rnd.choice(onset), rnd.choice("aeiou"), rnd.choice(medial), rnd.choice("aeiou"), *tail])

    protos = {f"s{i:03d}": word() for i in range(n)}
    law = Cascade("truth")
    for rule in truth:
        law.add(rule)
    return protos, {s: " ".join(law.derive(f).output) for s, f in protos.items()}


def _merged(ind):
    return [c for c in ind.candidates if c.kind == "merged"]


def test_intervocalic_voicing_is_one_law():
    protos, reflexes = _table(["C[-voice,+stop] > @1[+voiced] / V _ V"], seed=5)
    ind = induce_laws(Cascade("given"), protos, reflexes, seed=1, kinds=MERGED, environments=BOTH)
    top = ind.best("merged")[0]
    # this table has no stop after a vowel but before a vowel: "V _" ties
    assert top.law.rule in ("C[+stop,+voiceless] > @1[+voiced] / V _",
                            "C[+stop,+voiceless] > @1[+voiced] / V _ V")
    assert [m.pattern for m in top.members] == [("k", "ɡ"), ("p", "b"), ("t", "d")]
    assert all(m.held_out_gained for m in top.members)
    assert not top.held_out.broken and not top.train.broken
    # beside its parts, not instead of them
    assert {c.pattern for c in ind.best("substitution")} == {("k", "ɡ"), ("p", "b"), ("t", "d")}


def test_grimm_devoicing_merges():
    protos, reflexes = _table(["{b|d|g} > {p|t|k}"], seed=7, onset="bdgmnlr", medial="bdgmnlr")
    ind = induce_laws(Cascade("given"), protos, reflexes, seed=1, kinds=MERGED, environments=BOTH)
    assert ind.best("merged")[0].law.rule == "C[+stop,+voiced] > @1[+voiceless]"


def test_place_shift_falls_back_to_a_set_law():
    """Grimm's fricativisation, {p|t|k} > {f|θ|x}: in this feature model
    p > f and t > θ also change place, so no modifier maps the three. They
    share a core change (stop lost, fricative gained), so the group falls
    back to a set law over the members (INDUCTION-PLAN.md §4)."""
    protos, reflexes = _table(["{p|t|k} > {f|θ|x}"], seed=7)
    ind = induce_laws(Cascade("given"), protos, reflexes, seed=1, kinds=MERGED, environments=BOTH)
    (merged,) = ind.best("merged")
    assert merged.law.rule == "{k|p|t} > {x|f|θ}"
    assert not merged.held_out.broken and all(m.held_out_gained for m in merged.members)
    assert {c.pattern for c in ind.best() if not c.members} == {("p", "f"), ("t", "θ"), ("k", "x")}


def test_uniform_change_gives_no_set_law():
    """Where one modifier states the group, no set law is added beside it."""
    protos, reflexes = _table(["p > b / V _ V", "t > d / V _ V", "k > ɡ / V _ V"], seed=5)
    ind = induce_laws(Cascade("given"), protos, reflexes, seed=1, kinds=MERGED, environments=BOTH)
    assert [c.law.rule.split(" / ")[0] for c in ind.best("merged")] == ["C[+stop,+voiceless] > @1[+voiced]"]


def test_partial_group():
    """Verner-like voicing of fricatives: s, x and θ merge by one modifier;
    f > β changes place too, so all four merge only as a set law."""
    protos, reflexes = _table(["{f|θ|x|s} > {β|ð|ɣ|z} / V _ V"], seed=3, medial="fθxsptkmnlr")
    ind = induce_laws(Cascade("given"), protos, reflexes, seed=1, kinds=MERGED, environments=BOTH)
    merged = ind.best("merged")
    # the set law of all four leads; the modifier of the three is beside it
    assert merged[0].law.rule.startswith("{f|s|x|θ} > {β|z|ɣ|ð}")
    (mod,) = [c for c in merged if c.law.rule.startswith("C[+fricative,+voiceless] > @1[+voiced]")]
    assert {m.pattern for m in mod.members} == {("s", "z"), ("x", "ɣ"), ("θ", "ð")}


def test_one_member_carries_it():
    """Two voicings in different environments: the merged law's gains all
    come from one member, and the breakdown shows it."""
    protos, reflexes = _table(["p > b / V _ V", "t > d / # _"], seed=5)
    ind = induce_laws(Cascade("given"), protos, reflexes, seed=1, kinds=MERGED, environments=BOTH)
    merged = _merged(ind)
    assert merged
    for c in merged:
        gains = {m.pattern: m.train_gained + m.held_out_gained for m in c.members}
        assert gains[("t", "d")] == 0 < gains[("p", "b")]
        assert c.train.broken  # it also voices k
    assert ind.candidates[0].kind == "substitution"


def test_default_kinds_have_no_merged_laws():
    protos, reflexes = _table(["C[-voice,+stop] > @1[+voiced] / V _ V"], seed=5)
    a = induce_laws(Cascade("given"), protos, reflexes, seed=1)
    assert not _merged(a) and all(not c.members for c in a.candidates)
    b = induce_laws(Cascade("given"), protos, reflexes, seed=1, kinds=MERGED)
    assert [c.law.rule for c in b.candidates if c.kind != "merged"] == [c.law.rule for c in a.candidates]


@pytest.mark.parametrize("kinds", [("merged",)])
def test_merged_alone_lists_the_members(kinds):
    protos, reflexes = _table(["C[-voice,+stop] > @1[+voiced] / V _ V"], seed=5)
    ind = induce_laws(Cascade("given"), protos, reflexes, seed=1, kinds=kinds)
    assert ind.best("merged")
    assert {p for p, _ in ind.uninduced} == {("k", "ɡ"), ("p", "b"), ("t", "d")}


def test_verner_needs_unstressed():
    """Verner's law (casebook ``verner``): fricatives voice after an
    unstressed vowel. The neighbours share no feature that tells unstressed
    from stressed vowels, since the universe has no stressed graphemes, so the
    bundle says it: V[-stress]."""
    rnd = random.Random(11)

    def word():
        v1, v2 = rnd.choice("aeiou"), rnd.choice("aeiou")
        if rnd.random() < 0.5:
            v1 = "ˈ" + v1
        else:
            v2 = "ˈ" + v2
        return " ".join([rnd.choice("ptkmnlr"), v1, rnd.choice("fθxsmnlr"), v2])

    protos = {f"s{i:03d}": word() for i in range(400)}
    law = Cascade("truth").add("{f|θ|x|s} > {β|ð|ɣ|z} / V[-stress] _")
    reflexes = {s: " ".join(law.derive(f).output) for s, f in protos.items()}
    ind = induce_laws(Cascade("given"), protos, reflexes, seed=1, kinds=MERGED, environments=BOTH)
    merged = ind.best("merged")[0]
    assert merged.law.rule == "{f|s|x|θ} > {β|z|ɣ|ð} / V[-stress] _"
    assert not merged.held_out.broken and all(m.held_out_gained for m in merged.members)
    assert any(c.law.rule == "C[+fricative,+voiceless] > @1[+voiced] / V[-stress] _"
               for c in ind.best("merged"))
    assert ind.best("substitution")[0].left == "V[-stress]"
    # without bundles no option says "unstressed": the best breaks sets or lists vowels
    plain = induce_laws(Cascade("given"), protos, reflexes, seed=1)
    assert all("stress" not in c.law.rule for c in plain.candidates)


@pytest.mark.parametrize(("truth", "rule"), [
    ("N > :null: / # _", "C[+nasal] > :null: / # _"),   # a class deletion
    ("N > m / _ #", "C[+nasal] > m / _ #"),             # a neutralisation to one target
    ("C > :null: / _ #", "C > :null: / _ #"),
])
def test_class_laws_merge(truth, rule):
    """The benchmark's merged laws are mostly not one feature change: a class
    deleted, or neutralised to one target. These group by deletion and by
    target (beyond the plan's text, INDUCTION-PLAN.md §4)."""
    rnd = random.Random(5)

    def word():
        tail = [rnd.choice("mnŋrt")] if rnd.random() < 0.5 else []
        return " ".join([rnd.choice("ptkmnŋlr"), rnd.choice("aeiou"), rnd.choice("ptkmnŋlr"), rnd.choice("aeiou"), *tail])

    protos = {f"s{i:03d}": word() for i in range(400)}
    law = Cascade("truth").add(truth)
    reflexes = {s: " ".join(law.derive(f).output) for s, f in protos.items()}
    ind = induce_laws(Cascade("given"), protos, reflexes, seed=1, kinds=MERGED, environments=BOTH)
    top = ind.candidates[0]
    assert top.kind == "merged" and top.law.rule == rule
    assert not top.held_out.broken and all(m.held_out_gained for m in top.members)
