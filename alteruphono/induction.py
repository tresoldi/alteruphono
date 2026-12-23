"""Law induction from residue: candidate conditioned laws for what a daughter's
cascade leaves unexplained, scored on cognate sets they were not drawn from.

An audit's residue is the correspondences no law accounts for. Some of it is
a missing law. ``induce_laws`` proposes candidate laws for one daughter and
keeps fitting and testing apart:

1. The cognate sets are split, seeded and reproducible, into *training* and
   *held-out* sets (``held_out`` is a fraction or an explicit list of set ids).
2. Candidates come from the training residue only. A residue correspondence
   ``x : y`` (derived ``x`` where ``y`` is attested; ``y`` may be a deletion)
   occurring in at least ``min_support`` training sets gives a target
   ``x > y``. Its environment is generalised slot by slot over: no condition;
   the word boundary; each neighbour observed; the choice of all the observed
   neighbours; and every sound class of the class pack
   (``resources/classes.tsv``, whose members are computed from merkmal
   features) that contains an observed neighbour.
3. Each candidate is appended to the cascade (residue is what the whole
   cascade leaves, so a missing law is first tried as its latest change)
   and scored on the training sets: sets made regular (``gained``), regular
   sets it breaks (``broken``), residue positions removed and created. The
   candidates for one correspondence are ranked on training alone: net
   residue removed, then fewer residue positions created, then the more
   general environment (the one matching more of the inventory), then the
   rule text. ``tied`` counts the environments the training sets cannot tell
   apart from the best one: the data underdetermines the conditioning, and
   the preference for the more general one is a convention, not evidence.
4. The ``top`` candidates per correspondence are then scored once on the
   held-out sets. Those numbers are the evidence for a law; they never feed
   back into the ranking.

``kinds`` says which kinds of law are proposed: ``"substitution"``
(``x > y``), ``"deletion"`` (``x > :null:``) and ``"insertion"`` (a segment
attested where nothing was derived, ``:null: > y / L _ R``) and ``"merged"``
(I2: substitutions sharing one feature change, such as p:b, t:d and k:g,
as one law ``X[...] > @1[...]``, its focus the members' minimal bundle,
proposed beside its parts; ``Candidate.members`` gives each member's gains,
so a merged law carried by one member shows as such), and ``"multi-segment"``
(I3: adjacent residue of one form as one change, ``x1 x2 > y1 y2``, fusion,
fission or metathesis ``x1 x2 > @2 @1``, beside its one-segment parts). The default is
substitutions and deletions, as before insertions were added
(docs/v2/INDUCTION-PLAN.md, I1). An insertion's environment is its two
neighbours, and at least one slot is conditioned: with both unconditioned
it would insert between any two segments. A correspondence of a kind not asked for
is listed in ``uninduced``. Candidates of different kinds are ranked by the
same training score but are rivals side by side: an insertion and a
substitution can explain the same residue, and nothing here prefers one
kind to the other (``Induction.best(kind)``).

``environments`` says which options an environment slot has beside no
condition, ``#`` and the observed neighbours: ``"classes"`` (the sound
classes holding an observed neighbour, the default) and ``"bundles"`` (I2:
the features all observed neighbours share, written ``C[...]``, ``V[...]``
or ``[...]``, and each relaxation of it by one feature). A bundle's
generality is the number of graphemes of the universe it admits, as a
class's is its members, so the two compete on the same scale.

``place`` (I4) tries every candidate at each position of the cascade, not
only after its last law: ``Candidate.placement`` gives the best position
(the latest, when several tie), every position tying with it (the data
often cannot date a law), the scores there, and the candidate's relations
with the laws before and after it (feeding, bleeding, counterfeeding,
counterbleeding, counted over training sets, classified as
``alteruphono.chronology`` does). With ``place``, the environments of
substitutions, deletions and insertions are also read at every stage of
the derivation (each residue segment aligned back to the earlier forms),
so a law whose environment a later law changed is proposed as it applied;
where a residue segment was another segment at an earlier stage, the
change is also proposed on that segment (``lː > ʎ`` before a
degemination). A candidate is kept if it removes residue at its best
position. Its output is read at an earlier stage too: where the laws after
its position turn exactly one other segment into the attested one, the
law with that segment is tried. If it scores better it replaces the
output (``Placement.end_rule`` keeps the rule as read after the last
law); if it scores as well it is reported as ``Placement.alt_rule`` with
its tying positions (``{lː|nː} > {ʎ|ɲ}``, before the delateralisation,
beside ``{lː|nː} > {j|ɲ}``): the data do not choose between them. With ``reorder`` > 0, the first
``reorder`` candidates are also re-ordered: the laws interacting with the
candidate at its best position, the laws interacting with those, and so on
(the transitive closure), are permuted together with it, exhaustively up to
``max_reorder`` laws (8), the others keeping their order.
``Placement.reordering`` gives the best order and whether it scores better
than the placement. It is a proposal about the chronology, never applied.

A ``model`` (a ``alteruphono.model.pack.ChangeModel`` or anything with its
``logprob`` method) adds the change model's view of direction, reported
apart from the scores: the log-probability of ``x > y`` and of the reverse
``y > x`` in the observed environments, each among the two segments only.
It is never folded into the ranking.

Nothing here judges a candidate. The numbers are counts on named cognate
sets; what makes a law accepted is the argument built on them.

The search runs in the C engine (``ap_induce``, docs/v2/INDUCTION-PLAN.md
I0a). This module splits the sets, builds the class pack, and reports the
change model's direction, which needs the Python model.
"""

