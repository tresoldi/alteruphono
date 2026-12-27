"""Regression tests for A4: cross-family non-IE & IE showcase cascades and paper_eval."""

from __future__ import annotations

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "bench"))

from paper_eval import (  # noqa: E402
    render_latex,
    run_bantu_showcase,
    run_diagnostics_summary,
    run_indo_european_showcase,
    run_polynesian_showcase,
    run_sinitic_tonogenesis_showcase,
)


def test_polynesian_chain_shift_chronology_and_uncertainty() -> None:
    s = run_polynesian_showcase()
    assert s["exact_count"] == s["total_count"] == 8
    assert s["chain_shift_k_before_t_established"] is True
    assert s["hala_contains_sara_and_fara"] is True
    assert s["hala_posterior_entropy_bits"] > 1.5
    assert s["soundness_rate"] == 1.0


def test_bantu_dahls_law_and_spirantization() -> None:
    s = run_bantu_showcase()
    assert s["exact_count"] == s["total_count"] == 6
    assert s["dahl_backward_recovers_keka"] is True
    assert s["soundness_rate"] == 1.0


def test_sinitic_tonogenesis_register_split_and_wen_bai_doublets() -> None:
    s = run_sinitic_tonogenesis_showcase()
    assert s["register_split_exact"] is True
    assert s["coda_tonogenesis_exact"] is True
    assert s["wen_bai_pu_prob_fu"] == 0.6
    assert s["wen_bai_pu_prob_pu"] == 0.4
    assert s["wen_bai_entropy_bits"] > 0.9
    assert s["latent_backward_recovers_glottal"] is True
    assert s["register_backward_recovers_voiced"] is True
    assert s["soundness_rate"] == 1.0


def test_indo_european_and_diagnostics_and_latex_table() -> None:
    ie = run_indo_european_showcase()
    assert ie["pie_latent_recovers_h2ek"] is True
    assert ie["italian_open_vs_closed_exact"] is True
    assert ie["soundness_rate"] == 1.0

    diags = run_diagnostics_summary()
    by_rule = {d["rule"]: d for d in diags}
    assert by_rule["p > h"]["telescoped"] is True
    assert by_rule["p > b / V _ V"]["naturalness_prob"] > by_rule["v > p"]["naturalness_prob"]

    tex = render_latex(
        {
            "benchmarks": {"c_engine": {"forward_us": 0.21, "backward_us": 1.01}},
            "showcases": {
                "polynesian": run_polynesian_showcase(),
                "bantu": run_bantu_showcase(),
                "sinitic": run_sinitic_tonogenesis_showcase(),
                "indo_european": ie,
            },
        }
    )
    assert "\\begin{table}" in tex and "Oceanic (Polynesian)" in tex and "Sino-Tibetan" in tex
