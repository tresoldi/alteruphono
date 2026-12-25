"""Where version 3 and the alternative A1 disagree, and on what kind of set each wins.

A description, for a later pre-registration (docs/v2/bench/gapfree-prereg.md,
a draft): no rule is fitted to it. probatio found version 3 and A1 better on
different families and suggested looking at where they disagree.

The two rules differ only at a tie (p = a: as many changes with the segment as
without). Decided column by column, they disagree on exactly two classes:

* ``single minority tie``: a single column (not in a block) with material in
  fewer than half the languages present (2m < n): version 3 keeps, A1 drops;
* ``block half tie``: a column in a block with material in at least half
  (2m >= n): A1 keeps, version 3 drops.

This script counts the two classes per set (columns decided alone, on each
set's alignment), and, on the synthetic families, whether the material of
each such column is inherited (some language's segment there continues a
proto-segment; the generator records origins) or gained. Then, for the pooled
reconstructions (``reconstruct_by_correspondences``, read from the
diagnosis's work files), the sets on which the two outputs differ: how many,
which is nearer the gold, by how much, and which of the two classes the set
contains.

Gold: the synthetic families' own; Romance, the per-set NED against
Proto-Romance written by score.py (``--romance-scored DIR``, the run
directories ``<run>-counted-blocks`` and ``<run>-counted-languages`` after
``score.py --per-set``; Latin read only by the scorer). The seen Lexibank
reflexes (walworthpolynesian, yanglalo): descriptive only, the length of each
output against the median reflex length.

    PYTHONPATH=.:scripts/bench/reconstruction python3 \\
        scripts/bench/reconstruction/v3_a1_disagreement.py --work W \\
        [--romance-scored DIR] [--lexibank DIR] [--out OUT.json]
"""

from __future__ import annotations

import argparse
import json
import statistics
import sys
import warnings
from collections import Counter
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import empty_forms_diagnosis as efd  # noqa: E402

CLASSES = ("single minority tie", "block half tie")


def column_classes(forms: dict, tree, costs) -> tuple[dict, dict]:
    """Per set: the disagreement class of each column (or None), and the alignment."""
    from alteruphono.comparative.correspondence import (
        GAP,
        _unmarked,
        align_forms,
        block_columns,
        presence_changes,
        tree_languages,
    )
    langs = tree_languages(tree)
    out, aligned = {}, {}
    for c in sorted(forms):
        f = {k: list(v) for k, v in forms[c].items() if v}
        al = align_forms(f, costs, tree)
        width = len(next(iter(al.values()))) if al else 0
        blocks = block_columns(al) if al else set()
        row = []
        for i in range(width):
            leaves = {lang: (_unmarked(al[lang][i]) if lang in al else None) for lang in langs}
            present = [v for v in leaves.values() if v is not None]
            n, m = len(present), sum(v != GAP for v in present)
            p, a = presence_changes(tree, leaves)
            cl = None
            if p == a and m:
                if i not in blocks and 2 * m < n:
                    cl = CLASSES[0]
                elif i in blocks and 2 * m >= n:
                    cl = CLASSES[1]
            row.append(cl)
        out[c], aligned[c] = row, al
    return out, aligned


def _ned(a, b) -> float:
    from alteruphono.comparative.blind import form_distance
    return form_distance(a, b) if (a or b) else 0.0


def _kind(classes: list) -> str:
    have = {c for c in classes if c}
    if have == set(CLASSES):
        return "both classes"
    if have:
        return "only " + next(iter(have))
    return "neither class (pooling)"


def compare(v3: dict, a1: dict, classes: dict, score) -> dict:
    """The sets where the pooled outputs differ, by kind of set; ``score(c, rule, form)``
    gives a set's error under a rule (None when the set is unscored)."""
    rows: dict = {}
    for c in sorted(v3):
        if c not in a1 or v3[c] == a1[c]:
            continue
        kind = _kind(classes.get(c, []))
        r = rows.setdefault(kind, {"sets": 0, "scored": 0, "v3 better": 0, "A1 better": 0,
                                   "equal": 0, "d": [], "len": []})
        r["sets"] += 1
        r["len"].append(len([s for s in v3[c] if s]) - len([s for s in a1[c] if s]))
        s3, s1 = score(c, "v3", v3[c]), score(c, "A1", a1[c])
        if s3 is None or s1 is None:
            continue
        r["scored"] += 1
        r["d"].append(s3 - s1)
        r["v3 better" if s3 < s1 else "A1 better" if s1 < s3 else "equal"] += 1
    out = {}
    for kind, r in sorted(rows.items()):
        out[kind] = {k: r[k] for k in ("sets", "scored", "v3 better", "A1 better", "equal")}
        out[kind]["mean length, v3 minus A1"] = round(statistics.mean(r["len"]), 3)
        out[kind]["summed error, v3 minus A1"] = round(sum(r["d"]), 3)
    tot = {"sets differing": sum(r["sets"] for r in rows.values()),
           "v3 better": sum(r["v3 better"] for r in rows.values()),
           "A1 better": sum(r["A1 better"] for r in rows.values()),
           "summed error, v3 minus A1": round(sum(sum(r["d"]) for r in rows.values()), 3)}
    return {"total": tot, "by kind of set": out}


