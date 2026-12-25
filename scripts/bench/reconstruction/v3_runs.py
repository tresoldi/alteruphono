"""Method version 3: the runs, scored against the pre-registration.

docs/v2/bench/v3-prereg.md (committed before any code of version 3) declares
everything this script runs and scores:

* Romance: E0, B1, B3, B4, B5 under versions 1, 2, 3 and the alternatives A1
  (ties to the language count) and A2 (ties to the gap), through
  ``romance_blind.py reconstruct`` and ``score.py --per-set``, each to
  ``bench/reconstruction/out/v3/<run>-<rule>/``; paired bootstrap as in
  blind_runs.py (10,000 resamples, ``random.Random(20261224)``, one draw);
* synthetic deep families (``deep_families.py``), evaluation seeds 1001 to
  1010, both regimes, on the true tree, the UPGMA-NED tree of the reflexes and
  the star, under the same five rules and version 3 with ``boundaries=True``;
  the column-wise majority and the modal form beside; paired bootstrap per
  regime (``numpy.random.default_rng(20261224)``), and over both regimes for
  UPGMA;
* the pooling family (``make_sparse_family``, seeds 2001 to 2010): sets
  against columns under versions 2 and 3 on the true tree;
* the seen reflexes (``--lexibank DIR``, walworthpolynesian and yanglalo,
  proto-languages dropped as read; descriptive): column decisions under
  versions 2, 3, A1 and A2 on the star and UPGMA-NED trees, and the
  Polynesian example (set 48) under each rule and with boundaries.

Writes ``report.md`` and ``summary.json`` to ``bench/reconstruction/out/v3/``
(aggregates only; the example's reconstructions are the only forms).

    PYTHONPATH=.:scripts/bench/induction python3 scripts/bench/reconstruction/v3_runs.py \\
        --collatinus lemmes.la --lexibank DIR [--skip-romance-runs] [--jobs 6]
"""

from __future__ import annotations

import argparse
import json
import os
import statistics
import subprocess
import sys
import warnings
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
import deep_families as df  # noqa: E402
from blind_runs import bootstrap_indices, fmt, interval  # noqa: E402

HERE = Path(__file__).resolve().parent
OUT = Path("bench/reconstruction/out/v3")
LONG_FORMS = Path("bench/reconstruction/out/long-forms")
RUNS = {"E0": ("expert", "expert"), "B1": ("upgma", "none"), "B3": ("star", "none"),
        "B4": ("star", "infer"), "B5": ("feature", "none")}
RULES = {"v1": "weighted", "v2": "counted", "v3": "counted-blocks", "A1": "counted-languages",
         "A2": "counted-gap"}
SYN_RULES = [*RULES, "v3b"]  # v3b: version 3 with boundaries=True
EVAL_SEEDS = range(1001, 1011)
SPARSE_SEEDS = range(2001, 2011)
TREES = ("true", "upgma", "star")
REGIMES = ("loss", "gain")


# -- Romance -------------------------------------------------------------------

def romance_run(name, tree, units, presence, collatinus):
    out = OUT / name
    rec = [sys.executable, str(HERE / "romance_blind.py"), "reconstruct", "--tree", tree,
           "--units", units, "--presence", presence, "--run-info", "--out", str(out)]
    sc = [sys.executable, str(HERE / "score.py"), "--out", str(out), "--per-set"]
    if collatinus:
        sc += ["--collatinus", str(collatinus)]
    out.mkdir(parents=True, exist_ok=True)
    with open(out / "reconstruct.log", "w") as log, open(out / "reconstruct.err", "w") as err:
        subprocess.run(rec, check=True, stdout=log, stderr=err, env=dict(os.environ))
    with open(out / "score.log", "w") as log:
        subprocess.run(sc, check=True, stdout=log, env=dict(os.environ))


