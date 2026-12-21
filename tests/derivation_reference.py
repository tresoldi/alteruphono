"""REFERENCE: the pure-Python implementation of alteruphono.derivation (as of a68f7d7),
kept as the oracle that the C layer (src/derivation.c) is compared against in
tests/test_derivation_parity.py. Not part of the package. One change: segment
distances are computed in canonical order, as the C layer does.

Executable derivations: the regularity test of the comparative method.

A reconstruction is only as good as the derivations it licenses. This module
makes those derivations explicit objects, so that a proposed proto-form and a
proposed set of sound laws can be *run* and *checked* rather than asserted:

- a ``Law`` is one sound change (alteruphono rule notation) with its
  provenance: who states it, where, and an identifier to cite it by;
- a ``Cascade`` is the ordered laws of one line of descent (proto -> daughter);
  its order is the relative chronology;
- ``Cascade.derive`` runs a proto-form through the cascade and records every
  step (which law changed the form, from what, to what);
- ``Cascade.antecedents`` runs the cascade backward: every form that the
  cascade maps onto a given reflex, each one verified by running it forward
  again (alteruphono's single-rule ``backward`` proposes candidates; only the
  verified ones are kept);
- ``check`` compares a derivation's output with the attested reflex and
  returns the residue: the aligned positions where derived and attested
  forms differ;
- ``audit`` runs the whole test over a cognate table: one proto-form per
  cognate set, one cascade per daughter, and reports which reflexes are
  regular, which laws did work (and where), and the residue correspondences
  that no law accounts for. Those residue patterns are where missing laws,
  borrowings, analogy or a wrong reconstruction show up.

Nothing here decides between rival reconstructions. It makes each rival
executable, so the evidence for and against it can be counted.

Forms are space-separated segments without boundaries ("k w a t t u o r");
word boundaries are added internally, so laws may refer to "#".
"""

from __future__ import annotations

import json
from collections import Counter, defaultdict
from dataclasses import dataclass, field
from typing import Iterable, Mapping

from alteruphono import _core
from alteruphono.parser import parse_rule

__all__ = [
    "Law",
    "Cascade",
    "Step",
    "Derivation",
    "Antecedents",
    "Residue",
    "Check",
    "check",
    "Audit",
    "audit",
    "segment_distance",
    "Reconstruction",
    "reconstruct",
]


# ---------------------------------------------------------------------------
# forms


def _split(form: str | Iterable[str]) -> tuple[str, ...]:
    if isinstance(form, str):
        segs = tuple(s for s in form.split() if s != "#")
    else:
        segs = tuple(str(s) for s in form if str(s) != "#")
    if not segs:
        raise ValueError("a form needs at least one segment")
    return segs


def _to_seq(segs: tuple[str, ...]):
    return _core.parse_sequence("# " + " ".join(segs) + " #")


def _from_seq(seq) -> tuple[str, ...]:
    return tuple(s for s in (str(e) for e in seq) if s not in ("#", ""))


def _text(segs: tuple[str, ...]) -> str:
    return " ".join(segs)


# ---------------------------------------------------------------------------
# laws and cascades


@dataclass(frozen=True)
class Law:
    """One sound change, with its provenance.

    ``rule`` is alteruphono notation ("p > b / V _ V"). ``id`` is the name the
    law is cited by. ``source`` and ``locus`` say who states it and where (a
    handbook and its section, a paper and its page); ``note`` is free text.
    """

    rule: str
    id: str = ""
    source: str = ""
    locus: str = ""
    note: str = ""

    def __post_init__(self) -> None:
        parsed = parse_rule(self.rule)  # fail early, with the parser's diagnosis
        object.__setattr__(self, "_parsed", parsed)

    @property
    def label(self) -> str:
        return self.id or self.rule

    def apply(self, segs: tuple[str, ...]) -> tuple[str, ...]:
        return _from_seq(_core.forward(_to_seq(segs), self._parsed))

    def proposals(self, segs: tuple[str, ...]) -> list[tuple[str, ...]]:
        """Unverified antecedents from alteruphono's backward."""
        out = []
        for cand in _core.backward(_to_seq(segs), self._parsed):
            c = _from_seq(cand)
            if c:
                out.append(c)
        return out

    def to_dict(self) -> dict:
        return {k: v for k, v in (("rule", self.rule), ("id", self.id), ("source", self.source),
                                  ("locus", self.locus), ("note", self.note)) if v}

    @classmethod
    def from_dict(cls, d: Mapping) -> "Law":
        return cls(**{k: d[k] for k in ("rule", "id", "source", "locus", "note") if k in d})


