#!/usr/bin/env python3
"""Record and verify shared golden outputs across Python, C CLI, R, and WASM bindings.

Mirrors merkmal/tools/record_bindings.py: one TSV file (tests/golden/bindings.tsv)
pins deterministic outputs for every shared operation across bindings.

Usage:
  python3 tools/record_bindings.py           # write tests/golden/bindings.tsv
  python3 tools/record_bindings.py --check   # verify Python matches tests/golden/bindings.tsv
  python3 tools/record_bindings.py --check --cli /path/to/alteruphono  # also verify C CLI
"""

from __future__ import annotations

import argparse
import csv
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT))

from alteruphono.backward import backward
from alteruphono.derivation import Cascade, Law, check
from alteruphono.features import sound
from alteruphono.forward import forward
from alteruphono.parser import parse_rule, parse_sequence

GOLDEN = ROOT / "tests" / "golden" / "bindings.tsv"

CASES: list[tuple[str, str, str, str]] = [
    ("validate", "p > b / V _ V", "", ""),
    ("validate", "k > tʃ / _ i", "", ""),
    ("validate", ":null: > e / # _ s C", "", ""),
    ("validate", "not a rule", "", ""),
    ("features", "p", "", ""),
    ("features", "a", "", ""),
    ("forward", "p > b / V _ V", "# a p a #", ""),
    ("forward", "k > t / _ i", "# a k i #", ""),
    ("forward", "C > :null: / _ #", "# p a t #", ""),
    ("backward", "p > b / V _ V", "# a b a #", ""),
    ("derive", "k > t / _ i ; t > d / V _ V", "a k i", ""),
    ("derive", "p > b / V _ V | b > v / V _ V", "a p a", ""),
    ("derive", "[block-morpheme] p > b / V _ V | + > :null:", "r e + p u t a", ""),
    ("derive", "[block-morpheme] b > p / _.coda", "s u b + a r k", ""),
    ("antecedents_latent", "e > a / h₂ _ | h₂ > :null:", "a k", "1"),
    ("antecedents_latent", "[block-morpheme] p > b / V _ V | + > :null:", "r e p u t a", "1"),
    ("check", "p > b / V _ V", "a p a", "a b a"),
    ("check", "p > b / V _ V", "a p a", "a p a"),
]


def _parse_laws(spec: str) -> list[Law]:
    laws = []
    for i, raw in enumerate(spec.split("|")):
        r = raw.strip()
        bm = False
        if r.startswith("[block-morpheme]"):
            bm = True
            r = r[len("[block-morpheme]"):].strip()
        laws.append(Law(r, id=f"L{i+1}", block_morpheme=bm))
    return laws


def run_python(op: str, a: str, b: str, c: str) -> str:
    if op == "validate":
        try:
            parse_rule(a)
            return "true"
        except ValueError:
            return "false"
    if op == "features":
        return ",".join(sorted(sound(a).features))
    if op == "forward":
        res = forward(parse_sequence(b), parse_rule(a))
        return " ".join(str(x) for x in res)
    if op == "backward":
        outs = sorted(" ".join(str(x) for x in r) for r in backward(parse_sequence(b), parse_rule(a)))
        return "|".join(outs)
    if op == "derive":
        cas = Cascade("golden", _parse_laws(a))
        return " ".join(cas.derive(b).output)
    if op == "antecedents_latent":
        cas = Cascade("golden", _parse_laws(a))
        ant = cas.antecedents(b, limit=64, allow_latents=True, max_latents=int(c))
        return "|".join(sorted(" ".join(f) for f in ant.forms))
    if op == "check":
        cas = Cascade("golden", _parse_laws(a))
        ch = check(b, cas, c)
        return f"{'true' if ch.regular else 'false'}:{' '.join(ch.derivation.output)}:{len(ch.residue)}"
    raise ValueError(op)


def run_cli(cli_bin: str, op: str, a: str, b: str, c: str, tmpdir: Path) -> str:
    def call(*args: str) -> dict:
        proc = subprocess.run([cli_bin, "--json", *args], capture_output=True, text=True, check=False)
        return json.loads(proc.stdout)

    if op == "validate":
        return "true" if call("validate", a)["valid"] else "false"
    if op == "features":
        return ",".join(sorted(call("features", a)["features"]))
    if op == "forward":
        return call("forward", a, b)["output"]
    if op == "backward":
        return "|".join(sorted(call("backward", a, b)["outputs"]))
    if op == "derive":
        rf = tmpdir / "rules.txt"
        rf.write_text("\n".join(x.strip() for x in a.split("|")) + "\n", encoding="utf-8")
        return call("derive", str(rf), b)["output"]
    if op == "antecedents_latent":
        rf = tmpdir / "rules.txt"
        rf.write_text("\n".join(x.strip() for x in a.split("|")) + "\n", encoding="utf-8")
        return "|".join(sorted(call("antecedents", "--latents", c, str(rf), b)["antecedents"]))
    if op == "check":
        rf = tmpdir / "rules.txt"
        rf.write_text("\n".join(x.strip() for x in a.split("|")) + "\n", encoding="utf-8")
        res = call("check", str(rf), b, c)
        return f"{'true' if res['regular'] else 'false'}:{res['derived']}:{res['residue_count']}"
    raise ValueError(op)


def main() -> int:
    import tempfile

    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--cli", default=None, help="Optional path to compiled C alteruphono CLI binary")
    args = ap.parse_args()

    rows = [(op, a, b, c, run_python(op, a, b, c)) for op, a, b, c in CASES]
    if not args.check:
        GOLDEN.parent.mkdir(parents=True, exist_ok=True)
        with GOLDEN.open("w", newline="", encoding="utf-8") as f:
            w = csv.writer(f, delimiter="\t", lineterminator="\n")
            w.writerow(["op", "arg1", "arg2", "arg3", "expected"])
            w.writerows(rows)
        print(f"Wrote {len(rows)} golden rows to {GOLDEN}")
        return 0

    with GOLDEN.open(newline="", encoding="utf-8") as f:
        expected = [tuple(r) for r in list(csv.reader(f, delimiter="\t"))[1:]]
    if rows != expected:
        print("Python golden mismatch against tests/golden/bindings.tsv", file=sys.stderr)
        return 1
    if args.cli:
        with tempfile.TemporaryDirectory() as td:
            tdp = Path(td)
            for op, a, b, c, exp in expected:
                got = run_cli(args.cli, op, a, b, c, tdp)
                if got != exp:
                    print(f"C CLI mismatch on ({op}, {a}, {b}): got {got!r}, expected {exp!r}", file=sys.stderr)
                    return 1
        print(f"Python + C CLI matched all {len(expected)} golden rows")
    else:
        print(f"Python matched all {len(expected)} golden rows")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
