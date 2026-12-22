"""Fail if a benchmark report would commit benchmark rules (INDUCTION-PLAN.md §1).

The families' laws come from blindrec's mixture: Index Diachronica rules
(CC BY-NC-SA, never committed) and rules generated from its change model.
A committed report must hold aggregate numbers only. This guard reads every
law of the local families (``bench/induction/out/families-*.jsonl``) and
fails if any of them, whitespace-normalised, occurs in a file to be
committed. It also fails on any line that looks like a rule (``x > y``), so
a report cannot carry rules the local families no longer list.

    python scripts/bench/induction/check_licence.py docs/v2/bench/*.md

Exit status 0: clean; 1: a rule found (printed); 2: no local families, so
the check cannot run (fetch the data and run make_families.py first).
"""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path

OUT = Path("bench/induction/out")
RULE_LIKE = re.compile(r"(?<![|-])\S+ > \S+")


def _norm(text: str) -> str:
    return " ".join(text.split())


def main(paths: list[str]) -> int:
    families = sorted(OUT.glob("families-*.jsonl"))
    if not families:
        print("check_licence: no local families in bench/induction/out; cannot check", file=sys.stderr)
        return 2
    rules = set()
    for f in families:
        for line in f.open(encoding="utf-8"):
            for law in json.loads(line)["laws"]:
                rule = _norm(law["rule"])
                if len(rule) >= 5:
                    rules.add(rule)
    bad = 0
    for p in paths:
        text = Path(p).read_text(encoding="utf-8")
        flat = _norm(text)
        for rule in rules:
            if rule in flat:
                print(f"{p}: contains a benchmark rule: {rule}")
                bad += 1
        for n, line in enumerate(text.splitlines(), 1):
            if RULE_LIKE.search(line):
                print(f"{p}:{n}: looks like a rule: {line.strip()}")
                bad += 1
    if bad:
        return 1
    print(f"check_licence: {len(paths)} file(s) clean against {len(rules)} rules")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
