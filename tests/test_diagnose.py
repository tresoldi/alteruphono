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


def test_diagnose_rule_with_change_model(tmp_path: Path) -> None:
    from alteruphono.model import ChangeModel

    try:
        import merkmal
    except ImportError:
        return

    labels = "\t".join(merkmal.vector_labels(system="descriptive"))
    pack = tmp_path / "mini.pack"
    pack.write_text(
        f"alteruphono-change-model\t1\nsystem\tdescriptive\nlabels\t{labels}\n"
        "param\ta_sub\t-1.5\nparam\ta_del\t-2.5\n",
        encoding="utf-8",
    )
    cm = ChangeModel(pack)
    d0 = diagnose_rule("p > b / V _ V")
    d1 = diagnose_rule("p > b / V _ V", model=cm)
    assert d0["has_empirical"] is False
    assert d1["has_empirical"] is True
    assert abs(d1["empirical_eta"] - (-1.5)) < 1e-9
    assert d1["naturalness_prob"] < d0["naturalness_prob"]

    # Class context V _ V must map to representative vowel "a" (not "#"),
    # matching ChangeModel.eta("p", "a", "a", ["b"]) when z:voice assimilation is active.
    cms_pack = ROOT.parent / "cms" / "build" / "models" / "cms-empirical-v1.pack"
    if cms_pack.exists():
        cms_cm = ChangeModel(cms_pack)
        d_pb = diagnose_rule("p > b / V _ V", model=cms_cm)
        d_bp = diagnose_rule("b > p / V _ V", model=cms_cm)
        eta_pb_direct = cms_cm.eta("p", "a", "a", ["b"])[0]
        assert abs(d_pb["empirical_eta"] - eta_pb_direct) < 1e-9
        assert d_pb["empirical_eta"] > d_bp["empirical_eta"]
