"""probatio item 1: the long-forms runs, scored against the pre-registration.

Runs ``romance_blind.py reconstruct`` and ``score.py --per-set`` for the four
runs (E0, B1, B3, B4) under the three presence rules declared in
docs/v2/bench/long-forms-prereg.md (committed before the fix existed):
``weighted`` (version 1), ``counted`` (version 2) and ``counted-gap`` (the
alternative A), each to ``bench/reconstruction/out/long-forms/<run>-<v>/``;
then the paired bootstrap, the expectations' verdicts, and
``report.md`` and ``summary.json`` there. The report holds aggregates only.

Bootstrap as in blind_runs.py: 10,000 resamples of the scored sets with
replacement, ``random.Random(20261224)``, one draw shared by every quantity
and run; percentile 95% intervals.

    PYTHONPATH=.:scripts/bench/induction python3 \\
        scripts/bench/reconstruction/long_forms_runs.py --collatinus lemmes.la [--skip-runs]
"""

from __future__ import annotations

import argparse
import json
import os
import subprocess
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from blind_runs import RESAMPLES, SEED, bootstrap_indices, fmt, interval  # noqa: E402

HERE = Path(__file__).resolve().parent
OUT = Path("bench/reconstruction/out/long-forms")
RUNS = {"E0": ("expert", "expert"), "B1": ("upgma", "none"), "B3": ("star", "none"),
        "B4": ("star", "infer")}
VERSIONS = {"v1": "weighted", "v2": "counted", "A": "counted-gap"}
METHODS = ("majority", "columns", "sets")


def run(name: str, tree: str, units: str, presence: str, iecor, collatinus) -> None:
    out = OUT / name
    rec = [sys.executable, str(HERE / "romance_blind.py"), "reconstruct", "--tree", tree,
           "--units", units, "--presence", presence, "--run-info", "--out", str(out)]
    sc = [sys.executable, str(HERE / "score.py"), "--out", str(out), "--per-set"]
    if iecor:
        rec += ["--iecor", str(iecor)]
        sc += ["--iecor", str(iecor)]
    if collatinus:
        sc += ["--collatinus", str(collatinus)]
    out.mkdir(parents=True, exist_ok=True)
    env = dict(os.environ)
    with open(out / "reconstruct.log", "w") as log, open(out / "reconstruct.err", "w") as err:
        subprocess.run(rec, check=True, stdout=log, stderr=err, env=env)
    with open(out / "score.log", "w") as log:
        subprocess.run(sc, check=True, stdout=log, env=env)


