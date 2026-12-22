"""The C law induction (ap_induce) against its Python reference.

Random reflex tables are made by running random cascades of rules from
alteruphono's own catalogue (resources/sound_changes.tsv) on random words,
with some reflexes then perturbed (a substitution, a deletion or an
insertion), so the residue mixes missing laws with noise. The given cascade
is the true one with laws dropped. alteruphono.induction (C) and
tests/induction_reference.py (the Python it replaced) must give identical
inductions, field by field, on fractional and explicit splits; where one
raises, the other must raise the same exception type.
"""

import math
import random
import sys
from pathlib import Path

import pytest

from alteruphono.derivation import Cascade
from alteruphono.induction import induce_laws
from alteruphono.resources import load_sound_changes

sys.path.insert(0, str(Path(__file__).parent))
import induction_reference as ref  # noqa: E402

INVENTORY = "p t k b d g m n s z f v x h l r j w a e i o u ə ʃ ts ŋ".split()
VOWELS = set("aeiouə")
N_CASES = 120


def _word(rnd):
    out = []
    for _ in range(rnd.randint(1, 3)):
        if rnd.random() < 0.8:
            out.append(rnd.choice(CONS))
        out.append(rnd.choice(sorted(VOWELS)))
        if rnd.random() < 0.3:
            out.append(rnd.choice(CONS))
    return " ".join(out)


CONS = [s for s in INVENTORY if s not in VOWELS]
SLOTS = ["", "", "V", "C", "#", "{a|e}", "V C", "C[-voice]", "V[-high]"]


def _templated(rnd):
    """A conditioned change of a frequent segment, so the stream has laws to find."""
    x = rnd.choice(CONS[:8] + ["a", "e", "o"])
    y = rnd.choice([s for s in INVENTORY if s != x] + [":null:"])
    left, right = rnd.choice(SLOTS), rnd.choice(SLOTS)
    if not left and not right:
        return f"{x} > {y}"
    return f"{x} > {y} / " + " ".join(t for t in (left, "_", right) if t)


def _cascade(rnd, rules, k):
    c = Cascade("truth")
    for i in range(k):
        while True:
            try:
                c.add(_templated(rnd) if rnd.random() < 0.7 else rnd.choice(rules), id=f"l{i}")
                break
            except Exception:  # noqa: BLE001 - an unusable rule: draw again
                continue
    return c


def _perturb(rnd, segs):
    segs = list(segs)
    r = rnd.random()
    i = rnd.randrange(len(segs))
    if r < 0.4:
        segs[i] = rnd.choice(INVENTORY)
    elif r < 0.7 and len(segs) > 1:
        del segs[i]
    else:
        segs.insert(i, rnd.choice(INVENTORY))
    return segs


def _table(rnd, rules):
    """A reflex table and a given cascade missing at least one law that did work."""
    while True:
        truth = _cascade(rnd, rules, rnd.randint(1, 4))
        words, work = [], [0] * len(truth.laws)
        for _ in range(rnd.randint(6, 30)):
            w = _word(rnd)
            try:
                d = truth.derive(w)
            except Exception:  # noqa: BLE001
                continue
            if [s for s in d.output if s != "#"]:
                words.append((w, list(d.output)))
                for k, step in enumerate(d.steps):
                    work[k] += step.changed
        usable = [k for k, n in enumerate(work) if n >= 2]
        if usable or rnd.random() < 0.1:  # a few tables with nothing to find
            break
    drop = rnd.choice(usable) if usable else rnd.randrange(len(truth.laws))
    given = Cascade("given", [law for k, law in enumerate(truth.laws)
                              if k != drop and rnd.random() < 0.8])
    protos, refl = {}, {}
    for i, (w, out) in enumerate(words):
        if rnd.random() < 0.15:
            out = _perturb(rnd, out)
        protos[f"s{i:02d}"] = w
        refl[f"s{i:02d}"] = " ".join(out) if rnd.random() > 0.05 else None
    return given, protos, refl


def _cases():
    rnd = random.Random(20261222)
    rules = [row["RULE"] for row in load_sound_changes()]
    for n in range(N_CASES):
        given, protos, refl = _table(rnd, rules)
        kw = {"min_support": rnd.choice([1, 2, 2, 3]), "top": rnd.choice([1, 3, 5])}
        sids = sorted(s for s in protos if refl.get(s))
        if sids and rnd.random() < 0.3:
            kw["held_out"] = rnd.sample(sids, rnd.randint(0, max(0, len(sids) - 1)))
        else:
            kw["held_out"] = rnd.choice([0, 0.25, 0.3, 0.5])
            kw["seed"] = rnd.randrange(1000)
        yield pytest.param(given, protos, refl, kw, id=f"case{n:03d}")


def _flat(ind):
    def score(s):
        return None if s is None else (s.sets, s.gained, s.broken, s.residue_removed, s.residue_created)

    return (ind.branch, ind.train_sets, ind.held_out_sets, ind.train_regular, ind.held_out_regular,
            ind.examined, ind.uninduced, ind.summary(),
            [(c.law.rule, c.law.id, c.pattern, c.left, c.right, c.generality, c.support,
              score(c.train), score(c.held_out), c.direction, c.tied) for c in ind.candidates])


def _run(fn):
    try:
        return ("ok", _flat(fn()))
    except Exception as e:  # noqa: BLE001 - the type is what is compared
        return ("raise", type(e).__name__)


@pytest.mark.parametrize("given,protos,refl,kw", list(_cases()))
def test_induction_parity(given, protos, refl, kw):
    fast = _run(lambda: induce_laws(given, protos, refl, **kw))
    slow = _run(lambda: ref.induce_laws(given, protos, refl, **kw))
    assert fast == slow


class StubModel:
    def logprob(self, source, left, right, candidates):
        p = 0.5 + 0.4 * math.sin(len(source) + len(left) + 2 * len(right) + len(candidates[1]))
        return [math.log(1 - p), math.log(p)]


def test_direction_parity():
    rnd = random.Random(7)
    rules = [row["RULE"] for row in load_sound_changes()]
    checked = 0
    while checked < 10:
        given, protos, refl = _table(rnd, rules)
        a = _run(lambda: induce_laws(given, protos, refl, held_out=0.3, model=StubModel()))
        b = _run(lambda: ref.induce_laws(given, protos, refl, held_out=0.3, model=StubModel()))
        assert a == b
        checked += a[0] == "ok" and bool(a[1][-1])


def test_cases_exercise_the_search():
    """The stream is not trivial: many cases induce a law."""
    outcomes = [_run(lambda: induce_laws(*p.values[:3], **p.values[3])) for p in _cases()]
    induced = sum(1 for o in outcomes if o[0] == "ok" and o[1][-1])
    assert induced > N_CASES // 3
