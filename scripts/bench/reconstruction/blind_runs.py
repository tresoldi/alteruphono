"""probatio item 2: the blind Romance runs, scored against the expectations.

Runs ``romance_blind.py reconstruct`` and ``score.py --per-set`` for each run
declared in docs/v2/bench/romance-blind-expectations.md (committed before any
blind run was scored), each to ``bench/reconstruction/out/blind/<run>/``, then
computes the paired bootstrap and the expectations' verdicts and writes
``bench/reconstruction/out/blind/report.md`` and ``summary.json``. The report
holds aggregates only (means, intervals, counts, trees as language codes and
unit pairs as segments): no IE-CoR form.

Bootstrap: 10,000 resamples of the scored sets (sorted by set id) with
replacement, ``random.Random(20261224)``, one draw of indices shared by every
quantity and run; percentile 95% intervals.

    PYTHONPATH=. python3 scripts/bench/reconstruction/blind_runs.py \
        --collatinus lemmes.la [--skip-runs]
"""

from __future__ import annotations

import argparse
import json
import os
import random
import subprocess
import sys
from pathlib import Path

import numpy as np

from alteruphono.comparative.correspondence import ChangeCosts

HERE = Path(__file__).resolve().parent
OUT = Path("bench/reconstruction/out/blind")
RUNS = {  # run: (tree, units), as declared
    "E0": ("expert", "expert"),
    "B1": ("upgma", "none"),
    "B2": ("upgma", "infer"),
    "B3": ("star", "none"),
    "B4": ("star", "infer"),
    "B5": ("feature", "none"),
    "X1": ("expert", "none"),
    "X2": ("star", "expert"),
    "X3": ("expert", "infer"),
}
METHODS = ("majority", "columns", "sets")
RESAMPLES = 10_000
SEED = 20261224
DECLARED = {  # the bench's declared units, as romance_blind.py states them
    "spa": {("j", "e"), ("w", "e")},
    "ita": {("j", "ɛ"), ("w", "ɔ")},
    "fra": {("w", "a"), ("j", "ɛ"), ("j", "e"), ("ɥ", "i")},
    "ron": {("e̯", "a"), ("o̯", "a"), ("j", "e")},
}
GLIDES = {"j", "w", "ɥ", "e̯", "o̯", "i̯", "u̯"}
COSTS = ChangeCosts(system_name="ipa")


def run(name: str, tree: str, units: str, iecor: Path | None, collatinus: Path | None) -> None:
    out = OUT / name
    env = dict(os.environ)
    # method version 1, as the runs were declared and scored (version 2 became
    # the library's default later: docs/v2/bench/long-forms-results.md)
    rec = [sys.executable, str(HERE / "romance_blind.py"), "reconstruct", "--tree", tree,
           "--units", units, "--presence", "weighted", "--run-info", "--out", str(out)]
    sc = [sys.executable, str(HERE / "score.py"), "--out", str(out), "--per-set"]
    if iecor:
        rec += ["--iecor", str(iecor)]
        sc += ["--iecor", str(iecor)]
    if collatinus:
        sc += ["--collatinus", str(collatinus)]
    out.mkdir(parents=True, exist_ok=True)
    with open(out / "reconstruct.log", "w") as log, open(out / "reconstruct.err", "w") as err:
        subprocess.run(rec, check=True, stdout=log, stderr=err, env=env)
    with open(out / "score.log", "w") as log:
        subprocess.run(sc, check=True, stdout=log, env=env)


def seg_class(s: str) -> str:
    if s in GLIDES:
        return "G"
    return "V" if COSTS.is_vowel(s) else "C"


def units_table(info: dict) -> dict:
    """Inferred units against the declared ones, per language."""
    inferred = {lang: {tuple(p) for p in ps} for lang, ps in info["units"].items()}
    out = {}
    for lang in sorted(set(inferred) | set(DECLARED)):
        inf, dec = inferred.get(lang, set()), DECLARED.get(lang, set())
        extra = sorted(inf - dec)
        cv = [p for p in extra if {seg_class(p[0]), seg_class(p[1])} == {"C", "V"}]
        out[lang] = {
            "declared_inferred": sorted(inf & dec), "declared_missed": sorted(dec - inf),
            "undeclared": extra, "undeclared_consonant_vowel": cv,
        }
    return out


