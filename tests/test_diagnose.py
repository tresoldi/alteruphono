"""Python & CLI tests for A2: diagnose_rule (naturalness, telescoping, uncertainty)."""

from __future__ import annotations

import json
import subprocess
from pathlib import Path

from alteruphono import diagnose_rule

ROOT = Path(__file__).resolve().parent.parent
CLI = ROOT / "build" / "alteruphono"


def test_diagnose_rule_naturalness_telescoping_and_uncertainty() -> None:
    d_len = diagnose_rule("p > b / V _ V")
    assert d_len["valid"] is True
    assert d_len["direction"] == 1
    assert d_len["likely_telescoped"] is False
    assert d_len["naturalness_prob"] > 0.70
    assert 0.0 <= d_len["uncertainty"] <= 1.0

    d_fort = diagnose_rule("v > p")
    assert d_fort["direction"] == -1
    assert d_fort["naturalness_prob"] < d_len["naturalness_prob"]

    d_tele = diagnose_rule("p > h")
    assert d_tele["likely_telescoped"] is True
    assert "f" in d_tele["suggested_intermediate"]

    d_ks = diagnose_rule("k > s / _ i")
    assert d_ks["likely_telescoped"] is True
    assert "tʃ" in d_ks["suggested_intermediate"]

    d_uncond = diagnose_rule("e > a")
    assert d_uncond["direction"] == 0
    assert d_uncond["uncertainty"] > 0.70


def test_diagnose_rule_cli_json() -> None:
    if not CLI.exists():
        return
    p = subprocess.run(
        [str(CLI), "--json", "diagnose", "p > h"],
        capture_output=True,
        text=True,
        check=True,
    )
    doc = json.loads(p.stdout)
    assert doc["likely_telescoped"] is True
    assert "f" in doc["suggested_intermediate"]
    assert 0.0 < doc["naturalness_prob"] < 1.0
    assert 0.0 <= doc["uncertainty"] <= 1.0
