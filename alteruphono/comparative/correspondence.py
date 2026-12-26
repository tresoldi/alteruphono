"""Reconstruction by correspondence sets: the comparative method's own steps.

The column-by-column methods of :mod:`alteruphono.comparative.reconstruction`
decide each column of each group of forms on its own. A comparatist works
otherwise. The forms of every group are aligned; each column gives a
*correspondence*, the tuple of the languages' segments at that column; the
correspondences that recur across groups are collected with their
environments and the groups attesting them; correspondences that can be
continuations of one proto-segment are merged, and those that contrast are
kept apart; and each surviving set group is given one proto-segment, the
same in every group of forms that attests it. This module implements those
steps.

Inputs are groups of forms the caller supplies (``{group_id: {language:
segments}}``); the library does not know why the caller grouped them. The
output is a proposal: proto-segments with the evidence and the steps that
led to them, never a confidence.

Notation of the inputs:

* a segment may carry the stress mark ``ˈ`` (``ˈe``); stress is read as part
  of the environment and is not part of the correspondence;
* a unit of several segments that the caller wants treated as one reflex (a
  rising diphthong, say) is written with ``·`` between its parts (``j·e``);
  it aligns on its last vowel, and the change from one segment to such a
  unit is counted as the gain of a glide;
* the gap :data:`GAP` (the empty string) stands for a language whose form
  has nothing at a column; ``None`` for a language without a form in the
  group.

Merging (:func:`group_correspondences`) follows four stated relations:

1. *missing*: two correspondences that agree wherever both languages are
   present are compatible (a language without a form says nothing);
2. *gap*: they may also differ in one language where one of them has the
   gap, if each, decided alone, points to the same proto-segment (the gap is
   then a loss in that language and changes nothing else);
3. *split*: they may differ where the two values of one language are a
   known conditioned split of that language: two values that occur, with
   every other language the same, in disjoint environments, each at least
   ``min_support`` times;
4. *complementary*: two recurrent set groups (each attested at least
   ``min_support`` times, with heads of at least three segments that agree
   in at least half the languages where both have one, so that the
   difference is a split in some languages) whose environments are
   disjoint are merged when
   the larger group's own proto-segment is also the best source of the
   union, at an extra cost of at most ``complementary_slack`` per
   attestation of the smaller one. Two groups that share an environment
   contrast and stay apart.

Under each relation the two must also agree on at least two segments (under
*missing* one, if the correspondence has only one). Relations 1 to 3 attach
a correspondence to one existing head, the most complete correspondence it
fits (more languages present, then more support, then more shared
environments); a correspondence that fits several heads is attached to the
best and recorded as ambiguous, so a sparse correspondence never fuses two
heads.

Assignment (:func:`assign_proto`) is weighted parsimony (Sankoff) on a tree
the caller states, with the directional costs of :class:`ChangeCosts`: the
proto-segment of a group is the candidate (any value attested in the group,
or the gap) that minimises the summed cost over its attestations; in method
version 2, the default, the gap is decided first by counting gains and losses
(see "Method versions" below). A
correspondence attached only by the *missing* relation takes the group's
proto-segment but does not vote: it says nothing about the languages it
lacks, which may be the ones that would tell two sources apart (in version
4, a member with no gap is never sent to the gap by its group; see "Method
versions"). The
tree gives each independent branch one vote; the costs make a change in the
natural direction (voicing, spirantisation, loss, palatalisation,
degemination, reduction, nasalisation, diphthongisation) cheaper than its
reverse. Candidates are attested values only: a proto-segment no language
continues cannot be proposed.

Method versions. Whether a column (or a set group) has a proto-segment at
all is decided in one of two ways, chosen by ``ChangeCosts.presence`` or the
``version=`` of the reconstruct functions:

* version 1 (``presence="weighted"``, the method as first published, the
  default until version 2 was scored): inside
  the same weighted parsimony, the gap is one more candidate, a loss costs
  ``deletion`` and a gain ``insertion``. Since a gain costs 2.5 to 3.1 losses,
  material in a minority of the languages can win (on a star, in more than
  2/7 of the languages present);
* version 2 (``presence="counted"``): the gains and losses are counted
  (unweighted parsimony on presence, each change one): the segment is kept
  when it needs no more changes than its absence, a tie going to the segment
  (loss is the natural direction, which decides only between equal counts,
  the rule the costs state for every other change). Which segment is then
  chosen is unchanged: the weighted parsimony among the attested segments.
  On a star a segment is kept when at least half the languages present have
  it. It was the default until version 4 was scored.
  ``presence="counted-gap"`` sends ties to the gap (a measured alternative,
  not a version);
* version 3 (``presence="counted-blocks"``): as version 2, except that a tie
  goes to the gap for a column *in a block*: a column next to which another
  column has material in exactly the same languages, with at least one
  language of the group present with the gap there. Such a run is what a
  morpheme gained or lost as a whole leaves, to which the direction of sound
  change (version 2's tie-break) does not speak. A single column's tie still
  keeps the segment. For a set group, the tie keeps the segment when its
  voting attestations in single columns are at least as many as those in
  blocks. With ``boundaries=True`` (version 3 only), the forms may carry
  ``+``, which is removed, and a block is instead material that, in every
  language having it, is a whole morpheme the others lack.
  ``presence="counted-languages"`` breaks every tie by the languages instead
  (kept when at least half the languages present have material), a measured
  alternative, not a version;
* version 4 (``presence="counted"``, ``members="gap-free"``), the default
  since it was scored: as version 2,
  except that a correspondence with a segment in every language it attests
  (a *gap-free* one) is never sent to the gap by its set group's decision:
  when the group's proto-segment is the gap, such a member takes the
  proto-segment of its own attestations (what :func:`assign_proto` gives it
  as a group of its own). Nothing else changes: the groups, their
  proto-segments and voters, and every other member. Under versions 1 to 3 a
  member attached by the missing relation, which does not vote, can lose
  material that every language of its own group of forms has (the reported
  case: ``h e v a`` / ``ʔ e v a``, two languages of thirty, joined to the
  columns of a long form that most languages lack). ``members`` applies to
  every presence rule (``ChangeCosts(presence="counted-blocks",
  members="gap-free")`` is version 3 with the same rule); two measured
  alternatives, not versions: ``members="own-presence"`` (every member
  attached by the missing relation, or by a split that also differs from the
  head by a gap, decides presence from its own attestations, in both
  directions) and ``members="at-formation"`` (a correspondence joins a head
  by the missing relation only if their own decisions on presence agree).

See docs/v2/bench/long-forms-diagnosis.md and long-forms-prereg.md (version 2),
v3-diagnosis.md and v3-prereg.md (version 3), empty-forms-diagnosis.md,
gapfree-prereg.md and v4-results.md (version 4).

This is a pure-Python first implementation.
"""

from __future__ import annotations

import warnings
from collections import Counter
from collections.abc import Mapping, Sequence
from dataclasses import dataclass, field, replace
from functools import cache

from alteruphono.features import get_system

GAP = ""
STRESS = "ˈ"
JOIN = "·"

PRESENCE = ("weighted", "counted", "counted-gap", "counted-blocks", "counted-languages")
# how a set group's decision on presence reaches its members (ChangeCosts.members)
MEMBERS = ("group", "gap-free", "own-presence", "at-formation")
# how correspondences are grouped into set groups (ChangeCosts.pooling)
POOLING = ("legacy", "recurrent")
# how profiles are aligned and tones treated (ChangeCosts.align)
ALIGN = ("linear", "affine")
# version -> ChangeCosts.presence / members / pooling / align
METHOD_VERSIONS = {1: "weighted", 2: "counted", 3: "counted-blocks", 4: "counted", 5: "counted"}
METHOD_MEMBERS = {1: "group", 2: "group", 3: "group", 4: "gap-free", 5: "gap-free"}
METHOD_POOLING = {1: "legacy", 2: "legacy", 3: "legacy", 4: "legacy", 5: "recurrent"}
METHOD_ALIGN = {1: "linear", 2: "linear", 3: "linear", 4: "linear", 5: "affine"}
DEFAULT_VERSION = 5  # docs/v2/bench/v5-results.md (Romance F2 + probatio P5 part 4)
DEFAULT_PRESENCE = METHOD_VERSIONS[DEFAULT_VERSION]
DEFAULT_MEMBERS = METHOD_MEMBERS[DEFAULT_VERSION]
DEFAULT_POOLING = METHOD_POOLING[DEFAULT_VERSION]
DEFAULT_ALIGN = METHOD_ALIGN[DEFAULT_VERSION]
BOUNDARY = "+"
_CHAO_TONE_CHARS = frozenset("˥˦˧˨˩¹²³⁴⁵")
_DIGIT_TONE_CHARS = frozenset("12345")

Tree = str | tuple  # nested tuples of language names

