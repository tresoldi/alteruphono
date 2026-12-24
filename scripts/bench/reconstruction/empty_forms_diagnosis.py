"""probatio's empty proto-forms: where a column with material in every language goes.

A diagnosis only: it changes nothing. probatio reported two empty proto-forms
(a two-language Polynesian set on its UPGMA tree under the alternative A1, and
one simulated set under version 3). This script counts, under versions 1, 2, 3
and the alternatives A1 and A2:

* the empty outputs of ``reconstruct_by_correspondences`` (the pooled sets)
  and of ``reconstruct_by_columns`` (each group's columns alone);
* the *gap-free* columns that are dropped: columns in which every language
  with a form in the group has a segment (no gap). Decided alone, such a
  column can never be dropped under a counted rule (keeping it costs no
  change); a drop then comes from the pooled decision of its set group;
* for each dropped gap-free column, the path (``set group``: the column alone
  keeps it, its group sends it to the gap; ``column``: the column alone drops
  it too), the relation by which its correspondence joined the group (head,
  missing, gap, split, complementary), and whether the group's head has the
  gap in a language where the dropped correspondence has a segment.

Data, all allowed by docs/v2/bench/seen-data.md:

* Romance (IE-CoR's six daughters, Latin never read): runs E0, B1, B3, B4, B5
  of the blind bench, through romance_blind.py's own loading;
* synthetic families of deep_families.py, evaluation seeds 1001 to 1010 (both
  regimes), on the true tree, the UPGMA-NED tree of the reflexes and the star;
* the reflexes of walworthpolynesian and yanglalo (``--lexibank DIR``),
  proto-languages dropped as read, first form per language, ``+`` removed, on
  the star and the UPGMA-NED tree. Descriptive: no gold is read.

Every job writes its result to ``--work DIR`` (one JSON per job, outputs
included, local only) and is skipped when its file exists, so a long run can
be resumed. ``--aggregate OUT`` writes the aggregates (no form, except the
reported set's) to OUT.

    PYTHONPATH=.:scripts/bench/reconstruction python3 \\
        scripts/bench/reconstruction/empty_forms_diagnosis.py --work W \\
        [--lexibank DIR] [--only romance|synthetic|lexibank] [--jobs 4] \\
        [--aggregate docs/v2/bench/empty-forms-diagnosis.json]
"""

from __future__ import annotations

import argparse
import json
import sys
import warnings
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

RULES = {"v1": "weighted", "v2": "counted", "v3": "counted-blocks", "A1": "counted-languages",
         "A2": "counted-gap"}
ROMANCE_RUNS = {"E0": ("expert", "expert"), "B1": ("upgma", "none"), "B3": ("star", "none"),
                "B4": ("star", "infer"), "B5": ("feature", "none")}
SEEDS = range(1001, 1011)
REGIMES = ("loss", "gain")
TREES = ("true", "upgma", "star")
LEXIBANK = ("walworthpolynesian", "yanglalo")
REPORTED = ("ʔ e v a", "h e v a")  # probatio's two reflexes (public Lexibank data)


