"""Method version 4 and the two alternatives beside it (docs/v2/bench/v4-results.md).

A set group's decision on presence reaches its members through
``ChangeCosts.members``: ``"group"`` (versions 1 to 3, every member takes the
group's proto-segment), ``"gap-free"`` (R1, version 4 with presence counted:
a member with a segment in every language it attests is never sent to the
gap by its group), ``"own-presence"`` (R2: a member attached by the missing
relation decides presence from its own attestations) and ``"at-formation"``
(R3: such a member joins a head only if the two agree on presence).
"""

from __future__ import annotations

import random
import warnings

import pytest

from alteruphono.comparative import (
    ChangeCosts,
    TreeShapeWarning,
    reconstruct_by_columns,
    reconstruct_by_correspondences,
)
from alteruphono.comparative.correspondence import (
    GAP,
    MEMBERS,
    METHOD_MEMBERS,
    METHOD_VERSIONS,
    EmptyProtoFormError,
    versioned,
)

PRESENCE = ("weighted", "counted", "counted-blocks", "counted-languages", "counted-gap")
EVA = {"R": ["h", "e", "v", "a"], "S": ["ʔ", "e", "v", "a"]}  # probatio's reflexes
STAR = ("A", "B", "C", "D", "R", "S")
TIE = (("A", "B", "C"), ("R", "S"))


def _groups(others: tuple[str, ...]) -> dict:
    long = {lang: ["t", "u"] for lang in others}
    long |= {"R": ["t", "u", "h", "e", "v", "a"], "S": ["t", "u", "ʔ", "e", "v", "a"]}
    return {"long": long, "eva": dict(EVA)}


STAR_GROUPS = _groups(("A", "B", "C", "D"))
TIE_GROUPS = _groups(("A", "B", "C"))
# a missing member whose own languages mostly lack the material its head keeps:
# the head's x is a tie on the star (3 of 6, kept), the short set's 1 of 4
CONVERSE = {
    "long": {"A": ["t", "a", "x"], "B": ["t", "a", "x"], "C": ["t", "a", "x"],
             "D": ["t", "a"], "R": ["t", "a"], "S": ["t", "a"]},
    "short": {"A": ["t", "a", "x"], "D": ["t", "a"], "R": ["t", "a"], "S": ["t", "a"]},
}


def _run(groups, tree, costs=None, **kw):
    with warnings.catch_warnings():
        warnings.simplefilter("ignore", TreeShapeWarning)
        return reconstruct_by_correspondences(groups, tree, costs, **kw)


def _subsequence(short, long) -> bool:
    it = iter(long)
    return all(x in it for x in short)


class TestVersions:
    def test_version_4(self):
        assert METHOD_VERSIONS[4] == "counted"
        assert METHOD_MEMBERS == {1: "group", 2: "group", 3: "group", 4: "gap-free", 5: "gap-free"}
        v4 = versioned(None, 4)
        assert (v4.presence, v4.members) == ("counted", "gap-free")
        assert versioned(v4, 2) == ChangeCosts(presence="counted")
        assert versioned(ChangeCosts(members="own-presence"), 3).members == "group"
        assert versioned(v4, None) is v4

    def test_members(self):
        assert MEMBERS == ("group", "gap-free", "own-presence", "at-formation")
        with pytest.raises(ValueError, match="members"):
            ChangeCosts(members="sometimes")

    def test_default_and_v4_compat(self):
        assert ChangeCosts() == versioned(None, 5)
        assert ChangeCosts(members="gap-free") == versioned(None, 4)
        assert ChangeCosts(system_name="ipa").members == "gap-free"
        # a presence rule given by name means what it meant before version 4
        for presence in PRESENCE:
            assert ChangeCosts(presence=presence).members == "group"
        assert ChangeCosts(presence="counted") == versioned(None, 2)
        assert ChangeCosts(members="own-presence").presence == "counted"

    def test_default_output(self):
        assert _run(STAR_GROUPS, STAR).proto_forms == _run(
            STAR_GROUPS, STAR, version=5).proto_forms
        assert _run(STAR_GROUPS, STAR, version=4).proto_forms["eva"] == ["ʔ", "e", "v", "a"]
        with pytest.raises(EmptyProtoFormError):
            _run(STAR_GROUPS, STAR, ChangeCosts(presence="counted"))