def romance(collatinus, skip_runs: bool) -> dict:
    names = [f"{r}-{v}" for r in RUNS for v in RULES]
    if not skip_runs:
        for r, (tree, units) in RUNS.items():
            for v, presence in RULES.items():
                print(f"romance {r}-{v}", file=sys.stderr, flush=True)
                romance_run(f"{r}-{v}", tree, units, presence, collatinus)
    data = {}
    for n in names:
        d = OUT / n
        data[n] = (json.loads((d / "run.json").read_text(encoding="utf-8")),
                   [json.loads(x) for x in (d / "per_set.jsonl").open(encoding="utf-8")],
                   json.loads((d / "scores.json").read_text(encoding="utf-8")))
    sets = [x["set"] for x in data[names[0]][1]]
    idx = bootstrap_indices(len(sets))

    def col(n, m, k):
        return np.array([float(x[m][k]) for x in data[n][1]])

    def ned(n, m="sets"):
        return col(n, m, "ned_pr")

    def length(n, m="sets"):
        return col(n, m, "length") - col(n, m, "gold_pr")

    maj = ned(names[0], "majority")
    res: dict = {"scored_sets": len(sets), "runs": {}, "tests": {}}
    for n in names:
        info, _, scores = data[n]
        res["runs"][n] = {
            "ned_pr": interval(ned(n), idx), "minus_majority": interval(ned(n) - maj, idx),
            "length_minus_gold_pr": interval(length(n), idx),
            "mean_abs_length_error_pr": float(np.abs(length(n)).mean()),
            "exact_pr": int(col(n, "sets", "exact_pr").sum()),
            "columns_ned_pr": float(ned(n, "columns").mean()),
            "columns_length_minus_gold_pr": float(length(n, "columns").mean()),
            "sets_minus_columns": interval(ned(n) - ned(n, "columns"), idx),
            "tree_driven": info["tree_note"]["tree_driven"],
            "tree_driven_by_language": info["tree_note"]["tree_driven_by_language"],
            "warnings": info["tree_shape_warnings"],
            "sha256": scores["reconstruction_sha256"]}
    t = res["tests"]
    for r in RUNS:
        t[f"D({r}v3 − {r}v2)"] = interval(ned(f"{r}-v3") - ned(f"{r}-v2"), idx)
        t[f"L({r}v3 − {r}v2)"] = interval(length(f"{r}-v3") - length(f"{r}-v2"), idx)
        t[f"D({r}A1 − {r}v2)"] = interval(ned(f"{r}-A1") - ned(f"{r}-v2"), idx)
        t[f"D({r}A2 − {r}v2)"] = interval(ned(f"{r}-A2") - ned(f"{r}-v2"), idx)
        t[f"L({r}A1 − {r}v2)"] = interval(length(f"{r}-A1") - length(f"{r}-v2"), idx)
    same = {}
    for r in ("B3", "B4"):
        a = (OUT / f"{r}-A1" / "reconstruction.jsonl").read_bytes()
        b = (OUT / f"{r}-v2" / "reconstruction.jsonl").read_bytes()
        same[r] = a == b
    res["A1 equals v2 on the stars (reconstruction.jsonl)"] = same
    repro = {}
    for r in ("E0", "B1", "B3", "B4"):
        for mine, theirs in (("v1", "v1"), ("v2", "v2"), ("A2", "A")):
            old = LONG_FORMS / f"{r}-{theirs}" / "reconstruction.jsonl"
            if old.exists():
                new = (OUT / f"{r}-{mine}" / "reconstruction.jsonl").read_bytes()
                repro[f"{r}-{mine} = long-forms {r}-{theirs}"] = new == old.read_bytes()
    res["reproduction against the long-forms runs"] = repro
    return res


# -- synthetic -----------------------------------------------------------------

def _ned(a, b):
    from alteruphono.comparative.blind import form_distance
    return form_distance(a, b) if (a or b) else 0.0


def _modal(forms):
    from collections import Counter

    from alteruphono.comparative.blind import form_distance
    c = Counter(tuple(f) for f in forms.values())
    top = max(c.values())
    tied = sorted(f for f, k in c.items() if k == top)
    if len(tied) == 1:
        return list(tied[0])
    others = list(forms.values())
    return list(min(tied, key=lambda f: (statistics.mean(form_distance(f, o) for o in others), f)))


