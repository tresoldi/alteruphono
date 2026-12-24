"""Blind helpers: inferred trees, the tree-shape note and warning, inferred units."""

from __future__ import annotations

import warnings

import pytest

from alteruphono.comparative import (
    TreeShapeWarning,
    apply_units,
    infer_tree,
    infer_units,
    reconstruct_by_columns,
    reconstruct_by_correspondences,
    unit_candidates,
)
from alteruphono.comparative.blind import form_distance, language_distances
from alteruphono.comparative.correspondence import (
    ChangeCosts,
    lone_threshold,
    sister_clades,
    tree_languages,
)

COSTS = ChangeCosts(system_name="ipa")
COSTS_V1 = ChangeCosts(system_name="ipa", presence="weighted")  # method version 1


def _pairs_family():
    # A~B and C~D: A, B share t, C, D share d
    return {
        "g1": {
            "A": ["p", "a", "t", "a"],
            "B": ["p", "a", "t", "a"],
            "C": ["b", "a", "d", "o"],
            "D": ["b", "a", "d", "o"],
        },
        "g2": {
            "A": ["k", "e", "s"],
            "B": ["k", "e", "s"],
            "C": ["ɡ", "i", "z"],
            "D": ["ɡ", "i", "s"],
        },
        "g3": {"A": ["m", "a"], "B": ["m", "o"], "C": ["n", "u"], "D": ["n", "u"]},
    }


class TestInferTree:
    def test_star(self):
        assert infer_tree(_pairs_family(), "star") == ("A", "B", "C", "D")

    def test_upgma_groups_the_close_pairs(self):
        assert infer_tree(_pairs_family()) == (("A", "B"), ("C", "D"))
        assert infer_tree(_pairs_family(), distance="feature", system_name="ipa") == (
            ("A", "B"),
            ("C", "D"),
        )

    def test_language_order(self):
        tree = infer_tree(_pairs_family(), languages=["D", "C", "B", "A"])
        assert tree == (("D", "C"), ("B", "A"))
        with pytest.raises(ValueError):
            infer_tree(_pairs_family(), languages=["A", "B"])

    def test_ned_and_feature_distance(self):
        assert form_distance(["p", "a"], ["b", "a"]) == 0.5
        assert form_distance(["ˈj·e"], ["e"]) == 0.5  # plain_form: j e against e
        f_pb = form_distance(["p", "a"], ["b", "a"], "feature", "ipa")
        f_pa = form_distance(["p", "a"], ["a", "a"], "feature", "ipa")
        assert 0 < f_pb < 0.5 and f_pa == 0.5  # vowel against consonant costs 1

    def test_ties_are_broken_by_language_order(self):
        groups = {"g": {x: ["a"] for x in "ABCD"}}  # every distance 0
        assert infer_tree(groups) == ((("A", "B"), "C"), "D")
        assert infer_tree(groups) == infer_tree(groups)

    def test_missing_pairs_and_singletons(self):
        groups = _pairs_family()
        groups["g4"] = {"E": ["x", "a"]}  # E shares no group: no distance
        groups["g5"] = {"F": []}  # F has no form: not in the tree
        tree = infer_tree(groups)
        assert tree == ((("A", "B"), ("C", "D")), "E")
        assert "F" not in tree_languages(tree)
        assert infer_tree({"g": {"A": ["a"]}}) == ("A",)
        # with min_shared above every count, nothing joins: the star
        assert infer_tree(_pairs_family(), min_shared=4) == ("A", "B", "C", "D")
        assert language_distances(_pairs_family(), min_shared=4) == {}

    def test_errors(self):
        with pytest.raises(ValueError):
            infer_tree(_pairs_family(), "nj")
        with pytest.raises(ValueError):
            infer_tree(_pairs_family(), distance="cosine")
        with pytest.raises(ValueError):
            infer_tree({"g": {"A": []}})

    def test_reconstruction_takes_it(self):
        fam = _pairs_family()
        tree = infer_tree(fam)
        with warnings.catch_warnings():
            warnings.simplefilter("ignore", TreeShapeWarning)
            res = reconstruct_by_correspondences(fam, tree, COSTS)
        assert set(res.proto_forms) == set(fam)


