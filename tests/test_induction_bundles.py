"""I2: feature-bundle environments in law induction (INDUCTION-PLAN.md §4).

A bundle is the features all observed neighbours share, written ``C[...]``,
``V[...]`` or ``[...]``, plus each relaxation of it by one feature. Its
generality is counted over the same grapheme universe as a class's members,
so bundles and classes compete on one scale. With the default environments,
C3's, nothing changes.
"""

import random

import pytest

from alteruphono.derivation import Cascade
from alteruphono.induction import DEFAULT_ENVIRONMENTS, induce_laws

BOTH = ("classes", "bundles")


def _table(truth, seed=7, n=400):
    rnd = random.Random(seed)
    cons, vows = "ptkbdgmnslr", "aeiou"

    def word():
        mid = [rnd.choice(cons)] if rnd.random() < 0.5 else [rnd.choice("mnsrlptk"), rnd.choice("ptkbdgsrl")]
        tail = [rnd.choice(cons)] if rnd.random() < 0.4 else []
        return " ".join([rnd.choice(cons), rnd.choice(vows), *mid, rnd.choice(vows), *tail])

    protos = {f"s{i:03d}": word() for i in range(n)}
    law = Cascade("truth").add(truth)
    return protos, {s: " ".join(law.derive(f).output) for s, f in protos.items()}


def _rules(ind):
    return [c.law.rule for c in ind.candidates]


@pytest.mark.parametrize(("truth", "bundle"), [
    ("C[-voice,+stop] > @1[+voiced] / {m|n} _", "p > b / C[+nasal] _"),
    ("s > h / _ C[+stop]", "s > h / _ C[+stop]"),
])
def test_bundle_proposed(truth, bundle):
    protos, reflexes = _table(truth)
    ind = induce_laws(Cascade("given"), protos, reflexes, seed=1, environments=BOTH)
    hit = [c for c in ind.candidates if c.law.rule == bundle]
    assert hit, _rules(ind)
    assert hit[0].held_out.gained and not hit[0].held_out.broken


def test_bundle_generality_is_on_the_class_scale():
    """C[+nasal] admits exactly the universe's nasal consonants, so it ties
    with the class N in generality as in score."""
    protos, reflexes = _table("C[-voice,+stop] > @1[+voiced] / {m|n} _")
    ind = induce_laws(Cascade("given"), protos, reflexes, seed=1, environments=BOTH)
    gen = {c.law.rule: c.generality for c in ind.candidates}
    assert gen["p > b / C[+nasal] _"] == gen["p > b / N _"]


def test_bundles_alone_have_no_classes():
    protos, reflexes = _table("s > h / _ C[+stop]")
    ind = induce_laws(Cascade("given"), protos, reflexes, seed=1, environments=("bundles",))
    assert "s > h / _ C[+stop]" in _rules(ind)
    assert "s > h / _ S" not in _rules(ind)


def test_default_environments_are_c3():
    protos, reflexes = _table("C[-voice,+stop] > @1[+voiced] / {m|n} _")
    assert DEFAULT_ENVIRONMENTS == ("classes",)
    a = induce_laws(Cascade("given"), protos, reflexes, seed=1)
    assert not any("[" in r for r in _rules(a))
    b = induce_laws(Cascade("given"), protos, reflexes, seed=1, environments=DEFAULT_ENVIRONMENTS)
    assert _rules(a) == _rules(b)


def test_environments_are_checked():
    protos, reflexes = _table("s > h / _ C[+stop]")
    for bad in ((), ("features",)):
        with pytest.raises(ValueError):
            induce_laws(Cascade("given"), protos, reflexes, environments=bad)