@dataclass(frozen=True)
class Step:
    law: Law
    before: tuple[str, ...]
    after: tuple[str, ...]

    @property
    def changed(self) -> bool:
        return self.before != self.after


@dataclass(frozen=True)
class Derivation:
    """A form run through a cascade, step by step."""

    cascade: str
    input: tuple[str, ...]
    steps: tuple[Step, ...]

    @property
    def output(self) -> tuple[str, ...]:
        return self.steps[-1].after if self.steps else self.input

    @property
    def applied(self) -> tuple[Law, ...]:
        """The laws that changed the form, in order."""
        return tuple(s.law for s in self.steps if s.changed)

    def explain(self) -> str:
        lines = [f"*{_text(self.input)}  ({self.cascade or 'cascade'})"]
        for s in self.steps:
            if s.changed:
                lines.append(f"  > {_text(s.after)}   [{s.law.label}]")
        if not self.applied:
            lines.append("  (no law applies)")
        return "\n".join(lines)


@dataclass(frozen=True)
class Antecedents:
    """Every form the cascade maps onto ``reflex``, verified by derivation.

    ``complete`` is False when the search hit ``limit`` and was cut short:
    the forms listed are then verified but not exhaustive.
    """

    reflex: tuple[str, ...]
    forms: tuple[tuple[str, ...], ...]
    complete: bool


@dataclass
class Cascade:
    """The ordered laws of one line of descent; the order is the chronology."""

    name: str = ""
    laws: list[Law] = field(default_factory=list)
    source: str = ""

    def add(self, rule: str | Law, **meta) -> "Cascade":
        self.laws.append(rule if isinstance(rule, Law) else Law(rule, **meta))
        return self

    def __len__(self) -> int:
        return len(self.laws)

    def __iter__(self):
        return iter(self.laws)

    def derive(self, form: str | Iterable[str]) -> Derivation:
        cur = _split(form)
        start, steps = cur, []
        for law in self.laws:
            nxt = law.apply(cur)
            steps.append(Step(law, cur, nxt))
            cur = nxt
        return Derivation(self.name, start, tuple(steps))

    def antecedents(self, reflex: str | Iterable[str], limit: int = 1000) -> Antecedents:
        """Run the cascade backward from ``reflex``.

        Laws are undone from the last to the first. At each law, a proposal is
        kept only if applying that law to it gives back the current form, so
        what survives is exactly the set of forms the cascade derives the
        reflex from (up to ``limit`` intermediate forms per stage).
        """
        target = _split(reflex)
        frontier, complete = {target}, True
        for law in reversed(self.laws):
            nxt = set()
            for cur in sorted(frontier):
                for cand in law.proposals(cur):
                    if cand not in nxt and law.apply(cand) == cur:
                        nxt.add(cand)
                        if len(nxt) >= limit:
                            complete = False
                            break
                if not complete and len(nxt) >= limit:
                    break
            frontier = nxt
            if not frontier:
                break
        forms = tuple(sorted(f for f in frontier if self.derive(f).output == target))
        return Antecedents(target, forms, complete)

    def to_dict(self) -> dict:
        d = {"name": self.name, "laws": [law.to_dict() for law in self.laws]}
        if self.source:
            d["source"] = self.source
        return d

    @classmethod
    def from_dict(cls, d: Mapping) -> "Cascade":
        return cls(d.get("name", ""), [Law.from_dict(x) for x in d.get("laws", [])], d.get("source", ""))

    def to_json(self) -> str:
        return json.dumps(self.to_dict(), ensure_ascii=False, indent=2)

    @classmethod
    def from_json(cls, text: str) -> "Cascade":
        return cls.from_dict(json.loads(text))


# ---------------------------------------------------------------------------
# checking a derivation against an attested reflex


@dataclass(frozen=True)
class Residue:
    """One aligned position where derived and attested forms differ.

    ``derived`` or ``attested`` is None for a gap (a segment one side has and
    the other lacks). ``left`` and ``right`` are the derived form's
    neighbours ("#" at an edge), the environment the mismatch occurs in.
    """

    position: int
    derived: str | None
    attested: str | None
    left: str
    right: str

    @property
    def pattern(self) -> tuple[str, str]:
        return (self.derived or "-", self.attested or "-")


GAP = 0.55  # the change model's extraction uses the same gap cost (TRAINING_SPLIT.md 3)
_DIST: dict[tuple[str, str], float] = {}