def _reconstruct(forms, marked, tree, rule):
    from alteruphono.comparative.correspondence import (
        ChangeCosts,
        reconstruct_by_columns,
        reconstruct_by_correspondences,
    )
    boundaries = rule == "v3b"
    costs = ChangeCosts(presence=RULES["v3" if boundaries else rule])
    src = marked if boundaries else forms
    with warnings.catch_warnings():
        warnings.simplefilter("ignore")
        an = reconstruct_by_correspondences(src, tree, costs, boundaries=boundaries)
    cols = {c: reconstruct_by_columns(src[c], tree, costs, boundaries=boundaries) for c in src}
    return an.proto_forms, cols, an.tree_note.tree_driven


def synthetic_family(job):
    """Per-set NED and length of every rule, tree and baseline, for one family."""
    regime, seed = job
    from alteruphono.comparative import reconstruct_proto
    from alteruphono.comparative.blind import infer_tree
    fam = df.make_sparse_family(seed) if regime == "sparse" else df.make_family(seed, regime)
    forms, marked = fam.forms(), fam.forms(boundaries=True)
    sets = sorted(forms)
    gold = fam.proto
    rows: dict = {"sets": [f"{regime}-{seed}-{c}" for c in sets], "values": {}, "notes": {}}

    def put(key, rec):
        rows["values"][key + " ned"] = [_ned([s for s in rec[c] if s], gold[c]) for c in sets]
        rows["values"][key + " len"] = [len([s for s in rec[c] if s]) - len(gold[c]) for c in sets]

    if regime == "sparse":
        trees = {"true": fam.tree}
        rules = ["v2", "v3"]
    else:
        trees = {"true": fam.tree, "upgma": infer_tree(forms, method="upgma", distance="ned"),
                 "star": tuple(sorted({x for g in forms.values() for x in g}))}
        rules = SYN_RULES
        put("majority", {c: reconstruct_proto(forms[c], method="majority") for c in sets})
        put("modal", {c: _modal(forms[c]) for c in sets})
    for tname, tree in trees.items():
        for rule in rules:
            sets_rec, cols_rec, driven = _reconstruct(forms, marked, tree, rule)
            put(f"{tname} {rule} sets", sets_rec)
            put(f"{tname} {rule} columns", cols_rec)
            rows["notes"][f"{tname} {rule} tree-driven"] = driven
            rows["values"][f"{tname} {rule} sets rec"] = [" ".join(sets_rec[c]) for c in sets]
    return regime, seed, rows


def boot(n: int) -> np.ndarray:
    """10,000 resamples of n sets from a fresh generator (seed 20261224)."""
    return np.random.default_rng(20261224).integers(0, n, (10000, n), dtype=np.int32)


