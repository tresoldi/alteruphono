"""Parity tests verifying C ap_cascade_audit and ap_chronology_infer against Python."""

from __future__ import annotations

from alteruphono import _core, _native
from alteruphono.chronology import infer_chronology
from alteruphono.derivation import Cascade, _ids, _split, audit


def test_c_audit_and_chronology_match_python() -> None:
    protos = {"cup": "k u p p a", "wolf": "l u p u", "rope": "r u p p a", "foot": "p e d e"}
    reflexes = {"cup": "k u p a", "wolf": "l u b o", "rope": "r u p a", "foot": "p e d e"}
    cas = (
        Cascade("West")
        .add("p p > p", id="degemination")
        .add("p > b / V _ V", id="voicing")
        .add("u > o / _ #", id="final-u")
    )
    rows = [(sid, _ids(_split(protos[sid])), _ids(_split(reflexes[sid]))) for sid in sorted(protos)]

    # C cascade_audit vs Python audit
    py_aud = audit(protos, {"West": cas}, {sid: {"West": form} for sid, form in reflexes.items()})
    reg, irreg, law_applied, entries = _native.cascade_audit(_core.context(), cas._native(), rows, 1.0)
    assert reg == sum(1 for c in py_aud.checks.values() if c.regular)
    assert irreg == sum(1 for c in py_aud.checks.values() if not c.regular)
    assert len(entries) == len(protos)
    assert law_applied == [len(py_aud.law_work.get("West", {}).get(law.label, ())) for law in cas.laws]

    # C chronology_infer vs Python infer_chronology
    py_ch = infer_chronology(cas, protos, reflexes)
    given, best, total, opt_n, eval_n, exh, best_ord, precs = _native.chronology_infer(
        _core.context(), cas._native(), rows, 8, 20, 0
    )
    assert (given, best, total, opt_n, eval_n, exh) == (
        py_ch.given_score,
        py_ch.best_score,
        py_ch.total,
        py_ch.optimal_orders,
        py_ch.orders_evaluated,
        py_ch.exhaustive,
    )
    assert len(best_ord) == 3
    # Precedence (degemination=0, voicing=1): voicing before degemination, margin 2, counterfeeding=2
    est = [p for p in precs if p[2]]
    assert len(est) == 1
    earlier, later, is_est, margin, in_given, inter, sup, agn = est[0]
    assert (earlier, later, is_est, margin, in_given) == (1, 0, True, 2, False)
    assert inter == (0, 0, 2, 0)  # 2 counterfeeding sets
    assert sup == ("cup", "rope")
    assert agn == ()