def class_counts(classes: dict) -> dict:
    cnt = Counter(c for row in classes.values() for c in row if c)
    sets = Counter(_kind(row) for row in classes.values())
    return {"columns": {k: cnt[k] for k in CLASSES}, "sets by kind": dict(sorted(sets.items())),
            "sets": len(classes)}


def work_outputs(work: Path, stem: str) -> dict:
    p = work / f"{stem}.json"
    return json.loads(p.read_text(encoding="utf-8"))["outputs"]["sets"] if p.exists() else None


# -- benches ---------------------------------------------------------------------

def synthetic(work: Path) -> dict:
    import deep_families as df

    from alteruphono.comparative.blind import infer_tree
    from alteruphono.comparative.correspondence import GAP, ChangeCosts
    costs = ChangeCosts(presence="counted")
    out: dict = {}
    for regime in efd.REGIMES:
        for tname in efd.TREES:
            agg_cols: Counter = Counter()
            agg_inh: Counter = Counter()
            dropped: Counter = Counter()  # gap-free columns the pooled sets drop, per rule
            per_fam = []
            for seed in efd.SEEDS:
                fam = df.make_family(seed, regime)
                forms = fam.forms()
                tree = {"true": fam.tree,
                        "upgma": infer_tree(forms, method="upgma", distance="ned")
                        if tname == "upgma" else None,
                        "star": tuple(sorted({x for g in forms.values() for x in g}))}[tname]
                classes, aligned = column_classes(forms, tree, costs)
                stem = f"synthetic__{regime}__{seed}__{tname}"
                drops = {}
                for rule in efd.RULES:
                    p = work / f"{stem}__{rule}.json"
                    if p.exists():
                        r = json.loads(p.read_text(encoding="utf-8"))
                        drops[rule] = r.get("dropped gap-free columns")
                for c, row in classes.items():
                    al = aligned[c]
                    pos = {lang: 0 for lang in al}
                    for i, cl in enumerate(row):
                        origins = []
                        for lang in al:
                            if al[lang][i] != GAP:
                                origins.append(fam.reflexes[c][lang][pos[lang]].origin)
                                pos[lang] += 1
                        inherited = any(o is not None for o in origins)
                        if cl:
                            agg_cols[cl] += 1
                            agg_inh[cl] += inherited
                        for rule, d in drops.items():
                            if d is not None and i in d.get(c, ()):
                                dropped[rule + " columns"] += 1
                                dropped[rule + " inherited"] += inherited
                v3, a1 = work_outputs(work, stem + "__v3"), work_outputs(work, stem + "__A1")
                if v3 is None or a1 is None:
                    continue
                gold = fam.proto

                def score(c, rule, form, gold=gold):
                    return _ned([s for s in form if s], gold[c])

                per_fam.append((classes, compare(v3, a1, classes, score)))
            key = f"{regime} regime, {tname} tree"
            row = {"disagreeing columns (columns alone)": {
                k: {"columns": agg_cols[k], "inherited": agg_inh[k],
                    "share inherited": round(agg_inh[k] / agg_cols[k], 3) if agg_cols[k] else None}
                for k in CLASSES}}
            row["pooled outputs"] = _merge([r for _, r in per_fam])
            row["gap-free columns dropped by the pooled sets"] = {
                rule: {"columns": dropped[rule + " columns"],
                       "inherited": dropped[rule + " inherited"]}
                for rule in efd.RULES if dropped[rule + " columns"] or rule in ("v2",)}
            row["families"] = len(per_fam)
            out[key] = row
    return out


