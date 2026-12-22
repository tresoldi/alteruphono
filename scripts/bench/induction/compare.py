"""Compare two knock-out runs side by side (INDUCTION-PLAN.md §2.3, I1 onwards).

Reads ``bench/induction/out/knockouts-{label}-{split}.jsonl`` for a baseline
and a candidate label (the same families: run.py with the same ``--mix``)
and writes aggregate numbers only, by kind and by source, for the visible
knock-outs:

    python scripts/bench/induction/compare.py C3-mix I1-mix dev eval \\
        --title "I1: insertions" --report docs/v2/bench/induction-I1.md
"""

from __future__ import annotations

import argparse
import json
import statistics
from collections import defaultdict
from pathlib import Path

OUT = Path("bench/induction/out")
METRICS = ("full@1", "full@3", "exact@3")


def _load(label: str, split: str) -> list[dict]:
    with (OUT / f"knockouts-{label}-{split}.jsonl").open(encoding="utf-8") as fh:
        return [json.loads(line) for line in fh]


def _pct(rows, key):
    return f"{100 * sum(bool(r[key]) for r in rows) / len(rows):.0f}%" if rows else "-"


def _table(base, cand, key, labels):
    a, b = labels
    groups_a, groups_b = defaultdict(list), defaultdict(list)
    for r in base:
        if r["visible"]:
            groups_a[r[key]].append(r)
    for r in cand:
        if r["visible"]:
            groups_b[r[key]].append(r)
    head = [f"| {key} | n | " + " | ".join(f"{m} {a} | {m} {b}" for m in METRICS)
            + f" | false/cands {a} | false/cands {b} |",
            "|---|---|" + "---|" * (2 * len(METRICS) + 2)]
    lines = head
    names = sorted(set(groups_a) | set(groups_b), key=lambda g: (-len(groups_a.get(g, [])), g))
    for g in [*names, "all"]:
        ra = [r for rs in groups_a.values() for r in rs] if g == "all" else groups_a.get(g, [])
        rb = [r for rs in groups_b.values() for r in rs] if g == "all" else groups_b.get(g, [])
        cells = " | ".join(f"{_pct(ra, m)} | {_pct(rb, m)}" for m in METRICS)
        fa = f"{sum(r['false'] for r in ra)}/{sum(r['candidates'] for r in ra)}"
        fb = f"{sum(r['false'] for r in rb)}/{sum(r['candidates'] for r in rb)}"
        lines.append(f"| {g} | {len(ra)} | {cells} | {fa} | {fb} |")
    return lines


def _n(rows, key):
    return sum(bool(r.get(key)) for r in rows)


def _placement(base, cand, labels):
    """I4: restoring at the placement (and re-ordered), by the knocked-out law's position."""
    a, b = labels
    lines = ["### Placement (I4)", "",
             f"*full@3*: {a} with the candidate appended after the last law; *placed*: {b} with it "
             "at its best position; *re-ordered*: placed, or with the best re-ordering of its "
             "interaction closure (top 3 candidates).", "",
             f"| position | n | full@3 {a} | placed full@3 {b} | placed or re-ordered {b} |",
             "|---|---|---|---|---|"]
    for pos in ("first", "middle", "last", "all"):
        ia = [r for r in base if r["visible"] and (pos == "all" or r["position"] == pos)]
        ib = [r for r in cand if r["visible"] and (pos == "all" or r["position"] == pos)]
        if ib:
            lines.append(f"| {pos} | {len(ib)} | {_n(ia, 'full@3')} | {_n(ib, 'placed_full@3')} | "
                         f"{_n(ib, 'reorder_full@3')} |")
    pl = [r for r in cand if r["visible"] and r.get("pos_in_tie") is not None]
    ties = defaultdict(int)
    for r in pl:
        ties[r["pos_ties"]] += 1
    inter = defaultdict(int)
    for r in cand:
        if r["visible"] and r.get("interacting@1") is not None:
            inter[r["interacting@1"]] += 1
    rel = defaultdict(int)
    for r in cand:
        if r["visible"]:
            for k in r.get("relation@1") or {}:
                rel[k] += 1
    lost = sum(1 for x, y in zip(base, cand) if x["visible"] and x["full@3"] and not y.get("reorder_full@3"))
    lines += ["",
              f"- restored by placement: {len(pl)}; the true position in the tie set: "
              f"{sum(r['pos_in_tie'] for r in pl)}; the true position itself: {sum(r['pos_exact'] for r in pl)}",
              "- tying positions (of the first fully restoring candidate): "
              + ", ".join(f"{k}: {ties[k]}" for k in sorted(ties)),
              "- laws in the top candidate's interaction closure: "
              + ", ".join(f"{k}: {inter[k]}" for k in sorted(inter)),
              "- the top candidate's relations with its neighbours (knock-outs showing each): "
              + ", ".join(f"{k} {rel[k]}" for k in ("feeding", "bleeding", "counterfeeding", "counterbleeding")),
              f"- restored by {a} and by neither the placement nor the re-ordering: {lost}",
              f"- a re-ordering better than the placement (top 3): {_n([r for r in cand if r['visible']], 'reorder_improves')}",
              ""]
    return lines