def measure(form_groups, tree, costs, record: bool = False) -> dict:
    """The counts for one analysis, and its outputs (sets and columns)."""
    from alteruphono.comparative.correspondence import (
        GAP,
        _column_choice,
        _unmarked,
        block_columns,
        costs_for,
        plain_form,
        reconstruct_by_columns,
        reconstruct_by_correspondences,
    )
    with warnings.catch_warnings():
        warnings.simplefilter("ignore")
        kw = {"on_error": "record"} if record else {}
        an = reconstruct_by_correspondences(form_groups, tree, costs, **kw)
    cols_out, cols_err = {}, {}
    for gid in sorted(form_groups):
        try:
            cols_out[gid] = reconstruct_by_columns(form_groups[gid], tree, costs)
        except ValueError as e:
            cols_err[gid] = str(e)
    blocks = None
    if costs.presence == "counted-blocks":
        blocks = {gid: block_columns(al) for gid, al in an.aligned.items()}
    tab: Counter = Counter()
    rel_tab: Counter = Counter()
    cols_dropped_gapfree = 0
    per_set_dropped: dict[str, list[int]] = {}
    for gid, al in sorted(an.aligned.items()):
        env = an.environments[gid]
        for i, e in enumerate(env):
            leaves = {lang: (_unmarked(al[lang][i]) if lang in al else None)
                      for lang in an.languages}
            present = [v for v in leaves.values() if v is not None]
            gapfree = bool(present) and all(v != GAP for v in present)
            tab["columns"] += 1
            if not gapfree:
                continue
            tab["gap-free columns"] += 1
            values = an.column_values(gid, i)
            g = an.groups[an.group_of[values]]
            if g.proto != GAP:
                continue
            in_block = blocks is not None and i in blocks[gid]
            alone = _column_choice(tree, leaves, costs_for(e, costs), in_block)
            path = "column" if alone == GAP else "set group"
            tab[f"gap-free dropped, {path}"] += 1
            rel = "head" if g.head == values else dict(g.members).get(values, "?")
            head_gap = any(v not in (None, GAP) and h == GAP
                           for v, h in zip(values, g.head, strict=True))
            rel_tab[f"{rel}{', head has the gap there' if head_gap else ''}"] += 1
            per_set_dropped.setdefault(gid, []).append(i)
    for form in cols_out.values():
        if not plain_form(form):
            tab["empty, columns"] += 1
    sets_out = {gid: f for gid, f in an.proto_forms.items()}
    empty_sets = sorted(gid for gid, f in sets_out.items() if not plain_form(f))
    # the column path, gap-free columns dropped by reconstruct_by_columns
    from alteruphono.comparative.correspondence import align_forms, column_environments
    for gid in sorted(form_groups):
        forms = {k: list(v) for k, v in form_groups[gid].items() if v}
        if not forms or gid in cols_err:
            continue
        al = align_forms(forms, costs, tree)
        env = column_environments(al, costs)
        bl = block_columns(al) if costs.presence == "counted-blocks" and al else set()
        for i, e in enumerate(env):
            leaves = {lang: (_unmarked(al[lang][i]) if lang in al else None)
                      for lang in an.languages}
            present = [v for v in leaves.values() if v is not None]
            if (present and all(v != GAP for v in present)
                    and _column_choice(tree, leaves, costs_for(e, costs), i in bl) == GAP):
                cols_dropped_gapfree += 1
    return {
        "sets": len(sets_out),
        "errors": dict(an.errors),
        "empty, sets": len(empty_sets),
        "empty sets": empty_sets,
        "empty sets with a gap-free column": sum(
            any(all(v != GAP for v in (_unmarked(an.aligned[g][lang][i])
                                       for lang in an.aligned[g]))
                for i in range(len(an.environments[g])))
            for g in empty_sets),
        "counts": dict(tab),
        "dropped gap-free, by relation": dict(rel_tab),
        "sets with a dropped gap-free column": len(per_set_dropped),
        "gap-free dropped by reconstruct_by_columns": cols_dropped_gapfree,
        "column errors": cols_err,
        "dropped gap-free columns": per_set_dropped,
        "outputs": {"sets": sets_out, "columns": cols_out},
    }


# -- jobs ------------------------------------------------------------------------

def romance_job(run: str, rule: str) -> dict:
    import romance_blind as rb

    from alteruphono.comparative.blind import apply_units, infer_units
    from alteruphono.comparative.correspondence import ChangeCosts
    tree_opt, units = ROMANCE_RUNS[run]
    groups, _, _ = rb.load_daughters(rb.IECOR)
    usable = {c: g for c, g in groups.items() if len(g) >= 2}
    plain_forms, marked = {}, {}
    for c, g in sorted(usable.items()):
        plain_forms[c], marked[c] = {}, {}
        for lang, row in g.items():
            plain_forms[c][lang], marked[c][lang] = rb.tokenise(
                lang, row["Form"], row["Phonemic_Segments"], units == "expert")
    tree = rb.run_tree(tree_opt, plain_forms)
    costs = ChangeCosts(system_name="ipa", presence=RULES[rule])
    if units == "infer":
        marked = apply_units(marked, infer_units(marked, costs=costs, tree=tree))
    return measure(marked, tree, costs)


def synthetic_job(regime: str, seed: int, tname: str, rule: str) -> dict:
    import deep_families as df

    from alteruphono.comparative.blind import infer_tree
    from alteruphono.comparative.correspondence import ChangeCosts
    fam = df.make_family(seed, regime)
    forms = fam.forms()
    tree = {"true": lambda: fam.tree,
            "upgma": lambda: infer_tree(forms, method="upgma", distance="ned"),
            "star": lambda: tuple(sorted({x for g in forms.values() for x in g}))}[tname]()
    return measure(forms, tree, ChangeCosts(presence=RULES[rule]))


def lexibank_groups(root: Path) -> dict:
    import long_forms_diagnosis as lfd
    data = lfd.load_lexibank(root)
    raw = {k: {lang: v[0] for lang, v in g.items()} for k, g in data["sets"].items()}
    return {k: {lang: [s for s in f if s != "+"] for lang, f in g.items()}
            for k, g in raw.items() if len(g) >= 2}


