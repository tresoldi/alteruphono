"""Method version 4 (R1) and the alternatives R2 and R3: the runs and their scores.

The round is described in docs/v2/bench/v4-results.md. It was not
pre-registered (the maintainer waived it); the rule, the alternatives, the
families, the seeds and the default rule were fixed before any scoring, in
docs/v2/bench/gapfree-prereg.md and the maintainer's decisions recorded
there. Every rule is a pair (``ChangeCosts.presence``, ``ChangeCosts.members``):

* ``v1``, ``v2``, ``v3``, ``A1``, ``A2``: the versions and alternatives as they
  were (members ``group``);
* ``v4`` = ``v2`` + R1 (members ``gap-free``); ``v1R1``, ``v3R1``, ``A1R1``,
  ``A2R1``: the other rules with R1;
* ``R2`` (members ``own-presence``) and ``R3`` (``at-formation``), with
  presence counted, beside version 4.

Steps (each resumable: a job whose work file exists is skipped):

* ``romance``: E0, B1, B3, B4, B5 under every rule through
  ``romance_blind.py reconstruct --run-info`` and ``score.py --per-set``
  (Collatinus local), to ``bench/reconstruction/out/v4/<run>-<rule>/``;
* ``jobs``: in-process analyses, one work file per (bench, family, tree,
  rule), under ``bench/reconstruction/out/v4/work/``: Romance (for the
  supersequence check and the dropped gap-free columns), the synthetic deep
  families (``deep_families.py``, fresh seeds 3001 to 3010, both regimes,
  true, UPGMA-NED and star trees), the wide sparse family
  (``make_wide_sparse_family``, fresh seeds 4001 to 4010, true and UPGMA-NED
  trees), and the seen reflexes of walworthpolynesian and yanglalo
  (``--lexibank DIR``; proto-language rows dropped as read; descriptive);
* ``report``: the paired bootstrap (Romance: 10,000 resamples,
  ``random.Random(20261224)``, one draw for every run; synthetic: per
  regime and tree, ``numpy.random.default_rng(20261224)``), the informal
  expectations G0 to G6 and the default rule, to ``summary.json`` and
  ``report.md`` there (aggregates only, and the reported set's outputs).

    PYTHONPATH=.:scripts/bench/induction:scripts/bench/reconstruction python3 \\
        scripts/bench/reconstruction/v4_runs.py romance --collatinus lemmes.la
    ... v4_runs.py jobs --lexibank DIR [--only synthetic|wide|romance|lexibank] [--jobs 4]
    ... v4_runs.py report --lexibank DIR [--base-romance DIR]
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
from blind_runs import bootstrap_indices, fmt, interval  # noqa: E402

HERE = Path(__file__).resolve().parent
OUT = Path("bench/reconstruction/out/v4")
RUNS = {"E0": ("expert", "expert"), "B1": ("upgma", "none"), "B3": ("star", "none"),
        "B4": ("star", "infer"), "B5": ("feature", "none")}
RULES = {
    "v1": ("weighted", "group"), "v1R1": ("weighted", "gap-free"),
    "v2": ("counted", "group"), "v4": ("counted", "gap-free"),
    "R2": ("counted", "own-presence"), "R3": ("counted", "at-formation"),
    "v3": ("counted-blocks", "group"), "v3R1": ("counted-blocks", "gap-free"),
    "A1": ("counted-languages", "group"), "A1R1": ("counted-languages", "gap-free"),
    "A2": ("counted-gap", "group"), "A2R1": ("counted-gap", "gap-free"),
}
# base rule -> the variants computed beside it in one job
VARIANTS = {"v1": ["v1R1"], "v2": ["v4", "R2", "R3"], "v3": ["v3R1"], "A1": ["A1R1"],
            "A2": ["A2R1"]}
R1_PAIRS = {"v1R1": "v1", "v4": "v2", "v3R1": "v3", "A1R1": "A1", "A2R1": "A2"}
DEEP_SEEDS = range(3001, 3011)
WIDE_SEEDS = range(4001, 4011)
REGIMES = ("loss", "gain")
TREES = ("true", "upgma", "star")
WIDE_TREES = ("true", "upgma")
LEXIBANK = ("walworthpolynesian", "yanglalo")
REPORTED = ("ʔ e v a", "h e v a")  # probatio's two reflexes (public Lexibank data)


def costs_of(rule: str, system_name: str | None = None):
    from alteruphono.comparative.correspondence import ChangeCosts
    presence, members = RULES[rule]
    return ChangeCosts(system_name=system_name, presence=presence, members=members)


# -- Romance through the bench's own pipeline -------------------------------------

def romance_run(name, tree, units, rule, collatinus):
    out = OUT / name
    if (out / "per_set.jsonl").exists():
        return
    presence, members = RULES[rule]
    rec = [sys.executable, str(HERE / "romance_blind.py"), "reconstruct", "--tree", tree,
           "--units", units, "--presence", presence, "--members", members, "--run-info",
           "--out", str(out)]
    sc = [sys.executable, str(HERE / "score.py"), "--out", str(out), "--per-set"]
    if collatinus:
        sc += ["--collatinus", str(collatinus)]
    out.mkdir(parents=True, exist_ok=True)
    with open(out / "reconstruct.log", "w") as log, open(out / "reconstruct.err", "w") as err:
        subprocess.run(rec, check=True, stdout=log, stderr=err, env=dict(os.environ))
    with open(out / "score.log", "w") as log:
        subprocess.run(sc, check=True, stdout=log, env=dict(os.environ))


# -- in-process analyses -----------------------------------------------------------

def analyse(forms, tree, costs) -> dict:
    """Outputs (None where the guard refused an empty one), and the gap-free
    columns the pooled sets drop."""
    from alteruphono.comparative.correspondence import (
        GAP,
        plain_form,
        reconstruct_by_correspondences,
    )
    with warnings.catch_warnings():
        warnings.simplefilter("ignore")
        an = reconstruct_by_correspondences(forms, tree, costs, on_error="record")
    out, dropped, gapfree_sets = {}, {}, set()
    for gid in sorted(forms):
        if gid not in an.aligned:
            continue
        out[gid] = plain_form(an.proto_forms[gid]) if gid in an.proto_forms else None
        for i in range(len(an.environments[gid])):
            values = an.column_values(gid, i)
            if all(v != GAP for v in values if v is not None):
                gapfree_sets.add(gid)
                if an.column_proto(gid, i) == GAP:
                    dropped.setdefault(gid, []).append(i)
    empty = sorted(g for g, f in out.items() if f is None)
    return {"outputs": out, "dropped": dropped, "empty": empty,
            "empty with a gap-free column": sorted(g for g in empty if g in gapfree_sets),
            "other errors": sorted(g for g in an.errors if g not in empty)}


def _subsequence(short, long) -> bool:
    it = iter(long)
    return all(x in it for x in short)


def g1_check(base: dict, r1: dict) -> dict:
    """R1 only adds, exactly where the base drops a gap-free column."""
    res = {"sets": 0, "differ": 0, "differ without a dropped gap-free column": 0,
           "same despite a dropped gap-free column": 0, "not a supersequence": 0,
           "empty with a gap-free column": len(r1["empty with a gap-free column"])}
    for gid, old in base["outputs"].items():
        new = r1["outputs"].get(gid)
        res["sets"] += 1
        has = gid in base["dropped"]
        differ = new != old
        res["differ"] += differ
        res["differ without a dropped gap-free column"] += differ and not has
        res["same despite a dropped gap-free column"] += has and not differ
        if new is not None and old is not None and not _subsequence(old, new):
            res["not a supersequence"] += 1
        if new is None and old is not None:
            res["not a supersequence"] += 1
    return res


def _tree(tname, forms, fam=None):
    from alteruphono.comparative.blind import infer_tree
    if tname == "true":
        return fam.tree
    if tname == "upgma":
        return infer_tree(forms, method="upgma", distance="ned")
    return tuple(sorted({x for g in forms.values() for x in g}))


def _ned(a, b):
    from alteruphono.comparative.blind import form_distance
    return form_distance(a, b) if (a or b) else 0.0


def family_inputs(bench: str, seed: int):
    import deep_families as df
    fam = df.make_wide_sparse_family(seed) if bench == "wide" else df.make_family(seed, bench)
    return fam, fam.forms()


def romance_inputs(run: str):
    import romance_blind as rb
    tree_opt, units = RUNS[run]
    groups, _, _ = rb.load_daughters(rb.IECOR)
    usable = {c: g for c, g in groups.items() if len(g) >= 2}
    plain_forms, marked = {}, {}
    for c, g in sorted(usable.items()):
        plain_forms[c], marked[c] = {}, {}
        for lang, row in g.items():
            plain_forms[c][lang], marked[c][lang] = rb.tokenise(
                lang, row["Form"], row["Phonemic_Segments"], units == "expert")
    tree = rb.run_tree(tree_opt, plain_forms)
    return marked, tree, units


def lexibank_groups(root: Path) -> dict:
    import empty_forms_diagnosis as efd
    return efd.lexibank_groups(root)


def job(spec: tuple) -> dict:
    """One base rule and its variants on one bench, family and tree."""
    kind, *args = spec
    base = args[-1]
    rules = [base, *VARIANTS[base]]
    res: dict = {"spec": list(spec), "rules": {}}
    if kind == "romance":
        from alteruphono.comparative.blind import apply_units, infer_units
        run = args[0]
        marked, tree, units = romance_inputs(run)
        per = {}
        for r in rules:
            costs = costs_of(r, "ipa")
            forms = marked
            if units == "infer":
                forms = apply_units(marked, infer_units(marked, costs=costs, tree=tree))
            per[r] = analyse(forms, tree, costs)
        gold = None
    elif kind == "lexibank":
        root, tname = Path(args[0]), args[1]
        forms = lexibank_groups(root)
        tree = _tree(tname, forms)
        per = {r: analyse(forms, tree, costs_of(r)) for r in rules}
        gold = None
        med = {g: statistics.median(len(f) for f in forms[g].values()) for g in forms}
        res["reported set"] = sorted(
            k for k, g in forms.items() if sorted(" ".join(f) for f in g.values())
            == sorted(REPORTED))
    else:  # "loss", "gain" or "wide"
        bench, seed, tname = kind, int(args[0]), args[1]
        fam, forms = family_inputs(bench, seed)
        tree = _tree(tname, forms, fam)
        per = {r: analyse(forms, tree, costs_of(r)) for r in rules}
        gold = fam.proto
    sets = sorted(per[base]["outputs"])
    res["sets"] = sets
    for r in rules:
        a = per[r]
        row = {"dropped gap-free columns": sum(len(v) for v in a["dropped"].values()),
               "sets with a dropped gap-free column": len(a["dropped"]),
               "empty": a["empty"], "empty with a gap-free column":
               a["empty with a gap-free column"], "other errors": a["other errors"],
               "changed from the base": sum(a["outputs"][g] != per[base]["outputs"][g]
                                            for g in sets)}
        if gold is not None:
            outs = [a["outputs"][g] or [] for g in sets]
            row["ned"] = [_ned(o, gold[g]) for o, g in zip(outs, sets, strict=True)]
            row["len"] = [len(o) - len(gold[g]) for o, g in zip(outs, sets, strict=True)]
        if kind == "lexibank":
            row["length minus median reflex"] = [len(a["outputs"][g] or []) - med[g]
                                                 for g in sets]
            row["reported"] = {g: " ".join(a["outputs"][g] or []) for g in res["reported set"]}
        if r in R1_PAIRS:
            row["G1"] = g1_check(per[R1_PAIRS[r]], a)
        res["rules"][r] = row
    return res


def job_name(spec: tuple) -> str:
    return "__".join(Path(x).name if isinstance(x, str) else str(x) for x in spec) + ".json"


def run_job(spec: tuple, work: str) -> str:
    path = Path(work) / job_name(spec)
    if path.exists():
        return f"skip {path.name}"
    res = job(spec)
    tmp = path.with_suffix(".tmp")
    tmp.write_text(json.dumps(res, ensure_ascii=False), encoding="utf-8")
    tmp.rename(path)
    return f"done {path.name}"


def all_jobs(only: str | None, lexibank: Path | None) -> list[tuple]:
    out = []
    if only in (None, "lexibank") and lexibank is not None:
        out += [("lexibank", str(lexibank / d), t, b) for d in LEXIBANK
                if (lexibank / d).exists() for t in ("upgma", "star") for b in VARIANTS]
    if only in (None, "romance"):
        out += [("romance", r, b) for r in RUNS for b in VARIANTS]
    if only in (None, "synthetic"):
        out += [("family", g, s, t, b) for g in REGIMES for s in DEEP_SEEDS for t in TREES
                for b in VARIANTS]
    if only in (None, "wide"):
        out += [("family", "wide", s, t, b) for s in WIDE_SEEDS for t in WIDE_TREES
                for b in VARIANTS]
    return out


def _job_entry(spec: tuple) -> tuple:
    """The spec as stored: ("romance", run, base), ("lexibank", root, tree, base),
    or (regime or "wide", seed, tree, base) for the families."""
    return spec[1:] if spec[0] == "family" else spec


def run_jobs(only, lexibank, jobs: int) -> None:
    work = OUT / "work"
    work.mkdir(parents=True, exist_ok=True)
    todo = [_job_entry(s) for s in all_jobs(only, lexibank)]
    todo = [s for s in todo if not (work / job_name(s)).exists()]
    with ProcessPoolExecutor(max_workers=jobs) as ex:
        for msg in ex.map(run_job, todo, [str(work)] * len(todo)):
            print(msg, flush=True)


# -- the report ---------------------------------------------------------------------

def load_work() -> dict:
    out = {}
    for p in sorted((OUT / "work").glob("*.json")):
        out[p.name] = json.loads(p.read_text(encoding="utf-8"))
    return out


def romance_scores(base_romance: Path | None) -> dict:
    names = [f"{r}-{v}" for r in RUNS for v in RULES]
    data = {}
    for n in names:
        d = OUT / n
        data[n] = (json.loads((d / "run.json").read_text(encoding="utf-8")),
                   [json.loads(x) for x in (d / "per_set.jsonl").open(encoding="utf-8")],
                   json.loads((d / "scores.json").read_text(encoding="utf-8")))
    sets = [x["set"] for x in data[names[0]][1]]
    for n in names:
        assert [x["set"] for x in data[n][1]] == sets
    idx = bootstrap_indices(len(sets))

    def col(n, m, k):
        return np.array([float(x[m][k]) for x in data[n][1]])

    def ned(n):
        return col(n, "sets", "ned_pr")

    def length(n):
        return col(n, "sets", "length") - col(n, "sets", "gold_pr")

    maj = col(names[0], "majority", "ned_pr")
    res: dict = {"scored_sets": len(sets), "runs": {}, "tests": {}}
    for n in names:
        info, _, scores = data[n]
        rec = [json.loads(x) for x in (OUT / n / "reconstruction.jsonl").open(encoding="utf-8")]
        res["runs"][n] = {
            "ned_pr": interval(ned(n), idx), "minus_majority": interval(ned(n) - maj, idx),
            "length_minus_gold_pr": interval(length(n), idx),
            "exact_pr": int(col(n, "sets", "exact_pr").sum()),
            "tree_driven": info["tree_note"]["tree_driven"],
            "sets_out": {r["set"]: r["sets"] for r in rec},
            "sha256": scores["reconstruction_sha256"]}
    t = res["tests"]
    for r in RUNS:
        for x, y in (("v4", "v2"), ("R2", "v2"), ("R3", "v2"), ("v1R1", "v1"), ("v3R1", "v3"),
                     ("A1R1", "A1"), ("A2R1", "A2"), ("v4", "v3"), ("v4", "A1")):
            t[f"D({r} {x} − {y})"] = interval(ned(f"{r}-{x}") - ned(f"{r}-{y}"), idx)
            t[f"L({r} {x} − {y})"] = interval(length(f"{r}-{x}") - length(f"{r}-{y}"), idx)
            a, b = res["runs"][f"{r}-{x}"]["sets_out"], res["runs"][f"{r}-{y}"]["sets_out"]
            scored = set(sets)
            t[f"changed ({r} {x} vs {y})"] = [sum(a[s] != b[s] for s in a),
                                              sum(a[s] != b[s] for s in a if s in scored)]
    for n in names:
        del res["runs"][n]["sets_out"]
    if base_romance is not None:
        repro = {}
        for r in RUNS:
            for v, presence in (("v1", "weighted"), ("v2", "counted"), ("v3", "counted-blocks"),
                                ("A1", "counted-languages"), ("A2", "counted-gap")):
                old = base_romance / f"{r}-{presence}"
                new = OUT / f"{r}-{v}"
                same = all((old / f).read_bytes() == (new / f).read_bytes() for f in (
                    "reconstruction.jsonl", "sets.jsonl", "stats.json", "splits.json",
                    "run.json"))
                repro[f"{r}-{v}"] = same
        res["reproduction of the base's runs"] = repro
    return res


def families(work: dict, bench: str, trees) -> dict:
    """Per tree: pooled measures and paired differences over the bench's families."""
    out: dict = {}
    for tname in trees:
        rows = [w for w in work.values() if w["spec"][0] == bench and w["spec"][2] == tname]
        by_rule: dict = {}
        for w in sorted(rows, key=lambda w: (w["spec"][1], w["spec"][3])):
            for r, row in w["rules"].items():
                by_rule.setdefault(r, {}).setdefault(w["spec"][1], row)
        seeds = sorted(by_rule["v2"]) if "v2" in by_rule else []
        if not seeds or any(sorted(by_rule.get(r, {})) != seeds for r in RULES):
            out[tname] = {"incomplete": True}
            continue
        vals = {r: {k: np.concatenate([np.array(by_rule[r][s][k], dtype=float) for s in seeds])
                    for k in ("ned", "len")} for r in by_rule}
        n = len(vals["v2"]["ned"])
        idx = np.random.default_rng(20261224).integers(0, n, (10000, n), dtype=np.int32)
        res: dict = {"sets": n, "families": len(seeds), "rules": {}, "tests": {}}
        for r in RULES:
            if r not in by_rule:
                continue
            res["rules"][r] = {
                "ned": interval(vals[r]["ned"], idx), "len": interval(vals[r]["len"], idx),
                "dropped gap-free columns": sum(by_rule[r][s]["dropped gap-free columns"]
                                                for s in seeds),
                "sets with a dropped gap-free column": sum(
                    by_rule[r][s]["sets with a dropped gap-free column"] for s in seeds),
                "empty": sum(len(by_rule[r][s]["empty"]) for s in seeds),
                "empty with a gap-free column": sum(
                    len(by_rule[r][s]["empty with a gap-free column"]) for s in seeds),
                "changed from the base": sum(by_rule[r][s]["changed from the base"]
                                             for s in seeds)}
            if "G1" in by_rule[r][seeds[0]]:
                g1: dict = {}
                for s in seeds:
                    for k, v in by_rule[r][s]["G1"].items():
                        g1[k] = g1.get(k, 0) + v
                res["rules"][r]["G1"] = g1
        for x, y in (("v4", "v2"), ("R2", "v2"), ("R3", "v2"), ("v1R1", "v1"), ("v3R1", "v3"),
                     ("A1R1", "A1"), ("A2R1", "A2")):
            res["tests"][f"D({x} − {y})"] = interval(vals[x]["ned"] - vals[y]["ned"], idx)
            res["tests"][f"L({x} − {y})"] = interval(vals[x]["len"] - vals[y]["len"], idx)
        out[tname] = res
    return out