def segment_distance(a: str, b: str) -> float:
    """merkmal's dissimilarity of two segments (1.0 when merkmal cannot compare them)."""
    if a == b:
        return 0.0
    key = (a, b) if a < b else (b, a)
    if key not in _DIST:
        d = _core._native.segment_distance(_core.context(), *key)
        _DIST[key] = 1.0 if d is None else d
    return _DIST[key]


def _align(a: tuple[str, ...], b: tuple[str, ...]) -> list[tuple[str | None, str | None]]:
    """Global alignment: substitution costs merkmal's distance, a gap GAP.

    Deterministic: on equal cost a substitution is preferred, then a gap in
    the attested form."""
    n, m = len(a), len(b)
    d = [[0.0] * (m + 1) for _ in range(n + 1)]
    for i in range(1, n + 1):
        d[i][0] = i * GAP
    for j in range(1, m + 1):
        d[0][j] = j * GAP
    for i in range(1, n + 1):
        for j in range(1, m + 1):
            d[i][j] = min(d[i - 1][j - 1] + segment_distance(a[i - 1], b[j - 1]),
                          d[i - 1][j] + GAP, d[i][j - 1] + GAP)
    out, i, j = [], n, m
    eps = 1e-12
    while i > 0 or j > 0:
        if i > 0 and j > 0 and abs(d[i][j] - (d[i - 1][j - 1] + segment_distance(a[i - 1], b[j - 1]))) < eps:
            out.append((a[i - 1], b[j - 1]))
            i, j = i - 1, j - 1
        elif i > 0 and abs(d[i][j] - (d[i - 1][j] + GAP)) < eps:
            out.append((a[i - 1], None))
            i -= 1
        else:
            out.append((None, b[j - 1]))
            j -= 1
    out.reverse()
    return out


@dataclass(frozen=True)
class Check:
    derivation: Derivation
    attested: tuple[str, ...]
    residue: tuple[Residue, ...]

    @property
    def regular(self) -> bool:
        return not self.residue

    def explain(self) -> str:
        head = self.derivation.explain()
        verdict = (f"  = {_text(self.attested)}: regular" if self.regular else
                   f"  ≠ {_text(self.attested)}: " + "; ".join(
                       f"{r.pattern[0]} for {r.pattern[1]} / {r.left} _ {r.right}" for r in self.residue))
        return head + "\n" + verdict


def check(proto: str | Iterable[str], cascade: Cascade, attested: str | Iterable[str]) -> Check:
    """Derive ``proto`` through ``cascade`` and compare with ``attested``."""
    der = cascade.derive(proto)
    att = _split(attested)
    out = der.output
    residue, pos = [], 0
    for x, y in _align(out, att):
        if x != y:
            left = out[pos - 1] if pos > 0 else "#"
            right_i = pos + 1 if x is not None else pos
            right = out[right_i] if right_i < len(out) else "#"
            residue.append(Residue(pos, x, y, left, right))
        if x is not None:
            pos += 1
    return Check(der, att, tuple(residue))


# ---------------------------------------------------------------------------
# the regularity audit over a cognate table


@dataclass
class Audit:
    """The regularity test over a cognate table.

    ``checks[(set_id, branch)]`` is each reflex's ``Check``. The summaries:
    ``regular_rate(branch)``; ``law_work[branch][law label]``, the cognate
    sets in which the law changed the form; ``residue_patterns(branch)``, the
    unexplained correspondences (derived, attested) with their counts and
    the sets they occur in.
    """

    checks: dict[tuple[str, str], Check] = field(default_factory=dict)
    missing: list[tuple[str, str]] = field(default_factory=list)

    def branches(self) -> list[str]:
        return sorted({b for _, b in self.checks})

    def regular_rate(self, branch: str | None = None) -> float:
        cs = [c for (_, b), c in self.checks.items() if branch is None or b == branch]
        return sum(c.regular for c in cs) / len(cs) if cs else float("nan")

    @property
    def law_work(self) -> dict[str, dict[str, list[str]]]:
        work: dict[str, dict[str, list[str]]] = defaultdict(lambda: defaultdict(list))
        for (sid, b), c in sorted(self.checks.items()):
            for law in c.derivation.applied:
                work[b][law.label].append(sid)
        return {b: dict(v) for b, v in work.items()}

    def idle_laws(self, cascades: Mapping[str, Cascade]) -> dict[str, list[str]]:
        """Laws that changed no form anywhere: untested by this table."""
        work = self.law_work
        return {b: [law.label for law in c if law.label not in work.get(b, {})] for b, c in cascades.items()}

    def residue_patterns(self, branch: str) -> list[tuple[tuple[str, str], int, list[str]]]:
        pats: dict[tuple[str, str], list[str]] = defaultdict(list)
        for (sid, b), c in sorted(self.checks.items()):
            if b == branch:
                for r in c.residue:
                    pats[r.pattern].append(sid)
        return sorted(((p, len(s), s) for p, s in pats.items()), key=lambda t: (-t[1], t[0]))

    def exceptions(self, branch: str | None = None) -> list[tuple[str, str]]:
        return sorted(k for k, c in self.checks.items() if not c.regular and (branch is None or k[1] == branch))

    def summary(self) -> str:
        lines = []
        for b in self.branches():
            n = sum(1 for (_, bb) in self.checks if bb == b)
            reg = sum(1 for (_, bb), c in self.checks.items() if bb == b and c.regular)
            lines.append(f"{b}: {reg}/{n} regular")
            for (pat, k, sids) in self.residue_patterns(b)[:10]:
                lines.append(f"  residue {pat[0]} : {pat[1]}  x{k}  ({', '.join(sids[:5])}{'…' if k > 5 else ''})")
        if self.missing:
            lines.append(f"not checked (no reflex given): {len(self.missing)}")
        return "\n".join(lines)