_MANNER = {"stop": 0, "affricate": 1, "fricative": 2, "approximant": 3}
_PALATAL = {"palatal", "post-alveolar", "alveolo-palatal", "palatalized", "labio-palatal"}
_OBSTRUENT = {"stop", "affricate", "fricative"}


def plain(segment: str | None) -> str | None:
    """A segment without its stress mark."""
    return None if segment is None else segment.replace(STRESS, "")


_unmarked = plain  # the parameter ``plain`` of the reconstruct functions shadows the name


def plain_form(form: Sequence[str]) -> list[str]:
    """A proto-form as one segment per item: stress marks removed, units split
    at ``·`` into their parts, and empty items (gaps) dropped.

    ``["ˈj·e", "n", "t"]`` gives ``["j", "e", "n", "t"]``. What is lost: which
    vowel was stressed (the stress column), and which items formed one unit,
    so an item no longer stands for one column of the alignment.
    """
    return [p for segment in form for p in segment.replace(STRESS, "").split(JOIN) if p]


def parts(segment: str) -> list[str]:
    """The parts of a unit (``j·e`` gives ``j``, ``e``); a segment is one part."""
    return plain(segment).split(JOIN) if segment else []


@dataclass(frozen=True)
class ChangeCosts:
    """Directional costs of the change from a proto-segment to a reflex.

    A change costs ``floor`` plus the feature distance of the two segments,
    times ``natural`` if it goes in the natural direction on some dimension
    and against it on none, times ``unnatural`` in the reverse case. The
    dimensions: voicing of an obstruent (voiceless to voiced is natural),
    manner (stop, affricate, fricative, approximant, in that order), length
    (long to short), palatality (to palatal), vowel centralisation (to a
    central vowel), nasalisation (oral to nasal) and the gain of a glide in a
    unit (one segment to a diphthong). Changes among rhotics (tap, trill,
    uvular) are neutral. Loss of a segment costs ``deletion``; gain costs
    ``insertion`` for a vowel, ``epenthesis`` for a vowel next to two
    consonants (where it breaks a cluster, the common case:
    :meth:`epenthetic` gives these costs), and ``consonant_insertion`` for a
    consonant (rare); a change between a vowel
    and a consonant costs ``cv``. The ratio of ``unnatural`` to ``natural``
    is kept below two, so that direction decides between equal numbers of
    changes but does not outweigh a second independent change. The values
    are stated in advance, not fitted.

    ``presence`` says how the gap competes with the segments at the root of
    a column (see the module's method versions): ``"weighted"`` (version 1),
    as one more Sankoff candidate under these costs; ``"counted"`` (version
    2), by counting gains and losses, a tie keeping the segment;
    ``"counted-gap"``, the same with a tie going to the gap;
    ``"counted-blocks"`` (version 3), a tie keeping the segment of a single
    column and going to the gap in a block; ``"counted-languages"``, a tie
    broken by the number of languages with material. It does not change
    :meth:`cost`.

    ``members`` says how a set group's decision reaches the correspondences
    in it (see the module's method versions): ``"group"`` (versions 1 to 3),
    every member takes the group's proto-segment; ``"gap-free"`` (version
    4), as ``"group"``, except that a member with a segment in every
    language it attests is never sent to the gap by the group: it takes the
    proto-segment of its own attestations; ``"own-presence"``, every member
    attached by the missing relation (or by a split that also differs from
    the group's head by a gap) decides presence from its own attestations,
    the segment, when present, being the group's (its own if the group's is
    the gap); ``"at-formation"``, a correspondence joins a head by the
    missing relation only if its own decision on presence agrees with the
    head's. The last two are measured alternatives, not versions. It does
    not change :meth:`cost`, nor anything in
    :func:`reconstruct_by_columns`, where each column is its own group.

    Defaults: with neither ``presence`` nor ``members`` given, version 4
    (``"counted"``, ``"gap-free"``), the default since it was scored; with
    ``members`` alone, presence ``"counted"``; with ``presence`` alone,
    members ``"group"``, so that ``ChangeCosts(presence="counted")`` is
    version 2 and every presence rule given by name means what it meant
    before version 4 (``ChangeCosts(presence="counted-languages")`` is A1).
    """

    insertion: float = 2.0
    epenthesis: float = 1.2
    consonant_insertion: float = 2.5
    deletion: float = 0.8
    natural: float = 0.75
    unnatural: float = 1.25
    floor: float = 0.5
    cv: float = 2.0
    system_name: str | None = None
    # none given: version 5, the default since Romance F2 + probatio P5 part 4;
    # a presence or members given without pooling/align keeps its earlier
    # meaning (ChangeCosts(presence="counted") is v2; members="gap-free" is v4)
    presence: str | None = None
    members: str | None = None
    pooling: str | None = None
    align: str | None = None

    def __post_init__(self) -> None:
        if (self.presence is None and self.members is None
                and self.pooling is None and self.align is None):
            object.__setattr__(self, "presence", DEFAULT_PRESENCE)
            object.__setattr__(self, "members", DEFAULT_MEMBERS)
            object.__setattr__(self, "pooling", DEFAULT_POOLING)
            object.__setattr__(self, "align", DEFAULT_ALIGN)
        else:
            if self.presence is None:
                object.__setattr__(self, "presence", DEFAULT_PRESENCE)
                if self.members is None:
                    object.__setattr__(self, "members", DEFAULT_MEMBERS)
            elif self.members is None:
                object.__setattr__(self, "members", "group")
            if self.pooling is None:
                object.__setattr__(self, "pooling", "legacy")
            if self.align is None:
                object.__setattr__(self, "align", "linear")
        if self.presence not in PRESENCE:
            raise ValueError(f"presence must be one of {PRESENCE}, not {self.presence!r}")
        if self.members not in MEMBERS:
            raise ValueError(f"members must be one of {MEMBERS}, not {self.members!r}")
        if self.pooling not in POOLING:
            raise ValueError(f"pooling must be one of {POOLING}, not {self.pooling!r}")
        if self.align not in ALIGN:
            raise ValueError(f"align must be one of {ALIGN}, not {self.align!r}")

    def features(self, segment: str) -> frozenset[str]:
        return _features(self.system_name, segment)

    def is_vowel(self, segment: str) -> bool:
        f = self.features(segment)
        return "vowel" in f and "non-syllabic" not in f

    def is_tone(self, segment: str) -> bool:
        """True for standalone Chao tone letters, superscript digits, or pitch
        numbers (e.g. ``˥˩``, ``²¹``, ``55``) that carry no segmental features."""
        s = plain(segment)
        if not s or self.features(s):
            return False
        if all(ch in _CHAO_TONE_CHARS for ch in s):
            return True
        return 1 <= len(s) <= 3 and all(ch in _DIGIT_TONE_CHARS for ch in s)

    def direction(self, proto: str, reflex: str) -> int:
        """+1 natural, -1 unnatural, 0 neutral or mixed."""
        a, b = self.features(proto), self.features(reflex)
        signs = set()

        def step(x: bool, y: bool) -> None:
            if x != y:
                signs.add(1 if y else -1)

        if a & _OBSTRUENT and b & _OBSTRUENT:
            step("voiced" in a, "voiced" in b)
        ma = [_MANNER[m] for m in a if m in _MANNER]
        mb = [_MANNER[m] for m in b if m in _MANNER]
        if ma and mb and ma[0] != mb[0] and not (_rhotic(a) or _rhotic(b)):
            signs.add(1 if mb[0] > ma[0] else -1)
        step("long" not in a, "long" not in b)
        step(bool(a & _PALATAL), bool(b & _PALATAL))
        if "vowel" in a and "vowel" in b:
            step("central" in a, "central" in b)
            step("nasalized" in a, "nasalized" in b)
        step(len(parts(proto)) > 1, len(parts(reflex)) > 1)
        if 1 in signs and -1 not in signs:
            return 1
        if -1 in signs and 1 not in signs:
            return -1
        return 0

    def epenthetic(self) -> ChangeCosts:
        """The same costs where a gained vowel would break a cluster."""
        return replace(self, insertion=self.epenthesis)

    def cost(self, proto: str, reflex: str) -> float:
        return _cost(self, plain(proto), plain(reflex))

    def _cost(self, proto: str, reflex: str) -> float:
        if proto == reflex:
            return 0.0
        if proto == GAP:
            if self.align == "affine" and self.is_tone(reflex):
                return self.insertion
            return self.insertion if self.is_vowel(reflex) else self.consonant_insertion
        if reflex == GAP:
            return self.deletion
        if self.align == "affine":
            tp, tr = self.is_tone(proto), self.is_tone(reflex)
            if tp != tr:
                return self.cv
            if tp and tr:
                return self.floor
        if self.is_vowel(proto) != self.is_vowel(reflex):
            return self.cv
        sys = get_system(self.system_name)
        # rounded: the distance sums over a set, so its last bits follow hash order
        base = self.floor + round(
            sys.sound_distance(self.features(proto), self.features(reflex)), 9
        )
        base += 0.3 * abs(len(parts(proto)) - len(parts(reflex)))
        d = self.direction(proto, reflex)
        return round(base * (self.natural if d > 0 else self.unnatural if d < 0 else 1.0), 9)