def seen(work: dict) -> dict:
    out: dict = {}
    for w in work.values():
        if w["spec"][0] != "lexibank":
            continue
        name, tname = Path(w["spec"][1]).name, w["spec"][2]
        d = out.setdefault(name, {}).setdefault(tname, {"sets": len(w["sets"]), "rules": {}})
        if w["reported set"]:
            d["reported set"] = w["reported set"]
        for r, row in w["rules"].items():
            d["rules"][r] = {
                "dropped gap-free columns": row["dropped gap-free columns"],
                "sets with a dropped gap-free column": row["sets with a dropped gap-free column"],
                "empty": len(row["empty"]),
                "empty with a gap-free column": len(row["empty with a gap-free column"]),
                "changed from the base": row["changed from the base"],
                "mean length minus median reflex": round(
                    statistics.mean(row["length minus median reflex"]), 3),
                "reported": row["reported"]}
            if "G1" in row:
                d["rules"][r]["G1"] = row["G1"]
    for trees in out.values():
        for d in trees.values():
            rr = d["rules"]
            for x, y in R1_PAIRS.items():
                if x in rr and y in rr:
                    rr[x]["gap-free columns restored"] = (rr[y]["dropped gap-free columns"]
                                                          - rr[x]["dropped gap-free columns"])
    return out


