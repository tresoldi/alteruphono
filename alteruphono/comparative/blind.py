"""Helpers for a caller with neither an expert tree nor expert units.

:func:`reconstruct_by_correspondences` takes a tree and reads units written
with ``·``. The F2 Romance bench declares both from expert knowledge; a
blinded caller has neither. These helpers produce them from the forms alone:

* :func:`infer_tree`: a rooted tree from mean pairwise distances (UPGMA), or
  the star tree;
* :func:`infer_units`: per language, the adjacent segment pairs that answer to
  one segment in the other languages; :func:`apply_units` writes them into the
  forms;
* :func:`select_forms`: one form per language where a group gives several.

Both are conveniences with rules stated in advance
(docs/v2/bench/reconstruction-trees-units-design.md); neither is a model of the
family's history. Nothing here runs unless called.
"""

from __future__ import annotations

from typing import TYPE_CHECKING

from alteruphono.comparative.correspondence import (
    GAP,
    JOIN,
    STRESS,
    ChangeCosts,
    Tree,
    align_forms,
    plain,
    plain_form,
)
from alteruphono.features import get_system

if TYPE_CHECKING:
    from collections.abc import Mapping, Sequence

TREE_METHODS = ("upgma", "star")
DISTANCES = ("ned", "feature")

# -- trees -------------------------------------------------------------------


def _edit_distance(a: Sequence[str], b: Sequence[str], sub) -> float:
    """Weighted Levenshtein distance: insertion and deletion 1, substitution ``sub``."""
    prev = [float(j) for j in range(len(b) + 1)]
    for i in range(1, len(a) + 1):
        cur = [float(i)] + [0.0] * len(b)
        for j in range(1, len(b) + 1):
            cur[j] = min(
                prev[j] + 1.0,
                cur[j - 1] + 1.0,
                prev[j - 1] + (0.0 if a[i - 1] == b[j - 1] else sub(a[i - 1], b[j - 1])),
            )
        prev = cur
    return prev[-1]


def _feature_sub(system_name: str | None):
    sys = get_system(system_name)
    cache: dict[tuple[str, str], float] = {}

    def is_vowel(f) -> bool:
        return "vowel" in f and "non-syllabic" not in f

    def sub(x: str, y: str) -> float:
        key = (x, y) if x <= y else (y, x)
        if key not in cache:
            fx, fy = sys.grapheme_to_features(x), sys.grapheme_to_features(y)
            if not fx or not fy or is_vowel(fx) != is_vowel(fy):
                cache[key] = 1.0
            else:
                d = round(sys.sound_distance(frozenset(fx), frozenset(fy)), 9)
                cache[key] = min(1.0, max(0.0, d))
        return cache[key]

    return sub


def form_distance(
    a: Sequence[str], b: Sequence[str], distance: str = "ned", system_name: str | None = None
) -> float:
    """Normalised distance of two forms, read as :func:`plain_form` gives them.

    ``"ned"``: Levenshtein distance (every edit costs 1) over the longer
    length. ``"feature"``: the same with a substitution costing the feature
    distance of the two segments (``sound_distance`` of the feature system, in
    [0, 1]; a vowel against a consonant, or a segment without features, costs
    1). Two empty forms are at distance 0.
    """
    if distance not in DISTANCES:
        raise ValueError(f"distance must be one of {DISTANCES}, not {distance!r}")
    pa, pb = plain_form(a), plain_form(b)
    n = max(len(pa), len(pb))
    if n == 0:
        return 0.0
    sub = (lambda x, y: 1.0) if distance == "ned" else _feature_sub(system_name)
    return round(_edit_distance(pa, pb, sub) / n, 9)