def load(name: str) -> tuple[dict, list[dict], dict]:
    d = OUT / name
    info = json.loads((d / "run.json").read_text(encoding="utf-8"))
    per = [json.loads(line) for line in (d / "per_set.jsonl").open(encoding="utf-8")]
    scores = json.loads((d / "scores.json").read_text(encoding="utf-8"))
    return info, per, scores


def bootstrap_indices(n: int) -> np.ndarray:
    rng = random.Random(SEED)
    return np.array([[rng.randrange(n) for _ in range(n)] for _ in range(RESAMPLES)])


def interval(values: np.ndarray, idx: np.ndarray) -> tuple[float, float, float]:
    """(mean, 2.5th, 97.5th percentile of the resampled means)."""
    boot = values[idx].mean(axis=1)
    return float(values.mean()), float(np.percentile(boot, 2.5)), float(np.percentile(boot, 97.5))


def fmt(t: tuple[float, float, float], d: int = 3) -> str:
    return f"{t[0]:+.{d}f} [{t[1]:+.{d}f}, {t[2]:+.{d}f}]"


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--iecor", type=Path, default=None)
    ap.add_argument("--collatinus", type=Path, default=None)
    ap.add_argument("--skip-runs", action="store_true", help="score existing run directories")
    a = ap.parse_args()
    if not a.skip_runs:
        for name, (tree, units) in RUNS.items():
            print(f"run {name}: tree {tree}, units {units}", file=sys.stderr)
            run(name, tree, units, a.iecor, a.collatinus)

    data = {name: load(name) for name in RUNS}
    sets = [r["set"] for r in data["E0"][1]]
    for name, (_, per, _) in data.items():
        assert [r["set"] for r in per] == sets, name
    n = len(sets)
    idx = bootstrap_indices(n)

    def col(name: str, method: str, key: str) -> np.ndarray:
        return np.array([float(r[method][key]) for r in data[name][1]])

    def length_pr(name: str, method: str) -> np.ndarray:
        return col(name, method, "length") - col(name, method, "gold_pr")

    def length_latin(name: str, method: str) -> np.ndarray:
        return col(name, method, "length") - col(name, method, "gold_latin")

    maj = col("E0", "majority", "ned_pr")
    for name in RUNS:  # majority reads neither tree nor units
        assert np.array_equal(col(name, "majority", "ned_pr"), maj), name

    summary: dict = {"scored_sets": n, "resamples": RESAMPLES, "seed": SEED, "runs": {}}
    for name, (tree, units) in RUNS.items():
        info, _, scores = data[name]
        row = {"tree_option": tree, "units_option": units, "tree": info["tree"],
               "tree_shape_warnings": info["tree_shape_warnings"], "tree_note": info["tree_note"],
               "reconstruction_sha256": scores["reconstruction_sha256"]}
        for m in METHODS:
            row[m] = {
                "ned_pr": interval(col(name, m, "ned_pr"), idx),
                "ned_latin": float(col(name, m, "ned_latin").mean()),
                "exact_pr": int(col(name, m, "exact_pr").sum()),
                "exact_latin": int(col(name, m, "exact_latin").sum()),
                "minus_majority": interval(col(name, m, "ned_pr") - maj, idx),
                "length_minus_gold_pr": interval(length_pr(name, m), idx),
                "length_minus_gold_latin": interval(length_latin(name, m), idx),
                "scores_json_ned_pr": scores["methods"][m]["ned_pr"],
            }
        row["sets_minus_columns"] = interval(
            col(name, "sets", "ned_pr") - col(name, "columns", "ned_pr"), idx)
        if units == "infer":
            row["units"] = units_table(info)
        summary["runs"][name] = row

    def d_ned(x: str, y: str) -> tuple[float, float, float]:
        return interval(col(x, "sets", "ned_pr") - col(y, "sets", "ned_pr"), idx)

    def d_len(x: str, y: str) -> tuple[float, float, float]:
        return interval(length_pr(x, "sets") - length_pr(y, "sets"), idx)

    def positive(t):
        if t[1] > 0:
            return "holds"
        return ("fails (right direction, interval includes zero)" if t[0] > 0
                else "fails (opposite direction)")

    def negative(t):
        return positive((-t[0], -t[2], -t[1]))

    def not_negative(t):
        return "holds" if t[2] >= 0 else "fails (better, interval excludes zero)"

    def includes_zero(t):
        return "holds" if t[1] <= 0 <= t[2] else "fails (interval excludes zero)"

    exp = []

    def add(eid, what, t, verdict):
        exp.append({"id": eid, "test": what, "estimate": t, "verdict": verdict(t)})

    for b in ("B1", "B2", "B3", "B4", "B5"):
        add("X-tree-1", f"D({b} − E0)", d_ned(b, "E0"), positive)
    for x, y in (("B1", "B3"), ("B2", "B4"), ("B5", "B3")):
        add("X-tree-2", f"D({x} − {y})", d_ned(x, y), positive)
    for x, y in (("B1", "B3"), ("B2", "B4"), ("B5", "B3")):
        add("X-len-1", f"L({x} − {y})", d_len(x, y), positive)
    add("X-len-2", "L(E0 − X2)", d_len("E0", "X2"), positive)
    for r in ("E0", "X1", "X3", "B1", "B2", "B5"):
        add("X-len-3", f"length − gold, {r}", interval(length_pr(r, "sets"), idx), positive)
    for x, y in (("B2", "B1"), ("B4", "B3"), ("X3", "X1")):
        add("X-unit-1", f"D({x} − {y})", d_ned(x, y), not_negative)
    add("X-unit-2", "D(X3 − E0)", d_ned("X3", "E0"), positive)
    add("X-unit-3", "D(X1 − E0)", d_ned("X1", "E0"), positive)
    for b in ("B1", "B2", "B3", "B4", "B5"):
        mm = summary["runs"][b]["sets"]["minus_majority"]
        add("X-maj", f"{b} sets − majority", mm, negative)
    for r in RUNS:
        add("X-pool", f"D(sets − columns), {r}", summary["runs"][r]["sets_minus_columns"],
            includes_zero)
    warn = []
    for r in RUNS:
        td = summary["runs"][r]["tree_note"]["tree_driven"]
        star = RUNS[r][0] == "star"
        ok = (td == 0) if star else (td > 0 and (r != "E0" or td == 55))
        warn.append({"id": "X-warn", "test": f"tree_driven {r}", "value": td,
                     "verdict": "holds" if ok else "fails"})

    e0 = col("E0", "sets", "ned_pr")
    gain = (maj - e0)[idx].mean(axis=1)
    share = {}
    for b in ("B4", "B3", "B1", "B2", "B5", "X1", "X2", "X3"):
        v = col(b, "sets", "ned_pr")
        boot = (maj - v)[idx].mean(axis=1) / gain
        point = float((maj - v).mean() / (maj - e0).mean())
        share[b] = (point, float(np.percentile(boot, 2.5)), float(np.percentile(boot, 97.5)))
    summary["expectations"] = exp
    summary["warnings_expectation"] = warn
    summary["share_of_gain"] = share
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "summary.json").write_text(json.dumps(summary, ensure_ascii=False, indent=1),
                                      encoding="utf-8")
    (OUT / "report.md").write_text(report(summary), encoding="utf-8")
    print(report(summary))


