"""probatio, method version 3, step 1: where the remaining excess length comes from.

A diagnosis only: it changes nothing. Under method version 2 (the default),
every aligned column that the reconstruction keeps (its proto-segment is not
the gap) is put in one class, from the column's n (languages with a form in
the group) and m (those with material at the column), and from the counts of
version 2 on the column alone (``presence_changes``: p changes if the root
has a segment, a if it has none):

* ``majority`` / ``majority, tie``: n < 2m, with p < a or p = a (in a
  caterpillar the root's children are often a small clade and the rest, so
  material in the rest and not in the small clade is a tie);
* ``half, tie`` / ``half, strict``: 2m = n, with p = a (a tie, which version 2
  keeps) or p < a. On a star every kept half column is a tie (a *star tie*);
* ``minority, root tie``: 2m < n and p = a: the tie rule keeps material that
  most languages lack (in a binary tree the tie is decided at the root:
  material confined to one child of the root, against one loss in the other);
* ``minority, nested``: 2m < n and p < a: the tree's nesting makes the
  material cheaper to keep than to drop although most languages lack it
  (each of several small clades near the root counts once, as does the large
  clade that lacks it): evidence multiplied by depth;
* ``minority, pooling``: 2m < n and the column alone drops it; its pooled set
  group keeps it.

Data, all allowed by docs/v2/bench/seen-data.md:

* Romance (IE-CoR's six daughters, Latin never read): runs E0, B1, B3, B4 of
  the blind bench, the pooled analysis;
* the reflexes of walworthpolynesian and yanglalo (``--lexibank DIR``),
  proto-languages dropped as ``languages.csv`` is read and their forms
  skipped unread; columns decided alone (``reconstruct_by_columns``), on the
  star and on the UPGMA-NED tree, as in long_forms_diagnosis.py; mean length
  minus the median reflex length beside. The Polynesian example (set 48);
* synthetic families on deep unbalanced trees (``deep_families.py``,
  development seeds only), with their own gold: here each kept column is
  also marked *gained* when no language's material in it continues a
  proto-segment (the generator records each segment's origin), and the
  inherited columns that were dropped are counted, so the excess can be
  located; a gained column is *stacked* when its material comes from two or
  more gain events (different morphemes aligned into one column). On the true
  tree, the UPGMA-NED tree inferred from the reflexes,
  and the star; versions 1 and 2; the library's column-wise majority and the
  modal form (the most frequent reflex, ties to the medoid) beside.

Output: aggregates as JSON (no form, except the example's reconstructions).

    PYTHONPATH=. python3 scripts/bench/reconstruction/v3_diagnosis.py \
        [--lexibank DIR] [--seeds 1-10] [--out diagnosis.json]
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
import deep_families as df  # noqa: E402
import long_forms_diagnosis as lfd  # noqa: E402
import romance_blind as rb  # noqa: E402

from alteruphono.comparative import reconstruct_proto  # noqa: E402
from alteruphono.comparative.blind import (  # noqa: E402
    apply_units,
    form_distance,
    infer_tree,
    infer_units,
)
from alteruphono.comparative.correspondence import (  # noqa: E402
    GAP,
    ChangeCosts,
    _column_choice,
    _unmarked,
    align_forms,
    column_environments,
    costs_for,
    presence_changes,
    reconstruct_by_columns,
    reconstruct_by_correspondences,
    tree_languages,
)

CLASSES = ("majority", "majority, tie", "half, tie", "half, strict", "minority, root tie",
           "minority, nested", "minority, pooling")


def classify(tree, leaves: dict, kept_alone: bool) -> str:
    present = [v for v in leaves.values() if v is not None]
    n, m = len(present), sum(v != GAP for v in present)
    p, a = presence_changes(tree, leaves)
    if n < 2 * m:
        return "majority" if p < a else "majority, tie"
    if 2 * m == n:
        return "half, tie" if p == a else "half, strict"
    if not kept_alone:
        return "minority, pooling"
    return "minority, root tie" if p == a else "minority, nested"


def block_columns(al: dict, width: int) -> set[int]:
    """Columns in a run of two or more adjacent columns whose material is in the
    same languages (the same presence pattern, at least one language with the
    gap): a morpheme gained or lost as a whole leaves such a run; single losses,
    scattered over the form, rarely do."""
    pat = [frozenset(lang for lang in al if al[lang][i] != GAP) for i in range(width)]
    partial = [len(p) < len(al) for p in pat]
    out: set[int] = set()
    for i in range(width - 1):
        if partial[i] and pat[i] and pat[i] == pat[i + 1]:
            out.update((i, i + 1))
    return out


def max_depth(tree) -> int:
    return 0 if isinstance(tree, str) else 1 + max(max_depth(c) for c in tree)


def per_set(counter: Counter, sets: int) -> dict:
    return {k: round(counter[k] / sets, 3) for k in CLASSES if counter[k]} | {
        "total kept non-majority": round(sum(v for k, v in counter.items()
                                             if k in CLASSES and k != "majority") / sets, 3)}


def analyse(an, tree, costs) -> Counter:
    tab: Counter = Counter()
    for gid, al in an.aligned.items():
        blocks = block_columns(al, len(an.environments[gid]))
        for i, env in enumerate(an.environments[gid]):
            if an.column_proto(gid, i) == GAP:
                continue
            leaves = {lang: (_unmarked(al[lang][i]) if lang in al else None)
                      for lang in an.languages}
            alone = _column_choice(tree, leaves, costs_for(env, costs)) != GAP
            cl = classify(tree, leaves, alone)
            tab[cl] += 1
            tab[cl + " | in a block"] += i in blocks
    return tab


def romance() -> dict:
    groups, _, _ = rb.load_daughters(rb.IECOR)
    usable = {c: g for c, g in groups.items() if len(g) >= 2}
    costs = ChangeCosts(system_name="ipa", presence="counted")
    out = {}
    for name, tree, units in (("E0", "expert", "expert"), ("B1", "upgma", "none"),
                              ("B3", "star", "none"), ("B4", "star", "infer")):
        plain_forms, marked = {}, {}
        for c, g in sorted(usable.items()):
            plain_forms[c], marked[c] = {}, {}
            for lang, row in g.items():
                s, mk = rb.tokenise(lang, row["Form"], row["Phonemic_Segments"], units == "expert")
                plain_forms[c][lang], marked[c][lang] = s, mk
        t = rb.run_tree(tree, plain_forms)
        if units == "infer":
            marked = apply_units(marked, infer_units(marked, costs=costs, tree=t))
        with warnings.catch_warnings():
            warnings.simplefilter("ignore")
            an = reconstruct_by_correspondences(marked, t, costs)
        tab = analyse(an, t, costs)
        out[name] = {"tree": t, "max depth": max_depth(t), "sets": len(an.aligned),
                     "kept columns per set, version 2": per_set(tab, len(an.aligned)),
                     "kept columns, counts": {k: tab[k] for k in CLASSES},
                     "of them in a block": {k: tab[k + " | in a block"] for k in CLASSES}}
    return out


def lexibank(root: Path) -> dict:
    costs = ChangeCosts(presence="counted")
    data = lfd.load_lexibank(root)
    raw = {k: {lang: v[0] for lang, v in g.items()} for k, g in data["sets"].items()}
    raw = {k: g for k, g in raw.items() if len(g) >= 2}
    groups = {k: {lang: [s for s in f if s != "+"] for lang, f in g.items()}
              for k, g in raw.items()}
    res: dict = {"sets": len(groups)}
    trees = {"star": tuple(sorted({lang for g in groups.values() for lang in g})),
             "upgma": infer_tree(groups, method="upgma", distance="ned")}
    for tname, tree in trees.items():
        langs = tree_languages(tree)
        tab: Counter = Counter()
        lengths = []
        for k in sorted(groups):
            al = align_forms(groups[k], costs, tree)
            env = column_environments(al, costs)
            kept = 0
            blocks = block_columns(al, len(env))
            for i, e in enumerate(env):
                leaves = {lang: (_unmarked(al[lang][i]) if lang in al else None) for lang in langs}
                if _column_choice(tree, leaves, costs_for(e, costs)) == GAP:
                    continue
                kept += 1
                cl = classify(tree, leaves, True)
                tab[cl] += 1
                tab[cl + " | in a block"] += i in blocks
            lengths.append(kept - statistics.median(len(f) for f in groups[k].values()))
        res[tname] = {"max depth": max_depth(tree),
                      "kept columns per set, version 2 (columns alone)": per_set(tab, len(groups)),
                      "kept columns, counts": {k: tab[k] for k in CLASSES},
                      "of them in a block": {k: tab[k + " | in a block"] for k in CLASSES},
                      "mean length minus median reflex length":
                          round(statistics.mean(lengths), 3)}
    if root.name == "walworthpolynesian" and "48" in groups:
        g = groups["48"]
        res["example set 48"] = {}
        for t, tree in trees.items():
            row = {f"version {v}": " ".join(reconstruct_by_columns(g, tree, version=v))
                   for v in (1, 2)}
            al = align_forms(g, costs, tree)
            env = column_environments(al, costs)
            langs = tree_languages(tree)
            cls = []
            for i, e in enumerate(env):
                leaves = {lang: (_unmarked(al[lang][i]) if lang in al else None) for lang in langs}
                if _column_choice(tree, leaves, costs_for(e, costs)) != GAP:
                    p, a = presence_changes(tree, leaves)
                    present = [v for v in leaves.values() if v is not None]
                    m = sum(v != GAP for v in present)
                    cls.append(f"{classify(tree, leaves, True)} (m {m} of {len(present)}, "
                               f"p {p}, a {a})")
            row["kept columns, version 2"] = cls
            res["example set 48"][t] = row
    return res


def modal_form(forms: dict) -> list[str]:
    c = Counter(tuple(f) for f in forms.values())
    top = max(c.values())
    tied = sorted(f for f, k in c.items() if k == top)
    if len(tied) == 1:
        return list(tied[0])
    others = list(forms.values())
    return list(min(tied, key=lambda f: (statistics.mean(form_distance(f, o) for o in others), f)))


def ned(a, b) -> float:
    return form_distance(a, b) if (a or b) else 0.0


def synthetic(seeds: list[int], regime: str) -> dict:
    costs = ChangeCosts(presence="counted")
    agg: dict = {}
    for seed in seeds:
        fam = df.make_family(seed, regime)
        forms = fam.forms()
        trees = {"true": fam.tree, "upgma": infer_tree(forms, method="upgma", distance="ned"),
                 "star": tuple(sorted({x for g in forms.values() for x in g}))}
        base = {"majority": {c: [s for s in reconstruct_proto(g, method="majority") if s]
                             for c, g in forms.items()},
                "modal": {c: modal_form(g) for c, g in forms.items()}}
        for b, rec in base.items():
            a = agg.setdefault(b, {"ned": [], "len": []})
            for c in forms:
                a["ned"].append(ned(rec[c], fam.proto[c]))
                a["len"].append(len(rec[c]) - len(fam.proto[c]))
        for tname, tree in trees.items():
            for v in (1, 2):
                with warnings.catch_warnings():
                    warnings.simplefilter("ignore")
                    an = reconstruct_by_correspondences(forms, tree, version=v)
                key = f"{tname} v{v}"
                a = agg.setdefault(key, {"ned": [], "len": [], "depth": [],
                                         "kept": Counter(), "gained": Counter(),
                                         "stacked": Counter(),
                                         "dropped inherited": 0, "sets": 0})
                a["depth"].append(max_depth(tree))
                for c in forms:
                    p = [s for s in an.proto_forms[c] if s]
                    a["ned"].append(ned(p, fam.proto[c]))
                    a["len"].append(len(p) - len(fam.proto[c]))
                if v != 2:
                    continue
                for c, al in an.aligned.items():
                    a["sets"] += 1
                    pos = {lang: 0 for lang in al}
                    blocks = block_columns(al, len(an.environments[c]))
                    for lang in al:  # the alignment keeps each form's segments in order
                        assert [x for x in al[lang] if x != GAP] == forms[c][lang], (c, lang)
                    for i, env in enumerate(an.environments[c]):
                        leaves = {lang: (_unmarked(al[lang][i]) if lang in al else None)
                                  for lang in an.languages}
                        origins, events = [], set()
                        for lang in al:
                            if al[lang][i] != GAP:
                                seg = fam.reflexes[c][lang][pos[lang]]
                                origins.append(seg.origin)
                                events.add(seg.event)
                                pos[lang] += 1
                        gained = all(o is None for o in origins)
                        stacked = gained and len(events) >= 2
                        if an.column_proto(c, i) == GAP:
                            a["dropped inherited"] += not gained
                            continue
                        alone = _column_choice(tree, leaves, costs_for(env, costs)) != GAP
                        cl = classify(tree, leaves, alone)
                        a["kept"][cl] += 1
                        a["gained"][cl] += gained
                        a["stacked"][cl] += stacked
                        b = " | in a block" if i in blocks else " | single"
                        a["kept"][cl + b] += 1
                        a["gained"][cl + b] += gained
    out = {}
    for key, a in agg.items():
        row = {"sets": len(a["ned"]), "NED": round(statistics.mean(a["ned"]), 4),
               "length minus gold": round(statistics.mean(a["len"]), 3)}
        if "depth" in a:
            row["max depth, mean"] = round(statistics.mean(a["depth"]), 1)
        if a.get("sets"):
            s = a["sets"]
            row["kept columns per set"] = per_set(a["kept"], s)
            row["of them gained (not in the gold) per set"] = per_set(a["gained"], s)
            row["kept gained columns, per set, all classes"] = round(
                sum(a["gained"][k] for k in CLASSES) / s, 3)
            row["of the gained, stacked (material of two or more gain events) per set"] = \
                per_set(a["stacked"], s)
            row["dropped inherited columns per set"] = round(a["dropped inherited"] / s, 3)
            row["counts [kept, of them gained]"] = {
                k + b: [a["kept"][k + b], a["gained"][k + b]]
                for k in CLASSES for b in ("", " | in a block", " | single")}
        out[key] = row
    return out


def seed_list(text: str) -> list[int]:
    if "-" in text:
        a, b = text.split("-")
        return list(range(int(a), int(b) + 1))
    return [int(x) for x in text.split(",")]


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--lexibank", type=Path, default=None)
    ap.add_argument("--seeds", default="1-10", help="development seeds of deep_families.py")
    ap.add_argument("--skip-romance", action="store_true")
    ap.add_argument("--out", type=Path, default=None)
    a = ap.parse_args()
    out: dict = {}
    if not a.skip_romance:
        out["romance"] = romance()
    if a.lexibank:
        for d in lfd.LEXIBANK:
            if (a.lexibank / d).exists():
                out[d] = lexibank(a.lexibank / d)
    for regime in sorted(df.RATES, reverse=True):
        out[f"synthetic deep, {regime} regime (development seeds {a.seeds})"] = synthetic(
            seed_list(a.seeds), regime)
    text = json.dumps(out, ensure_ascii=False, indent=1)
    if a.out:
        a.out.write_text(text + "\n", encoding="utf-8")
    print(text)


if __name__ == "__main__":
    main()
