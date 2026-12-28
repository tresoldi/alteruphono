"""Regression tests for cross-family non-IE & IE showcase cascades and paper_eval."""

from __future__ import annotations

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "bench"))

from paper_eval import (  # noqa: E402
    render_latex,
    render_markdown,
    run_andean_showcase,
    run_bantu_showcase,
    run_diagnostics_summary,
    run_indo_european_showcase,
    run_polynesian_showcase,
    run_sinitic_tonogenesis_showcase,
)


def test_polynesian_chain_shift_chronology_induction_and_uncertainty() -> None:
    s = run_polynesian_showcase()
    assert s["exact_count"] == s["total_count"] == 10
    assert s["chain_shift_k_before_t_established"] is True
    assert s["h_loss_before_fs_established"] is True
    assert s["glot_loss_before_k_established"] is True
    assert s["hala_posterior_candidates"] == 4
    assert s["hala_posterior_entropy_bits"] == 2.0
    assert s["hala_contains_sala_and_fara"] is True
    assert s["induced_top_rule"] == "t > k"
    assert s["induced_held_out_gained"] == 2
    assert s["soundness_rate"] == 1.0


def test_kikuyu_dahls_law() -> None:
    s = run_bantu_showcase()
    assert s["exact_count"] == s["total_count"] == 5
    assert s["dahl_backward_recovers_kotema"] is True
    assert s["soundness_rate"] == 1.0


def test_east_asian_tonogenesis_register_split_and_optional_variation() -> None:
    s = run_sinitic_tonogenesis_showcase()
    assert s["register_split_exact"] is True
    assert s["coda_tonogenesis_exact"] is True
    assert s["opt_pju_prob_fju"] == 0.6
    assert s["opt_pju_prob_pju"] == 0.4
    assert s["opt_entropy_bits"] > 0.9
    assert s["latent_backward_recovers_glottal"] is True
    assert s["register_backward_recovers_voiced"] is True
    assert s["soundness_rate"] == 1.0


def test_andean_cusco_quechua_max_onset() -> None:
    s = run_andean_showcase()
    assert s["exact_count_mo1"] == s["total_count"] == 6
    assert s["exact_count_mo3"] == 2


def test_indo_european_diagnostics_and_renderers() -> None:
    ie = run_indo_european_showcase()
    assert ie["pie_latent_recovers_h2ek"] is True
    assert ie["latin_recovers_morpheme_boundary"] is True
    assert ie["sanskrit_grassmann_exact"] is True
    assert ie["sanskrit_backward_recovers_bhudha"] is True
    assert ie["tuscan_open_closed_unstressed_exact"] is True
    assert ie["soundness_rate"] == 1.0

    diags = run_diagnostics_summary()
    by_rule = {d["rule"]: d for d in diags}
    assert by_rule["p > h"]["telescoped"] is True
    assert by_rule["p > b / V _ V"]["naturalness_prob"] > by_rule["b > p / V _ V"]["naturalness_prob"]
    assert by_rule["p > b / V _ V"]["naturalness_prob"] > by_rule["v > p"]["naturalness_prob"]

    report = {
        "benchmarks": {"c_engine": {"forward_us": 0.21, "backward_us": 1.01, "rules": 801, "pairs": 20000}, "python_forward_us": 2.0},
        "showcases": {
            "polynesian": run_polynesian_showcase(),
            "bantu": run_bantu_showcase(),
            "sinitic": run_sinitic_tonogenesis_showcase(),
            "andean": run_andean_showcase(),
            "indo_european": ie,
        },
        "diagnostics": diags,
    }
    tex = render_latex(report)
    md = render_markdown(report)
    assert "\\begin{table}" in tex and "Oceanic (Polynesian)" in tex and "Andean (Cusco Quechua)" in tex
    assert "Andean (Cusco Quechua)" in md and "b > p / V _ V" in md
