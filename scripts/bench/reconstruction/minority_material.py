"""The minority-material bench case (probatio item 1; docs/v2/bench/long-forms-prereg.md §6).

Hand-built groups where material in a minority of the daughters (a compound
member, a suffix in one clade or in two of six daughters, a second form of
one language) must not be reconstructed, with a control where majority
material must stay. Each input is run through ``reconstruct_by_correspondences``
(its groups pooled) and ``reconstruct_by_columns`` under both method versions;
groups with several forms per language go through ``select_forms`` first.
Exit status 1 if any output differs from the declared one.

    PYTHONPATH=. python3 scripts/bench/reconstruction/minority_material.py
"""

from __future__ import annotations

import json
import sys
import warnings
from pathlib import Path

from alteruphono.comparative import select_forms
from alteruphono.comparative.correspondence import (
    TreeShapeWarning,
    reconstruct_by_columns,
    reconstruct_by_correspondences,
)

CASE = Path(__file__).resolve().parent / "minority-material.json"


def as_tree(t):
    return t if isinstance(t, str) else tuple(as_tree(c) for c in t)


def run(case: dict | None = None) -> list[dict]:
    """One row per group, version and method: the output and the declared one."""
    case = case or json.loads(CASE.read_text(encoding="utf-8"))
    rows = []
    for inp in case["inputs"]:
        tree = as_tree(inp["tree"])
        groups = {g: {lang: f.split() for lang, f in fs.items()}
                  for g, fs in inp["groups"].items()}
        if "several_forms" in inp:
            several = {g: {lang: [f.split() for f in vs] for lang, vs in fs.items()}
                       for g, fs in inp["several_forms"].items()}
            chosen, choices = select_forms(several)
            rows.append({"group": "selection", "method": "select_forms",
                         "output": choices, "expected": inp["expected_selection"]})
            groups.update(chosen)
        for version in (1, 2):
            with warnings.catch_warnings():
                warnings.simplefilter("ignore", TreeShapeWarning)
                an = reconstruct_by_correspondences(groups, tree, version=version)
            for g in groups:
                want = inp["expected"][g][f"version {version}"]
                rows.append({"group": g, "version": version, "method": "sets",
                             "output": " ".join(an.proto_forms[g]), "expected": want})
                cols = reconstruct_by_columns(groups[g], tree, version=version)
                rows.append({"group": g, "version": version, "method": "columns",
                             "output": " ".join(cols), "expected": want})
    return rows


def main() -> int:
    rows = run()
    bad = 0
    for r in rows:
        ok = r["output"] == r["expected"]
        bad += not ok
        tag = f"version {r['version']} {r['method']}" if "version" in r else r["method"]
        print(f"{'ok  ' if ok else 'FAIL'} {r['group']:28} {tag:18} {r['output']}"
              + ("" if ok else f"   (declared: {r['expected']})"))
    print(f"{len(rows) - bad} of {len(rows)} as declared")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