def _rhotic(f: frozenset[str]) -> bool:
    return bool(f & {"tap", "trill"}) or ("uvular" in f and "fricative" in f)


@cache
def _features(system_name: str | None, segment: str) -> frozenset[str]:
    sys = get_system(system_name)
    ps = parts(segment)
    if not ps:
        return frozenset()
    nucleus = next(
        (p for p in reversed(ps) if "vowel" in (sys.grapheme_to_features(p) or ())), ps[-1]
    )
    return frozenset(sys.grapheme_to_features(nucleus) or ())


@cache
def _cost(costs: ChangeCosts, proto: str, reflex: str) -> float:
    return costs._cost(proto, reflex)


def sankoff(
    tree: Tree, leaves: Mapping[str, str | None], candidates: Sequence[str], costs: ChangeCosts
) -> dict[str, float]:
    """Minimum cost of each root state over ``tree`` (weighted parsimony).

    ``leaves`` maps a language to its value (``None``: no evidence). A
    subtree without evidence costs nothing.
    """

    def down(node: Tree) -> dict[str, float] | None:
        if isinstance(node, str):
            v = leaves.get(node)
            if v is None:
                return None
            if plain(v) in candidates:
                return {s: (0.0 if s == plain(v) else float("inf")) for s in candidates}
            return {s: costs.cost(s, v) for s in candidates}
        tables = [t for t in (down(c) for c in node) if t is not None]
        if not tables:
            return None
        return {
            s: sum(
                min(t[x] + (0.0 if x == s else costs.cost(s, x)) for x in candidates)
                for t in tables
            )
            for s in candidates
        }

    root = down(tree)
    return root if root is not None else {s: 0.0 for s in candidates}


def presence_changes(tree: Tree, leaves: Mapping[str, str | None]) -> tuple[int, int]:
    """(changes if the root has a segment, changes if it has none): unweighted
    parsimony on presence over ``tree``, each gain and each loss one change.

    ``leaves`` maps a language to its value: the gap is absence, ``None`` no
    evidence (a subtree without evidence costs nothing), anything else
    presence.
    """

    def down(node: Tree) -> tuple[int, int] | None:
        if isinstance(node, str):
            v = leaves.get(node)
            if v is None:
                return None
            return (1, 0) if v == GAP else (0, 1)
        tables = [t for t in (down(c) for c in node) if t is not None]
        if not tables:
            return None
        return (
            sum(min(p, a + 1) for p, a in tables),
            sum(min(a, p + 1) for p, a in tables),
        )

    root = down(tree)
    return root if root is not None else (0, 0)


def _root_choice(
    cands: Sequence[str],
    table: Mapping[str, float],
    votes: Mapping[str, int],
    costs: ChangeCosts,
    present: float = 0.0,
    absent: float = 0.0,
    tie_keeps: bool = True,
) -> str:
    """The root state: the cheapest candidate (version 1), or, when presence is
    counted, the gap unless the counts keep a segment, then the cheapest segment.

    ``tie_keeps`` is what a tie (``present == absent``) does under the rules
    whose tie depends on the data (``"counted-blocks"``, ``"counted-languages"``);
    the other rules ignore it."""

    def key(s: str) -> tuple:
        return (round(table[s], 9), -votes.get(s, 0), s)

    if costs.presence == "weighted":
        return min(cands, key=key)
    segments = [s for s in cands if s != GAP]
    if costs.presence == "counted":
        keep = present <= absent
    elif costs.presence == "counted-gap":
        keep = present < absent
    else:
        keep = present < absent or (present == absent and tie_keeps)
    return min(segments, key=key) if keep and segments else GAP


def block_columns(
    aligned: Mapping[str, Sequence[str]], morphemes: Mapping[str, Sequence[int]] | None = None
) -> set[int]:
    """The columns of one group's alignment that are in a block (version 3).

    A column is in a block when the column before or after it has material in
    exactly the same languages and at least one language of the group has the
    gap there: the trace of material gained or lost as a whole. Material in
    every language of the group, and a column with no material, are never in
    a block.

    With ``morphemes`` (language to the morpheme index of each of its
    segments, in order, as :func:`split_boundaries` gives it), adjacency does
    not count: a column (with the same condition on the gap) is in a block
    when every language with material there has, at that column, a segment of
    a morpheme of a form of two or more morphemes, all of whose segments lie
    in columns with material in exactly the same languages.
    """
    width = len(next(iter(aligned.values()))) if aligned else 0
    pattern = [frozenset(lang for lang, f in aligned.items() if f[i] != GAP) for i in range(width)]
    partial = [bool(p) and len(p) < len(aligned) for p in pattern]
    out: set[int] = set()
    if morphemes is None:
        for i in range(width - 1):
            if partial[i] and pattern[i] == pattern[i + 1]:
                out.update((i, i + 1))
        return out
    where = {lang: [i for i in range(width) if f[i] != GAP] for lang, f in aligned.items()}
    for i in range(width):
        if not partial[i]:
            continue
        whole = True
        for lang in pattern[i]:
            index = morphemes[lang]
            if len(set(index)) < 2:
                whole = False
                break
            k = index[where[lang].index(i)]
            if any(pattern[where[lang][j]] != pattern[i] for j, x in enumerate(index) if x == k):
                whole = False
                break
        if whole:
            out.add(i)
    return out


def split_boundaries(form: Sequence[str]) -> tuple[list[str], list[int]]:
    """A form without its ``+`` items, and the morpheme index of each segment.

    ``["k", "e", "+", "s", "i"]`` gives ``(["k", "e", "s", "i"], [0, 0, 1, 1])``.
    ``+`` is a segmentation the source wrote into the form; nothing compares
    the morphemes of two languages.
    """
    segments: list[str] = []
    index: list[int] = []
    k = 0
    for x in form:
        if x == BOUNDARY:
            k += 1
        else:
            segments.append(x)
            index.append(k)
    return segments, index


def _tie_by_languages(values: Sequence[str | None]) -> bool:
    present = [v for v in values if v is not None]
    return 2 * sum(v != GAP for v in present) >= len(present)


def tree_languages(tree: Tree) -> list[str]:
    if isinstance(tree, str):
        return [tree]
    return [x for c in tree for x in tree_languages(c)]


# -- alignment and environments --------------------------------------------


def _key(segment: str, costs: ChangeCosts) -> str:
    """The grapheme a segment aligns on: the last vowel of a unit, unstressed."""
    ps = parts(segment)
    sys = get_system(costs.system_name)
    for p in reversed(ps):
        if "vowel" in (sys.grapheme_to_features(p) or ()):
            return p
    return ps[-1] if ps else segment


def _pair_score(a: str, b: str, costs: ChangeCosts) -> float:
    """Similarity of two segments for alignment: 1 identical, down to -2."""
    a, b = _key(a, costs), _key(b, costs)
    if a == b:
        return 1.0
    if costs.align == "affine":
        ta, tb = costs.is_tone(a), costs.is_tone(b)
        if ta and tb:
            return 0.5
        if ta != tb:
            return -2.0
    fa, fb = costs.features(a), costs.features(b)
    if not fa or not fb:
        return -1.0
    if ("vowel" in fa) != ("vowel" in fb):
        return -2.0
    return 1.0 - 2.0 * round(get_system(costs.system_name).sound_distance(fa, fb), 9)