def tree_str(t) -> str:
    return t if isinstance(t, str) else "(" + ", ".join(tree_str(c) for c in t) + ")"


def report(s: dict) -> str:
    lines = [f"# Blind Romance runs: {s['scored_sets']} scored sets, {s['resamples']} resamples, "
         f"seed {s['seed']}", ""]
    lines += ["## Runs (sets method)", "",
          "| run | tree | units | NED vs PR [95%] | − majority [95%] | length − gold PR [95%] "
          "| length − gold Latin | NED vs Latin | exact PR | warnings | tree-driven |",
          "|---|---|---|---|---|---|---|---|---|---|---|"]
    for name, r in s["runs"].items():
        m = r["sets"]
        td = r["tree_note"]
        by = ", ".join(f"{k} {v}" for k, v in td["tree_driven_by_language"].items())
        lines.append(f"| {name} | {r['tree_option']} | {r['units_option']} | {fmt(m['ned_pr'])} "
                 f"| {fmt(m['minus_majority'])} | {fmt(m['length_minus_gold_pr'], 2)} "
                 f"| {m['length_minus_gold_latin'][0]:+.2f} | {m['ned_latin']:.3f} "
                 f"| {m['exact_pr']} | {r['tree_shape_warnings']} | {td['tree_driven']}"
                 f"{' (' + by + ')' if by else ''} |")
    lines += ["", "## Columns method and majority", "",
          "| run | columns NED vs PR | columns − majority [95%] | columns length − gold PR "
          "| sets − columns [95%] | majority NED vs PR | majority length − gold PR |",
          "|---|---|---|---|---|---|---|"]
    for name, r in s["runs"].items():
        c, mj = r["columns"], r["majority"]
        lines.append(f"| {name} | {c['ned_pr'][0]:.3f} | {fmt(c['minus_majority'])} "
                 f"| {fmt(c['length_minus_gold_pr'], 2)} | {fmt(r['sets_minus_columns'])} "
                 f"| {mj['ned_pr'][0]:.3f} | {fmt(mj['length_minus_gold_pr'], 2)} |")
    lines += ["", "## Trees and tree notes", "",
          "| run | tree | max depth | sister clades | lone columns | lone kept | tree-driven |",
          "|---|---|---|---|---|---|---|"]
    for name, r in s["runs"].items():
        td = r["tree_note"]
        sc = ", ".join(f"{k} {v}" for k, v in sorted(td["sister_clades"].items()))
        lines.append(f"| {name} | `{tree_str(r['tree'])}` | {td['max_depth']} | {sc} "
                 f"| {td['lone_columns']} | {td['lone_kept']} | {td['tree_driven']} |")
    lines += ["", "## Inferred units", ""]
    for name, r in s["runs"].items():
        if "units" not in r:
            continue
        tot = sum(len(u["undeclared"]) for u in r["units"].values())
        cv = sum(len(u["undeclared_consonant_vowel"]) for u in r["units"].values())
        found = sum(len(u["declared_inferred"]) for u in r["units"].values())
        lines += [f"### {name}: {found} of 11 declared found, {tot} undeclared, "
              f"{cv} of them a consonant and a vowel", "",
              "| language | declared and inferred | declared, missed "
              "| undeclared (C+V marked *) |",
              "|---|---|---|---|"]
        for lang, u in r["units"].items():
            cvs = {tuple(p) for p in u["undeclared_consonant_vowel"]}
            und = ", ".join(("*" if tuple(p) in cvs else "") + "".join(p) for p in u["undeclared"])
            lines.append(f"| {lang} | {', '.join(''.join(p) for p in u['declared_inferred'])} "
                     f"| {', '.join(''.join(p) for p in u['declared_missed'])} | {und} |")
        lines.append("")
    lines += ["## Expectations", "", "| id | test | estimate [95%] | verdict |",
              "|---|---|---|---|"]
    for e in s["expectations"]:
        digits = 2 if ("L(" in e["test"] or "length" in e["test"]) else 3
        est = fmt(e["estimate"], digits)
        lines.append(f"| {e['id']} | {e['test']} | {est} | {e['verdict']} |")
    for e in s["warnings_expectation"]:
        lines.append(f"| {e['id']} | {e['test']} | {e['value']} | {e['verdict']} |")
    lines += ["", "## Share of E0's gain over majority kept", "",
          "| run | share [95%] |", "|---|---|"]
    for b, t in s["share_of_gain"].items():
        lines.append(f"| {b} | {t[0]:.2f} [{t[1]:.2f}, {t[2]:.2f}] |")
    return "\n".join(lines) + "\n"


if __name__ == "__main__":
    main()