from __future__ import annotations

import random
from dataclasses import dataclass, field
from functools import cache
from typing import Iterable, Mapping

from alteruphono import _core
from alteruphono.derivation import Cascade, Law, _ids, _split
from alteruphono.resources import load_graphemes, sound_class_graphemes

ANY = ""  # an unconditioned slot
KINDS = {"substitution": 1, "deletion": 2, "insertion": 4, "merged": 8, "multi-segment": 16}  # the C engine's AP_INDUCE_* bits
DEFAULT_KINDS = ("substitution", "deletion")
ENVIRONMENTS = {"classes": 1, "bundles": 2}  # AP_INDUCE_ENV_* bits
DEFAULT_ENVIRONMENTS = ("classes",)


@dataclass(frozen=True)
class Score:
    """A candidate's effect on a group of cognate sets."""

    sets: int
    gained: tuple[str, ...]
    broken: tuple[str, ...]
    residue_removed: int
    residue_created: int

    @property
    def net(self) -> int:
        return self.residue_removed - self.residue_created

    def __str__(self) -> str:
        return (f"{len(self.gained)} gained, {len(self.broken)} broken of {self.sets}; "
                f"residue -{self.residue_removed} +{self.residue_created}")


@dataclass(frozen=True)
class Member:
    """One correspondence of a merged law, and what the law does for it: the
    sets it gains among the training and held-out sets showing this member."""

    pattern: tuple[str, str]
    train_gained: int
    held_out_gained: int


RELATIONS = ("feeding", "bleeding", "counterfeeding", "counterbleeding")


@dataclass(frozen=True)
class Counts:
    """A score as counts only (I4): no set names."""

    sets: int
    gained: int
    broken: int
    residue_removed: int
    residue_created: int

    @property
    def net(self) -> int:
        return self.residue_removed - self.residue_created

    def __str__(self) -> str:
        return (f"{self.gained} gained, {self.broken} broken of {self.sets}; "
                f"residue -{self.residue_removed} +{self.residue_created}")


@dataclass(frozen=True)
class Reordering:
    """The laws interacting with a placed candidate, permuted (I4)."""

    evaluated: bool  # False: more interacting laws than max_reorder
    interacting: int  # the cascade's laws in the candidate's interaction closure (at least, if not evaluated)
    orders: int
    tied: int  # orders reaching the best training score
    improves: bool  # the best order scores better than the placement on training
    train: Counts
    held_out: Counts | None
    order: tuple[str, ...] | None  # the best order, the candidate as "*"
    direct: int = 0  # of the interacting laws, those interacting with the candidate itself

    def changed(self) -> bool:
        return self.order is not None and self.improves


@dataclass(frozen=True)
class Placement:
    """Where a candidate fits in the cascade (I4): position k is before law k
    (len(cascade.laws): after the last)."""

    position: int
    tied: tuple[int, ...]  # positions with the same training score, the best included
    train: Counts
    held_out: Counts | None
    earlier: dict[str, int]  # relations with law position-1, sets per kind
    later: dict[str, int]  # relations with law position
    reordering: Reordering | None = None
    # the rule as read after the last law, where an output read at an earlier
    # stage scored better and was taken
    end_rule: str | None = None
    # an output read at an earlier stage that scores as well, which the data
    # do not decide against (the later laws turn it into the attested one),
    # and the positions it ties at
    alt_rule: str | None = None
    alt_tied: tuple[int, ...] = ()


