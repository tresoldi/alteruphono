"""Method version 2 (presence counted), the empty-group fix and select_forms.

docs/v2/bench/long-forms-prereg.md states the rules these tests execute.
"""

from __future__ import annotations

import importlib.util
import itertools
import random
import warnings
from pathlib import Path

import pytest

from alteruphono.comparative import (
    ChangeCosts,
    TreeShapeWarning,
    reconstruct_by_columns,
    reconstruct_by_correspondences,
    select_forms,
)
from alteruphono.comparative.correspondence import (
    GAP,
    METHOD_VERSIONS,
    lone_threshold,
    presence_changes,
    versioned,
)

COSTS = ChangeCosts(system_name="ipa")
V1 = ChangeCosts(system_name="ipa", presence="weighted")
V2 = ChangeCosts(system_name="ipa", presence="counted")
VA = ChangeCosts(system_name="ipa", presence="counted-gap")
STAR6 = ("A", "B", "C", "D", "E", "F")


def _star(m: int, n: int) -> dict[str, list[str]]:
    """n languages, the first m with a final vowel o."""
    return {lang: ["t", "a"] + (["o"] if i < m else []) for i, lang in enumerate(STAR6[:n])}


def _quiet(f, *a, **k):
    with warnings.catch_warnings():
        warnings.simplefilter("ignore", TreeShapeWarning)
        return f(*a, **k)


class TestVersions:
    def test_default_is_version_4(self):
        # the default became version 4 (docs/v2/bench/v4-results.md); a presence
        # given by name keeps its own members, so "counted" alone is version 2
        assert ChangeCosts().presence == "counted"
        assert ChangeCosts().members == "gap-free"
        assert ChangeCosts(presence="counted").members == "group"
        assert METHOD_VERSIONS == {
            1: "weighted",
            2: "counted",
            3: "counted-blocks",
            4: "counted",
            5: "counted",
        }

    def test_versioned(self):
        assert versioned(COSTS, None) is COSTS
        assert versioned(COSTS, 2).presence == "counted"
        assert versioned(V2, 1).presence == "weighted"
        assert versioned(None, 2) == ChangeCosts(presence="counted")
        with pytest.raises(ValueError, match="version"):
            versioned(COSTS, 6)
        with pytest.raises(ValueError, match="presence"):
            ChangeCosts(presence="sometimes")

    def test_version_keyword_overrides_costs(self):
        forms = _star(2, 6)
        assert reconstruct_by_columns(forms, STAR6, V2, version=1) == ["t", "a", "o"]
        assert reconstruct_by_columns(forms, STAR6, V1, version=2) == ["t", "a"]
        assert reconstruct_by_columns(forms, STAR6, V2) == ["t", "a"]

    def test_cost_unchanged(self):
        for a, b in [("p", "b"), ("", "a"), ("a", ""), ("k", "tʃ")]:
            assert V1.cost(a, b) == V2.cost(a, b) == VA.cost(a, b)