def _profile_align_affine(
    pa: list[list[str]],
    pb: list[list[str]],
    costs: ChangeCosts,
    gap_open: float = -1.5,
    gap_extend: float = -0.5,
) -> tuple[list[int | None], list[int | None]]:
    """Gotoh 3-matrix affine-gap Needleman-Wunsch on two profiles."""

    def col_score(ca: list[str], cb: list[str]) -> float:
        xs = [_pair_score(x, y, costs) for x in ca if x != GAP for y in cb if y != GAP]
        return sum(xs) / len(xs) if xs else 0.0

    m, n = len(pa), len(pb)
    neg_inf = float("-inf")
    dp_m = [[neg_inf] * (n + 1) for _ in range(m + 1)]
    dp_x = [[neg_inf] * (n + 1) for _ in range(m + 1)]  # gap in pb (consume pa)
    dp_y = [[neg_inf] * (n + 1) for _ in range(m + 1)]  # gap in pa (consume pb)
    bt_m = [[0] * (n + 1) for _ in range(m + 1)]
    bt_x = [[0] * (n + 1) for _ in range(m + 1)]
    bt_y = [[0] * (n + 1) for _ in range(m + 1)]
    dp_m[0][0] = 0.0
    for i in range(1, m + 1):
        dp_x[i][0] = round(gap_open + gap_extend * (i - 1), 9)
        bt_x[i][0] = 1 if i > 1 else 0
    for j in range(1, n + 1):
        dp_y[0][j] = round(gap_open + gap_extend * (j - 1), 9)
        bt_y[0][j] = 2 if j > 1 else 0

    for i in range(1, m + 1):
        for j in range(1, n + 1):
            sc = col_score(pa[i - 1], pb[j - 1])
            m_opts = [
                (round(dp_m[i - 1][j - 1] + sc, 9), 0),
                (round(dp_x[i - 1][j - 1] + sc, 9), 1),
                (round(dp_y[i - 1][j - 1] + sc, 9), 2),
            ]
            dp_m[i][j], bt_m[i][j] = max(m_opts, key=lambda o: (o[0], -o[1]))
            x_opts = [
                (round(dp_m[i - 1][j] + gap_open, 9), 0),
                (round(dp_x[i - 1][j] + gap_extend, 9), 1),
                (round(dp_y[i - 1][j] + gap_open, 9), 2),
            ]
            dp_x[i][j], bt_x[i][j] = max(x_opts, key=lambda o: (o[0], -o[1]))
            y_opts = [
                (round(dp_m[i][j - 1] + gap_open, 9), 0),
                (round(dp_x[i][j - 1] + gap_open, 9), 1),
                (round(dp_y[i][j - 1] + gap_extend, 9), 2),
            ]
            dp_y[i][j], bt_y[i][j] = max(y_opts, key=lambda o: (o[0], -o[1]))

    end_opts = [(dp_m[m][n], 0), (dp_x[m][n], 1), (dp_y[m][n], 2)]
    _, state = max(end_opts, key=lambda o: (o[0], -o[1]))
    ia, ib = [], []
    i, j = m, n
    while i or j:
        if state == 0 and i > 0 and j > 0:
            state = bt_m[i][j]
            ia.append(i - 1)
            ib.append(j - 1)
            i, j = i - 1, j - 1
        elif state == 1 and i > 0:
            state = bt_x[i][j]
            ia.append(i - 1)
            ib.append(None)
            i -= 1
        elif j > 0:
            state = bt_y[i][j]
            ia.append(None)
            ib.append(j - 1)
            j -= 1
        else:
            ia.append(i - 1)
            ib.append(None)
            i -= 1
    return ia[::-1], ib[::-1]


def _profile_align(
    pa: list[list[str]], pb: list[list[str]], costs: ChangeCosts, gap: float
) -> tuple[list[int | None], list[int | None]]:
    """Needleman-Wunsch of two profiles (lists of columns); returns index paths."""

    def col_score(ca: list[str], cb: list[str]) -> float:
        xs = [_pair_score(x, y, costs) for x in ca if x != GAP for y in cb if y != GAP]
        return sum(xs) / len(xs) if xs else 0.0

    m, n = len(pa), len(pb)
    dp = [[0.0] * (n + 1) for _ in range(m + 1)]
    bt = [[0] * (n + 1) for _ in range(m + 1)]
    for i in range(1, m + 1):
        dp[i][0], bt[i][0] = dp[i - 1][0] + gap, 1
    for j in range(1, n + 1):
        dp[0][j], bt[0][j] = dp[0][j - 1] + gap, 2
    for i in range(1, m + 1):
        for j in range(1, n + 1):
            opts = [
                (round(dp[i - 1][j - 1] + col_score(pa[i - 1], pb[j - 1]), 9), 0),
                (round(dp[i - 1][j] + gap, 9), 1),
                (round(dp[i][j - 1] + gap, 9), 2),
            ]
            dp[i][j], bt[i][j] = max(opts, key=lambda o: (o[0], -o[1]))
    ia, ib = [], []
    i, j = m, n
    while i or j:
        move = bt[i][j]
        if move == 0:
            ia.append(i - 1)
            ib.append(j - 1)
            i, j = i - 1, j - 1
        elif move == 1:
            ia.append(i - 1)
            ib.append(None)
            i -= 1
        else:
            ia.append(None)
            ib.append(j - 1)
            j -= 1
    return ia[::-1], ib[::-1]


def align_forms(
    forms: Mapping[str, Sequence[str]],
    costs: ChangeCosts | None = None,
    tree: Tree | None = None,
    gap: float = -1.0,
) -> dict[str, list[str]]:
    """Align one group of forms progressively along ``tree``; gaps are :data:`GAP`.

    Profiles are joined from the innermost branches out (the languages of a
    branch in their stated order), and two profiles are aligned column
    against column by the mean similarity of their segments. Units align on
    their nucleus. Without a tree the languages are taken in sorted order.
    """
    costs = costs or ChangeCosts()
    tree = tree if tree is not None else tuple(sorted(forms))

    def build(node: Tree) -> tuple[list[str], list[list[str]]] | None:
        if isinstance(node, str):
            if node not in forms or not forms[node]:
                return None
            return [node], [[s] for s in forms[node]]
        acc = None
        for child in node:
            sub = build(child)
            if sub is None:
                continue
            if acc is None:
                acc = sub
                continue
            (la, pa), (lb, pb) = acc, sub
            if costs.align == "affine":
                ia, ib = _profile_align_affine(pa, pb, costs)
            else:
                ia, ib = _profile_align(pa, pb, costs, gap)
            cols = [
                (pa[x] if x is not None else [GAP] * len(la))
                + (pb[y] if y is not None else [GAP] * len(lb))
                for x, y in zip(ia, ib, strict=True)
            ]
            acc = (la + lb, cols)
        return acc

    extra = [lang for lang in sorted(forms) if lang not in tree_languages(tree)]
    root = build(tuple([tree] + extra) if extra else tree)
    if root is None:
        return {}
    langs, cols = root
    return {lang: [c[k] for c in cols] for k, lang in enumerate(langs)}


def column_environments(aligned: Mapping[str, Sequence[str]], costs: ChangeCosts) -> list[str]:
    """One environment label per column, read from the aligned forms alone.

    A column's type (vowel or consonant) is the majority of its segments. A
    consonant column is labelled by what precedes it (``#``, ``V``, ``C``)
    and follows it (``#``, ``C``, a front vowel ``F``, another vowel
    ``B``); a vowel column by stress (``S`` if the majority of the forms
    with a stress mark have it at this column, else ``U``), ``K`` if two
    consonant columns follow or precede it, and what follows (``#``, a
    nasal ``N``, another consonant ``C``, a vowel ``V``).
    """
    langs = list(aligned)
    n = max((len(v) for v in aligned.values()), default=0)
    cols = [[aligned[lang][i] for lang in langs if aligned[lang][i] != GAP] for i in range(n)]

    def tone(i: int) -> bool:
        if costs.align != "affine" or not cols[i]:
            return False
        ts = [costs.is_tone(s) for s in cols[i]]
        return sum(ts) * 2 >= len(ts)

    def vowel(i: int) -> bool:
        vs = [costs.is_vowel(s) for s in cols[i]]
        return sum(vs) * 2 >= len(vs) if vs else False

    def front(i: int) -> bool:
        fs = [("front" in costs.features(s) and "open" not in costs.features(s)) for s in cols[i]]
        return sum(fs) * 2 > len(fs)

    def nasal(i: int) -> bool:
        fs = ["nasal" in costs.features(s) for s in cols[i]]
        return sum(fs) * 2 > len(fs)

    marked = [lang for lang in langs if any(STRESS in s for s in aligned[lang])]
    is_tone_col = [tone(i) for i in range(n)]
    seg_indices = [i for i in range(n) if not is_tone_col[i]]
    seg_pos = {i: idx for idx, i in enumerate(seg_indices)}
    envs = []
    for i in range(n):
        if is_tone_col[i]:
            envs.append("T")
            continue
        if costs.align == "affine":
            p = seg_pos[i]
            left = seg_indices[p - 1] if p > 0 else None
            right = seg_indices[p + 1] if p + 1 < len(seg_indices) else None
            right2 = seg_indices[p + 2] if p + 2 < len(seg_indices) else None
            left2 = seg_indices[p - 2] if p >= 2 else None
        else:
            right = i + 1 if i + 1 < n else None
            left = i - 1 if i > 0 else None
            right2 = i + 2 if i + 2 < n else None
            left2 = i - 2 if i >= 2 else None
        if vowel(i):
            votes = sum(STRESS in aligned[lang][i] for lang in marked)
            stress = "S" if marked and votes * 2 > len(marked) else "U"
            r = "#" if right is None else ("V" if vowel(right) else "N" if nasal(right) else "C")
            cluster = (
                right is not None and right2 is not None and not vowel(right) and not vowel(right2)
            ) or (left is not None and left2 is not None and not vowel(left) and not vowel(left2))
            envs.append(f"V{stress}{'K' if cluster else ''}_{r}")
        else:
            lft = "#" if left is None else ("V" if vowel(left) else "C")
            r = "#" if right is None else (("F" if front(right) else "B") if vowel(right) else "C")
            envs.append(f"C{lft}_{r}")
    return envs