def language_distances(
    form_groups: Mapping[str, Mapping[str, Sequence[str]]],
    distance: str = "ned",
    system_name: str | None = None,
    min_shared: int = 1,
) -> dict[tuple[str, str], tuple[float, int]]:
    """Mean form distance of each pair of languages over the groups they share.

    Keys are sorted language pairs; values are (mean distance, number of shared
    groups). A pair sharing fewer than ``min_shared`` groups is left out (it has
    no distance).
    """
    sums: dict[tuple[str, str], list[float]] = {}
    for gid in sorted(form_groups):
        forms = {lang: f for lang, f in form_groups[gid].items() if f and plain_form(f)}
        langs = sorted(forms)
        for i, x in enumerate(langs):
            for y in langs[i + 1 :]:
                d = form_distance(forms[x], forms[y], distance, system_name)
                acc = sums.setdefault((x, y), [0.0, 0])
                acc[0] += d
                acc[1] += 1
    return {
        k: (round(s / n, 9), n) for k, (s, n) in sorted(sums.items()) if n >= max(1, min_shared)
    }


def infer_tree(
    form_groups: Mapping[str, Mapping[str, Sequence[str]]],
    method: str = "upgma",
    distance: str = "ned",
    *,
    system_name: str | None = None,
    min_shared: int = 1,
    languages: Sequence[str] | None = None,
) -> Tree:
    """A rooted tree for :func:`reconstruct_by_correspondences`, from the forms.

    This is a convenience, not phylogenetic inference: it clusters languages by
    how alike their forms are, which mixes shared history with shared
    retentions, contact and chance, and it gives no measure of support. Use it
    when no tree is known, and say so.

    ``method``: ``"upgma"`` (average linkage on the distances below; binary
    where the distances allow) or ``"star"`` (every language a child of the
    root, ``tuple(languages)``; probatio found it better than UPGMA on its five
    families, so it can be asked for by name).

    ``distance``: for two languages, the mean over the groups where both have a
    non-empty form of :func:`form_distance`, ``"ned"`` (normalised Levenshtein)
    or ``"feature"`` (substitutions weighted by merkmal's feature distance,
    through ``system_name``). Forms are tokenised by :func:`plain_form`: stress
    marks removed, units split at ``·``, gaps dropped.

    * Missing pairs: two languages sharing fewer than ``min_shared`` groups
      (default 1) have no distance. The distance of two clusters is the mean of
      the defined distances between their languages; clusters with none are
      never joined. When no joinable pair remains, the remaining clusters are
      children of the root (a multifurcation).
    * Singleton languages: a language that shares no group with another has no
      distance and ends as a child of the root. A language without a non-empty
      form is not in the tree.
    * Ties: distances are rounded to 9 decimals; among equal distances the pair
      whose clusters come first in the language order is joined (a cluster
      ranks by its first language). The language order is ``languages`` if
      given (it must cover every language with a form), else sorted; children
      of a node are in that order.

    The result is a tuple of nested tuples and language names; with one
    language, a 1-tuple.
    """
    if method not in TREE_METHODS:
        raise ValueError(f"method must be one of {TREE_METHODS}, not {method!r}")
    if distance not in DISTANCES:
        raise ValueError(f"distance must be one of {DISTANCES}, not {distance!r}")
    present = sorted(
        {lang for g in form_groups.values() for lang, f in g.items() if f and plain_form(f)}
    )
    if languages is not None:
        missing = [lang for lang in present if lang not in languages]
        if missing:
            raise ValueError(f"languages does not list {missing}")
        order = [lang for lang in languages if lang in present]
    else:
        order = present
    if not order:
        raise ValueError("no language has a non-empty form")
    rank = {lang: i for i, lang in enumerate(order)}
    if method == "star" or len(order) == 1:
        return tuple(order)
    dist = language_distances(form_groups, distance, system_name, min_shared)

    # a cluster: (first rank, node, member languages)
    clusters: list[tuple[int, Tree, list[str]]] = [(rank[x], x, [x]) for x in order]

    def between(a: list[str], b: list[str]) -> float | None:
        keys = [(x, y) if x < y else (y, x) for x in a for y in b]
        ds = [dist[k][0] for k in keys if k in dist]
        return round(sum(ds) / len(ds), 9) if ds else None

    while len(clusters) > 1:
        best = None
        for i, a in enumerate(clusters):
            for b in clusters[i + 1 :]:
                d = between(a[2], b[2])
                if d is None:
                    continue
                key = (d, a[0], b[0])
                if best is None or key < best[0]:
                    best = (key, a, b)
        if best is None:
            break
        _, a, b = best
        clusters.remove(a)
        clusters.remove(b)
        first, second = sorted((a, b), key=lambda c: c[0])
        clusters.append((first[0], (first[1], second[1]), first[2] + second[2]))
        clusters.sort(key=lambda c: c[0])
    if len(clusters) == 1:
        node = clusters[0][1]
        return node if isinstance(node, tuple) else (node,)
    return tuple(c[1] for c in clusters)