class TestTheCase:
    """probatio's h e v a / ʔ e v a, in the minimal family of test_empty_forms."""

    @pytest.mark.parametrize("tree,groups", [(STAR, STAR_GROUPS), (TIE, TIE_GROUPS)])
    def test_version_4_keeps_the_gap_free_columns(self, tree, groups):
        an = _run(groups, tree, version=4)
        assert an.proto_forms["eva"] == ["ʔ", "e", "v", "a"]
        assert not an.errors

    def test_version_2_unchanged(self):
        with pytest.raises(EmptyProtoFormError):
            _run(STAR_GROUPS, STAR, version=2)
        assert _run(TIE_GROUPS, TIE, version=2).proto_forms["eva"] == ["ʔ", "e", "v", "a"]

    @pytest.mark.parametrize("presence", PRESENCE)
    @pytest.mark.parametrize("members", MEMBERS[1:])
    @pytest.mark.parametrize("tree,groups", [(STAR, STAR_GROUPS), (TIE, TIE_GROUPS)])
    def test_every_rule_keeps_it(self, presence, members, tree, groups):
        an = _run(groups, tree, ChangeCosts(presence=presence, members=members))
        assert an.proto_forms["eva"] == ["ʔ", "e", "v", "a"]

    def test_the_group_is_untouched(self):
        before = _run(STAR_GROUPS, STAR, version=2, on_error="record")
        after = _run(STAR_GROUPS, STAR, version=4)
        assert [(g.head, g.members, g.proto) for g in before.groups] == [
            (g.head, g.members, g.proto) for g in after.groups]
        assert after.proto_forms["long"] == ["t", "u"]
        for i in range(4):
            values = after.column_values("eva", i)
            g = after.groups[after.group_of[values]]
            assert g.proto == GAP and g.own[values] != GAP
            assert after.column_proto("eva", i) == g.own[values]

    def test_columns_alone_are_unchanged(self):
        for groups in (STAR_GROUPS, CONVERSE):
            for g in groups.values():
                for v in (2, 4):
                    assert reconstruct_by_columns(g, STAR, version=v) == reconstruct_by_columns(
                        g, STAR, version=2)


class TestAlternatives:
    def test_converse_case(self):
        """R2 and R3 drop what the short set's own languages lack; R1 does not."""
        out = {m: _run(CONVERSE, STAR, ChangeCosts(members=m)).proto_forms["short"]
               for m in MEMBERS}
        assert out == {"group": ["t", "a", "x"], "gap-free": ["t", "a", "x"],
                       "own-presence": ["t", "a"], "at-formation": ["t", "a"]}

    def test_r2_keeps_the_group(self):
        an = _run(CONVERSE, STAR, ChangeCosts(members="own-presence"))
        before = _run(CONVERSE, STAR, version=4)
        assert [(g.head, g.members, g.proto) for g in an.groups] == [
            (g.head, g.members, g.proto) for g in before.groups]

    def test_r3_changes_the_group(self):
        an = _run(CONVERSE, STAR, ChangeCosts(members="at-formation"))
        values = an.column_values("short", 2)
        g = an.groups[an.group_of[values]]
        assert g.head == values and not g.members and g.proto == GAP


def _random_family(seed: int) -> tuple[dict, tuple]:
    """Small random families with sparse sets, and three sets of the reported
    shape: material that two languages share, which a fuller set has in those
    two only."""
    rng = random.Random(seed)
    langs = [f"L{i}" for i in range(7)]
    tree = ((("L0", "L1"), "L2"), (("L3", "L4"), ("L5", "L6")))
    groups = {}
    for c in range(30):
        base = [rng.choice("ptkmnsl") if i % 2 == 0 else rng.choice("aeiou")
                for i in range(rng.choice((2, 4, 4, 6)))]
        full = rng.random() < 0.3
        g = {}
        for lang in langs:
            if not full and rng.random() < 0.7:
                continue
            f = [s for s in base if rng.random() > 0.15]
            if rng.random() < 0.2:
                f += ["n", "a"]
            if f:
                g[lang] = f
        if len(g) >= 2:
            groups[f"c{c:02d}"] = g
    for c in range(3):
        two = rng.sample(langs, 2)
        tail = [rng.choice("ptkmnsl"), rng.choice("aeiou"), rng.choice("ptkmnsl"),
                rng.choice("aeiou")]
        other = [rng.choice("hʔfv")] + tail[1:]
        groups[f"long{c}"] = {lang: ["t", "u"] for lang in langs} | {
            two[0]: ["t", "u", *tail], two[1]: ["t", "u", *other]}
        groups[f"short{c}"] = {two[0]: list(tail), two[1]: list(other)}
    return groups, tree


class TestOnlyAdditions:
    """G1: R1 only adds segments, only where a gap-free column was dropped."""

    @pytest.mark.parametrize("seed", range(6))
    @pytest.mark.parametrize("presence", PRESENCE)
    def test_supersequence(self, seed, presence):
        groups, tree = _random_family(seed)
        before = _run(groups, tree, ChangeCosts(presence=presence), on_error="record")
        after = _run(groups, tree, ChangeCosts(presence=presence, members="gap-free"),
                     on_error="record")
        for gid in before.aligned:
            dropped = False
            for i in range(len(before.environments[gid])):
                values = before.column_values(gid, i)
                if before.column_proto(gid, i) == GAP and all(
                        v != GAP for v in values if v is not None):
                    dropped = True
            old = before.proto_forms.get(gid, [])
            new = after.proto_forms.get(gid)
            if dropped and presence != "weighted":
                assert new is not None and len(new) > len(old)
            if new is None:
                assert not dropped and gid in after.errors
                continue
            assert _subsequence(old, new)
            if not dropped:
                assert new == old
