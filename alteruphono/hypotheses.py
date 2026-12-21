"""Rival hypotheses side by side: two or more reconstructions (proto-forms
plus each daughter's cascade) audited on the same cognate table.

This is the comparative method's own argument form. Each hypothesis is run
through the regularity test (``derivation.audit``) on the same reflexes, and
``compare_hypotheses`` reports:

- for every reflex (a cognate set in one daughter), which hypotheses derive
  it regularly; grouped as explained by all, by only some (each subset
  named), or by none. A reflex a hypothesis does not reach (it reconstructs
  no proto-form for the set, or has no cascade for the daughter) is
  ``not reached``, kept apart from "derived irregularly";
- the same at the level of whole cognate sets (every reflex regular);
- for every law of every hypothesis, the reflexes that **need** it: those
  the hypothesis derives regularly with the law and irregularly without it
  (the law is removed and the reflex re-derived). A law nothing needs is
  idle or redundant on this table. The test removes one law at a time, so
  two laws that can stand in for each other each show as not needed;
- the size of each hypothesis: laws stated, laws needed.

Nothing here declares a winner. The counts are on named reflexes, and how to
weigh a set one hypothesis explains against a law the other saves is the
argument, not the arithmetic.
"""

from __future__ import annotations

from dataclasses import dataclass, field
from typing import Iterable, Mapping

from alteruphono.derivation import Audit, Cascade, audit, check

Reflex = tuple[str, str]  # (set id, branch)


@dataclass
class Hypothesis:
    name: str
    protos: Mapping[str, str | Iterable[str]]
    cascades: Mapping[str, Cascade]
    source: str = ""


@dataclass
class Comparison:
    names: tuple[str, ...]
    reflexes: tuple[Reflex, ...]  # every attested reflex in the table
    audits: dict[str, Audit]
    explains: dict[str, frozenset[Reflex]]
    unreached: dict[str, frozenset[Reflex]]
    needs: dict[str, dict[tuple[str, str], tuple[Reflex, ...]]]  # (branch, law label) -> reflexes
    laws: dict[str, int]
    sources: dict[str, str] = field(default_factory=dict)

    def explained_by(self, r: Reflex) -> frozenset[str]:
        return frozenset(n for n in self.names if r in self.explains[n])

    def groups(self) -> dict[frozenset[str], tuple[Reflex, ...]]:
        """Reflexes grouped by the exact set of hypotheses that explain them."""
        out: dict[frozenset[str], list[Reflex]] = {}
        for r in self.reflexes:
            out.setdefault(self.explained_by(r), []).append(r)
        return {k: tuple(v) for k, v in out.items()}

    def only(self, name: str) -> tuple[Reflex, ...]:
        return self.groups().get(frozenset([name]), ())

    def shared(self) -> tuple[Reflex, ...]:
        return self.groups().get(frozenset(self.names), ())

    def neither(self) -> tuple[Reflex, ...]:
        return self.groups().get(frozenset(), ())

    def sets(self) -> tuple[str, ...]:
        return tuple(sorted({s for s, _ in self.reflexes}))

    def sets_explained(self, name: str) -> tuple[str, ...]:
        """Cognate sets all of whose reflexes the hypothesis derives regularly."""
        by_set: dict[str, list[Reflex]] = {}
        for r in self.reflexes:
            by_set.setdefault(r[0], []).append(r)
        return tuple(s for s in sorted(by_set) if all(r in self.explains[name] for r in by_set[s]))

    def needed_laws(self, name: str) -> list[tuple[str, str]]:
        return [k for k, v in self.needs[name].items() if v]

    def unneeded_laws(self, name: str) -> list[tuple[str, str]]:
        return [k for k, v in self.needs[name].items() if not v]

    def residue(self, name: str, r: Reflex):
        c = self.audits[name].checks.get(r)
        return None if c is None else c.residue

    def summary(self) -> str:
        n = len(self.reflexes)
        lines = [f"{len(self.sets())} cognate sets, {n} reflexes"]
        for h in self.names:
            src = f" ({self.sources[h]})" if self.sources.get(h) else ""
            k = self.laws[h]
            lines.append(f"{h}{src}: {len(self.explains[h])}/{n} reflexes, "
                         f"{len(self.sets_explained(h))}/{len(self.sets())} sets regular; "
                         f"{k} law{'' if k == 1 else 's'}, {len(self.needed_laws(h))} needed")
        groups = self.groups()
        for key in sorted(groups, key=lambda k: (-len(k), sorted(k))):
            label = ("all" if key == frozenset(self.names) else
                     "none" if not key else "only " + " + ".join(sorted(key)))
            rs = groups[key]
            lines.append(f"  explained by {label}: {len(rs)}"
                         + ("" if key == frozenset(self.names) else
                            "  (" + ", ".join(f"{s}/{b}" for s, b in rs[:6]) + ("…" if len(rs) > 6 else "") + ")"))
        for h in self.names:
            if self.unreached[h]:
                lines.append(f"  {h}: not reached (no proto-form or no cascade): "
                             + ", ".join(f"{s}/{b}" for s, b in sorted(self.unreached[h])))
        for h in self.names:
            idle = self.unneeded_laws(h)
            if idle:
                lines.append(f"  {h}: not needed by any reflex: "
                             + ", ".join(f"{law} ({b})" for b, law in idle))
        return "\n".join(lines)


