"""Knock-out benchmark for law induction (INDUCTION-PLAN.md I0b, §2.2-2.3).

For each family written by ``make_families.py``:

1. ``N_SETS`` proto-forms are sampled from its lexicon, and the true cascade
   is built from its laws in order: a law is kept if it parses in alteruphono
   2.0, raises on no form, and changes at least ``MIN_WORK`` forms after the
   laws already kept. The first ``N_LAWS`` such laws are the cascade, and the
   reflexes are the cascade's outputs.
2. Each law in turn is knocked out, and ``induce_laws`` is run on the reduced
   cascade and the reflexes (held-out fraction 0.3, seeded by the family).
3. Each knock-out is described by the law's effect (its *kind*, from aligning
   each form before and after it) and its position, and scored:
   - ``visible``: the reduced cascade leaves residue in at least
     ``min_support`` training sets. An invisible knock-out cannot be found
     from the data and is counted apart.
   - ``proposed``: some candidate or uninduced item is for a residue
     correspondence of the knock-out.
   - ``full@k``: one of the top k candidates, appended to the reduced
     cascade, gives every true reflex (extensional recovery, on all sets,
     training and held-out).
   - ``exact@k``: the same rule text, after whitespace normalisation.
   - ``sets@1``: the share of sets the top candidate restores.
   - the top candidate's held-out net residue, its ties, and the number of
     best-per-correspondence candidates whose held-out net is not positive
     (false proposals);
   - the cost: seconds and candidates examined.

Per-knock-out rows go to ``bench/induction/out/`` (git-ignored: they contain
the laws, some from Index Diachronica). ``--report`` writes aggregate numbers
only, safe to commit after ``check_licence.py``.

    PYTHONPATH=. python scripts/bench/induction/run.py dev --label C3 \\
        --report docs/v2/bench/induction-C3-dev.md
"""

from __future__ import annotations

import argparse
import json
import random
import statistics
import time
from collections import defaultdict
from pathlib import Path

import templates

from alteruphono.derivation import Cascade, Law, check
from alteruphono.induction import induce_laws

OUT = Path("bench/induction/out")
N_SETS = 150
N_LAWS = 6
MIN_WORK = 3
HELD_OUT = 0.3


def _norm(rule: str) -> str:
    return " ".join(rule.split())


def _specs(family, mix, stages):
    """The family's candidate laws, with an extra (templates.py) drawn before
    each at rate ``mix`` from the forms as they stand; ``mix`` 0 is I0b's."""
    rng = random.Random(f"mix:{family['seed']}")
    for spec in family["laws"]:
        if mix and rng.random() < mix:
            extra = templates.extra(rng, sorted(set(stages.values())))
            if extra is not None:
                yield extra
        yield spec


def _truth(family, rnd, mix=0.0):
    words = rnd.sample(family["words"], min(N_SETS, len(family["words"])))
    forms = {f"s{i:03d}": w for i, w in enumerate(words)}
    laws, stages = [], dict(forms)
    for k, spec in enumerate(_specs(family, mix, stages)):
        if len(laws) == N_LAWS:
            break
        try:
            law = Law(spec["rule"], id=f"law{k}")
            one = Cascade("one", [law])
            after = {s: " ".join(one.derive(f).output) for s, f in stages.items()}
        except Exception:  # noqa: BLE001 - unparseable or failing in 2.0: not kept
            continue
        if any(not a.replace("#", "").strip() for a in after.values()):
            continue  # a law that deletes a whole form
        if sum(after[s] != stages[s] for s in stages) < MIN_WORK:
            continue
        laws.append((law, spec["source"]))
        stages.clear()
        stages.update(after)
    return forms, laws, stages


