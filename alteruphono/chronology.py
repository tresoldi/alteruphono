"""Relative chronology from the evidence: which orders of a daughter's laws
derive its reflexes regularly, and which precedences the data forces.

A cascade's order is a claim. Given the cognate sets of one daughter (a
proto-form and the attested reflex for each), ``infer_chronology`` scores
orders of the cascade's laws by how many reflexes they derive regularly
(exactly), and reports, for every pair of laws:

- whether the data **establishes** that one precedes the other: every order
  that reaches the best score has it so. The ``margin`` is how many cognate
  sets the best order with the reverse precedence loses, and ``support``
  names those sets (``against`` names sets that only the reverse derives);
- or that the data leaves the pair **undetermined**: optimal orders exist
  both ways. That is the honest answer for laws that never interact in these
  forms, whatever a handbook's ordering says.

Each established precedence is classified on the forms that decide it, at
the point in the derivation where the earlier law applies: *feeding* (the
earlier law creates the later law's input), *bleeding* (it destroys it),
*counterfeeding* (the later law would have fed the earlier one, had it come
first), *counterbleeding* (the later law would have bled it). Several can
hold at once; none may (the outputs then simply differ).

Up to ``max_exhaustive`` laws (default 8), every order is evaluated and the
statuses are exact for this table. Beyond that a seeded local search is used,
``exhaustive`` is False, and "established" means "in every optimum found".

A chronology inferred this way is relative to the laws as stated and to the
cognate sets given. A precedence that rests on one or two sets is as strong
as those sets' etymologies.
"""

from __future__ import annotations

import itertools
import random
from dataclasses import dataclass, field
from typing import Iterable, Mapping

from alteruphono.derivation import Cascade, Law, _graphemes, _ids, _split

__all__ = ["Precedence", "Chronology", "infer_chronology"]


@dataclass(frozen=True)
class Precedence:
    earlier: str
    later: str
    status: str  # "established" | "undetermined"
    margin: int  # sets lost by the best order with the reverse precedence (0 if undetermined)
    support: tuple[str, ...] = ()  # regular only with earlier < later
    against: tuple[str, ...] = ()  # regular only with later < earlier
    interactions: tuple[tuple[str, tuple[str, ...]], ...] = ()  # (set id, kinds) for supporting sets
    in_given_order: bool = True  # whether the cascade as given has earlier < later


@dataclass
class Chronology:
    cascade: str
    laws: tuple[str, ...]
    best_score: int
    total: int
    given_score: int
    best_order: tuple[str, ...]
    optimal_orders: int  # how many evaluated orders reach best_score
    orders_evaluated: int
    exhaustive: bool
    precedences: list[Precedence] = field(default_factory=list)
    regular_in_best: tuple[str, ...] = ()
    irregular_in_best: tuple[str, ...] = ()

    def established(self) -> list[Precedence]:
        return [p for p in self.precedences if p.status == "established"]

    def contradicted(self) -> list[Precedence]:
        """Established precedences that the cascade as given violates."""
        return [p for p in self.established() if not p.in_given_order]

    def summary(self) -> str:
        lines = [
            f"{self.cascade or 'cascade'}: given order {self.given_score}/{self.total} regular; "
            f"best {self.best_score}/{self.total} "
            f"({self.optimal_orders} optimal of {self.orders_evaluated} orders"
            f"{'' if self.exhaustive else ', local search'})",
            "  best order: " + " > ".join(self.best_order),
        ]
        for p in self.established():
            kinds = sorted({k for _, ks in p.interactions for k in ks})
            lines.append(
                f"  {p.earlier} before {p.later}: established by {p.margin} set(s)"
                f" ({', '.join(p.support[:5])}{'…' if len(p.support) > 5 else ''})"
                + (f"; {', '.join(kinds)}" if kinds else "")
                + ("" if p.in_given_order else "  [contradicts the given order]")
            )
        und = [p for p in self.precedences if p.status == "undetermined"]
        if und:
            lines.append("  undetermined: " + "; ".join(f"{p.earlier} / {p.later}" for p in und))
        return "\n".join(lines)


def _classify(a: Law, b: Law, x: tuple[str, ...]) -> tuple[str, ...]:
    """Interactions of a (earlier) and b (later) on form x, entering a's slot."""
    ax, bx = a.apply(x), b.apply(x)
    bax = b.apply(ax)  # b after a
    abx = a.apply(bx)  # a after b (the reverse order)
    kinds = []
    if bx == x and bax != ax:
        kinds.append("feeding")
    if bx != x and bax == ax:
        kinds.append("bleeding")
    if ax == x and abx != bx:
        kinds.append("counterfeeding")
    if ax != x and abx == bx:
        kinds.append("counterbleeding")
    return tuple(kinds)