def audit(
    protos: Mapping[str, str | Iterable[str]],
    cascades: Mapping[str, Cascade],
    reflexes: Mapping[str, Mapping[str, str | Iterable[str] | None]],
) -> Audit:
    """Run the regularity test.

    ``protos[set_id]`` is the reconstructed form of each cognate set,
    ``cascades[branch]`` the laws of each daughter, and
    ``reflexes[set_id][branch]`` the attested reflex (absent or None when the
    daughter has no reflex in that set; those are listed in ``missing``).
    """
    result = Audit()
    for sid in sorted(protos):
        for b in sorted(cascades):
            att = reflexes.get(sid, {}).get(b)
            if att is None or (isinstance(att, str) and not att.strip()):
                result.missing.append((sid, b))
                continue
            result.checks[(sid, b)] = check(protos[sid], cascades[b], att)
    return result


# ---------------------------------------------------------------------------
# reconstruction by intersecting antecedents


@dataclass(frozen=True)
class Reconstruction:
    """The proto-forms that a set of cascades allows for one cognate set.

    ``forms`` derive *every* attested reflex regularly: they are the
    intersection of each daughter's antecedents. When that intersection is
    empty, ``best`` holds the forms that derive the most reflexes, and
    ``unexplained[form]`` the daughters each one fails (a loan, analogy, a
    missing law, or a wrong cognate judgment). ``complete`` is False if any
    daughter's backward search was cut short by ``limit``, so a form may be
    missing from the lists, never wrongly included.
    """

    forms: tuple[tuple[str, ...], ...]
    best: tuple[tuple[str, ...], ...]
    unexplained: dict[tuple[str, ...], tuple[str, ...]]
    support: dict[tuple[str, ...], tuple[str, ...]]
    complete: bool


def reconstruct(
    reflexes: Mapping[str, str | Iterable[str] | None],
    cascades: Mapping[str, Cascade],
    limit: int = 1000,
) -> Reconstruction:
    """Proto-forms that the daughters' cascades derive their reflexes from.

    ``reflexes[branch]`` is the attested form in each daughter (None or
    absent: no reflex), ``cascades[branch]`` its laws. Each candidate is
    verified by running it forward through every cascade.
    """
    branches = [b for b in sorted(cascades) if reflexes.get(b) not in (None, "")]
    if not branches:
        raise ValueError("no daughter has a reflex")
    support: dict[tuple[str, ...], set[str]] = defaultdict(set)
    complete = True
    for b in branches:
        ants = cascades[b].antecedents(reflexes[b], limit=limit)
        complete &= ants.complete
        for f in ants.forms:
            support[f].add(b)
    # a candidate antecedent of one daughter may also derive another daughter's reflex
    # even if that daughter's (possibly truncated) search missed it: verify forward
    for f in list(support):
        for b in branches:
            if b not in support[f] and cascades[b].derive(f).output == _split(reflexes[b]):
                support[f].add(b)
    full = tuple(sorted(f for f, s in support.items() if len(s) == len(branches)))
    top = max((len(s) for s in support.values()), default=0)
    best = full or tuple(sorted(f for f, s in support.items() if len(s) == top))
    unexplained = {f: tuple(b for b in branches if b not in support[f]) for f in best}
    return Reconstruction(full, best, unexplained, {f: tuple(sorted(support[f])) for f in best}, complete)