@dataclass(frozen=True)
class Candidate:
    law: Law
    pattern: tuple[str, str]  # (derived, attested); "-" for a deletion or an insertion
    left: str  # environment slot as written in the rule; "" = unconditioned
    right: str
    generality: int  # inventory graphemes the environment admits (higher = more general)
    support: tuple[str, ...]  # training sets showing the correspondence
    train: Score
    held_out: Score | None
    direction: tuple[float, float] | None = None  # (log P(x>y), log P(y>x)), change model
    tied: int = 1  # environments for this correspondence with the same training score as the best
    members: tuple[Member, ...] = ()  # a merged law's correspondences (I2); () otherwise
    placement: Placement | None = None  # with place (I4)
    # indices into Induction.candidates of candidates of another kind that
    # derive in full one of the same training sets (at their placements when
    # placed): each alone accounts for that set's residue. Kinds are never
    # ranked against each other; this links them.
    rivals: tuple[int, ...] = ()

    @property
    def kind(self) -> str:
        """substitution, deletion, insertion, merged or multi-segment."""
        if self.members:
            return "merged"
        if " " in self.pattern[0] or " " in self.pattern[1]:
            return "multi-segment"
        if self.pattern[0] == "-":
            return "insertion"
        return "deletion" if self.pattern[1] == "-" else "substitution"


@dataclass
class Induction:
    branch: str
    train_sets: tuple[str, ...]
    held_out_sets: tuple[str, ...]
    train_regular: int
    held_out_regular: int
    candidates: list[Candidate] = field(default_factory=list)  # top per pattern, ranked by training
    uninduced: list[tuple[tuple[str, str], tuple[str, ...]]] = field(default_factory=list)
    examined: int = 0  # candidate laws scored on training

    def best(self, kind: str | None = None) -> list[Candidate]:
        """The training-best candidate for each correspondence (of one kind, if given)."""
        seen, out = set(), []
        for c in self.candidates:
            if kind is not None and c.kind != kind:
                continue
            if c.pattern not in seen:
                seen.add(c.pattern)
                out.append(c)
        return out

    def summary(self) -> str:
        lines = [f"{self.branch}: {self.train_regular}/{len(self.train_sets)} training and "
                 f"{self.held_out_regular}/{len(self.held_out_sets)} held-out sets regular; "
                 f"{self.examined} candidate laws examined"]
        for c in self.candidates:
            tie = f"; {c.tied} environments tie on training" if c.tied > 1 else ""
            lines.append(f"  {c.law.rule}   [{c.pattern[0]} : {c.pattern[1]}, "
                         f"from {len(c.support)} set(s){tie}]")
            lines.append(f"    training: {c.train}")
            if c.held_out is not None:
                lines.append(f"    held-out: {c.held_out}")
                if c.held_out.gained or c.held_out.broken:
                    lines.append(f"      gained {', '.join(c.held_out.gained) or '-'}; "
                                 f"broken {', '.join(c.held_out.broken) or '-'}")
            if c.direction is not None:
                lines.append(f"    change model, log P: {c.pattern[0]} > {c.pattern[1]} "
                             f"{c.direction[0]:.2f}, reverse {c.direction[1]:.2f}")
        for pat, sids in self.uninduced:
            lines.append(f"  not induced: {pat[0]} : {pat[1]} ({', '.join(sids)})")
        return "\n".join(lines)


# ---------------------------------------------------------------------------


def _direction(model, x: str, y: str, envs: list[tuple[str, str]]) -> tuple[float, float] | None:
    if model is None or y == "-":
        return None
    try:
        fwd = [model.logprob(x, l, r, [x, y])[1] for l, r in envs]
        rev = [model.logprob(y, l, r, [y, x])[1] for l, r in envs]
    except Exception:  # segments the model cannot score
        return None
    return (sum(fwd) / len(fwd), sum(rev) / len(rev))