def load(name: str):
    d = OUT / name
    info = json.loads((d / "run.json").read_text(encoding="utf-8"))
    per = [json.loads(line) for line in (d / "per_set.jsonl").open(encoding="utf-8")]
    scores = json.loads((d / "scores.json").read_text(encoding="utf-8"))
    return info, per, scores


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--iecor", type=Path, default=None)
    ap.add_argument("--collatinus", type=Path, default=None)
    ap.add_argument("--skip-runs", action="store_true", help="score existing run directories")
    a = ap.parse_args()
    names = [f"{r}-{v}" for r in RUNS for v in VERSIONS]
    if not a.skip_runs:
        for r, (tree, units) in RUNS.items():
            for v, presence in VERSIONS.items():
                print(f"run {r}-{v}: tree {tree}, units {units}, presence {presence}",
                      file=sys.stderr)
                run(f"{r}-{v}", tree, units, presence, a.iecor, a.collatinus)
    data = {n: load(n) for n in names}
    sets = [x["set"] for x in data[names[0]][1]]
    for n in names:
        assert [x["set"] for x in data[n][1]] == sets, n
    idx = bootstrap_indices(len(sets))

    def col(n, method, key):
        return np.array([float(x[method][key]) for x in data[n][1]])

    def ned(n, method="sets"):
        return col(n, method, "ned_pr")

    def length(n, method="sets"):
        return col(n, method, "length") - col(n, method, "gold_pr")

    maj = ned(names[0], "majority")
    for n in names:
        assert np.array_equal(ned(n, "majority"), maj), n
    summary: dict = {"scored_sets": len(sets), "resamples": RESAMPLES, "seed": SEED, "runs": {}}
    for n in names:
        info, _, scores = data[n]
        row = {"tree_note": info["tree_note"], "tree_shape_warnings": info["tree_shape_warnings"],
               "reconstruction_sha256": scores["reconstruction_sha256"]}
        for m in METHODS:
            row[m] = {
                "ned_pr": interval(ned(n, m), idx),
                "minus_majority": interval(ned(n, m) - maj, idx),
                "length_minus_gold_pr": interval(length(n, m), idx),
                "length_minus_gold_latin": float((col(n, m, "length")
                                                  - col(n, m, "gold_latin")).mean()),
                "ned_latin": float(col(n, m, "ned_latin").mean()),
                "exact_pr": int(col(n, m, "exact_pr").sum()),
                "mean_abs_length_error_pr": float(np.abs(length(n, m)).mean()),
            }
        row["sets_minus_columns"] = interval(ned(n) - ned(n, "columns"), idx)
        summary["runs"][n] = row

    def d(x, y):
        return interval(ned(x) - ned(y), idx)

    def dl(x, y):
        return interval(length(x) - length(y), idx)

    def positive(t):
        if t[1] > 0:
            return "holds"
        return ("fails (right direction, interval includes zero)" if t[0] > 0
                else "fails (opposite direction)")

    def negative(t):
        return positive((-t[0], -t[2], -t[1]))

    def zero(t):
        return "holds" if t[1] <= 0 <= t[2] else "fails (interval excludes zero)"

    exp = []

    def add(eid, what, t, verdict):
        exp.append({"id": eid, "test": what, "estimate": t, "verdict": verdict(t)})

    for r in RUNS:
        add("L1", f"L({r}v2 − {r}v1)", dl(f"{r}-v2", f"{r}-v1"), negative)
    for r in ("E0", "B3"):
        add("L2", f"length − gold, {r}v2", interval(length(f"{r}-v2"), idx), zero)
    add("L3", "L(B1v2 − B3v2)", dl("B1-v2", "B3-v2"), zero)
    for r in ("E0", "B3", "B4"):
        add({"E0": "N1", "B3": "N2", "B4": "N3"}[r], f"D({r}v2 − {r}v1)",
            d(f"{r}-v2", f"{r}-v1"), zero)
    add("N4", "D(B1v2 − B1v1)", d("B1-v2", "B1-v1"), negative)
    add("N5", "D(B1v2 − B3v2)", d("B1-v2", "B3-v2"), positive)
    for r in RUNS:
        add("N6", f"{r}v2 − majority", interval(ned(f"{r}-v2") - maj, idx), negative)
    for r in RUNS:
        add("A1", f"L({r}A − {r}v2)", dl(f"{r}-A", f"{r}-v2"), negative)
    for r in RUNS:
        add("A2", f"D({r}A − {r}v2)", d(f"{r}-A", f"{r}-v2"), positive)
    for r in RUNS:
        add("A3", f"length − gold, {r}A", interval(length(f"{r}-A"), idx), negative)
    tree_note = []
    for r in RUNS:
        v1 = summary["runs"][f"{r}-v1"]["tree_note"]["tree_driven"]
        v2 = summary["runs"][f"{r}-v2"]["tree_note"]["tree_driven"]
        ok = v2 == 0 if RUNS[r][0] == "star" else v2 < v1
        tree_note.append({"id": "T", "test": f"tree-driven {r}: v1 {v1}, v2 {v2}",
                          "verdict": "holds" if ok else "fails"})
    # the default rule (§2): no D(v2 − v1) positive with an interval excluding zero
    worse = [r for r in RUNS if d(f"{r}-v2", f"{r}-v1")[1] > 0]
    summary["expectations"] = exp
    summary["tree_note_expectation"] = tree_note
    summary["default_rule"] = {"runs where v2 is measurably worse": worse,
                               "Romance part of the rule met": not worse}
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "summary.json").write_text(json.dumps(summary, ensure_ascii=False, indent=1),
                                      encoding="utf-8")
    (OUT / "report.md").write_text(report(summary), encoding="utf-8")
    print(report(summary))


def report(s: dict) -> str:
    lines = [f"# Long-forms runs: {s['scored_sets']} scored sets, {s['resamples']} resamples, "
             f"seed {s['seed']}", "",
             "| run | NED vs PR [95%] | − majority [95%] | length − gold PR [95%] "
             "| mean abs length error | − gold Latin | NED vs Latin | exact PR "
             "| columns NED vs PR | columns length − gold PR | warnings | tree-driven |",
             "|---|---|---|---|---|---|---|---|---|---|---|---|"]
    for n, r in s["runs"].items():
        m, c, td = r["sets"], r["columns"], r["tree_note"]
        by = ", ".join(f"{k} {v}" for k, v in td["tree_driven_by_language"].items())
        lines.append(f"| {n} | {fmt(m['ned_pr'])} | {fmt(m['minus_majority'])} "
                     f"| {fmt(m['length_minus_gold_pr'], 2)} "
                     f"| {m['mean_abs_length_error_pr']:.2f} "
                     f"| {m['length_minus_gold_latin']:+.2f} | {m['ned_latin']:.3f} "
                     f"| {m['exact_pr']} | {c['ned_pr'][0]:.3f} "
                     f"| {fmt(c['length_minus_gold_pr'], 2)} | {r['tree_shape_warnings']} "
                     f"| {td['tree_driven']}{' (' + by + ')' if by else ''} |")
    lines += ["", "| id | test | estimate [95%] | verdict |", "|---|---|---|---|"]
    for e in s["expectations"]:
        digits = 2 if ("L(" in e["test"] or "length" in e["test"]) else 3
        lines.append(f"| {e['id']} | {e['test']} | {fmt(e['estimate'], digits)} "
                     f"| {e['verdict']} |")
    for e in s["tree_note_expectation"]:
        lines.append(f"| {e['id']} | {e['test']} | | {e['verdict']} |")
    lines += ["", f"Default rule, Romance part: {s['default_rule']}", ""]
    return "\n".join(lines)


if __name__ == "__main__":
    main()
