"""The tied-blocks bench case (method version 3; docs/v2/bench/v3-prereg.md §8).

Hand-built groups where a tie between keeping and dropping material falls
in a block (version 3: the gap) or on a single column (the segment), on a
balanced tree, a star and a caterpillar, and three cases for
``boundaries=True``. Each input is run through
``reconstruct_by_correspondences`` and ``reconstruct_by_columns`` under the
rules its expectations name; ``+`` is removed from the forms except under
``v3 boundaries``. The version-2 bench case (``minority-material.json``) is
also run under version 3, against its declared version-2 outputs. Exit
status 1 if any output differs from the declared one.

    PYTHONPATH=. python3 scripts/bench/reconstruction/tied_blocks.py
"""

from __future__ import annotations

import json
import sys
import warnings
from pathlib import Path

from alteruphono.comparative import select_forms
from alteruphono.comparative.correspondence import (
    ChangeCosts,
    TreeShapeWarning,
    reconstruct_by_columns,
    reconstruct_by_correspondences,
)

HERE = Path(__file__).resolve().parent
CASE = HERE / "tied-blocks.json"
V2_CASE = HERE / "minority-material.json"
RULES = {"v2": ("counted", False), "v3": ("counted-blocks", False),
         "A1": ("counted-languages", False), "A2": ("counted-gap", False),
         "v3 boundaries": ("counted-blocks", True)}


def as_tree(t):
    return t if isinstance(t, str) else tuple(as_tree(c) for c in t)


def _run(groups, tree, rule):
    presence, boundaries = RULES[rule]
    costs = ChangeCosts(presence=presence)
    if not boundaries:
        groups = {g: {lang: [x for x in f if x != "+"] for lang, f in fs.items()}
                  for g, fs in groups.items()}
    with warnings.catch_warnings():
        warnings.simplefilter("ignore", TreeShapeWarning)
        an = reconstruct_by_correspondences(groups, tree, costs, boundaries=boundaries)
    return {g: (" ".join(an.proto_forms[g]),
                " ".join(reconstruct_by_columns(groups[g], tree, costs, boundaries=boundaries)))
            for g in groups}


def run() -> list[dict]:
    rows = []
    case = json.loads(CASE.read_text(encoding="utf-8"))
    for inp in case["inputs"]:
        tree = as_tree(inp["tree"])
        groups = {g: {lang: f.split() for lang, f in fs.items()}
                  for g, fs in inp["groups"].items()}
        rules = sorted({r for e in inp["expected"].values() for r in e})
        for rule in rules:
            out = _run(groups, tree, rule)
            for g, (sets, cols) in out.items():
                want = inp["expected"][g][rule]
                rows.append({"group": g, "rule": rule, "method": "sets", "output": sets,
                             "expected": want})
                rows.append({"group": g, "rule": rule, "method": "columns", "output": cols,
                             "expected": want})
    v2 = json.loads(V2_CASE.read_text(encoding="utf-8"))
    for inp in v2["inputs"]:
        tree = as_tree(inp["tree"])
        groups = {g: {lang: f.split() for lang, f in fs.items()}
                  for g, fs in inp["groups"].items()}
        if "several_forms" in inp:
            several = {g: {lang: [f.split() for f in vs] for lang, vs in fs.items()}
                       for g, fs in inp["several_forms"].items()}
            groups.update(select_forms(several)[0])
        out = _run(groups, tree, "v3")
        for g, (sets, cols) in out.items():
            want = inp["expected"][g]["version 2"]
            rows.append({"group": "v2 case " + g, "rule": "v3", "method": "sets",
                         "output": sets, "expected": want})
            rows.append({"group": "v2 case " + g, "rule": "v3", "method": "columns",
                         "output": cols, "expected": want})
    return rows


def main() -> int:
    rows = run()
    bad = 0
    for r in rows:
        ok = r["output"] == r["expected"]
        bad += not ok
        print(f"{'ok  ' if ok else 'FAIL'} {r['group']:40} {r['rule']:14} {r['method']:8} "
              f"{r['output']}" + ("" if ok else f"   (declared: {r['expected']})"))
    print(f"{len(rows) - bad} of {len(rows)} as declared")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