class TestPresenceCounts:
    def test_star(self):
        leaves = {"A": "a", "B": GAP, "C": GAP, "D": None}
        assert presence_changes(("A", "B", "C", "D"), leaves) == (2, 1)

    def test_tree(self):
        tree = (("A", "B"), "C", "D")
        # material in the clade (A, B): two losses (C, D) against one gain
        assert presence_changes(tree, {"A": "s", "B": "s", "C": GAP, "D": GAP}) == (2, 1)
        # in C alone: losses in (A, B) and D against one gain
        assert presence_changes(tree, {"A": GAP, "B": GAP, "C": "s", "D": GAP}) == (2, 1)
        # D without evidence: one loss against one gain
        assert presence_changes(tree, {"A": GAP, "B": GAP, "C": "s", "D": None}) == (1, 1)

    def test_no_evidence(self):
        assert presence_changes(("A", "B"), {"A": None}) == (0, 0)

    @pytest.mark.parametrize("m,n", [(m, n) for n in range(2, 7) for m in range(1, n)])
    def test_star_rule(self, m, n):
        """Version 2: kept iff 2m >= n; the alternative: iff 2m exceeds n."""
        forms = _star(m, n)
        tree = STAR6[:n]
        v2 = reconstruct_by_columns(forms, tree, V2)
        va = reconstruct_by_columns(forms, tree, VA)
        assert (v2 == ["t", "a", "o"]) == (2 * m >= n)
        assert (va == ["t", "a", "o"]) == (n < 2 * m)

    @pytest.mark.parametrize("m,n", [(1, 6), (2, 6), (2, 5), (1, 3), (1, 2), (3, 6)])
    def test_version_1_unchanged(self, m, n):
        """Version 1 keeps the weighted rule: a vowel kept iff g x 0.8 < m x 2.0."""
        forms = _star(m, n)
        kept = reconstruct_by_columns(forms, STAR6[:n], V1) == ["t", "a", "o"]
        assert kept == ((n - m) * 0.8 < m * 2.0)

    @pytest.mark.parametrize(
        "tree,kept",
        [
            (("A", "B", "C", "D"), False),  # s = 3
            ((("A", "B"), ("C", "D")), False),  # s = 2: kept by version 1
            (("A", ("B", "C", "D")), True),  # s = 1: a tie keeps it
            (("A", "B", "C"), False),  # a star of 3: kept by version 1
            (((("B", "C"), "D"), "A"), True),  # the outgroup: s = 1
        ],
    )
    def test_lone_vowel(self, tree, kept):
        n = len(tree)
        langs = "ABCD"[: 4 if n != 3 else 3]
        forms = {x: ["p", "a", "t"] + (["a"] if x == "A" else []) for x in langs}
        out = reconstruct_by_columns(forms, tree, V2)
        assert out == (["p", "a", "t", "a"] if kept else ["p", "a", "t"])
        assert reconstruct_by_columns(forms, tree, VA) == ["p", "a", "t"]

    def test_lone_threshold(self):
        assert lone_threshold(V1) == 2
        assert lone_threshold(V2) == 1
        assert lone_threshold(VA) == 0
        assert lone_threshold(V2, V2.consonant_insertion) == 1

    def test_segment_choice_unchanged(self):
        """Where version 2 keeps a column, the segment is version 1's choice."""
        rng = random.Random(20261224)
        segs = ["p", "b", "t", "d", "a", "e", "o", GAP]
        tree = (("A", "B"), "C", ("D", "E"))
        for _ in range(300):
            forms = {lang: ["k", rng.choice(segs), "a"] for lang in "ABCDE"}
            forms = {k: [s for s in v if s] for k, v in forms.items()}
            one = reconstruct_by_columns(forms, tree, V1)
            two = reconstruct_by_columns(forms, tree, V2)
            if len(one) == len(two):
                assert one == two

    def test_tree_note_version_2(self):
        tree = (("A", "B"), "C", "D")
        groups = {
            "g1": {"A": list("pata"), "B": list("pata"), "C": list("pata"), "D": list("patamuli")},
            "g2": {"A": list("kelu"), "B": list("kelu"), "C": list("kelus"), "D": None},
        }
        with warnings.catch_warnings(record=True) as caught:
            warnings.simplefilter("always", TreeShapeWarning)
            an = reconstruct_by_correspondences(groups, tree, V2)
        assert an.tree_note.threshold == 1
        assert an.tree_note.presence == "counted"
        # g2: C's lone s has one sister clade with evidence, (A, B): kept (tie);
        # the star of A, B, C has two others present: dropped
        assert an.proto_forms["g2"] == list("kelus")
        assert an.tree_note.tree_driven == 1
        assert "presence counted" in str(caught[0].message)
        assert an.proto_forms["g1"] == list("pata")


class TestBenchCase:
    def test_declared_outputs(self):
        path = Path(__file__).resolve().parents[1] / "scripts/bench/reconstruction"
        spec = importlib.util.spec_from_file_location("minority_material",
                                                      path / "minority_material.py")
        mod = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)
        rows = mod.run()
        assert len(rows) == 25
        assert all(r["output"] == r["expected"] for r in rows), [
            r for r in rows if r["output"] != r["expected"]
        ]


