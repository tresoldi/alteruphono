"""The C derivation layer against its pure-Python reference.

Random cascades of rules from alteruphono's own catalogue (resources/
sound_changes.tsv) are run on random words, through alteruphono.derivation
(C) and tests/derivation_reference.py (Python). Derivations, antecedents and
checks must agree exactly; where one side raises, the other must raise the
same exception type.
"""

import random
import sys
from pathlib import Path

import pytest

from alteruphono import derivation as fast
from alteruphono.resources import load_sound_changes

sys.path.insert(0, str(Path(__file__).parent))
import derivation_reference as ref  # noqa: E402

INVENTORY = "p t k b d g m n s z f v x h l r j w a e i o u ə ʃ tʃ ts ŋ ɲ".split()
N_CASES = 400


def _rules():
    """(rule, its catalogue test input): the input is a word the rule applies to."""
    return [(row["RULE"], row.get("TEST_ANTE") or "") for row in load_sound_changes()]


def _run(fn):
    try:
        return ("ok", fn())
    except Exception as e:  # noqa: BLE001 - the type is what is compared
        return ("raise", type(e).__name__)


def _cases():
    rnd = random.Random(20261221)
    rules = _rules()
    out = []
    while len(out) < N_CASES:
        picked = rnd.sample(rules, rnd.randint(1, 4))
        laws = [r for r, _ in picked]
        try:
            for r in laws:
                ref.Law(r)
        except Exception:  # noqa: BLE001 - a catalogue rule the parser refuses
            continue
        tests = [t for _, t in picked if t.strip(" #")]
        words = [rnd.choice(tests) if tests else "a", rnd.choice(tests) if tests else "a",
                 " ".join(rnd.choice(INVENTORY) for _ in range(rnd.randint(1, 6)))]
        out.append((laws, words))
    return out


@pytest.fixture(scope="module")
def cases():
    return _cases()


def _pair(laws):
    c_fast, c_ref = fast.Cascade("t"), ref.Cascade("t")
    for k, r in enumerate(laws):
        c_fast.add(r, id=f"l{k}")
        c_ref.add(r, id=f"l{k}")
    return c_fast, c_ref


def test_derivations_agree(cases):
    n = 0
    for laws, words in cases:
        cf, cr = _pair(laws)
        for w in words:
            a = _run(lambda: [(s.before, s.after) for s in cf.derive(w).steps])
            b = _run(lambda: [(s.before, s.after) for s in cr.derive(w).steps])
            assert a == b, (laws, w)
            n += 1
    assert n == 3 * N_CASES


def test_antecedents_agree(cases):
    disagreements = []
    for k, (laws, words) in enumerate(cases):
        cf, cr = _pair(laws)
        w = cr.derive(words[0])
        reflex = " ".join(w.output) if w.output else words[0]
        limit = (3, 50)[k % 2]

        def run(c):
            ants = c.antecedents(reflex, limit=limit)
            return ants.forms, ants.complete

        a, b = _run(lambda: run(cf)), _run(lambda: run(cr))
        if a != b:
            disagreements.append((laws, reflex, a, b))
    assert not disagreements, disagreements[:3]


def test_checks_agree(cases):
    rnd = random.Random(7)
    for laws, words in cases:
        cf, cr = _pair(laws)
        att = " ".join(rnd.choice(INVENTORY) for _ in range(rnd.randint(1, 6)))
        a = _run(lambda: [(r.position, r.derived, r.attested, r.left, r.right) for r in fast.check(words[1], cf, att).residue])
        b = _run(lambda: [(r.position, r.derived, r.attested, r.left, r.right) for r in ref.check(words[1], cr, att).residue])
        assert a == b, (laws, words[1], att)


def test_cases_exercise_the_laws(cases):
    """Guard against a vacuous comparison: most cases must make a law fire."""
    fired = sum(bool(_pair(laws)[0].derive(words[0]).applied) for laws, words in cases)
    assert fired > N_CASES // 2