def romance_work(work: dict) -> dict:
    out: dict = {}
    for w in work.values():
        if w["spec"][0] != "romance":
            continue
        run = w["spec"][1]
        for r, row in w["rules"].items():
            out.setdefault(run, {})[r] = {
                k: (len(v) if isinstance(v, list) else v) for k, v in row.items()}
    return out


# -- expectations (informal: the round was not pre-registered) -------------------------

def neg(t):
    return "holds" if t[2] < 0 else ("fails (right direction, interval includes zero)"
                                     if t[0] < 0 else "fails (opposite direction or zero)")


def zero(t):
    return "holds" if t[1] <= 0 <= t[2] else "fails (interval excludes zero)"


def expectations(rom, romw, syn, wide, lex, g0: dict) -> list[dict]:
    exp = []

    def add(eid, test, est, verdict):
        exp.append({"id": eid, "test": test, "estimate": est, "verdict": verdict})

    for k, v in g0.items():
        add("G0", k, None, "holds" if v else "fails")
    g1rows = []
    for run, rr in (romw or {}).items():
        for r, row in rr.items():
            if "G1" in row:
                g1rows.append((f"Romance {run} {r}", row["G1"]))
    for bench, res in (("deep loss", syn.get("loss")), ("deep gain", syn.get("gain")),
                       ("wide sparse", wide)):
        for tname, t in (res or {}).items():
            for r, row in t.get("rules", {}).items():
                if "G1" in row:
                    g1rows.append((f"{bench} {tname} {r}", row["G1"]))
    for name, trees in (lex or {}).items():
        for tname, d in trees.items():
            for r, row in d["rules"].items():
                if "G1" in row:
                    g1rows.append((f"{name} {tname} {r}", row["G1"]))
    for label, g in g1rows:
        bad = (g["differ without a dropped gap-free column"] + g["not a supersequence"]
               + g["empty with a gap-free column"])
        exact = bad == 0 and g["same despite a dropped gap-free column"] == 0
        add("G1", label, g, "holds" if exact else (
            "holds except sets kept alike (own decision the gap)" if bad == 0 else "fails"))
    if rom:
        t = rom["tests"]
        for r in RUNS:
            add("G2", f"D({r} v4 − v2) includes zero", t[f"D({r} v4 − v2)"],
                zero(t[f"D({r} v4 − v2)"]))
            e = t[f"L({r} v4 − v2)"]
            want_pos = r in ("B1", "B5")
            ok = (e[1] > 0) if want_pos else (e[0] >= 0)
            add("G2", f"L({r} v4 − v2) {'> 0' if want_pos else '≥ 0'}", e,
                "holds" if ok else "fails")
        for r in ("B1", "B5"):
            add("G3", f"D({r} A2R1 − A2) < 0", t[f"D({r} A2R1 − A2)"],
                neg(t[f"D({r} A2R1 − A2)"]))
    for reg in REGIMES:
        for tname, res in syn.get(reg, {}).items():
            if "tests" not in res:
                continue
            for x, y in R1_PAIRS.items():
                e = res["tests"][f"D({x} − {y})"]
                add("G4", f"D({x} − {y}), deep {reg}, {tname}, includes zero", e, zero(e))
    for tname, res in (wide or {}).items():
        if "tests" not in res:
            continue
        for x, y in (("v4", "v2"), ("A1R1", "A1")):
            e = res["tests"][f"D({x} − {y})"]
            add("G5", f"D({x} − {y}), wide sparse, {tname}, < 0", e, neg(e))
    want = {("walworthpolynesian", "upgma"): (150, 94), ("walworthpolynesian", "star"): (120, 72)}
    for (name, tname), (cols, nsets) in want.items():
        if lex and name in lex and tname in lex[name]:
            r = lex[name][tname]["rules"]["v4"]
            got = (r["gap-free columns restored"], r["changed from the base"])
            add("G6", f"{name} {tname}: v4 restores {cols} columns in {nsets} sets", got,
                "holds" if got == (cols, nsets) else "fails")
    if lex and "walworthpolynesian" in lex:
        expect = {"upgma": {r: "h e v a" for r in ("v4", "v3R1")}, "star": {
            r: "f e v a" for r in ("v4", "v3R1", "A1R1", "A2R1")} | {"v1R1": "f e k a"}}
        expect["upgma"]["v1R1"] = "h e v a"
        for tname, rows in expect.items():
            d = lex["walworthpolynesian"].get(tname)
            if not d or "reported set" not in d:
                continue
            gid = d["reported set"][0]
            for r, w in rows.items():
                got = d["rules"][r]["reported"][gid]
                add("G6", f"set {gid}, {tname}, {r}: {w}", got,
                    "holds" if got == w else f"fails ({got})")
            if tname == "upgma":
                for r in ("A1R1", "A2R1"):
                    got = d["rules"][r]["reported"][gid]
                    ok = got in ("h e v a", "ʔ e v a")
                    add("G6", f"set {gid}, upgma, {r}: h e v a or ʔ e v a", got,
                        "holds" if ok else f"fails ({got})")
    return exp