class TestEmptyGroup:
    GROUPS = {
        "g1": {"A": ["p", "a"], "B": ["p", "a"]},
        "g2": {"A": ["t", "a"], "B": ["t", "a"]},
        "zz": {"zz": ["p"]},
    }

    @pytest.mark.parametrize("version", [1, 2])
    def test_raise(self, version):
        with pytest.raises(ValueError, match="no language of the tree") as e:
            reconstruct_by_correspondences(self.GROUPS, ("A", "B"), COSTS, version=version)
        assert "'zz'" in "".join(e.value.__notes__)

    @pytest.mark.parametrize("version", [1, 2])
    def test_record(self, version):
        an = reconstruct_by_correspondences(
            self.GROUPS, ("A", "B"), COSTS, on_error="record", version=version
        )
        assert set(an.proto_forms) == {"g1", "g2"}
        assert an.errors["zz"].startswith("ValueError: no language of the tree")
        assert "zz" not in an.aligned
        good = {k: v for k, v in self.GROUPS.items() if k != "zz"}
        ref = reconstruct_by_correspondences(good, ("A", "B"), COSTS, version=version)
        assert an.proto_forms == ref.proto_forms
        assert [g.tuples() for g in an.groups] == [g.tuples() for g in ref.groups]

    def test_columns(self):
        with pytest.raises(ValueError, match="no language of the tree"):
            reconstruct_by_columns({"zz": ["p"]}, ("A", "B"))
        assert reconstruct_by_columns({}, ("A", "B")) == []

    def test_empty_group_still_skipped(self):
        an = reconstruct_by_correspondences(
            {"g1": {"A": ["p", "a"], "B": ["p", "a"]}, "e": {"A": [], "B": None}}, ("A", "B")
        )
        assert set(an.proto_forms) == {"g1"}
        assert an.errors == {}

    def test_one_language_outside_is_fine(self):
        an = reconstruct_by_correspondences(
            {"g1": {"A": ["p", "a"], "B": ["p", "a"], "zz": ["p", "o"]}}, ("A", "B")
        )
        assert an.proto_forms["g1"] == ["p", "a"]


class TestSelectForms:
    def test_medoid(self):
        groups = {"g": {"A": [list("sula"), list("sulakite")], "B": [list("sula")],
                        "C": [list("sula")]}}
        out, chosen = select_forms(groups)
        assert out == {"g": {"A": list("sula"), "B": list("sula"), "C": list("sula")}}
        assert chosen == {"g": {"A": 0}}
        groups["g"]["A"] = groups["g"]["A"][::-1]
        out, chosen = select_forms(groups)
        assert out["g"]["A"] == list("sula") and chosen == {"g": {"A": 1}}

    def test_first_and_ties(self):
        groups = {"g": {"A": [list("pa"), list("ta")], "B": [list("ka")]}}
        assert select_forms(groups)[1] == {"g": {"A": 0}}  # a tie keeps the first
        assert select_forms(groups, "first")[0]["g"]["A"] == list("pa")
        alone = {"g": {"A": [list("ta"), list("pa")]}}
        assert select_forms(alone) == ({"g": {"A": list("ta")}}, {"g": {"A": 0}})
        with pytest.raises(ValueError, match="method"):
            select_forms(groups, "random")

    def test_other_languages_with_several_forms(self):
        groups = {"g": {"A": [list("pa"), list("pata")], "B": [list("pata"), list("pati")]}}
        out, chosen = select_forms(groups)
        assert out["g"] == {"A": list("pata"), "B": list("pata")}
        assert chosen == {"g": {"A": 1, "B": 0}}

    def test_nested_forms_are_refused(self):
        groups = {"g": {"A": [list("pa"), list("ta")], "B": [list("pa")]}}
        with pytest.raises(TypeError, match="select_forms"):
            reconstruct_by_correspondences(groups, ("A", "B"))
        an = reconstruct_by_correspondences(groups, ("A", "B"), on_error="record")
        assert an.errors["g"].startswith("TypeError")
        with pytest.raises(TypeError, match="select_forms"):
            reconstruct_by_columns(groups["g"], ("A", "B"))
        chosen, _ = select_forms(groups)
        assert reconstruct_by_correspondences(chosen, ("A", "B")).proto_forms["g"] == ["p", "a"]


def test_version_2_pooled_equals_columns_on_single_groups():
    """With one group, pooling has nothing to pool: both methods agree."""
    tree = (("A", "B"), "C", ("D", "E"))
    rng = random.Random(7)
    for _ in range(40):
        forms = {lang: [s for s in rng.choice([list("tara"), list("tarao"), list("ara")])]
                 for lang in "ABCDE"}
        an = _quiet(reconstruct_by_correspondences, {"g": forms}, tree, V2)
        assert an.proto_forms["g"] == reconstruct_by_columns(forms, tree, V2)


def test_counts_are_symmetric_in_languages():
    tree = ("A", "B", "C", "D")
    for vals in itertools.product(["a", GAP, None], repeat=4):
        leaves = dict(zip(tree, vals, strict=True))
        p, a = presence_changes(tree, leaves)
        filled = sum(v not in (None, GAP) for v in vals)
        gaps = sum(v == GAP for v in vals)
        if filled + gaps:
            assert (p, a) == (gaps, filled)