def synthetic(jobs: int, smoke: bool = False) -> dict:
    seeds, sparse = (range(1, 3), range(1, 3)) if smoke else (EVAL_SEEDS, SPARSE_SEEDS)
    todo = [(r, s) for r in REGIMES for s in seeds] + [("sparse", s) for s in sparse]
    with ProcessPoolExecutor(max_workers=jobs) as ex:
        results = list(ex.map(synthetic_family, todo))
    by_regime: dict = {}
    for regime, _seed, rows in sorted(results, key=lambda x: (x[0], x[1])):
        agg = by_regime.setdefault(regime, {"sets": [], "values": {}, "notes": {}})
        agg["sets"] += rows["sets"]
        for k, v in rows["values"].items():
            agg["values"].setdefault(k, []).extend(v)
        for k, v in rows["notes"].items():
            agg["notes"][k] = agg["notes"].get(k, 0) + v
    res: dict = {"regimes": {}, "tests": {}}
    arrays = {}
    for regime, agg in by_regime.items():
        n = len(agg["sets"])
        idx = boot(n)
        vals = {k: np.array(v, dtype=float) for k, v in agg["values"].items() if not
                k.endswith(" rec")}
        arrays[regime] = vals
        row = {"sets": n, "families": len({s.rsplit("-", 1)[0] for s in agg["sets"]}),
               "measures": {k: interval(v, idx) for k, v in sorted(vals.items())},
               "tree-driven": agg["notes"]}
        t = {}
        trees = ("true",) if regime == "sparse" else TREES
        for tree in trees:
            def d(x, y, kind="ned", tree=tree, vals=vals, idx=idx):
                return interval(vals[f"{tree} {x} sets {kind}"] - vals[f"{tree} {y} sets {kind}"],
                                idx)
            if regime == "sparse":
                for v in ("v2", "v3"):
                    t[f"D(sets − columns), {v}"] = interval(
                        vals[f"true {v} sets ned"] - vals[f"true {v} columns ned"], idx)
                continue
            t[f"D(v3 − v2), {tree}"] = d("v3", "v2")
            t[f"L(v3 − v2), {tree}"] = d("v3", "v2", "len")
            t[f"D(A1 − v2), {tree}"] = d("A1", "v2")
            t[f"D(A2 − v2), {tree}"] = d("A2", "v2")
            t[f"D(v3 − A1), {tree}"] = d("v3", "A1")
            t[f"D(v3 − A2), {tree}"] = d("v3", "A2")
            t[f"D(v3b − v3), {tree}"] = d("v3b", "v3")
            t[f"D(v3 − v1), {tree}"] = d("v3", "v1")
            t[f"v3 − modal, {tree}"] = interval(vals[f"{tree} v3 sets ned"] - vals["modal ned"],
                                                idx)
            t[f"v2 − modal, {tree}"] = interval(vals[f"{tree} v2 sets ned"] - vals["modal ned"],
                                                idx)
            t[f"D(sets − columns), v3, {tree}"] = interval(
                vals[f"{tree} v3 sets ned"] - vals[f"{tree} v3 columns ned"], idx)
            a1 = agg["values"][f"{tree} A1 sets rec"]
            v2 = agg["values"][f"{tree} v2 sets rec"]
            t[f"A1 reconstructions equal v2's, {tree}"] = sum(x == y for x, y in zip(a1, v2,
                                                                                       strict=True))
        res["regimes"][regime] = row
        res["tests"][regime] = t
    pooled = {k: np.concatenate([arrays["loss"][k], arrays["gain"][k]])
              for k in arrays["loss"]}
    idx = boot(len(pooled["upgma v3 sets ned"]))
    res["tests"]["pooled"] = {
        "D(v3 − v2), upgma": interval(pooled["upgma v3 sets ned"] - pooled["upgma v2 sets ned"],
                                      idx)}
    return res


# -- seen reflexes (descriptive) ------------------------------------------------

def seen(root: Path) -> dict:
    import long_forms_diagnosis as lfd

    from alteruphono.comparative.blind import infer_tree
    from alteruphono.comparative.correspondence import (
        GAP,
        ChangeCosts,
        _column_choice,
        _unmarked,
        align_forms,
        block_columns,
        column_environments,
        costs_for,
        reconstruct_by_columns,
        tree_languages,
    )
    out = {}
    for name in lfd.LEXIBANK:
        if not (root / name).exists():
            continue
        data = lfd.load_lexibank(root / name)
        raw = {k: {lang: v[0] for lang, v in g.items()} for k, g in data["sets"].items()}
        raw = {k: g for k, g in raw.items() if len(g) >= 2}
        groups = {k: {lang: [s for s in f if s != "+"] for lang, f in g.items()}
                  for k, g in raw.items()}
        trees = {"star": tuple(sorted({lang for g in groups.values() for lang in g})),
                 "upgma": infer_tree(groups, method="upgma", distance="ned")}
        res: dict = {"sets": len(groups)}
        for tname, tree in trees.items():
            langs = tree_languages(tree)
            kept = {r: 0 for r in ("v2", "v3", "A1", "A2")}
            excess = {r: [] for r in kept}
            for k in sorted(groups):
                al = align_forms(groups[k], ChangeCosts(), tree)
                env = column_environments(al, ChangeCosts())
                blocks = block_columns(al)
                med = statistics.median(len(f) for f in groups[k].values())
                for r in kept:
                    costs = ChangeCosts(presence=RULES[r])
                    n = 0
                    for i, e in enumerate(env):
                        leaves = {lang: (_unmarked(al[lang][i]) if lang in al else None)
                                  for lang in langs}
                        n += _column_choice(tree, leaves, costs_for(e, costs), i in blocks) != GAP
                    kept[r] += n
                    excess[r].append(n - med)
            res[tname] = {"kept columns per set": {r: round(v / len(groups), 3)
                                                   for r, v in kept.items()},
                          "kept columns, v2 minus v3": kept["v2"] - kept["v3"],
                          "mean length minus median reflex length": {
                              r: round(statistics.mean(v), 3) for r, v in excess.items()}}
        if name == "walworthpolynesian" and "48" in groups:
            ex = {}
            for tname, tree in trees.items():
                row = {}
                for r in ("v2", "v3", "A1", "A2"):
                    row[r] = " ".join(reconstruct_by_columns(groups["48"], tree,
                                                             ChangeCosts(presence=RULES[r])))
                row["v3 boundaries"] = " ".join(reconstruct_by_columns(
                    raw["48"], tree, ChangeCosts(presence="counted-blocks"), boundaries=True))
                ex[tname] = row
            res["example set 48"] = ex
        out[name] = res
    return out


