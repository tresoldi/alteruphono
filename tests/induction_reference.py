"""The Python implementation of C3 law induction before I0a, kept as the
oracle for the C port (tests/test_induction_parity.py). Not part of the
package.

Law induction from residue: candidate conditioned laws for what a daughter's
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

Insertions (a segment attested where nothing was derived) are listed in
``uninduced`` rather than proposed: they need an epenthesis notation that
the induced rules do not cover.

A ``model`` (a ``alteruphono.model.pack.ChangeModel`` or anything with its
``logprob`` method) adds the change model's view of direction, reported
apart from the scores: the log-probability of ``x > y`` and of the reverse
``y > x`` in the observed environments, each among the two segments only.
It is never folded into the ranking.

Nothing here judges a candidate. The numbers are counts on named cognate
sets; what makes a law accepted is the argument built on them.
"""

from __future__ import annotations

import random
from collections import defaultdict
from dataclasses import dataclass, field
from typing import Iterable, Mapping

from alteruphono.derivation import Cascade, Law, _split, _text, check
from alteruphono.resources import load_graphemes, sound_class_graphemes

ANY = ""  # an unconditioned slot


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
class Candidate:
    law: Law
    pattern: tuple[str, str]  # (derived, attested); "-" for a deletion
    left: str  # environment slot as written in the rule; "" = unconditioned
    right: str
    generality: int  # inventory graphemes the environment admits (higher = more general)
    support: tuple[str, ...]  # training sets showing the correspondence
    train: Score
    held_out: Score | None
    direction: tuple[float, float] | None = None  # (log P(x>y), log P(y>x)), change model
    tied: int = 1  # environments for this correspondence with the same training score as the best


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

    def best(self) -> list[Candidate]:
        """The training-best candidate for each correspondence."""
        seen, out = set(), []
        for c in self.candidates:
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


def _spec_options(observed: list[str], classes: Mapping[str, frozenset[str]],
                  universe: frozenset[str]) -> list[tuple[str, int]]:
    """Environment slot options for the observed neighbours, with their generality."""
    opts: dict[str, int] = {ANY: len(universe) + 1}
    segs = sorted({o for o in observed if o != "#"})
    if "#" in observed:
        opts["#"] = 1
    for s in segs:
        if s not in classes and "|" not in s:
            opts[s] = 1
    if 2 <= len(segs) <= 4 and all(s not in classes for s in segs):
        opts["|".join(segs)] = len(segs)
    for name, members in classes.items():
        if any(s in members for s in segs):
            opts[name] = len(members)
    return sorted(opts.items(), key=lambda t: (-t[1], t[0]))


def _rule(x: str, y: str, left: str, right: str) -> str:
    post = ":null:" if y == "-" else y
    if left == ANY and right == ANY:
        return f"{x} > {post}"
    return f"{x} > {post} / " + " ".join(t for t in (left, "_", right) if t)


def _score(law: Law, rows: list[tuple[str, tuple[str, ...], tuple[str, ...], int]]) -> Score:
    """rows: (set id, cascade output, attested, residue count before)."""
    c = Cascade("candidate", [law])
    gained, broken, removed, created = [], [], 0, 0
    for sid, out, att, before in rows:
        # a law that leaves the form unchanged leaves its residue unchanged
        after = before if c.derive(out).output == out else len(check(out, c, att).residue)
        if before and not after:
            gained.append(sid)
        if not before and after:
            broken.append(sid)
        if after < before:
            removed += before - after
        else:
            created += after - before
    return Score(len(rows), tuple(gained), tuple(broken), removed, created)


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
) -> Induction:
    """Propose laws for what ``cascade`` leaves unexplained in one daughter.

    ``protos[set_id]`` is each set's proto-form and ``reflexes[set_id]`` the
    daughter's attested reflex (sets without one are skipped).
    ``held_out`` is the fraction of sets held out (seeded by ``seed``) or the
    held-out set ids themselves; 0 holds out nothing and leaves every
    ``held_out`` score None.
    """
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

    def rows_for(ids):
        rows, residue = [], {}
        for s in ids:
            ch = check(protos[s], cascade, reflexes[s])
            rows.append((s, ch.derivation.output, ch.attested, len(ch.residue)))
            residue[s] = ch.residue
        return rows, residue

    train_rows, train_res = rows_for(train_ids)
    test_rows, _ = rows_for(test_ids)

    occ: dict[tuple[str, str], list[tuple[str, str, str]]] = defaultdict(list)
    for s in train_ids:
        for r in train_res[s]:
            occ[r.pattern].append((s, r.left, r.right))

    classes = {k: v for k, v in sound_class_graphemes().items() if v}
    universe = frozenset(load_graphemes())
    result = Induction(cascade.name, tuple(train_ids), tuple(test_ids),
                       sum(1 for r in train_rows if not r[3]), sum(1 for r in test_rows if not r[3]))

    for pat in sorted(occ, key=lambda p: (-len({o[0] for o in occ[p]}), p)):
        support = tuple(sorted({o[0] for o in occ[pat]}))
        if len(support) < min_support:
            continue
        x, y = pat
        if x == "-":
            result.uninduced.append((pat, support))
            continue
        lefts = _spec_options([o[1] for o in occ[pat]], classes, universe)
        rights = _spec_options([o[2] for o in occ[pat]], classes, universe)
        scored = []
        for left, gl in lefts:
            for right, gr in rights:
                try:
                    law = Law(_rule(x, y, left, right), id=f"induced:{x}>{y}")
                except Exception:
                    continue
                result.examined += 1
                sc = _score(law, train_rows)
                if sc.residue_removed == 0:
                    continue
                scored.append((-sc.net, sc.residue_created, -(gl * gr), law.rule, law, left, right, gl * gr, sc))
        scored.sort(key=lambda t: t[:4])
        envs = [(o[1], o[2]) for o in occ[pat]]
        direction = _direction(model, x, y, envs)
        if scored:
            b = scored[0][-1]
            tied = sum(1 for t in scored if (t[-1].net, t[-1].residue_created) == (b.net, b.residue_created))
        for *_, law, left, right, gen, sc in scored[:top]:
            result.candidates.append(Candidate(
                law, pat, left, right, gen, support, sc,
                _score(law, test_rows) if test_rows else None, direction, tied))
    result.candidates.sort(key=lambda c: (-c.train.net, c.train.residue_created, -c.generality, c.law.rule))
    return result


__all__ = ["Candidate", "Induction", "Score", "induce_laws"]