def _lone(n: int, extra: str) -> dict[str, list[str]]:
    """n languages with pat; the first also has a final ``extra``."""
    return {x: ["p", "a", "t"] + ([extra] if x == "A" else []) for x in "ABCDEFG"[:n]}


class TestTreeShapeArithmetic:
    """A segment found in one leaf: lost on s sister clades (0.8 each) or
    inserted once (vowel 2.0, consonant 2.5). Reconstructed iff 0.8 s < cost.

    This is method version 1 (presence weighted), pinned here; version 2's
    counts are tested in test_long_forms.py."""

    def test_thresholds(self):
        assert lone_threshold(COSTS_V1) == 2
        assert lone_threshold(COSTS_V1, COSTS_V1.consonant_insertion) == 3
        assert lone_threshold(COSTS_V1, COSTS_V1.epenthesis) == 1
        low = ChangeCosts(insertion=1.6, deletion=0.8, presence="weighted")
        assert lone_threshold(low) == 1  # 2 x 0.8 = 1.6

    def test_sister_clades(self):
        assert sister_clades(("A", "B", "C", "D")) == dict.fromkeys("ABCD", 3)
        assert sister_clades((("A", "B"), ("C", "D"))) == dict.fromkeys("ABCD", 2)
        assert sister_clades(((("A", "B"), "C"), "D")) == {"A": 3, "B": 3, "C": 2, "D": 1}
        assert sister_clades((("spa", "por", "cat", "fra"), "ita", "ron")) == {
            "spa": 5,
            "por": 5,
            "cat": 5,
            "fra": 5,
            "ita": 2,
            "ron": 2,
        }

    @pytest.mark.parametrize(
        "tree,kept",
        [
            (("A", "B", "C", "D"), False),  # s = 3: 2.4 > 2.0, inserted
            ((("A", "B"), ("C", "D")), True),  # s = 2: 1.6 < 2.0
            (("A", ("B", "C", "D")), True),  # s = 1
            (("A", "B", "C"), True),  # a star of 3: s = 2
            (((("A", "B"), "C"), "D"), False),  # A deep in a caterpillar: s = 3
            (((("B", "C"), "D"), "A"), True),  # A as the outgroup: s = 1
        ],
    )
    def test_lone_vowel(self, tree, kept):
        n = len(tree_languages(tree))
        out = reconstruct_by_columns(_lone(n, "a"), tree, COSTS_V1)
        assert out == (["p", "a", "t", "a"] if kept else ["p", "a", "t"])

    def test_lone_consonant(self):
        # s = 3: 2.4 < 2.5, reconstructed; s = 4: 3.2 > 2.5, inserted
        assert reconstruct_by_columns(_lone(4, "s"), tuple("ABCD"), COSTS_V1)[-1] == "s"
        assert reconstruct_by_columns(_lone(5, "s"), tuple("ABCDE"), COSTS_V1) == ["p", "a", "t"]

    def test_note_and_warning(self):
        groups = {"g1": _lone(4, "a")}
        with pytest.warns(TreeShapeWarning, match="1 segment"):
            res = reconstruct_by_correspondences(groups, (("A", "B"), ("C", "D")), COSTS_V1)
        note = res.tree_note
        assert res.proto_forms == {"g1": ["p", "a", "t", "a"]}
        shape = (note.languages, note.internal_nodes, note.max_depth, note.threshold)
        assert shape == (4, 3, 2, 2)
        assert (note.lone_columns, note.lone_kept, note.tree_driven) == (1, 1, 1)
        assert note.tree_driven_by_language == {"A": 1}

    def test_star_never_warns(self):
        with warnings.catch_warnings():
            warnings.simplefilter("error", TreeShapeWarning)
            for n in (3, 4, 5):
                groups = {"g1": _lone(n, "a"), "g2": _lone(n, "s")}
                res = reconstruct_by_correspondences(groups, tuple("ABCDEFG"[:n]), COSTS_V1)
                assert res.tree_note.tree_driven == 0
        # a star of 3 keeps the lone vowel, but so would the star: no warning
        assert res.tree_note.lone_columns == 2

    def test_note_changes_nothing(self):
        groups = {"g1": _lone(4, "a"), "g2": _lone(4, "s")}
        tree = (("A", "B"), ("C", "D"))
        with warnings.catch_warnings():
            warnings.simplefilter("ignore", TreeShapeWarning)
            res = reconstruct_by_correspondences(groups, tree, COSTS_V1)
        for gid, forms in groups.items():
            assert res.proto_forms[gid] == reconstruct_by_columns(forms, tree, COSTS_V1)