def _kind(before: dict, after: dict) -> str:
    """The law's effect, from aligning each changed form before and after it."""
    kinds = set()
    patterns = set()
    for s in before:
        if before[s] == after[s]:
            continue
        res = sorted(check(before[s], Cascade("id"), after[s]).residue, key=lambda r: r.position)
        # a run of adjacent positions is one multi-segment change if it mixes
        # gaps and segments or differs position by position (a b > b a); the
        # same change at adjacent positions (t a a > t e e) is two changes
        for x, y in zip(res, res[1:]):
            if y.position - x.position <= 1 and (
                    x.pattern != y.pattern or "-" in x.pattern or "-" in y.pattern):
                kinds.add("multi-segment")
        for r in res:
            patterns.add(r.pattern)
            kinds.add("insertion" if r.pattern[0] == "-" else
                      "deletion" if r.pattern[1] == "-" else "substitution")
    if "multi-segment" in kinds:
        return "multi-segment"
    if len(kinds) > 1:
        return "mixed"
    (kind,) = kinds
    if kind != "insertion" and len(patterns) > 1:
        return "merged"
    return kind


def _restores(given: Cascade, law: Law, protos: dict, reflexes: dict) -> int:
    c = Cascade("restored", list(given.laws) + [law])
    return sum(" ".join(c.derive(protos[s]).output) == reflexes[s] for s in protos)


def _restores_at(given: Cascade, law: Law, position: int, protos: dict, reflexes: dict) -> int:
    laws = list(given.laws)
    c = Cascade("restored", laws[:position] + [law] + laws[position:])
    return sum(" ".join(c.derive(protos[s]).output) == reflexes[s] for s in protos)


def _restores_order(given: Cascade, law: Law, order, protos: dict, reflexes: dict) -> int:
    by = {l.label: l for l in given.laws}
    c = Cascade("restored", [law if name == "*" else by[name] for name in order])
    return sum(" ".join(c.derive(protos[s]).output) == reflexes[s] for s in protos)


def _placed(given, cands, k, protos, reflexes, truth=""):
    """I4: restoring with each candidate at its placement (and re-ordered,
    when it was); whether the true position is in the tie set of the first
    candidate that the placement restores fully."""
    if not cands or cands[0].placement is None:
        return {}
    full = [_restores_at(given, c.law, c.placement.position, protos, reflexes) == len(protos) for c in cands[:3]]
    first = next((c for c, f in zip(cands[:3], full) if f), None)
    ro = [c.placement.reordering for c in cands[:3]]
    ro_full = [r is not None and r.order is not None
               and _restores_order(given, c.law, r.order, protos, reflexes) == len(protos)
               for c, r in zip(cands[:3], ro)]
    r0 = cands[0].placement.reordering
    return {
        "placed_full@1": full[0], "placed_full@3": any(full),
        "pos_in_tie": None if first is None else k in first.placement.tied,
        "pos_exact": None if first is None else first.placement.position == k,
        "pos_ties": None if first is None else len(first.placement.tied),
        "reorder_full@3": any(ro_full) or any(full),
        "reorder_improves": any(r is not None and r.improves for r in ro),
        "interacting@1": None if r0 is None else r0.interacting,
        "relation@1": {k2: v for side in (cands[0].placement.earlier, cands[0].placement.later)
                       for k2, v in side.items() if v},
        # the output read at an earlier stage: alternatives reported beside the
        # first three candidates, whether one is the true law, and whether the
        # true position is among its tying positions; outputs taken (end_rule)
        "alt@3": sum(c.placement.alt_rule is not None for c in cands[:3]),
        "alt_exact@3": any(c.placement.alt_rule is not None and _norm(c.placement.alt_rule) == _norm(truth)
                           for c in cands[:3]),
        "alt_pos_in_tie": next((k in c.placement.alt_tied for c in cands[:3]
                                if c.placement.alt_rule is not None and _norm(c.placement.alt_rule) == _norm(truth)),
                               None),
        "end_rule@3": sum(c.placement.end_rule is not None for c in cands[:3]),
    }