# -- expectations ----------------------------------------------------------------

def neg(t):
    return "holds" if t[2] < 0 else ("fails (right direction, interval includes zero)"
                                     if t[0] < 0 else "fails (opposite direction)")


def pos(t):
    return "holds" if t[1] > 0 else ("fails (right direction, interval includes zero)"
                                     if t[0] > 0 else "fails (opposite direction)")


def zero(t):
    return "holds" if t[1] <= 0 <= t[2] else "fails (interval excludes zero)"


def not_pos(t):
    return "holds" if not t[1] > 0 else "fails (positive, interval excludes zero)"


def expectations(rom: dict | None, syn: dict, lex: dict | None, bench_ok: bool) -> list[dict]:
    exp = []

    def add(eid, test, est, verdict):
        exp.append({"id": eid, "test": test, "estimate": est, "verdict": verdict})

    for reg in REGIMES:
        t = syn["tests"][reg]
        for tree in TREES:
            add("S1", f"L(v3 − v2), {reg}, {tree}", t[f"L(v3 − v2), {tree}"],
                neg(t[f"L(v3 − v2), {tree}"]))
    add("S2", "D(v3 − v2), gain, upgma", syn["tests"]["gain"]["D(v3 − v2), upgma"],
        neg(syn["tests"]["gain"]["D(v3 − v2), upgma"]))
    for reg, tree in (("loss", "true"), ("gain", "true"), ("loss", "upgma"), ("loss", "star"),
                      ("gain", "star")):
        e = syn["tests"][reg][f"D(v3 − v2), {tree}"]
        add("S3", f"D(v3 − v2), {reg}, {tree}", e, zero(e))
    e = syn["tests"]["pooled"]["D(v3 − v2), upgma"]
    add("S4", "D(v3 − v2), both regimes, upgma", e, neg(e))
    for reg, tree, sign in (("loss", "true", neg), ("gain", "true", neg), ("loss", "upgma", neg),
                            ("loss", "star", neg), ("gain", "upgma", pos), ("gain", "star", pos)):
        e = syn["tests"][reg][f"v3 − modal, {tree}"]
        add("S5", f"v3 − modal, {reg}, {tree}", e, sign(e))
    for reg in REGIMES:
        t = syn["tests"][reg]
        for tree in ("true", "upgma"):
            add("S6", f"D(A1 − v2), {reg}, {tree}", t[f"D(A1 − v2), {tree}"],
                pos(t[f"D(A1 − v2), {tree}"]))
        n = syn["regimes"][reg]["sets"]
        same = t["A1 reconstructions equal v2's, star"]
        add("S6", f"A1 = v2 on the star, {reg}", (same, n, n),
            "holds" if same == n else "fails")
    for reg in REGIMES:
        for tree in TREES:
            e = syn["tests"][reg][f"D(A2 − v2), {tree}"]
            add("S7", f"D(A2 − v2), {reg}, {tree}", e, pos(e))
    for reg in REGIMES:
        for alt in ("A1", "A2"):
            e = syn["tests"][reg][f"D(v3 − {alt}), upgma"]
            add("S8", f"D(v3 − {alt}), {reg}, upgma", e, neg(e))
    for reg in REGIMES:
        for tree in TREES:
            e = syn["tests"][reg][f"D(v3b − v3), {tree}"]
            add("B1", f"D(v3 boundaries − v3), {reg}, {tree}", e, not_pos(e))
    e = syn["tests"]["gain"]["D(v3b − v3), upgma"]
    add("B1", "D(v3 boundaries − v3), gain, upgma, negative", e, neg(e))
    for v in ("v3", "v2"):
        e = syn["tests"]["sparse"][f"D(sets − columns), {v}"]
        add("PO1", f"D(sets − columns), sparse family, {v}", e, neg(e))
    if rom:
        t = rom["tests"]
        for r in RUNS:
            add("RL", f"L({r}v3 − {r}v2)", t[f"L({r}v3 − {r}v2)"], neg(t[f"L({r}v3 − {r}v2)"]))
        for r in RUNS:
            add("RN", f"D({r}v3 − {r}v2)", t[f"D({r}v3 − {r}v2)"], zero(t[f"D({r}v3 − {r}v2)"]))
        for r in RUNS:
            e = rom["runs"][f"{r}-v3"]["minus_majority"]
            add("RM", f"{r}v3 − majority", e, neg(e))
        for r in ("B3", "B4"):
            ok = rom["A1 equals v2 on the stars (reconstruction.jsonl)"][r]
            add("RA1", f"{r}: A1 output = v2 output", None, "holds" if ok else "fails")
        for r in ("E0", "B1", "B5"):
            add("RA1", f"D({r}A1 − {r}v2)", t[f"D({r}A1 − {r}v2)"], zero(t[f"D({r}A1 − {r}v2)"]))
        for r in ("B1", "B3", "B4", "B5"):
            add("RA2", f"D({r}A2 − {r}v2)", t[f"D({r}A2 − {r}v2)"], pos(t[f"D({r}A2 − {r}v2)"]))
        for r in RUNS:
            v2, v3 = rom["runs"][f"{r}-v2"]["tree_driven"], rom["runs"][f"{r}-v3"]["tree_driven"]
            ok = v3 == 0 if RUNS[r][0] == "star" else v3 <= v2
            add("T", f"tree-driven {r}: v2 {v2}, v3 {v3}", None, "holds" if ok else "fails")
        ok = all(rom["reproduction against the long-forms runs"].values())
        add("R", "v1, v2, A2 = the long-forms runs' v1, v2, A (E0, B1, B3, B4)", None,
            "holds" if ok and rom["reproduction against the long-forms runs"] else "fails")
    if lex:
        want = {("walworthpolynesian", "star"): 171, ("walworthpolynesian", "upgma"): 320,
                ("yanglalo", "star"): 103, ("yanglalo", "upgma"): 659}
        for (name, tree), w in want.items():
            if name in lex:
                got = lex[name][tree]["kept columns, v2 minus v3"]
                add("P1", f"{name} {tree}: columns v2 − v3 = {w}", got,
                    "holds" if got == w else f"fails ({got})")
        if "walworthpolynesian" in lex:
            ex = lex["walworthpolynesian"]["example set 48"]
            want = {"upgma": {"v3": "n n a m u", "A1": "n a m u", "A2": "a m u",
                              "v3 boundaries": "n n a m u"},
                    "star": {r: "n a m u" for r in ("v2", "v3", "A1", "A2", "v3 boundaries")}}
            for tree, rows in want.items():
                for r, w in rows.items():
                    got = ex[tree][r]
                    add("P2", f"set 48, {tree}, {r}: {w}", got,
                        "holds" if got == w else f"fails ({got})")
    add("bench", "tied-blocks.json and minority-material.json under v3", None,
        "holds" if bench_ok else "fails")
    return exp


