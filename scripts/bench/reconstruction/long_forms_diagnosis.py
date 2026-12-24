"""probatio item 1, step 1: why do the correspondence-set reconstructions run long?

A diagnosis only: it changes nothing and scores nothing. It reads reflexes
alone. On Romance, Latin is never read (``romance_blind.load_daughters`` drops
it as it reads). On the Lexibank families, every language whose name or ID
begins with "Proto" is dropped as ``languages.csv`` is read: its rows in
``forms.csv`` are skipped unread, and no proto-form is stored or compared.

For each aligned column it records how many languages have a form in the
group (n), how many of them have material at the column (m), whether the
reconstruction keeps the column (its proto-segment is not the gap), and
whether the column decided alone (Sankoff, as ``reconstruct_by_columns``)
keeps it, so that "kept by the column's own arithmetic" can be told from
"kept by pooling". A column is a *majority* column when n < 2m, *half* when
2m = n, *minority* when 2m < n.

* Romance (IE-CoR's six daughters, as the F2 bench tokenises them): the full
  correspondence-set analysis of runs E0 (expert tree, expert units), B1
  (UPGMA on NED, no units), B3 (star, no units) and X2 (star, expert units).
* Lexibank (``--lexibank DIR`` with clones of walworthpolynesian and
  yanglalo, not committed): the column decisions of ``reconstruct_by_columns``
  (no pooling) on the star tree and the UPGMA-NED tree of the reflexes, with
  ``+`` read only to locate morphemes (the forms are reconstructed without
  it); a kept minority column is "in a minority morpheme" when, for some
  language with material there, every segment of that morpheme sits in a
  minority column. Also the mean reconstruction length minus the median
  length of the group's reflexes, and the count of language-group pairs
  with several forms. The proto-forms these datasets carry are never read.
* The probatio example (Polynesian 'mosquito', cognate set 48): the old
  method's output on the UPGMA tree and on the star.

Output: aggregate counts as JSON (no form, except the one example's
reconstructions).

    PYTHONPATH=. python3 scripts/bench/reconstruction/long_forms_diagnosis.py \
        [--lexibank DIR] [--out diagnosis.json]
"""

from __future__ import annotations

import argparse
import csv
import json
import statistics
import sys
import warnings
from collections import Counter, defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import romance_blind as rb  # noqa: E402

from alteruphono.comparative.blind import infer_tree  # noqa: E402
from alteruphono.comparative.correspondence import (  # noqa: E402
    GAP,
    ChangeCosts,
    _column_choice,
    _unmarked,
    align_forms,
    column_environments,
    costs_for,
    reconstruct_by_correspondences,
    sister_clades,
)

LEXIBANK = ("walworthpolynesian", "yanglalo")


def share(m: int, n: int) -> str:
    return "majority" if n < 2 * m else "half" if 2 * m == n else "minority"


def root_branches(tree) -> dict[str, int]:
    out: dict[str, int] = {}

    def walk(node, k):
        if isinstance(node, str):
            out[node] = k
        else:
            for c in node:
                walk(c, k)

    for k, child in enumerate(tree):
        walk(child, k)
    return out


def romance() -> dict:
    groups, _, _ = rb.load_daughters(rb.IECOR)
    usable = {c: g for c, g in groups.items() if len(g) >= 2}
    out = {}
    for name, tree, units in (("E0", "expert", "expert"), ("B1", "upgma", "none"),
                              ("B3", "star", "none"), ("X2", "star", "expert")):
        plain_forms, marked = {}, {}
        for c, g in sorted(usable.items()):
            plain_forms[c], marked[c] = {}, {}
            for lang, row in g.items():
                s, m = rb.tokenise(lang, row["Form"], row["Phonemic_Segments"], units == "expert")
                plain_forms[c][lang], marked[c][lang] = s, m
        t = rb.run_tree(tree, plain_forms)
        with warnings.catch_warnings():
            warnings.simplefilter("ignore")
            an = reconstruct_by_correspondences(marked, t, rb.COSTS)
        branch = root_branches(t)
        tab: Counter = Counter()
        detail: Counter = Counter()
        for gid, al in an.aligned.items():
            for i, env in enumerate(an.environments[gid]):
                leaves = {lang: (_unmarked(al[lang][i]) if lang in al else None)
                          for lang in an.languages}
                present = [lang for lang, v in leaves.items() if v is not None]
                filled = [lang for lang in present if leaves[lang] != GAP]
                n, m = len(present), len(filled)
                kept = an.column_proto(gid, i) != GAP
                sh = share(m, n)
                tab[f"{sh} {'kept' if kept else 'dropped'}"] += 1
                if kept and sh != "majority":
                    alone = _column_choice(t, leaves, costs_for(env, rb.COSTS)) != GAP
                    detail[" ".join((sh, f"m={m}", f"n={n}",
                                     "vowel" if env.startswith("V") else "consonant",
                                     "one root branch" if len({branch[x] for x in filled}) == 1
                                     else "several root branches",
                                     "column arithmetic" if alone else "pooling"))] += 1
        out[name] = {"tree": t, "columns": sum(tab.values()),
                     "by share": dict(sorted(tab.items())),
                     "kept non-majority columns": dict(detail.most_common())}
    return out