def _unit_family(n_groups: int, single: int) -> dict:
    """A has j e where B, C, D have e, in ``single`` groups; in the others, B
    and C also have j e (so the occurrence is not single)."""
    out = {}
    cons = ["p", "t", "k", "m", "n", "s", "l"]
    for g in range(n_groups):
        c = cons[g % len(cons)]
        both = g >= single
        out[f"g{g}"] = {
            "A": [c, "j", "e", "r"],
            "B": [c, "j", "e", "r"] if both else [c, "e", "r"],
            "C": [c, "j", "e", "r"] if both else [c, "e", "r"],
            "D": [c, "e", "r"],
        }
    return out


class TestInferUnits:
    def test_unit_found(self):
        assert infer_units(_unit_family(3, 3), costs=COSTS) == {"A": {("j", "e")}}
        assert unit_candidates(_unit_family(3, 3), costs=COSTS)["A"][("j", "e")] == (3, 3)

    def test_recurrence_k(self):
        assert infer_units(_unit_family(2, 2), costs=COSTS) == {}
        assert infer_units(_unit_family(2, 2), min_count=2, costs=COSTS) == {"A": {("j", "e")}}

    def test_share_s(self):
        # 3 occurrences, 2 single: 2 >= 2/3 x 3
        assert ("j", "e") in infer_units(_unit_family(3, 2), costs=COSTS)["A"]
        # 3 occurrences, 1 single: not a unit of A
        assert ("j", "e") not in infer_units(_unit_family(3, 1), costs=COSTS).get("A", set())

    def test_a_loss_is_not_a_unit(self):
        # D alone lost the s of s t: for A, B, C the pair faces two segments
        groups = {
            f"g{i}": {
                "A": [v, "s", "t", "a"],
                "B": [v, "s", "t", "a"],
                "C": [v, "s", "t", "a"],
                "D": [v, "t", "a"],
            }
            for i, v in enumerate("aeio")
        }
        units = infer_units(groups, costs=COSTS)
        assert all(("s", "t") not in u for u in units.values())

    def test_apply_units(self):
        groups = {"g": {"A": ["p", "j", "ˈe", "j", "e"], "B": ["p", "e"], "C": None}}
        out = apply_units(groups, {"A": {("j", "e")}})
        assert out == {"g": {"A": ["p", "ˈj·e", "j·e"], "B": ["p", "e"], "C": None}}
        # left to right, one unit per item
        assert apply_units({"g": {"A": ["a", "b", "c"]}}, {"A": [("a", "b"), ("b", "c")]}) == {
            "g": {"A": ["a·b", "c"]}
        }

    def test_reconstruction_units(self):
        fam = _unit_family(3, 3)
        tree = ("A", "B", "C", "D")
        default = reconstruct_by_correspondences(fam, tree, COSTS)
        assert default.units is None
        inferred = reconstruct_by_correspondences(fam, tree, COSTS, units="infer")
        assert inferred.units == {"A": [("j", "e")]}
        manual = reconstruct_by_correspondences(apply_units(fam, {"A": {("j", "e")}}), tree, COSTS)
        assert inferred.proto_forms == manual.proto_forms
        assert inferred.aligned == manual.aligned
        assert inferred.aligned["g0"]["A"] == ["p", "j·e", "r"]
        assert default.aligned["g0"]["A"] == ["p", "j", "e", "r"]
        with pytest.raises(ValueError):
            reconstruct_by_correspondences(fam, tree, COSTS, units="guess")

    def test_bad_thresholds(self):
        with pytest.raises(ValueError):
            infer_units(_unit_family(3, 3), min_count=0)
        with pytest.raises(ValueError):
            infer_units(_unit_family(3, 3), min_share=0)