# -- correspondences --------------------------------------------------------


def _check_forms(forms: Mapping[str, Sequence], languages: Sequence[str]) -> None:
    """A group's forms must be segment lists, and some language of the tree must
    have one (a group with none has no evidence for any proto-segment)."""
    for lang, f in forms.items():
        bad = next((x for x in f if not isinstance(x, str)), None)
        if bad is not None:
            raise TypeError(
                f"the form of {lang!r} is not a sequence of segments (an item of type "
                f"{type(bad).__name__!r}); for several forms per language choose one first "
                "(alteruphono.comparative.select_forms)"
            )
    if not any(lang in languages for lang in forms):
        raise ValueError(
            f"no language of the tree has a form in this group (its languages: {sorted(forms)})"
        )


def versioned(costs: ChangeCosts | None, version: int | None) -> ChangeCosts:
    """``costs`` (default :class:`ChangeCosts`) with the method version's rules.

    ``version`` 1 (weighted), 2 (counted), 3 (counted, tied blocks to the gap),
    4 (counted, gap-free members kept) or 5 (version 4 + recurrent-head pooling
    and tone-aware affine alignment): sets ``presence``, ``members``,
    ``pooling`` and ``align``; None keeps ``costs`` as they are.
    """
    costs = costs or ChangeCosts()
    if version is None:
        return costs
    if version not in METHOD_VERSIONS:
        raise ValueError(f"version must be one of {sorted(METHOD_VERSIONS)}, not {version!r}")
    return replace(
        costs,
        presence=METHOD_VERSIONS[version],
        members=METHOD_MEMBERS[version],
        pooling=METHOD_POOLING[version],
        align=METHOD_ALIGN[version],
    )


@dataclass
class Correspondence:
    """One tuple of segments across the languages, with its evidence."""

    values: tuple[str | None, ...]
    environments: Counter = field(default_factory=Counter)
    attestations: list[tuple[str, int]] = field(default_factory=list)  # (group id, column)

    @property
    def support(self) -> int:
        return len(self.attestations)

    @property
    def present(self) -> int:
        return sum(v is not None for v in self.values)


@dataclass
class SetGroup:
    """Correspondences taken to continue one proto-segment."""

    head: tuple[str | None, ...]
    members: list[tuple[tuple[str | None, ...], str]] = field(
        default_factory=list
    )  # (values, relation)
    ambiguous: list[tuple[str | None, ...]] = field(default_factory=list)
    proto: str | None = None
    cost: float = 0.0
    # members whose proto-segment is not the group's (ChangeCosts.members other
    # than "group"): values -> their own proto-segment (the gap or a segment)
    own: dict[tuple[str | None, ...], str] = field(default_factory=dict)

    def proto_of(self, values: tuple[str | None, ...]) -> str | None:
        """The proto-segment a correspondence of this group gives its columns."""
        return self.own.get(values, self.proto)

    def tuples(self) -> list[tuple[str | None, ...]]:
        return [self.head] + [m for m, _ in self.members]

    def voters(self) -> list[tuple[str | None, ...]]:
        """The correspondences that decide the proto-segment: all but those
        attached only because a language is missing (or sparse gap/split
        members under recurrent pooling)."""
        return [
            self.head,
            *(m for m, rel in self.members if rel not in ("missing", "gap-sparse", "split-sparse")),
        ]


class EmptyProtoFormError(ValueError):
    """The presence rule removed every column of a group: no proto-segment is left.

    A group's columns are decided by their set groups; a column whose
    correspondence joined a set group by the *missing* relation takes the
    group's decision without voting, so a group with material in every
    language present can still be sent to the gap column by column
    (docs/v2/bench/empty-forms-diagnosis.md). Such a proto-form is never
    returned: it raises, or is recorded with ``on_error="record"``.
    """


def _empty_message(costs: ChangeCosts) -> str:
    return (
        f"the presence rule (presence {costs.presence!r}) removed every column: "
        "the proto-form would have no segment"
    )


class TreeShapeWarning(UserWarning):
    """The tree's shape, not the data, put lone segments into the proto-forms.

    See :class:`TreeNote`; filter with ``warnings.filterwarnings("ignore",
    category=TreeShapeWarning)``.
    """


def sister_clades(tree: Tree) -> dict[str, int]:
    """Per leaf, the number of sister clades on its path from the root.

    A node with c children gives each of its leaves c - 1 sisters. A segment
    found in one leaf only is lost once per sister clade if it is
    reconstructed, and gained once if it is not.
    """
    out: dict[str, int] = {}

    def walk(node: Tree, s: int) -> None:
        if isinstance(node, str):
            out[node] = s
            return
        for child in node:
            walk(child, s + len(node) - 1)

    walk(tree, 0)
    return out


def _internal_nodes(tree: Tree) -> int:
    return 0 if isinstance(tree, str) else 1 + sum(_internal_nodes(c) for c in tree)


def _depth(tree: Tree) -> int:
    return 0 if isinstance(tree, str) else 1 + max((_depth(c) for c in tree), default=0)