def lexibank_job(root: str, tname: str, rule: str) -> dict:
    from alteruphono.comparative.blind import infer_tree
    from alteruphono.comparative.correspondence import ChangeCosts
    groups = lexibank_groups(Path(root))
    tree = (infer_tree(groups, method="upgma", distance="ned") if tname == "upgma"
            else tuple(sorted({lang for g in groups.values() for lang in g})))
    res = measure(groups, tree, ChangeCosts(presence=RULES[rule]))
    res["reported set"] = sorted(k for k, g in groups.items()
                                 if sorted(" ".join(f) for f in g.values()) == sorted(REPORTED))
    return res


def run_job(job: tuple, work: Path) -> str:
    path = work / ("__".join(Path(x).name if isinstance(x, str) else str(x) for x in job)
                   + ".json")
    if path.exists():
        return f"skip {path.name}"
    kind, *args = job
    fn = {"romance": romance_job, "synthetic": synthetic_job, "lexibank": lexibank_job}[kind]
    res = fn(*args)
    tmp = path.with_suffix(".tmp")
    tmp.write_text(json.dumps(res, ensure_ascii=False), encoding="utf-8")
    tmp.rename(path)
    return f"done {path.name}"


def jobs(only: str | None, lexibank: Path | None) -> list[tuple]:
    out = []
    if only in (None, "romance"):
        out += [("romance", r, v) for r in ROMANCE_RUNS for v in RULES]
    if only in (None, "lexibank") and lexibank is not None:
        out += [("lexibank", str(lexibank / d), t, v) for d in LEXIBANK
                if (lexibank / d).exists() for t in ("star", "upgma") for v in RULES]
    if only in (None, "synthetic"):
        out += [("synthetic", g, s, t, v) for g in REGIMES for s in SEEDS for t in TREES
                for v in RULES]
    return out


# -- aggregates ------------------------------------------------------------------

def bench_of(name: str) -> tuple[str, str, str]:
    parts = name.removesuffix(".json").split("__")
    if parts[0] == "romance":
        return "Romance", parts[1], parts[2]
    if parts[0] == "lexibank":
        return parts[1], parts[2], parts[3]
    return f"synthetic {parts[1]}", parts[3], parts[4]


def aggregate(work: Path) -> dict:
    agg: dict = {}
    for p in sorted(work.glob("*.json")):
        bench, config, rule = bench_of(p.name)
        r = json.loads(p.read_text(encoding="utf-8"))
        a = agg.setdefault(bench, {}).setdefault(config, {}).setdefault(rule, Counter())
        a["runs"] += 1
        a["sets"] += r["sets"]
        a["empty, sets"] += r["empty, sets"]
        a["empty sets with a gap-free column"] += r["empty sets with a gap-free column"]
        a["sets with a dropped gap-free column"] += r["sets with a dropped gap-free column"]
        a["gap-free dropped by reconstruct_by_columns"] += r[
            "gap-free dropped by reconstruct_by_columns"]
        for k, v in r["counts"].items():
            a[k] += v
        for k, v in r["dropped gap-free, by relation"].items():
            a["relation: " + k] += v
        if "reported set" in r:
            for k in r["reported set"]:
                a[f"reported set {k}: sets output"] = (
                    " ".join(r["outputs"]["sets"][k]) or "(empty)")
                a[f"reported set {k}: columns output"] = (
                    " ".join(r["outputs"]["columns"][k]) or "(empty)")
    return {b: {c: {v: dict(sorted(x.items())) for v, x in sorted(cs.items())}
                for c, cs in sorted(bc.items())} for b, bc in sorted(agg.items())}


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--work", type=Path, required=True)
    ap.add_argument("--lexibank", type=Path, default=None)
    ap.add_argument("--only", choices=["romance", "synthetic", "lexibank"], default=None)
    ap.add_argument("--jobs", type=int, default=4)
    ap.add_argument("--aggregate", type=Path, default=None)
    a = ap.parse_args()
    a.work.mkdir(parents=True, exist_ok=True)
    todo = jobs(a.only, a.lexibank)
    # the slowest first
    todo.sort(key=lambda j: {"lexibank": 0, "synthetic": 1, "romance": 2}[j[0]])
    with ProcessPoolExecutor(a.jobs) as ex:
        for msg in ex.map(run_job, todo, [a.work] * len(todo)):
            print(msg, flush=True)
    if a.aggregate:
        text = json.dumps(aggregate(a.work), ensure_ascii=False, indent=1)
        a.aggregate.write_text(text + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