def _swapped(rows, label):
    """I4: the two given laws beside the knocked-out slot swapped."""
    vis = [r for r in rows if r["visible"]]
    lines = [f"### Misordered given cascades (`{label}`)", "",
             "The two given laws on either side of the knocked-out slot are also swapped; *the swap "
             "matters* when it changes some set's output.", "",
             "| | n | full@3 (appended) | placed full@3 | placed or re-ordered | re-ordering better |",
             "|---|---|---|---|---|---|"]
    for name, rs in (("the swap matters", [r for r in vis if r.get("swap_matters")]),
                     ("the swap is harmless", [r for r in vis if not r.get("swap_matters")])):
        lines.append(f"| {name} | {len(rs)} | {_n(rs, 'full@3')} | {_n(rs, 'placed_full@3')} | "
                     f"{_n(rs, 'reorder_full@3')} | {_n(rs, 'reorder_improves')} |")
    return lines + [""]


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("baseline")
    ap.add_argument("candidate")
    ap.add_argument("splits", nargs="+")
    ap.add_argument("--title", default="Knock-out comparison")
    ap.add_argument("--report")
    ap.add_argument("--swap", help="I4: a run.py --swap label (the given order misordered), reported apart")
    args = ap.parse_args()
    labels = (args.baseline, args.candidate)
    lines = [f"# {args.title}", "",
             "Generated by `scripts/bench/induction/compare.py`; aggregate numbers only (no rules).",
             "Development numbers, not claims: there is no pre-registration (INDUCTION-PLAN.md §1).",
             f"Baseline `{args.baseline}`, candidate `{args.candidate}`, on the same families.", ""]
    for split in args.splits:
        base, cand = _load(args.baseline, split), _load(args.candidate, split)
        if [(r["family"], r["law"]) for r in base] != [(r["family"], r["law"]) for r in cand]:
            raise SystemExit(f"{split}: the two runs do not knock out the same laws")
        vis = sum(r["visible"] for r in base)
        lines += [f"## {split} split", "",
                  f"{len(base)} knock-outs, {vis} visible.", "",
                  "### By kind", "", *_table(base, cand, "kind", labels), "",
                  "### By source", "", *_table(base, cand, "source", labels), "",
                  "### Cost", "",
                  f"- seconds per induction: {args.baseline} "
                  f"{statistics.mean(r['seconds'] for r in base):.2f}, {args.candidate} "
                  f"{statistics.mean(r['seconds'] for r in cand):.2f}",
                  f"- candidate laws examined per induction: {args.baseline} "
                  f"{statistics.mean(r['examined'] for r in base):.0f}, {args.candidate} "
                  f"{statistics.mean(r['examined'] for r in cand):.0f}", ""]
        runs = [(lab, [r for r in rows if r["kind"] == "multi-segment" and r["visible"]])
                for lab, rows in ((args.baseline, base), (args.candidate, cand)) if rows and "run_share" in rows[0]]
        if runs:
            lines += ["### Runs (multi-segment knock-outs)", ""]
            for lab, rows in runs:
                shares = [r["run_share"] for r in rows if r["run_share"] is not None]
                lines.append(f"- {lab}: {len(shares)} of {len(rows)} with a run proposed; best run seen in "
                             f"all residue sets: {sum(s >= 1 for s in shares)}; mean share "
                             f"{statistics.mean(shares) if shares else 0:.2f}")
            lines.append("")
        if cand and "placed_full@3" in cand[0]:
            lines += _placement(base, cand, labels)
            if args.swap:
                lines += _swapped(_load(args.swap, split), args.swap)
        merged = [(lab, rows) for lab, rows in ((args.baseline, base), (args.candidate, cand))
                  if rows and "merged" in rows[0]]
        if merged:
            lines += ["### Merged candidates (best per correspondence)", ""]
            for lab, rows in merged:
                n = sum(r["merged"] for r in rows)
                one = sum(r["merged_one"] for r in rows)
                none = sum(r["merged_none"] for r in rows)
                lines.append(f"- {lab}: {n} proposed; held-out gain from one member only: {one}; "
                             f"from no member: {none}")
            lines.append("")
    text = "\n".join(lines)
    if args.report:
        Path(args.report).write_text(text, encoding="utf-8")
    print(text)


if __name__ == "__main__":
    main()