def lone_threshold(costs: ChangeCosts, insertion: float | None = None) -> int:
    """K: the largest number of sister clades s with s x deletion < insertion.

    A segment found in one leaf only, with the gap in every other language
    present, is reconstructed (Sankoff) when its leaf has at most K sister
    clades with evidence. With presence weighted (version 1) and the default
    costs: K = 2 for a vowel (0.8 s < 2.0), 3 for a consonant (2.5), 1 for an
    epenthetic vowel (1.2). When presence is counted (version 2, the default)
    the costs do not enter: K = 1 for every segment
    (one loss against one gain is a tie, which keeps the segment), and 0 for
    ``"counted-gap"``. Version 3 (``"counted-blocks"``): 1 for a lone single
    column (a lone block is never kept by a tie). ``"counted-languages"``: 0
    (a tie keeps a lone segment only where one other language is present).
    """
    if costs.presence != "weighted":
        return 1 if costs.presence in ("counted", "counted-blocks") else 0
    ins = costs.insertion if insertion is None else insertion
    if costs.deletion <= 0:
        return 10**9
    k = int(ins // costs.deletion)
    while k > 0 and round(k * costs.deletion, 9) >= round(ins, 9):
        k -= 1
    return k


@dataclass
class TreeNote:
    """What the tree's shape did to segments found in one language only.

    Structural: ``languages``, ``internal_nodes``, ``max_depth`` (internal
    nodes on the longest root path), ``sister_clades`` per leaf (s) and
    ``threshold`` (K, :func:`lone_threshold` for a vowel under the costs):
    with every language present, a vowel found only in a leaf with s <= K is
    reconstructed, at s > K inserted. In a star of n languages s = n - 1.

    From the data: ``lone_columns``, the aligned columns where one language
    has a segment and every other language with a form in the group has the
    gap; ``lone_kept``, those whose proto-segment is not the gap; and
    ``tree_driven``, the kept ones where the column decided alone (Sankoff,
    the column's costs, the vote tie-break of :func:`reconstruct_by_columns`)
    gives the segment on this tree and the gap on the star tree of the same
    languages, with ``tree_driven_by_language``. It is zero on a star tree.
    Proto-segments come from pooled set groups, so ``lone_kept`` also counts
    columns kept by pooling. Diagnostic only: nothing in the reconstruction
    reads it.
    """

    languages: int
    internal_nodes: int
    max_depth: int
    sister_clades: dict[str, int]
    threshold: int
    lone_columns: int = 0
    lone_kept: int = 0
    tree_driven: int = 0
    tree_driven_by_language: dict[str, int] = field(default_factory=dict)
    presence: str = "weighted"  # ChangeCosts.presence of the run

    def message(self) -> str:
        langs = ", ".join(f"{k} {v}" for k, v in self.tree_driven_by_language.items())
        if self.presence == "counted-blocks":
            return (
                f"the tree put {self.tree_driven} segment(s) found in one language only into "
                f"the proto-forms that a star tree would leave out ({langs}): with presence "
                f"counted (version 3), a leaf with at most {self.threshold} sister clade(s) with "
                "evidence on its root path keeps a lone segment in a single column "
                "(CorrespondenceAnalysis.tree_note)"
            )
        if self.presence != "weighted":
            return (
                f"the tree put {self.tree_driven} segment(s) found in one language only into "
                f"the proto-forms that a star tree would leave out ({langs}): with presence "
                f"counted, a leaf with at most {self.threshold} sister clade(s) with evidence "
                "on its root path keeps a lone segment (CorrespondenceAnalysis.tree_note)"
            )
        return (
            f"the tree put {self.tree_driven} segment(s) found in one language only into "
            f"the proto-forms that a star tree would leave out ({langs}): a leaf with at "
            f"most {self.threshold} sister clades on its root path loses a lone vowel more "
            "cheaply than it inserts it; consonants and epenthetic vowels have their own "
            "thresholds (CorrespondenceAnalysis.tree_note)"
        )


@dataclass
class CorrespondenceAnalysis:
    """The aligned groups, their correspondences, the set groups and proto-forms."""

    languages: list[str]
    aligned: dict[str, dict[str, list[str]]]
    environments: dict[str, list[str]]
    correspondences: dict[tuple[str | None, ...], Correspondence]
    groups: list[SetGroup]
    splits: dict[str, list[tuple[str, str]]]
    contrasts: int
    group_of: dict[tuple[str | None, ...], int]
    proto_forms: dict[str, list[str]]
    # group id -> the failure that kept the group out of the analysis
    # (``on_error="record"``); such a group has no alignment and no proto-form
    errors: dict[str, str] = field(default_factory=dict)
    plain: bool = False  # proto_forms are plain (:func:`plain_form`)
    tree_note: TreeNote | None = None  # diagnostic (:class:`TreeNote`)
    # the units applied (``units=``): language -> sorted pairs; None if none asked
    units: dict[str, list[tuple[str, str]]] | None = None

    def plain_forms(self) -> dict[str, list[str]]:
        """``proto_forms`` as plain forms (:func:`plain_form`), whatever ``plain`` is."""
        return {gid: plain_form(form) for gid, form in self.proto_forms.items()}

    def column_proto(self, group_id: str, column: int) -> str:
        values = self.column_values(group_id, column)
        return self.groups[self.group_of[values]].proto_of(values)

    def column_values(self, group_id: str, column: int) -> tuple[str | None, ...]:
        al = self.aligned[group_id]
        return tuple(plain(al[lang][column]) if lang in al else None for lang in self.languages)


ON_ERROR = ("raise", "record")


def collect_correspondences(
    form_groups: Mapping[str, Mapping[str, Sequence[str]]],
    languages: Sequence[str],
    costs: ChangeCosts | None = None,
    tree: Tree | None = None,
    errors: dict[str, str] | None = None,
) -> tuple[dict, dict, dict]:
    """Align every group along ``tree`` and collect its columns' correspondences.

    A group whose forms cannot be read, aligned or labelled raises, with a
    note naming the group; if ``errors`` is a dict, the failure is recorded
    there instead (group id to ``"ExceptionType: message"``) and the group
    contributes nothing.
    """
    costs = costs or ChangeCosts()
    tree = tree if tree is not None else tuple(languages)
    aligned, envs = {}, {}
    corr: dict[tuple[str | None, ...], Correspondence] = {}
    for gid in sorted(form_groups):
        # everything for one group is computed before anything is stored, so
        # a failing group leaves no trace in the pooled correspondences
        try:
            forms = {lang: list(f) for lang, f in form_groups[gid].items() if f}
            if not forms:
                continue
            _check_forms(forms, languages)
            al = align_forms(forms, costs, tree)
            env = column_environments(al, costs)
            columns = [
                tuple(_unmarked(al[lang][i]) if lang in al else None for lang in languages)
                for i in range(len(env))
            ]
            for values in columns:
                hash(values)
        except Exception as e:
            if errors is None:
                e.add_note(f"in the group of forms {gid!r}")
                raise
            errors[gid] = f"{type(e).__name__}: {e}"
            continue
        aligned[gid] = al
        envs[gid] = env
        for i, (label, values) in enumerate(zip(env, columns, strict=True)):
            c = corr.setdefault(values, Correspondence(values))
            c.environments[label] += 1
            c.attestations.append((gid, i))
    return aligned, envs, corr


def known_splits(
    corr: Mapping[tuple, Correspondence], languages: Sequence[str], min_support: int = 2
) -> dict[str, set[tuple[str, str]]]:
    """Value pairs of one language in complementary distribution, all else equal."""
    out: dict[str, set[tuple[str, str]]] = {lang: set() for lang in languages}
    for k, lang in enumerate(languages):
        by_rest: dict[tuple, list[Correspondence]] = {}
        for values, c in corr.items():
            if values[k] is None or values[k] == GAP or c.support < min_support:
                continue
            rest = values[:k] + values[k + 1 :]
            if sum(v is not None for v in rest) < 2:
                continue
            by_rest.setdefault(rest, []).append(c)
        for cs in by_rest.values():
            for i, a in enumerate(cs):
                for b in cs[i + 1 :]:
                    if not set(a.environments) & set(b.environments):
                        out[lang].add(tuple(sorted((a.values[k], b.values[k]))))
    return out


def _fits_detail(
    s: tuple, h: tuple, langs: Sequence[str], splits: Mapping[str, set], max_gaps: int = 1
) -> tuple[str | None, int]:
    """(relation, gap_count) by which ``s`` fits head ``h``, or (None, 0)."""
    relation, shared, gaps = "missing", 0, 0
    for k, (a, b) in enumerate(zip(s, h, strict=True)):
        if a is None or b is None:
            continue
        if a == b:
            shared += a != GAP
            continue
        if GAP in (a, b):
            gaps += 1
            relation = "gap" if relation == "missing" else relation
            continue
        if tuple(sorted((a, b))) in splits[langs[k]]:
            relation = "split"
            continue
        return None, 0
    need = 2 if relation != "missing" else min(2, sum(v not in (None, GAP) for v in s))
    return (relation, gaps) if gaps <= max_gaps and shared >= need else (None, 0)


def _fits(
    s: tuple, h: tuple, langs: Sequence[str], splits: Mapping[str, set], max_gaps: int = 1
) -> str | None:
    """The relation by which ``s`` fits head ``h``, or None."""
    return _fits_detail(s, h, langs, splits, max_gaps)[0]


@cache
def costs_for(env: str, costs: ChangeCosts) -> ChangeCosts:
    """The costs that apply in an environment (epenthesis next to a cluster)."""
    return costs.epenthetic() if env.startswith("V") and "K" in env.split("_")[0] else costs


def _table(
    tree: Tree, values: tuple, languages: tuple, candidates: tuple, costs: ChangeCosts
) -> tuple[float, ...]:
    t = sankoff(tree, dict(zip(languages, values, strict=True)), list(candidates), costs)
    return tuple(t[c] for c in candidates)


@cache
def _presence(tree: Tree, values: tuple, languages: tuple) -> tuple[int, int]:
    return presence_changes(tree, dict(zip(languages, values, strict=True)))


def _similar(a: tuple, b: tuple) -> bool:
    """Heads with at least three segments each that agree in half the languages
    where both have one: a split in some languages, not two unrelated sets."""
    both = [
        (x, y) for x, y in zip(a, b, strict=True) if x not in (None, GAP) and y not in (None, GAP)
    ]
    full = all(sum(v not in (None, GAP) for v in h) >= 3 for h in (a, b))
    return full and bool(both) and 2 * sum(x == y for x, y in both) >= len(both)


def assign_proto(
    group: SetGroup,
    corr: Mapping[tuple, Correspondence],
    languages: Sequence[str],
    tree: Tree,
    costs: ChangeCosts,
    blocks: frozenset | None = None,
) -> tuple[str, float, dict[str, float]]:
    """The proto-segment minimising the summed cost of the group's voting attestations.

    ``blocks``: the attestations (group id, column) in a block, read by version
    3 to break a tie (:func:`block_columns`)."""
    keys = group.voters()
    cands = sorted({v for k in keys for v in k if v is not None})
    if GAP not in cands:
        cands.append(GAP)
    total = {s: 0.0 for s in cands}
    present = absent = 0
    for k in keys:
        if costs.presence != "weighted":
            p, a = _presence(tree, k, tuple(languages))
            present += corr[k].support * p
            absent += corr[k].support * a
        for env, n in corr[k].environments.items():
            table = _table(tree, k, tuple(languages), tuple(cands), costs_for(env, costs))
            for s, x in zip(cands, table, strict=True):
                total[s] += n * x
    votes = Counter(v for k in keys for v in k if v is not None for _ in range(corr[k].support))
    tie_keeps = True
    if costs.presence == "counted-blocks":
        att = [a for k in keys for a in corr[k].attestations]
        in_block = sum(a in blocks for a in att) if blocks else 0
        tie_keeps = len(att) - in_block >= in_block
    elif costs.presence == "counted-languages":
        m = n = 0
        for k in keys:
            vals = [v for v in k if v is not None]
            m += corr[k].support * sum(v != GAP for v in vals)
            n += corr[k].support * len(vals)
        tie_keeps = 2 * m >= n
    best = _root_choice(cands, total, votes, costs, present, absent, tie_keeps)
    return best, total[best], total


def group_correspondences(
    corr: Mapping[tuple, Correspondence],
    languages: Sequence[str],
    tree: Tree,
    costs: ChangeCosts | None = None,
    min_support: int = 2,
    complementary_slack: float = 1.0,
    blocks: frozenset | None = None,
) -> tuple[list[SetGroup], dict, int]:
    """Merge correspondences into set groups and give each its proto-segment.

    ``blocks``: the attestations in a block (version 3, :func:`assign_proto`)."""
    costs = costs or ChangeCosts()
    recurrent = costs.pooling == "recurrent"
    splits = known_splits(corr, languages, min_support)
    if recurrent:
        order = sorted(
            corr,
            key=lambda v: (
                -(corr[v].support >= min_support),
                -corr[v].present,
                -corr[v].support,
                str(v),
            ),
        )
    else:
        order = sorted(corr, key=lambda v: (-corr[v].present, -corr[v].support, str(v)))
    groups: list[SetGroup] = []
    own: dict[tuple, str] = {}

    def own_proto(values: tuple) -> str:
        if values not in own:
            own[values] = assign_proto(SetGroup(values), corr, languages, tree, costs, blocks)[0]
        return own[values]

    for values in order:
        fits = []
        for gi, g in enumerate(groups):
            hc = corr[g.head]
            if recurrent and hc.support < min_support:
                continue  # never let a non-recurrent hapax absorb other correspondences
            rel, ngaps = _fits_detail(values, g.head, languages, splits)
            if rel is None:
                continue
            if recurrent and rel == "split" and (set(corr[values].environments) & set(hc.environments)):
                continue  # contrasting correspondences in a shared environment stay apart
            if (rel == "gap" or (recurrent and ngaps > 0)) and own_proto(values) != own_proto(g.head):
                continue  # the gap changes what the set points to: not a mere loss
            if (
                rel == "missing"
                and costs.members == "at-formation"
                and (own_proto(values) == GAP) != (own_proto(g.head) == GAP)
            ):
                continue  # R3: the two would not agree on whether there is a segment
            shared_env = sum(
                min(corr[values].environments[e], hc.environments[e]) for e in hc.environments
            )
            rank_key = (
                (-hc.support, -hc.present, -shared_env, gi)
                if recurrent
                else (-hc.present, -hc.support, -shared_env, gi)
            )
            fits.append((rank_key, gi, rel))
        if not fits:
            groups.append(SetGroup(values))
            continue
        fits.sort()
        _, gi, rel = fits[0]
        if recurrent and len({own_proto(groups[g].head) for _, g, _ in fits}) > 1:
            # conflicting recurrent heads: record ambiguity and do not force
            groups[gi].ambiguous.append(values)
            groups.append(SetGroup(values))
            continue
        if recurrent and rel in ("gap", "split") and corr[values].present < corr[groups[gi].head].present:
            rel = f"{rel}-sparse"
        groups[gi].members.append((values, rel))
        if len({groups[g].head for _, g, _ in fits}) > 1:
            groups[gi].ambiguous.append(values)
    for g in groups:
        g.proto, g.cost, _ = assign_proto(g, corr, languages, tree, costs, blocks)

    def envs(g: SetGroup) -> set[str]:
        return {e for k in g.tuples() for e in corr[k].environments}

    def support(g: SetGroup) -> int:
        return sum(corr[k].support for k in g.tuples())

    def voter_support(g: SetGroup) -> int:
        return sum(corr[k].support for k in g.voters())

    def is_vowel(g: SetGroup) -> bool:
        vs = [costs.is_vowel(v) for v in g.head if v]
        return sum(vs) * 2 >= len(vs) if vs else False

    contrasts = 0
    merged = True
    while merged:
        merged = False
        live = [g for g in groups if support(g) >= min_support]
        best = None
        for i, a in enumerate(live):
            for b in live[i + 1 :]:
                if is_vowel(a) != is_vowel(b) or a.proto == GAP or b.proto == GAP:
                    continue
                if envs(a) & envs(b) or not _similar(a.head, b.head):
                    continue
                big, small = (a, b) if support(a) >= support(b) else (b, a)
                union = SetGroup(
                    big.head, big.members + [(small.head, "complementary")] + small.members
                )
                proto, cost, _ = assign_proto(union, corr, languages, tree, costs, blocks)
                extra = cost - big.cost - small.cost
                slack_n = voter_support(small) if recurrent else support(small)
                fits = proto == big.proto and extra <= complementary_slack * slack_n + 1e-9
                if fits and (best is None or extra < best[0]):
                    best = (extra, big, small, union, cost)
        if best is not None:
            _, big, small, union, cost = best
            big.members = union.members
            big.ambiguous += small.ambiguous
            big.cost = cost
            groups.remove(small)
            merged = True
    # minimal contrasts: recurrent heads that differ in one language only and
    # share an environment (so neither gap, split nor complementarity joins them)
    rec = [g for g in groups if support(g) >= min_support]
    for i, a in enumerate(rec):
        for b in rec[i + 1 :]:
            diff = [
                k
                for k, (x, y) in enumerate(zip(a.head, b.head, strict=True))
                if x is not None and y is not None and x != y
            ]
            if len(diff) == 1 and envs(a) & envs(b):
                contrasts += 1
    if costs.members in ("gap-free", "own-presence"):
        for g in groups:
            _member_protos(g, own_proto, costs.members)
    return groups, {k: sorted(v) for k, v in splits.items()}, contrasts


def _gap_free(values: tuple) -> bool:
    """A segment in every language the correspondence attests (no gap)."""
    return all(v != GAP for v in values if v is not None)


def _differs_by_gap(values: tuple, head: tuple) -> bool:
    return any(
        a is not None and b is not None and a != b and GAP in (a, b)
        for a, b in zip(values, head, strict=True)
    )


def _member_protos(g: SetGroup, own_proto, rule: str) -> None:
    """Fill ``g.own`` under ``ChangeCosts.members`` ``"gap-free"`` (R1) or
    ``"own-presence"`` (R2); the group's proto-segment, its voters and its
    other members are unchanged."""
    if rule == "gap-free":
        if g.proto != GAP:
            return
        for k in g.tuples():
            if _gap_free(k) and (p := own_proto(k)) != GAP:
                g.own[k] = p
        return
    for k, rel in g.members:
        if not (rel == "missing" or (rel == "split" and _differs_by_gap(k, g.head))):
            continue
        p = own_proto(k)
        if p == GAP and g.proto != GAP:
            g.own[k] = GAP
        elif p != GAP and g.proto == GAP:
            g.own[k] = p


def _column_choice(tree: Tree, leaves: dict, costs: ChangeCosts, in_block: bool = False) -> str:
    cands = sorted({v for v in leaves.values() if v is not None} | {GAP})
    table = sankoff(tree, leaves, cands, costs)
    votes = Counter(v for v in leaves.values() if v is not None)
    present, absent = (0, 0) if costs.presence == "weighted" else presence_changes(tree, leaves)
    tie_keeps = True
    if costs.presence == "counted-blocks":
        tie_keeps = not in_block
    elif costs.presence == "counted-languages":
        tie_keeps = _tie_by_languages(list(leaves.values()))
    return _root_choice(cands, table, votes, costs, present, absent, tie_keeps)


def tree_note(
    tree: Tree,
    costs: ChangeCosts,
    aligned: Mapping[str, Mapping[str, Sequence[str]]] | None = None,
    environments: Mapping[str, Sequence[str]] | None = None,
    column_proto=None,
    blocks: frozenset | None = None,
) -> TreeNote:
    """The :class:`TreeNote` of ``tree``; with an analysis's alignments, also its
    lone columns (``column_proto(group_id, column)`` gives the proto-segment).
    ``blocks`` (version 3): the columns in a block, which a tie does not keep
    on either tree."""
    languages = tree_languages(tree)
    note = TreeNote(
        languages=len(languages),
        internal_nodes=_internal_nodes(tree),
        max_depth=_depth(tree),
        sister_clades=sister_clades(tree),
        threshold=lone_threshold(costs),
        presence=costs.presence,
    )
    if aligned is None:
        return note
    star = tuple(languages)
    by_lang: Counter = Counter()
    for gid in sorted(aligned):
        al = aligned[gid]
        for i, env in enumerate(environments[gid]):
            leaves = {lang: (_unmarked(al[lang][i]) if lang in al else None) for lang in languages}
            present = [lang for lang, v in leaves.items() if v is not None]
            filled = [lang for lang in present if leaves[lang] != GAP]
            if len(filled) != 1 or len(present) < 2:
                continue
            note.lone_columns += 1
            if column_proto(gid, i) == GAP:
                continue
            note.lone_kept += 1
            c = costs_for(env, costs)
            b = blocks is not None and (gid, i) in blocks
            if (
                _column_choice(tree, leaves, c, b) != GAP
                and _column_choice(star, leaves, c, b) == GAP
            ):
                note.tree_driven += 1
                by_lang[filled[0]] += 1
    note.tree_driven_by_language = dict(sorted(by_lang.items()))
    return note


def _check_boundaries(costs: ChangeCosts, boundaries: bool) -> None:
    if boundaries and costs.presence != "counted-blocks":
        raise ValueError(
            "boundaries=True needs method version 3 (presence 'counted-blocks'), "
            f"not presence {costs.presence!r}"
        )


def _split_groups(form_groups: Mapping[str, Mapping[str, Sequence[str]]]) -> tuple[dict, dict]:
    """The groups without ``+`` items, and each form's morpheme indices.

    A form that is not a list of strings is passed on as it is, so that the
    usual checks report it."""
    out: dict = {}
    morphemes: dict = {}
    for gid, forms in form_groups.items():
        out[gid], morphemes[gid] = {}, {}
        for lang, f in forms.items():
            if f and all(isinstance(x, str) for x in f):
                out[gid][lang], morphemes[gid][lang] = split_boundaries(f)
            else:
                out[gid][lang] = f
    return out, morphemes


def reconstruct_by_correspondences(
    form_groups: Mapping[str, Mapping[str, Sequence[str]]],
    tree: Tree,
    costs: ChangeCosts | None = None,
    min_support: int = 2,
    complementary_slack: float = 1.0,
    *,
    plain: bool = False,
    on_error: str = "raise",
    units: Mapping[str, set[tuple[str, str]] | Sequence[tuple[str, str]]] | str | None = None,
    version: int | None = None,
    boundaries: bool = False,
) -> CorrespondenceAnalysis:
    """Reconstruct every group's proto-form from the set groups of its columns.

    ``tree`` names the languages (nested tuples, one tuple per independent
    branch). The stressed column's proto-vowel carries the stress mark, and a
    proto-segment that is a unit keeps its ``·``: one item per column.

    With ``plain=True``, ``proto_forms`` holds plain forms instead
    (:func:`plain_form`: no stress mark, units split at ``·``, no empty
    items); the stress column and the unit structure are then lost from
    them. Nothing else changes: the alignments, sets and proto-segments are
    the same, and :meth:`CorrespondenceAnalysis.plain_forms` gives the plain
    forms of a default analysis.

    ``on_error`` is what a group of forms that cannot be read, aligned or
    labelled does: ``"raise"`` (the default) raises, with a note naming the
    group; ``"record"`` records the failure in ``errors`` and reconstructs
    the other groups without it (its columns are not pooled, so they neither
    vote nor form sets). A failure in the pooled steps, which belong to no
    one group, raises in either mode.

    ``units`` (default None: the forms as given) writes units into the forms
    before anything else: a mapping of language to adjacent pairs, as
    :func:`alteruphono.comparative.blind.infer_units` returns, applied by
    :func:`~alteruphono.comparative.blind.apply_units`; or ``"infer"``, to
    infer them from these forms with that function's stated defaults, aligned
    along ``tree``. The units applied are in ``units`` of the result.

    ``tree_note`` of the result (:class:`TreeNote`) reports what the tree's
    shape did to segments found in one language only; when it put any into
    the proto-forms that a star tree would leave out, a
    :class:`TreeShapeWarning` is issued. Neither changes the reconstruction.

    ``version`` selects the method version (the module docstring): 1, the
    gap weighed as a Sankoff candidate; 2, presence counted; 3, presence
    counted with tied blocks to the gap; 4, presence counted with gap-free
    members never sent to the gap by their group. None (the default) takes
    ``costs.presence`` and ``costs.members`` as given, so the default
    version is that of :class:`ChangeCosts`.

    ``boundaries=True`` (version 3 only; an error otherwise) reads ``+`` items
    in the forms as morpheme boundaries: they are removed before anything
    else (after ``units``, which never join across one), and a block is
    material that in every language having it is a whole morpheme the others
    lack (:func:`block_columns`). Without it, a ``+`` in a form is read as a
    segment, as before: remove it first. ``+`` is a segmentation of one
    language's form; no morpheme of one language is compared with another's.

    A group with forms but none in a language of the tree is an error (it
    raises, or is recorded with ``on_error="record"``), as is a form that is
    not a list of segments (several forms per language: see
    :func:`alteruphono.comparative.select_forms`). A group with no non-empty
    form is skipped.

    A group whose every column the presence rule sends to the gap is an
    error too (:class:`EmptyProtoFormError`, a ``ValueError``): it raises,
    with a note naming the group, or with ``on_error="record"`` is recorded
    in ``errors`` and has no proto-form. Its columns were pooled and voted
    like any other group's, so no other group's output changes.
    """
    if on_error not in ON_ERROR:
        raise ValueError(f"on_error must be one of {ON_ERROR}, not {on_error!r}")
    costs = versioned(costs, version)
    _check_boundaries(costs, boundaries)
    languages = tree_languages(tree)
    applied = None
    if units is not None:
        from alteruphono.comparative.blind import apply_units, infer_units

        if isinstance(units, str):
            if units != "infer":
                raise ValueError(f"units must be a mapping, 'infer' or None, not {units!r}")
            source = _split_groups(form_groups)[0] if boundaries else form_groups
            units = infer_units(source, costs=costs, tree=tree)
        applied = {lang: sorted(tuple(p) for p in ps) for lang, ps in sorted(units.items())}
        form_groups = apply_units(form_groups, units)
    morphemes = None
    if boundaries:
        form_groups, morphemes = _split_groups(form_groups)
    errors: dict[str, str] | None = {} if on_error == "record" else None
    aligned, envs, corr = collect_correspondences(form_groups, languages, costs, tree, errors)
    blocks = None
    if costs.presence == "counted-blocks":
        blocks = frozenset(
            (gid, i)
            for gid, al in aligned.items()
            for i in block_columns(al, morphemes[gid] if morphemes is not None else None)
        )
    groups, splits, contrasts = group_correspondences(
        corr, languages, tree, costs, min_support, complementary_slack, blocks
    )
    group_of = {k: gi for gi, g in enumerate(groups) for k in g.tuples()}
    protos: dict[str, list[str]] = {}
    for gid, al in aligned.items():
        out = []
        for i, env in enumerate(envs[gid]):
            values = tuple(_unmarked(al[lang][i]) if lang in al else None for lang in languages)
            p = groups[group_of[values]].proto_of(values)
            if p == GAP:
                continue
            out.append(STRESS + p if env.startswith("VS") and costs.is_vowel(p) else p)
        if not plain_form(out):
            # never returned silently: the group's columns stay pooled (they
            # voted as before), only its output is refused
            e = EmptyProtoFormError(_empty_message(costs))
            if errors is None:
                e.add_note(f"in the group of forms {gid!r}")
                raise e
            errors[gid] = f"{type(e).__name__}: {e}"
            continue
        protos[gid] = plain_form(out) if plain else out
    analysis = CorrespondenceAnalysis(
        languages,
        aligned,
        envs,
        corr,
        groups,
        splits,
        contrasts,
        group_of,
        protos,
        errors=errors or {},
        plain=plain,
        units=applied,
    )
    analysis.tree_note = tree_note(tree, costs, aligned, envs, analysis.column_proto, blocks)
    if analysis.tree_note.tree_driven:
        warnings.warn(analysis.tree_note.message(), TreeShapeWarning, stacklevel=2)
    return analysis


def reconstruct_by_columns(
    forms: Mapping[str, Sequence[str]],
    tree: Tree,
    costs: ChangeCosts | None = None,
    *,
    plain: bool = False,
    version: int | None = None,
    boundaries: bool = False,
) -> list[str]:
    """The same criteria applied to each column of one group alone (no pooling).

    ``plain=True`` returns the plain form (:func:`plain_form`), as in
    :func:`reconstruct_by_correspondences`; so do ``version`` and
    ``boundaries``. A group with forms but none in a language of the tree
    raises ``ValueError``, and so (:class:`EmptyProtoFormError`) does a group
    whose every column the presence rule sends to the gap.
    """
    costs = versioned(costs, version)
    _check_boundaries(costs, boundaries)
    languages = tree_languages(tree)
    present = {k: list(v) for k, v in forms.items() if v}
    morphemes = None
    if boundaries:
        split = {k: split_boundaries(v) for k, v in present.items()}
        present = {k: f for k, (f, _) in split.items() if f}
        morphemes = {k: m for k, (_, m) in split.items()}
    if present:
        _check_forms(present, languages)
    al = align_forms(present, costs, tree)
    env = column_environments(al, costs)
    blocks = block_columns(al, morphemes) if costs.presence == "counted-blocks" and al else set()
    out = []
    for i, e in enumerate(env):
        leaves = {lang: (_unmarked(al[lang][i]) if lang in al else None) for lang in languages}
        p = _column_choice(tree, leaves, costs_for(e, costs), i in blocks)
        if p != GAP:
            out.append(STRESS + p if e.startswith("VS") and costs.is_vowel(p) else p)
    if present and not plain_form(out):
        raise EmptyProtoFormError(_empty_message(costs))
    return plain_form(out) if plain else out