def default_rule(rom, wide, g0, cases_ok) -> dict:
    harm = [r for r in RUNS if rom and rom["tests"][f"D({r} v4 − v2)"][1] > 0]
    gain = {t: ("tests" in res and res["tests"]["D(v4 − v2)"][2] < 0)
            for t, res in (wide or {}).items()}
    ok = bool(rom) and not harm and bool(gain) and all(gain.values())
    return {"Romance runs where v4 is measurably worse than v2": harm,
            "wide sparse family: v4 measurably better than v2, per tree": gain,
            "reproduction (G0) and bench cases": bool(all(g0.values()) and cases_ok),
            "version 4 becomes the default": ok}


def report(s: dict) -> str:
    lines = ["# Method version 4 runs (not pre-registered)", ""]
    rom = s.get("romance")
    if rom:
        lines += [f"## Romance ({rom['scored_sets']} scored sets)", "",
                  "| run | NED vs PR | − majority | length − gold PR | exact | tree-driven |",
                  "|---|---|---|---|---|---|"]
        for n, r in rom["runs"].items():
            lines.append(f"| {n} | {fmt(r['ned_pr'])} | {fmt(r['minus_majority'])} "
                         f"| {fmt(r['length_minus_gold_pr'], 2)} | {r['exact_pr']} "
                         f"| {r['tree_driven']} |")
        lines += ["", "| test | estimate [95%] |", "|---|---|"]
        for k, v in rom["tests"].items():
            shown = v if k.startswith("changed") else fmt(v, 2 if k[0] == "L" else 3)
            lines.append(f"| {k} | {shown} |")
        repro = rom.get("reproduction of the base's runs")
        lines += ["", f"reproduction: {repro}", ""]
    for title, res in [(f"Synthetic deep, {reg}", s["synthetic"].get(reg, {}))
                       for reg in REGIMES] + [("Wide sparse", s.get("wide") or {})]:
        for tname, t in res.items():
            if t.get("incomplete"):
                lines += [f"## {title}, {tname}: incomplete", ""]
                continue
            lines += [f"## {title}, {tname} ({t['sets']} sets, {t['families']} families)", "",
                      "| rule | NED | length − gold | dropped gap-free (sets) | empty "
                      "| changed from base |", "|---|---|---|---|---|---|"]
            for r, row in t["rules"].items():
                lines.append(f"| {r} | {fmt(row['ned'])} | {fmt(row['len'], 2)} "
                             f"| {row['dropped gap-free columns']} "
                             f"({row['sets with a dropped gap-free column']}) | {row['empty']} "
                             f"| {row['changed from the base']} |")
            lines += ["", "| test | estimate [95%] |", "|---|---|"]
            for k, v in t["tests"].items():
                lines.append(f"| {k} | {fmt(v, 2 if k[0] == 'L' else 3)} |")
            lines.append("")
    if s.get("seen"):
        lines += ["## Seen reflexes (descriptive)", "", "```",
                  json.dumps(s["seen"], ensure_ascii=False, indent=1), "```", ""]
    if s.get("romance work"):
        lines += ["## Romance, in-process counts", "", "```",
                  json.dumps(s["romance work"], ensure_ascii=False, indent=1), "```", ""]
    lines += ["## Expectations (informal)", "", "| id | test | estimate | verdict |",
              "|---|---|---|---|"]
    for e in s["expectations"]:
        est = e["estimate"]
        if isinstance(est, list | tuple) and len(est) == 3 and all(
                isinstance(x, float) for x in est):
            est = fmt(est, 3)
        lines.append(f"| {e['id']} | {e['test']} | {'' if est is None else est} "
                     f"| {e['verdict']} |")
    lines += ["", f"Default rule: {s['default_rule']}", ""]
    return "\n".join(lines)


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("step", choices=["romance", "jobs", "report"])
    ap.add_argument("--collatinus", type=Path, default=None)
    ap.add_argument("--lexibank", type=Path, default=None)
    ap.add_argument("--only", choices=["romance", "synthetic", "wide", "lexibank"], default=None)
    ap.add_argument("--jobs", type=int, default=4)
    ap.add_argument("--runs", default=None, help="romance: comma-separated runs (default all)")
    ap.add_argument("--base-romance", type=Path, default=None,
                    help="report: romance_blind outputs of the base, <run>-<presence>/")
    ap.add_argument("--g0", type=Path, default=None,
                    help="report: JSON of the byte-identity checks run outside this script")
    a = ap.parse_args()
    if a.step == "romance":
        runs = a.runs.split(",") if a.runs else list(RUNS)
        for r in runs:
            tree, units = RUNS[r]
            for v in RULES:
                print(f"romance {r}-{v}", file=sys.stderr, flush=True)
                romance_run(f"{r}-{v}", tree, units, v, a.collatinus)
        return
    if a.step == "jobs":
        run_jobs(a.only, a.lexibank, a.jobs)
        return
    import minority_material
    import tied_blocks
    cases_ok = (all(r["output"] == r["expected"] for r in tied_blocks.run())
                and all(r["output"] == r["expected"] for r in minority_material.run()))
    work = load_work()
    rom = romance_scores(a.base_romance)
    syn = {reg: families(work, reg, TREES) for reg in REGIMES}
    wide = families(work, "wide", WIDE_TREES)
    lex = seen(work)
    romw = romance_work(work)
    g0 = json.loads(a.g0.read_text(encoding="utf-8")) if a.g0 else {}
    if "reproduction of the base's runs" in rom:
        g0["Romance v1, v2, v3, A1, A2 output files = the base's (25 runs)"] = all(
            rom["reproduction of the base's runs"].values())
    g0["bench cases (tied_blocks 64, minority_material 25) as declared"] = cases_ok
    summary = {"romance": rom, "romance work": romw, "synthetic": syn, "wide": wide,
               "seen": lex}
    summary["expectations"] = expectations(rom, romw, syn, wide, lex, g0)
    summary["default_rule"] = default_rule(rom, wide, g0, cases_ok)
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "summary.json").write_text(json.dumps(summary, ensure_ascii=False, indent=1),
                                      encoding="utf-8")
    (OUT / "report.md").write_text(report(summary), encoding="utf-8")
    print(report(summary))


if __name__ == "__main__":
    main()