def infer_chronology(
    cascade: Cascade,
    protos: Mapping[str, str | Iterable[str]],
    reflexes: Mapping[str, str | Iterable[str] | None],
    max_exhaustive: int = 8,
    restarts: int = 20,
    seed: int = 0,
) -> Chronology:
    """Infer the relative chronology of ``cascade``'s laws from one daughter's data.

    ``protos[set_id]`` and ``reflexes[set_id]`` are the proto-form and the
    attested reflex of each cognate set; sets without a reflex are skipped.
    Laws are named by their ``label`` (id, or rule text), which must be unique.
    """
    laws = list(cascade.laws)
    labels = [law.label for law in laws]
    if len(set(labels)) != len(labels):
        raise ValueError("law labels must be unique to name precedences")
    n = len(laws)
    sids = sorted(s for s in protos if reflexes.get(s) not in (None, ""))
    if not sids:
        raise ValueError("no cognate set has a reflex")
    starts = [_graphemes(_ids(_split(protos[s]))) for s in sids]
    targets = [_graphemes(_ids(_split(reflexes[s]))) for s in sids]

    cache: dict[tuple[int, tuple[str, ...]], tuple[str, ...]] = {}

    def apply(k: int, form: tuple[str, ...]) -> tuple[str, ...]:
        key = (k, form)
        if key not in cache:
            cache[key] = laws[k].apply(form) if form else form
        return cache[key]

    def mask_of(forms) -> int:
        m = 0
        for i, (f, t) in enumerate(zip(forms, targets)):
            if f == t:
                m |= 1 << i
        return m

    def run(order) -> int:
        forms = starts
        for k in order:
            forms = [apply(k, f) for f in forms]
        return mask_of(forms)

    # best[(i, j)] = (score, mask, order): the best order found with i before j
    best: dict[tuple[int, int], tuple[int, int, tuple[int, ...]]] = {}
    top = {"score": -1, "mask": 0, "order": (), "count": 0}
    evaluated = 0

    def record(order: tuple[int, ...], mask: int) -> None:
        nonlocal evaluated
        evaluated += 1
        score = bin(mask).count("1")
        if score > top["score"]:
            top.update(score=score, mask=mask, order=order, count=1)
        elif score == top["score"]:
            top["count"] += 1
        pos = {k: p for p, k in enumerate(order)}
        for i in range(n):
            for j in range(n):
                if i != j and pos[i] < pos[j]:
                    cur = best.get((i, j))
                    if cur is None or score > cur[0]:
                        best[(i, j)] = (score, mask, order)

    exhaustive = n <= max_exhaustive
    if exhaustive:
        # depth-first over orders, sharing the forms of common prefixes
        def dfs(prefix: tuple[int, ...], forms, remaining: tuple[int, ...]):
            if not remaining:
                record(prefix, mask_of(forms))
                return
            for idx, k in enumerate(remaining):
                dfs(prefix + (k,), [apply(k, f) for f in forms], remaining[:idx] + remaining[idx + 1:])

        dfs((), starts, tuple(range(n)))
    else:
        rnd = random.Random(seed)

        scores: dict[tuple[int, ...], int] = {}

        def visit(order):
            if order not in scores:
                mask = run(order)
                record(order, mask)
                scores[order] = bin(mask).count("1")
            return scores[order]

        for r in range(restarts):
            order = tuple(range(n)) if r == 0 else tuple(rnd.sample(range(n), n))
            score = visit(order)
            improved = True
            while improved:
                improved = False
                for a, b in itertools.combinations(range(n), 2):
                    cand = list(order)
                    cand[a], cand[b] = cand[b], cand[a]
                    cand = tuple(cand)
                    s = visit(cand)
                    if s > score:
                        order, score, improved = cand, s, True
                        break

    given = tuple(range(n))
    given_mask = run(given)
    best_order = top["order"]
    precedences = []
    for i, j in itertools.combinations(range(n), 2):
        sij, sji = best.get((i, j)), best.get((j, i))
        if sij is None or sji is None:  # only possible in local search
            continue
        if sij[0] == sji[0]:
            precedences.append(Precedence(labels[i], labels[j], "undetermined", 0,
                                          in_given_order=True))
            continue
        (e, l), win, lose = ((i, j), sij, sji) if sij[0] > sji[0] else ((j, i), sji, sij)
        support = tuple(sids[b] for b in range(len(sids)) if win[1] >> b & 1 and not lose[1] >> b & 1)
        against = tuple(sids[b] for b in range(len(sids)) if lose[1] >> b & 1 and not win[1] >> b & 1)
        # classify on the winning order's form entering the earlier law's slot
        order = win[2]
        inter = []
        for b in range(len(sids)):
            if sids[b] in support:
                form = starts[b]
                for k in order:
                    if k == e:
                        break
                    form = apply(k, form)
                inter.append((sids[b], _classify(laws[e], laws[l], form)))
        precedences.append(Precedence(labels[e], labels[l], "established", win[0] - lose[0], support, against,
                                      tuple(inter), in_given_order=e < l))
    return Chronology(
        cascade=cascade.name,
        laws=tuple(labels),
        best_score=top["score"],
        total=len(sids),
        given_score=bin(given_mask).count("1"),
        best_order=tuple(labels[k] for k in best_order),
        optimal_orders=top["count"],
        orders_evaluated=evaluated,
        exhaustive=exhaustive,
        precedences=precedences,
        regular_in_best=tuple(sids[b] for b in range(len(sids)) if top["mask"] >> b & 1),
        irregular_in_best=tuple(sids[b] for b in range(len(sids)) if not top["mask"] >> b & 1),
    )
