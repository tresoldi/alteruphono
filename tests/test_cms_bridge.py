"""Tests for the cms-catalogue-v1 consumer and reviewed-window replay bridge."""

from __future__ import annotations

import hashlib
import json
from pathlib import Path

import pytest

from alteruphono.cms_bridge import CMSCatalogueConsumer


def _make_bundle(tmp_path: Path) -> Path:
    claims = [
        {
            "claim_id": "clm-001",
            "raw_notation": "kt > tː",
            "input_variety": "Latin",
            "output_variety": "Italian",
            "verification_status": "verified",
            "rule_compatibility": {"execution_authorized": False},
        }
    ]
    discovery = [
        {
            "record_id": "clm-001",
            "claim_id": "clm-001",
            "level": "claim",
            "raw_notation": "kt > tː",
            "assessment": "verified",
            "source_variety": "Latin",
            "target_variety": "Italian",
            "source": "kt",
            "target": "tː",
            "context": None,
        }
    ]
    reviewed = {
        "records": [{"record_id": "win-kt", "catalogue_claim_ids": ["clm-001"]}],
        "execution_cases": [
            {
                "case_id": "kt-assim-1",
                "record_id": "win-kt",
                "rule": "k t > tː",
                "scope": "local_window",
                "input_tokens": ["#", "o", "k", "t", "o", "#"],
                "expected_window_output": ["#", "o", "tː", "o", "#"],
                "weight_as_new_observation": 0,
            }
        ],
    }
    files_payload = {
        "claims.jsonl": "\n".join(json.dumps(r) for r in claims) + "\n",
        "discovery.jsonl": "\n".join(json.dumps(r) for r in discovery) + "\n",
        "reviewed-windows.json": json.dumps(reviewed, indent=2) + "\n",
    }
    manifest_files = {}
    for name, text in files_payload.items():
        raw = text.encode("utf-8")
        (tmp_path / name).write_bytes(raw)
        manifest_files[name] = {"bytes": len(raw), "sha256": hashlib.sha256(raw).hexdigest()}
    manifest = {"format": "cms-catalogue-v1", "files": manifest_files}
    (tmp_path / "manifest.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")
    return tmp_path


def test_cms_bridge_discover_and_replay(tmp_path: Path) -> None:
    bundle = _make_bundle(tmp_path)
    consumer = CMSCatalogueConsumer(bundle)
    hits = consumer.discover(source="kt", variety="Italian", status="verified")
    assert len(hits) == 1
    assert hits[0]["claim_id"] == "clm-001"
    assert consumer.execution_case_ids() == ["kt-assim-1"]

    res = consumer.replay_window("kt-assim-1")
    assert res.matches_expected
    assert res.output_tokens == ["#", "o", "tː", "o", "#"]
    assert res.full_word_derivation is False
    assert res.new_observation_weight == 0
    assert res.provenance["merkmal"] == "1.0.0"
    assert res.provenance["merkmal_data_profile"] == "cc-by"


def test_cms_bridge_refuses_unknown_case_and_tampered_file(tmp_path: Path) -> None:
    bundle = _make_bundle(tmp_path)
    consumer = CMSCatalogueConsumer(bundle)
    with pytest.raises(ValueError, match="unknown reviewed case"):
        consumer.replay_window("clm-001")

    (bundle / "claims.jsonl").write_text("tampered\n", encoding="utf-8")
    with pytest.raises(ValueError, match="integrity mismatch"):
        CMSCatalogueConsumer(bundle)