def default_rule(rom, syn, bench_ok) -> dict:
    worse_rom = [r for r in RUNS if rom and rom["tests"][f"D({r}v3 − {r}v2)"][1] > 0]
    worse_syn = [f"{reg} {tree}" for reg in REGIMES for tree in TREES
                 if syn["tests"][reg][f"D(v3 − v2), {tree}"][1] > 0]
    s4 = syn["tests"]["pooled"]["D(v3 − v2), upgma"][2] < 0
    return {"Romance runs where v3 is measurably worse": worse_rom,
            "synthetic configurations where v3 is measurably worse": worse_syn,
            "S4 (better on UPGMA, both regimes)": s4, "bench cases as declared": bench_ok,
            "version 3 becomes the default": bool(rom) and not worse_rom and not worse_syn
            and s4 and bench_ok}


def report(s: dict) -> str:
    lines = ["# Method version 3 runs", ""]
    rom = s.get("romance")
    if rom:
        lines += [f"## Romance ({rom['scored_sets']} scored sets)", "",
                  "| run | NED vs PR | − majority | length − gold PR | mean abs length error "
                  "| exact | columns NED | columns length | sets − columns | tree-driven |",
                  "|---|---|---|---|---|---|---|---|---|---|"]
        for n, r in rom["runs"].items():
            by = ", ".join(f"{k} {v}" for k, v in r["tree_driven_by_language"].items())
            lines.append(f"| {n} | {fmt(r['ned_pr'])} | {fmt(r['minus_majority'])} "
                         f"| {fmt(r['length_minus_gold_pr'], 2)} "
                         f"| {r['mean_abs_length_error_pr']:.2f} | {r['exact_pr']} "
                         f"| {r['columns_ned_pr']:.3f} | {r['columns_length_minus_gold_pr']:+.2f} "
                         f"| {fmt(r['sets_minus_columns'])} "
                         f"| {r['tree_driven']}{' (' + by + ')' if by else ''} |")
        lines += ["", "| test | estimate [95%] |", "|---|---|"]
        for k, v in rom["tests"].items():
            lines.append(f"| {k} | {fmt(v, 2 if k.startswith('L') else 3)} |")
        lines.append("")
    syn = s["synthetic"]
    for reg, row in syn["regimes"].items():
        lines += [f"## Synthetic, {reg} ({row['sets']} sets, {row['families']} families)", "",
                  "| measure | mean [95%] |", "|---|---|"]
        for k, v in row["measures"].items():
            lines.append(f"| {k} | {fmt(v, 2 if k.endswith('len') else 3)} |")
        lines += ["", "| test | estimate [95%] |", "|---|---|"]
        for k, v in syn["tests"][reg].items():
            lines.append(f"| {k} | {v if isinstance(v, int) else fmt(v, 2 if 'L(' in k else 3)} |")
        lines += ["", f"tree-driven: {row['tree-driven']}", ""]
    lines += [f"Pooled: {syn['tests']['pooled']}", ""]
    if s.get("seen"):
        lines += ["## Seen reflexes (descriptive)", "", "```",
                  json.dumps(s["seen"], ensure_ascii=False, indent=1), "```", ""]
    lines += ["## Expectations", "", "| id | test | estimate | verdict |", "|---|---|---|---|"]
    for e in s["expectations"]:
        est = e["estimate"]
        est = fmt(est, 3) if isinstance(est, list | tuple) and len(est) == 3 and \
            all(isinstance(x, float) for x in est) else ("" if est is None else str(est))
        lines.append(f"| {e['id']} | {e['test']} | {est} | {e['verdict']} |")
    lines += ["", f"Default rule: {s['default_rule']}", ""]
    return "\n".join(lines)


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--collatinus", type=Path, default=None)
    ap.add_argument("--lexibank", type=Path, default=None)
    ap.add_argument("--skip-romance-runs", action="store_true")
    ap.add_argument("--no-romance", action="store_true")
    ap.add_argument("--jobs", type=int, default=6)
    ap.add_argument("--smoke", action="store_true",
                    help="development seeds 1-2 only, to check the script runs (not a score)")
    a = ap.parse_args()
    import tied_blocks
    bench_ok = all(r["output"] == r["expected"] for r in tied_blocks.run())
    rom = None if a.no_romance else romance(a.collatinus, a.skip_romance_runs)
    syn = synthetic(a.jobs, a.smoke)
    lex = seen(a.lexibank) if a.lexibank else None
    summary = {"romance": rom, "synthetic": syn, "seen": lex, "bench cases": bench_ok}
    summary["expectations"] = expectations(rom, syn, lex, bench_ok)
    summary["default_rule"] = default_rule(rom, syn, bench_ok)
    out = OUT / "smoke" if a.smoke else OUT
    out.mkdir(parents=True, exist_ok=True)
    (out / "summary.json").write_text(json.dumps(summary, ensure_ascii=False, indent=1),
                                      encoding="utf-8")
    (out / "report.md").write_text(report(summary), encoding="utf-8")
    print(report(summary))


if __name__ == "__main__":
    main()