def _attested(reflexes, sid, b):
    a = reflexes.get(sid, {}).get(b)
    return None if a is None or (isinstance(a, str) and not a.strip()) else a


def compare_hypotheses(
    hypotheses: Iterable[Hypothesis],
    reflexes: Mapping[str, Mapping[str, str | Iterable[str] | None]],
) -> Comparison:
    """Audit every hypothesis on ``reflexes[set_id][branch]`` and compare.

    The table's reflexes are fixed by ``reflexes`` alone, so every hypothesis
    answers for the same data, including sets it does not reconstruct.
    """
    hyps = list(hypotheses)
    names = tuple(h.name for h in hyps)
    if len(hyps) < 2:
        raise ValueError("a comparison needs at least two hypotheses")
    if len(set(names)) != len(names):
        raise ValueError("hypothesis names must be distinct")
    table = tuple(sorted((s, b) for s, row in reflexes.items() for b in row
                         if _attested(reflexes, s, b) is not None))
    if not table:
        raise ValueError("the table has no attested reflex")

    audits, explains, unreached, needs, laws = {}, {}, {}, {}, {}
    for h in hyps:
        reached = [(s, b) for s, b in table if s in h.protos and b in h.cascades]
        sub: dict[str, dict[str, object]] = {}
        for s, b in reached:
            sub.setdefault(s, {})[b] = reflexes[s][b]
        a = audit({s: h.protos[s] for s in sub}, h.cascades, sub)
        a.missing = []  # reflexes outside the table are not this comparison's business
        audits[h.name] = a
        regular = frozenset(k for k, c in a.checks.items() if c.regular)
        explains[h.name] = regular
        unreached[h.name] = frozenset(table) - frozenset(reached)
        laws[h.name] = sum(len(c) for c in h.cascades.values())
        need: dict[tuple[str, str], tuple[Reflex, ...]] = {}
        for b, casc in sorted(h.cascades.items()):
            mine = [r for r in sorted(regular) if r[1] == b]
            labels = [law.label for law in casc.laws]
            for i, law in enumerate(casc.laws):
                ablated = Cascade(casc.name, casc.laws[:i] + casc.laws[i + 1:])
                key = law.label if labels.count(law.label) == 1 else f"{law.label}#{i + 1}"
                need[(b, key)] = tuple(
                    r for r in mine
                    if not check(h.protos[r[0]], ablated, reflexes[r[0]][b]).regular)
        needs[h.name] = need
    return Comparison(names, table, audits, explains, unreached, needs, laws,
                      {h.name: h.source for h in hyps})


__all__ = ["Comparison", "Hypothesis", "compare_hypotheses"]