def knockouts(family, options, mix=0.0, swap=False):
    rnd = random.Random(family["seed"])
    protos, laws, reflexes = _truth(family, rnd, mix)
    rows = []
    for k, (law, source) in enumerate(laws):
        given = Cascade("given", [l for j, (l, _) in enumerate(laws) if j != k])
        swapped = None
        if swap and len(given.laws) >= 2:
            # I4: the two given laws on either side of the knocked-out slot are
            # also stated in the wrong order (a misordered handbook cascade);
            # swap_matters: the swap changes some set's output
            gl = list(given.laws)
            i = min(max(k - 1, 0), len(gl) - 2)
            gl[i], gl[i + 1] = gl[i + 1], gl[i]
            swapped = Cascade("given", gl)
            swap_matters = any(swapped.derive(f).output != given.derive(f).output for f in protos.values())
            given = swapped
        prefix = Cascade("prefix", [l for l, _ in laws[:k]])
        before = {s: " ".join(prefix.derive(f).output) for s, f in protos.items()}
        after = {s: " ".join(Cascade("one", [law]).derive(f).output) for s, f in before.items()}
        kind = _kind(before, after)
        position = "first" if k == 0 else "last" if k == len(laws) - 1 else "middle"
        knocked = {r.pattern for s in protos for r in check(protos[s], given, reflexes[s]).residue}
        t0 = time.perf_counter()
        ind = induce_laws(given, protos, reflexes, held_out=HELD_OUT, seed=family["seed"], **options)
        seconds = time.perf_counter() - t0
        min_support = options.get("min_support", 2)
        train_res = sum(1 for s in ind.train_sets if check(protos[s], given, reflexes[s]).residue)
        cands = ind.candidates
        restored = [_restores(given, c.law, protos, reflexes) for c in cands[:3]]
        best = ind.best()
        row = {
            "family": family["seed"], "split": family["split"], "law": law.rule, "source": source,
            "kind": kind, "position": position, "visible": train_res >= min_support,
            "proposed": any(c.pattern in knocked for c in cands) or any(p in knocked for p, _ in ind.uninduced),
            "full@1": bool(restored[:1]) and restored[0] == len(protos),
            "full@3": any(r == len(protos) for r in restored),
            "exact@1": bool(cands) and _norm(cands[0].law.rule) == _norm(law.rule),
            "exact@3": any(_norm(c.law.rule) == _norm(law.rule) for c in cands[:3]),
            "sets@1": restored[0] / len(protos) if restored else 0.0,
            "held_net@1": cands[0].held_out.net if cands and cands[0].held_out else None,
            "tied@1": cands[0].tied if cands else None,
            "false": sum(1 for c in best if c.held_out is not None and c.held_out.net <= 0),
            "candidates": len(best), "seconds": seconds, "examined": ind.examined,
            # I2: merged candidates, and those whose held-out gain comes from one
            # member only, or from none (INDUCTION-PLAN.md §4, the negative result)
            "merged": sum(1 for c in best if c.members),
            "merged_one": sum(1 for c in best if c.members
                              and sum(m.held_out_gained > 0 for m in c.members) == 1),
            "merged_none": sum(1 for c in best if c.members
                               and not any(m.held_out_gained for m in c.members)),
            # I3: the share of the residue sets the best run supports (1.0 = the
            # run is seen in every set; less = support split, by alignment ties
            # or by the run reaching past two segments)
            "run_share": max((len(c.support) / train_res for c in cands if c.kind == "multi-segment"),
                             default=None) if train_res else None,
            "k": k,
        }
        if swapped is not None:
            row["swap_matters"] = swap_matters
        row.update(_placed(given, cands, k, protos, reflexes, law.rule))
        rows.append(row)
    return rows, len(laws)


def _rate(rows, key):
    return f"{sum(bool(r[key]) for r in rows)}/{len(rows)}" if rows else "-"


def _pct(rows, key):
    return f"{100 * sum(bool(r[key]) for r in rows) / len(rows):.0f}%" if rows else "-"


