"""Executable derivations: the regularity test of the comparative method.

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
word boundaries are added internally, so laws may refer to "#". A form is its
written text: after every law it is re-read as "# g1 g2 ... #".

The work is done in C (src/derivation.c, ``ap_cascade_*`` in
include/alteruphono.h); this module holds the Python objects and the
aggregations (``audit``, ``reconstruct``). The pure-Python reference it was
ported from is tests/derivation_reference.py.
"""

from __future__ import annotations

import json
from collections import defaultdict
from dataclasses import dataclass, field
from typing import Iterable, Mapping

from alteruphono import _core
from alteruphono.parser import parse_rule

__all__ = [
    "Law",
    "Cascade",
    "Step",
    "Derivation",
    "FormDistribution",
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


def _trim(segs: Iterable[str]) -> tuple[str, ...]:
    """Drop the outer word boundaries; keep one "#" for each run inside."""
    out: list[str] = []
    for s in segs:
        if s == "":
            continue
        if s == "#" and (not out or out[-1] == "#"):
            continue
        out.append(s)
    while out and out[-1] == "#":
        out.pop()
    return tuple(out)


def _split(form: str | Iterable[str]) -> tuple[str, ...]:
    segs = _trim(form.split() if isinstance(form, str) else (str(s) for s in form))
    if not any(s != "#" for s in segs):
        raise ValueError("a form needs at least one segment")
    return segs


def _to_seq(segs: tuple[str, ...]):
    return _core.parse_sequence("# " + " ".join(segs) + " #")


def _from_seq(seq) -> tuple[str, ...]:
    return _trim(str(e) for e in seq)


def _text(segs: tuple[str, ...]) -> str:
    return " ".join(segs)


def _ids(segs: tuple[str, ...]) -> list[int]:
    return [_core.seg_id(e) for e in _core.parse_sequence(" ".join(segs))]


def _graphemes(ids) -> tuple[str, ...]:
    return tuple(str(_core.element(i)) for i in ids)


def _graphemes_trim(ids) -> tuple[str, ...]:
    return _trim(str(_core.element(i)) for i in ids)


def _tags(tags: str | Iterable[str]) -> tuple[str, ...]:
    tags = (tags,) if isinstance(tags, str) else tuple(tags)
    if any(not isinstance(t, str) or not t for t in tags):
        raise ValueError("tags are non-empty strings")
    return tags


# ---------------------------------------------------------------------------
# laws and cascades


@dataclass(frozen=True)
class Law:
    """One sound change, with its provenance.

    ``rule`` is alteruphono notation ("p > b / V _ V"). ``id`` is the name the
    law is cited by. ``source`` and ``locus`` say who states it and where (a
    handbook and its section, a paper and its page); ``note`` is free text.

    ``only`` and ``unless`` condition the law morphologically: it applies to
    a form carrying one of the ``only`` tags (to every form if there are
    none) and none of the ``unless`` tags. A form's tags are given to
    ``Cascade.derive``, ``Cascade.antecedents`` and ``check`` ("sg", "noun",
    "verb.pres"); they are names, which the law does not interpret.
    """

    rule: str
    id: str = ""
    source: str = ""
    locus: str = ""
    note: str = ""
    only: tuple[str, ...] = ()
    unless: tuple[str, ...] = ()
    block_morpheme: bool = False
    optional: bool = False
    sporadic: bool = False
    prob: float | None = None

    def __post_init__(self) -> None:
        for name in ("only", "unless"):
            value = getattr(self, name)
            tags = (value,) if isinstance(value, str) else tuple(value)
            if any(not isinstance(t, str) or not t for t in tags):
                raise ValueError(f"{name}: tags are non-empty strings")
            object.__setattr__(self, name, tags)
        if self.prob is None:
            p = 0.15 if self.sporadic else (0.5 if self.optional else 1.0)
            object.__setattr__(self, "prob", p)
        elif not (0.0 < float(self.prob) <= 1.0):
            raise ValueError("prob must be in (0.0, 1.0]")
        else:
            object.__setattr__(self, "prob", float(self.prob))
        # fail early, with the parser's diagnosis; a law can stand for
        # several rules applied simultaneously (see ``rules``)
        parsed = tuple(parse_rule(r) for r in _core._native.law_split(self.rule))
        object.__setattr__(self, "_parsed", parsed)

    @property
    def label(self) -> str:
        return self.id or self.rule

    def applies(self, tags: Iterable[str] = ()) -> bool:
        """Whether the law applies to a form with these tags."""
        tags = _tags(tags)
        return (not self.only or any(t in tags for t in self.only)) and not any(t in tags for t in self.unless)

    @property
    def rules(self) -> tuple[str, ...]:
        """The rules the law stands for. Usually one. Rules separated by ";"
        ("e > i ; o > u") are one change, applied simultaneously, as is a set
        of sequences: "{n k|š k} > {h k|s k}" is "n k > h k ; š k > s k"."""
        return tuple(p.source for p in self._parsed)

    def apply(self, segs: tuple[str, ...]) -> tuple[str, ...]:
        if "+" in segs:
            # the morpheme boundary: the cascade puts it back (see Cascade)
            return Cascade("", [self]).derive(segs).output
        if len(self._parsed) == 1:
            return _from_seq(_core.forward(_to_seq(segs), self._parsed[0]))
        handles = [p.__dict__.get("_ap_rule") or _core.rule_handle(p) for p in self._parsed]
        ids = [_core.seg_id(e) for e in _to_seq(segs)]
        return _graphemes_trim(_core._native.forward_group(_core.context(), handles, ids))

    def proposals(self, segs: tuple[str, ...]) -> list[tuple[str, ...]]:
        """Unverified antecedents from alteruphono's backward (for a
        simultaneous law, each rule undone in turn on all proposals so far)."""
        if len(self._parsed) == 1:
            out = []
            for cand in _core.backward(_to_seq(segs), self._parsed[0]):
                c = _from_seq(cand)
                if c:
                    out.append(c)
            return out
        pool: list[tuple[str, ...]] = [tuple(segs)]
        for rule in self._parsed:
            for src in pool[:]:
                for cand in _core.backward(_to_seq(src), rule):
                    c = _from_seq(cand)
                    if c and c not in pool:
                        pool.append(c)
        return pool

    def to_dict(self) -> dict:
        d = {k: v for k, v in (("rule", self.rule), ("id", self.id), ("source", self.source),
                               ("locus", self.locus), ("note", self.note)) if v}
        for k in ("only", "unless"):
            if getattr(self, k):
                d[k] = list(getattr(self, k))
        if self.block_morpheme:
            d["block_morpheme"] = True
        if self.optional:
            d["optional"] = True
        if self.sporadic:
            d["sporadic"] = True
        if self.prob is not None and (self.optional or self.sporadic or self.prob < 1.0):
            d["prob"] = self.prob
        return d

    @classmethod
    def from_dict(cls, d: Mapping) -> "Law":
        return cls(**{k: d[k] for k in ("rule", "id", "source", "locus", "note", "only", "unless", "block_morpheme", "optional", "sporadic", "prob") if k in d})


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
    tags: tuple[str, ...] = ()

    @property
    def output(self) -> tuple[str, ...]:
        return self.steps[-1].after if self.steps else self.input

    @property
    def applied(self) -> tuple[Law, ...]:
        """The laws that changed the form, in order."""
        return tuple(s.law for s in self.steps if s.changed)

    def explain(self) -> str:
        lines = [f"*{_text(self.input)}  ({self.cascade or 'cascade'})"
                 + (f"  [{', '.join(self.tags)}]" if self.tags else "")]
        for s in self.steps:
            if s.changed:
                lines.append(f"  > {_text(s.after)}   [{s.law.label}]")
        if not self.applied:
            lines.append("  (no law applies)")
        return "\n".join(lines)


@dataclass(frozen=True)
class FormDistribution:
    """Probability distribution over phonological forms with Shannon entropy (bits)."""

    entries: tuple[tuple[tuple[str, ...], float, float], ...]
    entropy: float
    total_mass: float = 1.0
    complete: bool = True

    @property
    def probs(self) -> dict[tuple[str, ...], float]:
        return {f: p for f, p, _lp in self.entries}

    @property
    def map_form(self) -> tuple[str, ...] | None:
        return self.entries[0][0] if self.entries else None

    def __len__(self) -> int:
        return len(self.entries)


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
    """The ordered laws of one line of descent; the order is the chronology.

    ``max_onset`` is the longest syllable onset the laws' ``_.onset``,
    ``_.nucleus`` and ``_.coda`` assume: a property of the language. The
    default (None) is 3, onsets maximised by sonority; 1 is a language
    without complex onsets, such as Quechua or Hausa, where "u p j a"
    syllabifies as up.ja, not u.pja.

    "+" in a form is a morpheme boundary. A law that writes "+" in its rule
    sees it as a segment ("t > d / _ +"); every other law applies as if it
    were not there ("t > d / V _ V" voices the t of "k a t + a") and the
    boundary is put back after the segments of the morpheme before it. A
    morpheme a law deletes entirely leaves its boundaries side by side.
    """

    name: str = ""
    laws: list[Law] = field(default_factory=list)
    source: str = ""
    max_onset: int | None = None

    def __post_init__(self) -> None:
        if self.max_onset is not None and self.max_onset < 1:
            raise ValueError("max_onset must be at least 1")

    def add(self, rule: str | Law, **meta) -> "Cascade":
        self.laws.append(rule if isinstance(rule, Law) else Law(rule, **meta))
        return self

    def __len__(self) -> int:
        return len(self.laws)

    def __iter__(self):
        return iter(self.laws)

    def _native(self):
        key = tuple(
            (
                law.rule,
                law.id,
                law.source,
                law.locus,
                law.note,
                law.only,
                law.unless,
                (1 if law.block_morpheme else 0)
                | (2 if law.optional else 0)
                | (4 if law.sporadic else 0),
                float(law.prob if law.prob is not None else 1.0),
            )
            for law in self.laws
        )
        cached = self.__dict__.get("_native_cache")
        if cached is None or cached[0] != key or cached[1] != (self.name, self.max_onset):
            handle = _core._native.cascade_new(_core.context(), self.name, list(key), self.max_onset or 0)
            cached = (key, (self.name, self.max_onset), handle)
            self.__dict__["_native_cache"] = cached
        return cached[2]

    def _derivation(self, stages, tags: tuple[str, ...] = ()) -> Derivation:
        forms = [_graphemes(st) for st in stages]
        steps = tuple(Step(law, forms[k], forms[k + 1]) for k, law in enumerate(self.laws))
        return Derivation(self.name, forms[0], steps, tags)

    def derive(self, form: str | Iterable[str], tags: str | Iterable[str] = ()) -> Derivation:
        """Run ``form`` through the laws in order. ``tags`` are the form's
        morphological tags, read by laws with ``only`` or ``unless``."""
        tags = _tags(tags)
        stages = _core._native.cascade_derive(_core.context(), self._native(), _ids(_split(form)), tags)
        return self._derivation(stages, tags)

    def derive_prob(
        self,
        form: str | Iterable[str],
        tags: str | Iterable[str] = (),
        *,
        max_states: int = 256,
    ) -> FormDistribution:
        """Propagate ``form`` through optional/sporadic/probabilistic laws, returning
        an exact posterior distribution over output forms and Shannon entropy (bits)."""
        tags = _tags(tags)
        items, ent, mass = _core._native.cascade_derive_prob(
            _core.context(), self._native(), _ids(_split(form)), tags, int(max_states)
        )
        return FormDistribution(
            entries=tuple((_graphemes(ids), float(p), float(lp)) for ids, p, lp in items),
            entropy=float(ent),
            total_mass=float(mass),
        )

    def derive_dist(
        self,
        inputs: Iterable[tuple[str | Iterable[str], float]],
        tags: str | Iterable[str] = (),
        *,
        max_states: int = 256,
    ) -> FormDistribution:
        """Propagate an uncertain/polymorphic input distribution ``[(form, prior), ...]``
        through a deterministic or probabilistic cascade."""
        tags = _tags(tags)
        encoded = [(_ids(_split(f)), float(pr)) for f, pr in inputs]
        items, ent, mass = _core._native.cascade_derive_dist(
            _core.context(), self._native(), encoded, tags, int(max_states)
        )
        return FormDistribution(
            entries=tuple((_graphemes(ids), float(p), float(lp)) for ids, p, lp in items),
            entropy=float(ent),
            total_mass=float(mass),
        )

    def antecedents_prob(
        self,
        reflex: str | Iterable[str],
        limit: int = 1000,
        tags: str | Iterable[str] = (),
        *,
        allow_latents: bool = False,
        max_latents: int = 2,
    ) -> FormDistribution:
        """Return forward-verified antecedents scored by exact cascade likelihood
        P(reflex | antecedent, cascade), normalized to posterior probabilities
        with Shannon entropy H(antecedent | reflex) in bits."""
        if limit < 1:
            raise ValueError("limit must be at least 1")
        tags = _tags(tags)
        target = _split(reflex)
        lat = max_latents if allow_latents else 0
        items, ent, complete = _core._native.cascade_antecedents_prob(
            _core.context(), self._native(), _ids(target), int(limit), tags, int(lat)
        )
        return FormDistribution(
            entries=tuple((_graphemes(ids), float(p), float(lp)) for ids, p, lp in items),
            entropy=float(ent),
            total_mass=1.0,
            complete=bool(complete),
        )

    def antecedents(self, reflex: str | Iterable[str], limit: int = 1000,
                    tags: str | Iterable[str] = (), *, allow_latents: bool = False,
                    max_latents: int = 2) -> Antecedents:
        """Run the cascade backward from ``reflex``.

        Laws are undone from the last to the first. At each law, a proposal of
        alteruphono's ``backward`` is kept only if applying that law to it
        gives back the current form, so what survives is exactly the set of
        forms the cascade derives the reflex from (up to ``limit`` forms per
        stage; ``complete`` says whether a stage was cut short).

        With ``allow_latents=True``, context-free deletions in the cascade
        (such as vanished phonemes ``h₂ > :null:`` or fused morpheme
        boundaries ``+ > :null:``) may restore up to ``max_latents`` deleted
        symbols per candidate, strictly where an earlier law counterfactually
        licenses the insertion (triggering a change or blocking a
        ``block_morpheme`` law).
        """
        if limit < 1:
            raise ValueError("limit must be at least 1")
        if max_latents < 0:
            raise ValueError("max_latents must be non-negative")
        tags = _tags(tags)
        target = _split(reflex)
        lat = max_latents if allow_latents else 0
        forms, complete = _core._native.cascade_antecedents(
            _core.context(), self._native(), _ids(target), limit, tags, lat)
        return Antecedents(_graphemes(_ids(target)), tuple(_graphemes(f) for f in forms), bool(complete))

    def to_dict(self) -> dict:
        d = {"name": self.name, "laws": [law.to_dict() for law in self.laws]}
        if self.source:
            d["source"] = self.source
        if self.max_onset is not None:
            d["max_onset"] = self.max_onset
        return d

    @classmethod
    def from_dict(cls, d: Mapping) -> "Cascade":
        return cls(d.get("name", ""), [Law.from_dict(x) for x in d.get("laws", [])], d.get("source", ""),
                   d.get("max_onset"))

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


def segment_distance(a: str, b: str) -> float:
    """merkmal's dissimilarity of two segments (1.0 when merkmal cannot compare them)."""
    if a == b:
        return 0.0
    if b < a:
        a, b = b, a
    d = _core._native.segment_distance(_core.context(), a, b)
    return 1.0 if d is None else d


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


def check(proto: str | Iterable[str], cascade: Cascade, attested: str | Iterable[str],
          tags: str | Iterable[str] = ()) -> Check:
    """Derive ``proto`` through ``cascade`` and compare with ``attested``.

    The derived and attested forms are aligned with merkmal's distance as the
    substitution cost and ``GAP`` for a gap; on equal cost a substitution is
    preferred, then a gap in the attested form."""
    tags = _tags(tags)
    stages, att, res = _core._native.cascade_check(
        _core.context(), cascade._native(), _ids(_split(proto)), _ids(_split(attested)), GAP, tags)
    der = cascade._derivation(stages, tags)

    def g(i):
        return None if i is None else str(_core.element(i))

    residue = tuple(Residue(pos, g(d), g(a), "#" if left == 0 else g(left), "#" if right == 0 else g(right))
                    for pos, d, a, left, right in res)
    return Check(der, _graphemes(att), residue)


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
