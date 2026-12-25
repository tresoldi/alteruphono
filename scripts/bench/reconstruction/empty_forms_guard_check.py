"""The guard on empty proto-forms changes no other output: the check.

Reads the work files of empty_forms_diagnosis.py (written before the guard
existed: every output of every rule on every bench, sets and columns), runs
the same analyses with the guard, and compares:

* ``reconstruct_by_correspondences(..., on_error="record")``: every set whose
  earlier output had a segment must have the same output, item for item; every
  set whose earlier output was empty must be absent from ``proto_forms`` and
  recorded in ``errors`` as an ``EmptyProtoFormError``; no other error may
  appear;
* ``reconstruct_by_columns``: the same outputs, except that an earlier empty
  output now raises ``EmptyProtoFormError``.

Prints one line per job and a summary; exits 1 on any difference.

    PYTHONPATH=.:scripts/bench/reconstruction python3 \\
        scripts/bench/reconstruction/empty_forms_guard_check.py --work W \\
        [--lexibank DIR] [--jobs 4]
"""

from __future__ import annotations

import argparse
import json
import sys
import warnings
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import empty_forms_diagnosis as efd  # noqa: E402


def inputs(job: tuple, lexibank: Path | None):
    """The forms, tree and costs of a diagnosis job, rebuilt as it built them."""
    from alteruphono.comparative.blind import apply_units, infer_tree, infer_units
    from alteruphono.comparative.correspondence import ChangeCosts
    kind, *args = job
    if kind == "romance":
        import romance_blind as rb
        run, rule = args
        tree_opt, units = efd.ROMANCE_RUNS[run]
        groups, _, _ = rb.load_daughters(rb.IECOR)
        usable = {c: g for c, g in groups.items() if len(g) >= 2}
        plain_forms, marked = {}, {}
        for c, g in sorted(usable.items()):
            plain_forms[c], marked[c] = {}, {}
            for lang, row in g.items():
                plain_forms[c][lang], marked[c][lang] = rb.tokenise(
                    lang, row["Form"], row["Phonemic_Segments"], units == "expert")
        tree = rb.run_tree(tree_opt, plain_forms)
        costs = ChangeCosts(system_name="ipa", presence=efd.RULES[rule])
        if units == "infer":
            marked = apply_units(marked, infer_units(marked, costs=costs, tree=tree))
        return marked, tree, costs
    if kind == "synthetic":
        import deep_families as df
        regime, seed, tname, rule = args
        fam = df.make_family(int(seed), regime)
        forms = fam.forms()
        tree = {"true": lambda: fam.tree,
                "upgma": lambda: infer_tree(forms, method="upgma", distance="ned"),
                "star": lambda: tuple(sorted({x for g in forms.values() for x in g}))}[tname]()
        return forms, tree, ChangeCosts(presence=efd.RULES[rule])
    name, tname, rule = args
    groups = efd.lexibank_groups(lexibank / name)
    tree = (infer_tree(groups, method="upgma", distance="ned") if tname == "upgma"
            else tuple(sorted({lang for g in groups.values() for lang in g})))
    return groups, tree, ChangeCosts(presence=efd.RULES[rule])


def check(path: str, lexibank: str | None) -> tuple[str, dict]:
    from alteruphono.comparative.correspondence import (
        EmptyProtoFormError,
        plain_form,
        reconstruct_by_columns,
        reconstruct_by_correspondences,
    )
    p = Path(path)
    job = tuple(p.stem.split("__"))
    before = json.loads(p.read_text(encoding="utf-8"))
    forms, tree, costs = inputs(job, Path(lexibank) if lexibank else None)
    with warnings.catch_warnings():
        warnings.simplefilter("ignore")
        an = reconstruct_by_correspondences(forms, tree, costs, on_error="record")
    res = {"sets": 0, "same": 0, "empty recorded": 0, "columns same": 0,
           "columns empty raised": 0, "differences": []}
    old = before["outputs"]["sets"]
    for gid, form in old.items():
        res["sets"] += 1
        if plain_form(form):
            if an.proto_forms.get(gid) == form:
                res["same"] += 1
            else:
                res["differences"].append(f"sets {gid}")
        elif gid not in an.proto_forms and an.errors.get(gid, "").startswith(
                "EmptyProtoFormError: the presence rule"):
            res["empty recorded"] += 1
        else:
            res["differences"].append(f"empty sets {gid}")
    extra = set(an.errors) - {g for g, f in old.items() if not plain_form(f)} - set(
        before["errors"])
    res["differences"] += [f"new error {g}" for g in sorted(extra)]
    res["differences"] += [f"new output {g}" for g in sorted(set(an.proto_forms) - set(old))]
    for gid, form in before["outputs"]["columns"].items():
        try:
            got = reconstruct_by_columns(forms[gid], tree, costs)
        except EmptyProtoFormError:
            got = None
        if plain_form(form):
            ok = got == form
            res["columns same"] += ok
        else:
            ok = got is None
            res["columns empty raised"] += ok
        if not ok:
            res["differences"].append(f"columns {gid}")
    return p.name, res


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--work", type=Path, required=True)
    ap.add_argument("--lexibank", type=Path, default=None)
    ap.add_argument("--jobs", type=int, default=4)
    ap.add_argument("--only", default=None, help="a prefix of the work files to check")
    ap.add_argument("--out", type=Path, default=None, help="per-job results as JSON")
    a = ap.parse_args()
    files = sorted(str(p) for p in a.work.glob("*.json")
                   if a.only is None or p.name.startswith(a.only))
    files.sort(key=lambda f: not Path(f).name.startswith("lexibank"))  # the slowest first
    total = {"jobs": 0, "sets": 0, "same": 0, "empty recorded": 0, "columns same": 0,
             "columns empty raised": 0, "differences": 0}
    out = {}
    lex = str(a.lexibank) if a.lexibank else None
    with ProcessPoolExecutor(a.jobs) as ex:
        for name, r in ex.map(check, files, [lex] * len(files)):
            out[name] = r
            total["jobs"] += 1
            for k in total:
                if k not in ("jobs", "differences"):
                    total[k] += r[k]
            total["differences"] += len(r["differences"])
            print(name, {k: v for k, v in r.items() if k != "differences"},
                  r["differences"][:5], flush=True)
    print(json.dumps(total))
    if a.out:
        a.out.write_text(json.dumps({"total": total, "jobs": out}, indent=1) + "\n")
    sys.exit(1 if total["differences"] else 0)


if __name__ == "__main__":
    main()