def report(rows, label, split, families, short):
    vis = [r for r in rows if r["visible"]]
    lines = [f"# Induction knock-out benchmark: {label}, {split} split", "",
             "Generated by `scripts/bench/induction/run.py`; aggregate numbers only (no rules).",
             "Development numbers, not claims: there is no pre-registration (INDUCTION-PLAN.md §1).",
             "",
             f"- families: {families} ({short} with fewer than {N_LAWS} working laws)",
             f"- knock-outs: {len(rows)}; visible (residue in at least min_support training sets): "
             f"{len(vis)}",
             f"- sets per family: {N_SETS}; held-out fraction {HELD_OUT}", ""]

    def table(title, key):
        groups = defaultdict(list)
        for r in vis:
            groups[r[key]].append(r)
        lines.extend([f"## Visible knock-outs by {title}", "",
                      "| " + title + " | n | proposed | full@1 | full@3 | exact@3 | mean sets@1 |"
                      " mean held-out net@1 | false proposals / candidates |",
                      "|---|---|---|---|---|---|---|---|---|"])
        for g in sorted(groups, key=lambda g: (-len(groups[g]), g)) + ["all"]:
            rs = vis if g == "all" else groups[g]
            if not rs:
                continue
            nets = [r["held_net@1"] for r in rs if r["held_net@1"] is not None]
            lines.append(
                f"| {g} | {len(rs)} | {_pct(rs, 'proposed')} | {_pct(rs, 'full@1')} | "
                f"{_pct(rs, 'full@3')} | {_pct(rs, 'exact@3')} | "
                f"{statistics.mean(r['sets@1'] for r in rs):.2f} | "
                f"{statistics.mean(nets) if nets else 0:.1f} | "
                f"{sum(r['false'] for r in rs)}/{sum(r['candidates'] for r in rs)} |")
        lines.append("")

    table("kind", "kind")
    table("position", "position")
    table("source", "source")
    ties = [r["tied@1"] for r in vis if r["tied@1"]]
    lines.extend(["## Ties and cost", "",
                  f"- mean ties of the top candidate: {statistics.mean(ties):.1f}; "
                  f"share with more than one tying environment: "
                  f"{100 * sum(t > 1 for t in ties) / len(ties):.0f}%" if ties else "- no candidates",
                  f"- seconds per induction: mean {statistics.mean(r['seconds'] for r in rows):.2f}, "
                  f"max {max(r['seconds'] for r in rows):.2f}",
                  f"- candidate laws examined per induction: mean "
                  f"{statistics.mean(r['examined'] for r in rows):.0f}", ""])
    inv = [r for r in rows if not r["visible"]]
    lines.extend(["## Invisible knock-outs", "",
                  f"{len(inv)} knock-outs left residue in fewer than min_support training sets "
                  "(a later law hides the law's effect, or it touched too few sets). They "
                  "cannot be recovered from the data and are not counted above.", ""])
    return "\n".join(lines)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("split", choices=["dev", "eval"])
    ap.add_argument("--label", default="C3")
    ap.add_argument("--families", type=int, default=60)
    ap.add_argument("--report")
    ap.add_argument("--mix", type=float, default=0.0,
                    help="rate of templated/catalogue laws mixed in (I1); 0 is I0b's families")
    ap.add_argument("--option", action="append", default=[], help="induce_laws option, key=value")
    ap.add_argument("--swap", action="store_true",
                    help="I4: also swap the two given laws beside the knocked-out slot")
    args = ap.parse_args()
    options = {}
    for o in args.option:
        k, v = o.split("=", 1)
        options[k] = json.loads(v)
    fams = [json.loads(line) for line in (OUT / f"families-{args.split}.jsonl").open(encoding="utf-8")]
    fams = fams[: args.families]
    rows, short = [], 0
    for fam in fams:
        rs, n = knockouts(fam, options, args.mix, args.swap)
        rows.extend(rs)
        short += n < N_LAWS
    with (OUT / f"knockouts-{args.label}-{args.split}.jsonl").open("w", encoding="utf-8") as fh:
        for r in rows:
            fh.write(json.dumps(r, ensure_ascii=False) + "\n")
    text = report(rows, args.label, args.split, len(fams), short)
    if args.report:
        Path(args.report).parent.mkdir(parents=True, exist_ok=True)
        Path(args.report).write_text(text + "\n", encoding="utf-8")
    print(text)


if __name__ == "__main__":
    main()