def _merge(results: list[dict]) -> dict:
    tot: Counter = Counter()
    kinds: dict = {}
    for r in results:
        for k in ("sets differing", "v3 better", "A1 better"):
            tot[k] += r["total"][k]
        tot["summed error, v3 minus A1"] += r["total"]["summed error, v3 minus A1"]
        for kind, x in r["by kind of set"].items():
            a = kinds.setdefault(kind, Counter())
            for k in ("sets", "scored", "v3 better", "A1 better", "equal"):
                a[k] += x[k]
            a["summed error, v3 minus A1"] += x["summed error, v3 minus A1"]
            a["summed length, v3 minus A1"] += x["mean length, v3 minus A1"] * x["sets"]
    tot["summed error, v3 minus A1"] = round(tot["summed error, v3 minus A1"], 3)
    out = {}
    for kind, a in sorted(kinds.items()):
        out[kind] = {k: a[k] for k in ("sets", "scored", "v3 better", "A1 better", "equal")}
        out[kind]["summed error, v3 minus A1"] = round(a["summed error, v3 minus A1"], 3)
        out[kind]["mean length, v3 minus A1"] = round(
            a["summed length, v3 minus A1"] / a["sets"], 3)
    return {"total": dict(tot), "by kind of set": out}


def romance(work: Path, scored: Path | None) -> dict:
    import romance_blind as rb

    from alteruphono.comparative.blind import apply_units, infer_units
    from alteruphono.comparative.correspondence import ChangeCosts
    out = {}
    groups, _, _ = rb.load_daughters(rb.IECOR)
    usable = {c: g for c, g in groups.items() if len(g) >= 2}
    for run, (tree_opt, units) in efd.ROMANCE_RUNS.items():
        plain_forms, marked = {}, {}
        for c, g in sorted(usable.items()):
            plain_forms[c], marked[c] = {}, {}
            for lang, row in g.items():
                plain_forms[c][lang], marked[c][lang] = rb.tokenise(
                    lang, row["Form"], row["Phonemic_Segments"], units == "expert")
        tree = rb.run_tree(tree_opt, plain_forms)
        costs = ChangeCosts(system_name="ipa", presence="counted-blocks")
        if units == "infer":  # the classes are read on version 3's forms
            marked = apply_units(marked, infer_units(marked, costs=costs, tree=tree))
        classes, _ = column_classes(marked, tree, costs)
        v3 = work_outputs(work, f"romance__{run}__v3")
        a1 = work_outputs(work, f"romance__{run}__A1")
        ned: dict = {}
        if scored is not None:
            for rule, presence in (("v3", "counted-blocks"), ("A1", "counted-languages")):
                p = scored / f"{run}-{presence}" / "per_set.jsonl"
                ned[rule] = {r["set"]: r["sets"]["ned_pr"]
                             for r in map(json.loads, p.read_text(encoding="utf-8").splitlines())}

        def score(c, rule, form, ned=ned):
            return ned[rule].get(c) if ned else None

        row = {"disagreeing columns (columns alone)": class_counts(classes)}
        if v3 is not None and a1 is not None:
            row["pooled outputs"] = compare(v3, a1, classes, score)
        out[run] = row
    return out


def lexibank(work: Path, root: Path) -> dict:
    from alteruphono.comparative.blind import infer_tree
    from alteruphono.comparative.correspondence import ChangeCosts
    out = {}
    for d in efd.LEXIBANK:
        if not (root / d).exists():
            continue
        groups = efd.lexibank_groups(root / d)
        med = {c: statistics.median(len(f) for f in g.values()) for c, g in groups.items()}
        out[d] = {}
        for tname in ("star", "upgma"):
            tree = (infer_tree(groups, method="upgma", distance="ned") if tname == "upgma"
                    else tuple(sorted({lang for g in groups.values() for lang in g})))
            classes, _ = column_classes(groups, tree, ChangeCosts())
            stem = f"lexibank__{d}__{tname}"
            v3, a1 = work_outputs(work, stem + "__v3"), work_outputs(work, stem + "__A1")
            row = {"disagreeing columns (columns alone)": class_counts(classes)}
            if v3 is not None and a1 is not None:
                def score(c, rule, form, med=med):
                    return abs(len([s for s in form if s]) - med[c])
                row["pooled outputs (error: |length - median reflex length|, descriptive)"] = \
                    compare(v3, a1, classes, score)
            out[d][tname] = row
    return out


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--work", type=Path, required=True)
    ap.add_argument("--romance-scored", type=Path, default=None)
    ap.add_argument("--lexibank", type=Path, default=None)
    ap.add_argument("--out", type=Path, default=None)
    a = ap.parse_args()
    with warnings.catch_warnings():
        warnings.simplefilter("ignore")
        out = {"romance": romance(a.work, a.romance_scored), "synthetic": synthetic(a.work)}
        if a.lexibank:
            out["lexibank (descriptive)"] = lexibank(a.work, a.lexibank)
    text = json.dumps(out, ensure_ascii=False, indent=1)
    if a.out:
        a.out.write_text(text + "\n", encoding="utf-8")
    print(text)


if __name__ == "__main__":
    main()