def induce_laws(
    cascade: Cascade,
    protos: Mapping[str, str | Iterable[str]],
    reflexes: Mapping[str, str | Iterable[str] | None],
    held_out: float | Iterable[str] = 0.3,
    seed: int = 0,
    min_support: int = 2,
    top: int = 3,
    model=None,
    kinds: Iterable[str] = DEFAULT_KINDS,
    environments: Iterable[str] = DEFAULT_ENVIRONMENTS,
    place: bool = False,
    reorder: int = 0,
    max_reorder: int = 8,
) -> Induction:
    """Propose laws for what ``cascade`` leaves unexplained in one daughter.

    ``protos[set_id]`` is each set's proto-form and ``reflexes[set_id]`` the
    daughter's attested reflex (sets without one are skipped).
    ``held_out`` is the fraction of sets held out (seeded by ``seed``) or the
    held-out set ids themselves; 0 holds out nothing and leaves every
    ``held_out`` score None. ``kinds`` are the kinds of law proposed
    (``KINDS``; default substitutions and deletions), and ``environments``
    the slot options (``ENVIRONMENTS``; default classes). ``place``,
    ``reorder`` and ``max_reorder``: I4, see the module.
    """
    if reorder < 0 or (reorder and not place):
        raise ValueError("reorder needs place, and must be at least 0")
    if not 1 <= max_reorder <= 10:
        raise ValueError("max_reorder must be in 1..10")
    kinds = tuple(kinds)
    unknown_kinds = set(kinds) - set(KINDS)
    if unknown_kinds or not kinds:
        raise ValueError(f"kinds must be a non-empty subset of {sorted(KINDS)}: {sorted(unknown_kinds)}")
    mask = sum(KINDS[k] for k in set(kinds))
    environments = tuple(environments)
    unknown_envs = set(environments) - set(ENVIRONMENTS)
    if unknown_envs or not environments:
        raise ValueError(
            f"environments must be a non-empty subset of {sorted(ENVIRONMENTS)}: {sorted(unknown_envs)}")
    envmask = sum(ENVIRONMENTS[e] for e in set(environments))
    sids = sorted(s for s in protos if reflexes.get(s) is not None
                  and not (isinstance(reflexes[s], str) and not reflexes[s].strip()))
    if not sids:
        raise ValueError("no cognate set has a reflex")
    if min_support < 1 or top < 1:
        raise ValueError("min_support and top must be at least 1")
    if isinstance(held_out, (int, float)):
        if not 0 <= held_out < 1:
            raise ValueError("held_out must be a fraction in [0, 1)")
        order = list(sids)
        random.Random(seed).shuffle(order)
        test = set(order[: round(held_out * len(sids))])
    else:
        test = set(held_out)
        unknown = test - set(sids)
        if unknown:
            raise ValueError(f"held-out sets without a reflex: {sorted(unknown)}")
    train_ids = [s for s in sids if s not in test]
    test_ids = [s for s in sids if s in test]
    if not train_ids:
        raise ValueError("no training sets left")

    rows = [(s, _ids(_split(protos[s])), _ids(_split(reflexes[s]))) for s in sids]
    pack = _class_pack()
    trains, tests, train_regular, test_regular, examined, cands, uninduced = _core._native.induce(
        _core.context(), cascade._native(), rows, test_ids, pack, len(_universe()), min_support, top, mask, envmask,
        bool(place), reorder, max_reorder)
    result = Induction(cascade.name, trains, tests, train_regular, test_regular, examined=examined)
    directions: dict[tuple[str, str], tuple[float, float] | None] = {}
    labels = [law.label for law in cascade.laws]
    for rule, x, y, left, right, gen, tied, support, train, held, envs, _kind, mems, plc, rivals in cands:
        if mems or " " in x or " " in y:  # the change model scores one segment pair only
            direction = None
        else:
            if (x, y) not in directions:
                directions[(x, y)] = _direction(model, x, y, envs)
            direction = directions[(x, y)]
        result.candidates.append(Candidate(
            Law(rule, id=f"induced:{x}>{y}"), (x, y), left, right, gen, support, Score(*train),
            None if held is None else Score(*held), direction, tied,
            tuple(Member((d, a), t, h) for d, a, t, h in mems), _placement(plc, labels), rivals))
    result.uninduced = [((x, y), support) for x, y, support in uninduced]
    return result


def _placement(p, labels: list[str]) -> Placement | None:
    if p is None:
        return None
    pos, tied, train, held, earlier, later, ro, end_rule, alt_rule, alt_tied = p
    reordering = None
    if ro is not None:
        ev, ninter, orders, rtied, improves, rtrain, rheld, order, direct = ro
        n = len(labels)
        names = None if order is None else tuple("*" if k == n else labels[k] for k in order)
        reordering = Reordering(bool(ev), ninter, orders, rtied, bool(improves), Counts(*rtrain),
                                None if rheld is None else Counts(*rheld), names, direct)
    return Placement(pos, tuple(tied), Counts(*train), None if held is None else Counts(*held),
                     dict(zip(RELATIONS, earlier)), dict(zip(RELATIONS, later)), reordering, end_rule, alt_rule,
                     tuple(alt_tied))


@cache
def _class_pack() -> tuple[tuple[str, tuple[str, ...]], ...]:
    return tuple((k, tuple(sorted(v))) for k, v in sound_class_graphemes().items() if v)


@cache
def _universe() -> frozenset[str]:
    return frozenset(load_graphemes())


__all__ = ["DEFAULT_ENVIRONMENTS", "DEFAULT_KINDS", "ENVIRONMENTS", "KINDS", "RELATIONS", "Candidate", "Counts",
           "Induction", "Member", "Placement", "Reordering", "Score", "induce_laws"]