def load_lexibank(root: Path) -> dict:
    """{set: {language: [forms, segments with '+']}}; proto-languages dropped as read."""
    with open(root / "cldf" / "languages.csv", encoding="utf-8") as f:
        hidden = {r["ID"] for r in csv.DictReader(f)
                  if r["ID"].lower().startswith("proto")
                  or r.get("Name", "").lower().replace("-", " ").startswith("proto")}
    forms = {}
    with open(root / "cldf" / "forms.csv", encoding="utf-8") as f:
        for r in csv.DictReader(f):
            if r["Language_ID"] in hidden:
                continue  # proto-language: skipped unread
            forms[r["ID"]] = (r["Language_ID"], [s.split("/")[-1] for s in r["Segments"].split()])
    sets: dict = defaultdict(lambda: defaultdict(list))
    with open(root / "cldf" / "cognates.csv", encoding="utf-8") as f:
        for r in csv.DictReader(f):
            if r["Form_ID"] in forms:
                lang, segs = forms[r["Form_ID"]]
                sets[r["Cognateset_ID"]][lang].append(segs)
    return {"hidden_languages": len(hidden), "sets": sets}


def morpheme_index(segs: list[str]) -> list[int]:
    k, out = 0, []
    for s in segs:
        if s == "+":
            k += 1
        else:
            out.append(k)
    return out


def lexibank(root: Path) -> dict:
    costs = ChangeCosts()
    data = load_lexibank(root)
    raw = {k: {lang: v[0] for lang, v in g.items()} for k, g in data["sets"].items()}
    raw = {k: g for k, g in raw.items() if len(g) >= 2}
    several = sum(len(v) >= 2 for k in raw for v in data["sets"][k].values())
    groups = {k: {lang: [s for s in f if s != "+"] for lang, f in g.items()}
              for k, g in raw.items()}
    res = {"hidden_languages": data["hidden_languages"], "sets": len(groups),
           "forms": sum(len(g) for g in groups.values()),
           "forms with +": sum("+" in f for g in raw.values() for f in g.values()),
           "language-set pairs with several forms (the first is used)": several}
    trees = {"star": tuple(sorted({lang for g in groups.values() for lang in g})),
             "upgma": infer_tree(groups, method="upgma", distance="ned")}
    for tname, tree in trees.items():
        langs = list(sister_clades(tree))
        tab: Counter = Counter()
        excess = []
        for k in sorted(groups):
            al = align_forms(groups[k], costs, tree)
            env = column_environments(al, costs)
            mor = {lang: morpheme_index(raw[k][lang]) for lang in groups[k]}
            cols = []
            for i, e in enumerate(env):
                leaves = {lang: (_unmarked(al[lang][i]) if lang in al else None) for lang in langs}
                filled = [lang for lang in al if al[lang][i] != GAP]
                kept = _column_choice(tree, leaves, costs_for(e, costs)) != GAP
                cols.append((len(al), len(filled), kept))
            minority = {i for i, (n, m, _) in enumerate(cols) if 2 * m < n}
            in_min_morpheme = set()
            for lang in al:
                where = [i for i in range(len(env)) if al[lang][i] != GAP]
                by: dict = defaultdict(list)
                for j, i in enumerate(where):
                    by[mor[lang][j]].append(i)
                for cs in by.values():
                    if len(by) >= 2 and all(i in minority for i in cs):
                        in_min_morpheme.update(cs)
            for i, (n, m, kept) in enumerate(cols):
                sh = share(m, n)
                tab[f"{sh} {'kept' if kept else 'dropped'}"] += 1
                if kept and sh == "minority":
                    tab["minority kept: m=" + (str(m) if m < 3 else "3 or more")] += 1
                    tab["minority kept: " + ("in a minority morpheme" if i in in_min_morpheme
                                             else "inside shared morphemes")] += 1
            excess.append(sum(k for _, _, k in cols)
                          - statistics.median(len(f) for f in groups[k].values()))
        res[tname] = {"columns": dict(sorted(tab.items())),
                      "mean length minus median reflex length": round(statistics.mean(excess), 3)}
        if tname == "upgma":
            res[tname]["tree"] = tree
    if root.name == "walworthpolynesian" and "48" in groups:
        from alteruphono.comparative.correspondence import reconstruct_by_columns
        res["example set 48 (old method, columns)"] = {
            t: " ".join(reconstruct_by_columns(groups["48"], tree)) for t, tree in trees.items()}
    return res


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--lexibank", type=Path, default=None,
                    help="directory with clones of " + " and ".join(LEXIBANK))
    ap.add_argument("--out", type=Path, default=None)
    a = ap.parse_args()
    out = {"romance": romance()}
    if a.lexibank:
        for d in LEXIBANK:
            if (a.lexibank / d).exists():
                out[d] = lexibank(a.lexibank / d)
    text = json.dumps(out, ensure_ascii=False, indent=1)
    if a.out:
        a.out.write_text(text + "\n", encoding="utf-8")
    print(text)


if __name__ == "__main__":
    main()
