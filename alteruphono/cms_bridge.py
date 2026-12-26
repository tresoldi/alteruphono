"""Consumer bridge for ``cms-catalogue-v1`` bundles (Academic Index Diachronica).

Reads exported CMS bundles (``manifest.json``, ``claims.jsonl``,
``discovery.jsonl``, ``reviewed-windows.json``) using the Python standard
library only, honoring CMS's strict provenance and refusal rules:

- Parent catalogue claims carry ``execution_authorized=False`` and are never
  parsed or executed as sound laws here.
- Only declared execution cases in ``reviewed-windows.json`` may be replayed
  through alteruphono's native engine.
- Every replay records ``alteruphono.version_info()`` provenance and verifies
  output equality against the reviewed expectation under Unicode NFD
  normalization.
"""

from __future__ import annotations

import hashlib
import json
import unicodedata
from dataclasses import dataclass
from pathlib import Path
from typing import Any

import alteruphono
from alteruphono.forward import forward
from alteruphono.parser import parse_rule, parse_sequence

SUPPORTED_FORMAT = "cms-catalogue-v1"


def _sha256_bytes(raw: bytes) -> str:
    return hashlib.sha256(raw).hexdigest()


def _norm_tokens(tokens: list[str]) -> list[str]:
    return [unicodedata.normalize("NFD", t) for t in tokens]


@dataclass(frozen=True)
class ReplayResult:
    """Outcome of replaying one reviewed local window case in alteruphono."""

    case_id: str
    record_id: str
    rule: str
    scope: str
    input_tokens: list[str]
    output_tokens: list[str]
    expected_tokens: list[str]
    matches_expected: bool
    full_word_derivation: bool
    new_observation_weight: int
    provenance: dict[str, Any]


class CMSCatalogueConsumer:
    """Read-only, integrity-checked consumer of a ``cms-catalogue-v1`` bundle."""

    def __init__(self, bundle_dir: str | Path) -> None:
        self.root = Path(bundle_dir)
        manifest_path = self.root / "manifest.json"
        if not manifest_path.exists():
            raise FileNotFoundError(f"missing manifest.json in {self.root}")
        self.manifest: dict[str, Any] = json.loads(manifest_path.read_text(encoding="utf-8"))
        if self.manifest.get("format") != SUPPORTED_FORMAT:
            raise ValueError(f"unsupported CMS catalogue format: {self.manifest.get('format')!r}")
        self._verify_files()
        self.claims = self._read_jsonl("claims.jsonl")
        self.discovery = (
            self._read_jsonl("discovery.jsonl")
            if "discovery.jsonl" in self.manifest.get("files", {})
            else []
        )
        self.reviewed_windows: dict[str, Any] = (
            json.loads((self.root / "reviewed-windows.json").read_text(encoding="utf-8"))
            if "reviewed-windows.json" in self.manifest.get("files", {})
            else {"records": [], "execution_cases": []}
        )

    def _verify_files(self) -> None:
        for name, info in self.manifest.get("files", {}).items():
            if Path(name).name != name or "/" in name or "\\" in name or name in (".", ".."):
                raise ValueError(f"unsafe bundle file name: {name!r}")
            raw = (self.root / name).read_bytes()
            if len(raw) != info["bytes"] or _sha256_bytes(raw) != info["sha256"]:
                raise ValueError(f"bundle integrity mismatch for {name!r}")

    def _read_jsonl(self, name: str) -> list[dict[str, Any]]:
        path = self.root / name
        return [
            json.loads(line)
            for line in path.read_text(encoding="utf-8").splitlines()
            if line.strip()
        ]

    def discover(
        self,
        *,
        source: str | None = None,
        target: str | None = None,
        context: str | None = None,
        variety: str | None = None,
        status: str | None = None,
        level: str = "claim",
    ) -> list[dict[str, Any]]:
        """Literal substring search over ``discovery.jsonl`` (never parses raw notation)."""
        if level not in {"claim", "atomic_assertion"}:
            raise ValueError("level must be 'claim' or 'atomic_assertion'")

        def contains(needle: str | None, value: str | None) -> bool:
            return needle is None or needle.casefold() in (value or "").casefold()

        return [
            r
            for r in self.discovery
            if r.get("level") == level
            and contains(source, r.get("source"))
            and contains(target, r.get("target"))
            and contains(context, r.get("context"))
            and contains(variety, f"{r.get('source_variety', '')} {r.get('target_variety', '')}")
            and (status is None or r.get("assessment") == status)
        ]

    def execution_case_ids(self) -> list[str]:
        """IDs of declared reviewed local-window cases eligible for replay."""
        return [c["case_id"] for c in self.reviewed_windows.get("execution_cases", [])]

    def replay_window(self, case_id: str) -> ReplayResult:
        """Replay a single declared reviewed window case through alteruphono.

        Refuses unknown case IDs; never executes arbitrary parent claims.
        """
        cases = self.reviewed_windows.get("execution_cases", [])
        case = next((c for c in cases if c["case_id"] == case_id), None)
        if case is None:
            raise ValueError(
                f"unknown reviewed case {case_id!r}; arbitrary rules or parent claims are refused"
            )
        rule = parse_rule(case["rule"])
        seq = parse_sequence(" ".join(case["input_tokens"]))
        out_tokens = [str(elem) for elem in forward(seq, rule)]
        expected = list(case["expected_window_output"])
        matches = _norm_tokens(out_tokens) == _norm_tokens(expected)
        return ReplayResult(
            case_id=case_id,
            record_id=case["record_id"],
            rule=case["rule"],
            scope=case["scope"],
            input_tokens=list(case["input_tokens"]),
            output_tokens=out_tokens,
            expected_tokens=expected,
            matches_expected=matches,
            full_word_derivation=False,
            new_observation_weight=int(case.get("weight_as_new_observation", 0)),
            provenance=alteruphono.version_info(),
        )