# -- units -------------------------------------------------------------------

UNIT_MIN_COUNT = 3
UNIT_MIN_SHARE = 2 / 3


def unit_candidates(
    form_groups: Mapping[str, Mapping[str, Sequence[str]]],
    costs: ChangeCosts | None = None,
    tree: Tree | None = None,
) -> dict[str, dict[tuple[str, str], tuple[int, int]]]:
    """Per language, every adjacent pair with (groups it occurs in, single ones).

    A pair is an adjacent pair of items of one form, read without stress marks
    (an item that is already a unit, with ``·``, is not paired); it is counted
    once per group, by its first occurrence. The group's forms are aligned along
    ``tree`` (the star of the sorted languages if None), with no units. The
    occurrence is *single* when, over the two columns the pair occupies, at
    least one other language has material, and at least as many of those have
    exactly one segment there as have two. Other languages with nothing in
    either column are not counted.
    """
    costs = costs or ChangeCosts()
    out: dict[str, dict[tuple[str, str], list[int]]] = {}
    for gid in sorted(form_groups):
        forms = {lang: list(f) for lang, f in form_groups[gid].items() if f}
        if not forms:
            continue
        al = align_forms(forms, costs, tree)
        for lang in sorted(al):
            row = al[lang]
            cols = [i for i, s in enumerate(row) if s != GAP]  # one per item, in order
            seen: set[tuple[str, str]] = set()
            for a, b in zip(cols, cols[1:], strict=False):
                x, y = plain(row[a]), plain(row[b])
                if not x or not y or JOIN in x or JOIN in y or (x, y) in seen:
                    continue
                seen.add((x, y))
                one = two = 0
                for other, orow in al.items():
                    if other == lang:
                        continue
                    n = (orow[a] != GAP) + (orow[b] != GAP)
                    one += n == 1
                    two += n == 2
                acc = out.setdefault(lang, {}).setdefault((x, y), [0, 0])
                acc[0] += 1
                acc[1] += int(one + two > 0 and one >= two)
    return {
        lang: {pair: (n, s) for pair, (n, s) in sorted(pairs.items())}
        for lang, pairs in sorted(out.items())
    }


def infer_units(
    form_groups: Mapping[str, Mapping[str, Sequence[str]]],
    min_count: int = UNIT_MIN_COUNT,
    min_share: float = UNIT_MIN_SHARE,
    *,
    costs: ChangeCosts | None = None,
    tree: Tree | None = None,
) -> dict[str, set[tuple[str, str]]]:
    """Per language, the adjacent pairs to read as one unit, from the data alone.

    A pair (see :func:`unit_candidates`) becomes a unit of a language when (a)
    it occurs in at least ``min_count`` groups and (b) at least ``min_share``
    of those occurrences are single: aligned against the other languages, it
    lines up as one column's worth of material against a single segment.

    The defaults were fixed in advance, from first principles, not fitted
    (docs/v2/bench/reconstruction-trees-units-design.md §3):

    * a unit re-tokenises every occurrence of the pair, so it needs more
      support than a correspondence, whose recurrence threshold in the
      reconstruction is ``min_support`` = 2: two single occurrences, and
      recurrence beyond them;
    * ``min_count`` = 3 is the smallest count that allows both;
    * ``min_share`` = 2/3 is then the smallest share that requires two single
      occurrences at three (one exception in three); above three it stays a
      two-to-one majority, so one occurrence does not swing the decision for
      the others.

    The result maps a language to a set of pairs (languages without a unit are
    left out); :func:`apply_units` writes them into forms, and
    ``reconstruct_by_correspondences(..., units=...)`` takes it directly.
    Unlike the F2 bench's declared units, inference looks neither at stress
    nor at the segment before the pair.
    """
    if min_count < 1:
        raise ValueError("min_count must be at least 1")
    if not 0.0 < min_share <= 1.0:
        raise ValueError("min_share must be in (0, 1]")
    cands = unit_candidates(form_groups, costs, tree)
    out = {}
    for lang, pairs in cands.items():
        units = {p for p, (n, s) in pairs.items() if n >= min_count and s >= min_share * n - 1e-9}
        if units:
            out[lang] = units
    return out


def apply_units(
    form_groups: Mapping[str, Mapping[str, Sequence[str]]],
    units: Mapping[str, set[tuple[str, str]] | Sequence[tuple[str, str]]],
) -> dict[str, dict[str, list[str]]]:
    """The forms with each language's unit pairs joined with ``·``.

    Left to right, each item joins at most one unit; pairs are matched without
    stress marks, and a unit carries ``ˈ`` in front if either part had it
    (``ˈj·e``). Items already units are left alone. Forms of languages without
    units are copied unchanged.
    """
    out: dict[str, dict[str, list[str]]] = {}
    for gid, forms in form_groups.items():
        out[gid] = {}
        for lang, form in forms.items():
            if form is None:
                out[gid][lang] = form
                continue
            pairs = {tuple(p) for p in units.get(lang, ())}
            items = list(form)
            res, i = [], 0
            while i < len(items):
                s = items[i]
                if pairs and i + 1 < len(items):
                    t = items[i + 1]
                    if JOIN not in s and JOIN not in t and (plain(s), plain(t)) in pairs:
                        mark = STRESS if (STRESS in s or STRESS in t) else ""
                        res.append(mark + JOIN.join((plain(s), plain(t))))
                        i += 2
                        continue
                res.append(s)
                i += 1
            out[gid][lang] = res
    return out


# -- several forms per language ----------------------------------------------

SELECT_METHODS = ("medoid", "first")


def select_forms(
    form_groups: Mapping[str, Mapping[str, Sequence[Sequence[str]]]],
    method: str = "medoid",
) -> tuple[dict[str, dict[str, list[str]]], dict[str, dict[str, int]]]:
    """One form per language, for groups that give a language several forms.

    ``form_groups`` maps a group to a language to a list of forms (each a list
    of segments). Returns the groups with one form per language, in the format
    :func:`~alteruphono.comparative.correspondence.reconstruct_by_correspondences`
    takes, and the choices made: group
    to language to the index of the form kept, for the languages that had
    more than one. The reconstruction takes one form per language because its
    unit is the correspondence, one value per language at a column; choosing
    keeps one vote per language and leaves every later step unchanged.

    ``"medoid"`` keeps the form with the least mean normalised edit distance
    (:func:`form_distance`, plain forms) to every form of the other languages
    in the group; a tie, or a group where no other language has a form, keeps
    the first form given. ``"first"`` keeps the first. A language with one
    form (or none) is copied unchanged.
    """
    if method not in SELECT_METHODS:
        raise ValueError(f"method must be one of {SELECT_METHODS}, not {method!r}")
    out: dict[str, dict[str, list[str]]] = {}
    chosen: dict[str, dict[str, int]] = {}
    for gid, forms in form_groups.items():
        out[gid] = {}
        for lang, variants in forms.items():
            variants = [list(f) for f in (variants or [])]
            if not variants:
                continue
            k = 0
            if len(variants) > 1 and method == "medoid":
                others = [list(f) for lg, vs in forms.items() if lg != lang for f in (vs or [])]
                if others:
                    means = [
                        round(sum(form_distance(v, o) for o in others) / len(others), 9)
                        for v in variants
                    ]
                    k = min(range(len(variants)), key=lambda i: (means[i], i))
            if len(variants) > 1:
                chosen.setdefault(gid, {})[lang] = k
            out[gid][lang] = variants[k]
    return out, chosen
