"""Method version 3 (tied blocks to the gap), its alternatives and ``boundaries``.

docs/v2/bench/v3-prereg.md states the rules these tests execute.
"""

from __future__ import annotations

import importlib.util
import random
import warnings
from pathlib import Path

import pytest

from alteruphono.comparative import (
    ChangeCosts,
    TreeShapeWarning,
    reconstruct_by_columns,
    reconstruct_by_correspondences,
)
from alteruphono.comparative.correspondence import (
    GAP,
    METHOD_VERSIONS,
    block_columns,
    lone_threshold,
    split_boundaries,
    versioned,
)

V2 = ChangeCosts(system_name="ipa", presence="counted")
V3 = ChangeCosts(system_name="ipa", presence="counted-blocks")
A1 = ChangeCosts(system_name="ipa", presence="counted-languages")
A2 = ChangeCosts(system_name="ipa", presence="counted-gap")
BENCH = Path(__file__).resolve().parents[1] / "scripts/bench/reconstruction"


def _quiet(f, *a, **k):
    with warnings.catch_warnings():
        warnings.simplefilter("ignore", TreeShapeWarning)
        return f(*a, **k)


def _subsequence(short: list, long: list) -> bool:
    it = iter(long)
    return all(x in it for x in short)


class TestVersion:
    def test_version_3(self):
        assert METHOD_VERSIONS[3] == "counted-blocks"
        assert versioned(V2, 3).presence == "counted-blocks"
        with pytest.raises(ValueError, match="version"):
            versioned(V2, 4)

    def test_lone_threshold(self):
        assert lone_threshold(V3) == 1
        assert lone_threshold(A1) == 0

    def test_boundaries_need_version_3(self):
        forms = {"A": ["t", "a"], "B": ["t", "a"]}
        for costs in (V2, A1, A2, ChangeCosts(presence="weighted")):
            with pytest.raises(ValueError, match="version 3"):
                reconstruct_by_columns(forms, ("A", "B"), costs, boundaries=True)
            with pytest.raises(ValueError, match="version 3"):
                reconstruct_by_correspondences({"g": forms}, ("A", "B"), costs, boundaries=True)
        assert reconstruct_by_columns(forms, ("A", "B"), version=3, boundaries=True) == ["t", "a"]


class TestBlocks:
    def test_adjacent_same_languages(self):
        al = {"A": ["k", "e", "s", "i"], "B": ["k", "e", "s", "i"], "C": ["k", "e", GAP, GAP]}
        assert block_columns(al) == {2, 3}

    def test_different_languages_are_no_block(self):
        al = {"A": ["k", "s", GAP], "B": ["k", GAP, "i"], "C": ["k", GAP, GAP]}
        assert block_columns(al) == set()

    def test_full_columns_are_never_blocks(self):
        al = {"A": ["k", "e"], "B": ["k", "e"]}
        assert block_columns(al) == set()

    def test_split_boundaries(self):
        assert split_boundaries(["k", "e", "+", "s", "i"]) == (["k", "e", "s", "i"], [0, 0, 1, 1])
        assert split_boundaries(["k", "e"]) == (["k", "e"], [0, 0])

    def test_morpheme_blocks(self):
        al = {"A": ["t", "a", "n"], "B": ["t", "a", "n"], "C": ["t", "a", GAP]}
        # n is a whole morpheme in A and B: a block, though it is one column
        assert block_columns(al, {"A": [0, 0, 1], "B": [0, 0, 1], "C": [0, 0]}) == {2}
        # in B it belongs to a morpheme with material elsewhere: no block
        assert block_columns(al, {"A": [0, 0, 1], "B": [0, 1, 1], "C": [0, 0]}) == set()
        # no + anywhere: no block, even for adjacent runs
        al = {"A": ["m", "n", "t"], "B": ["m", "n", "t"], "C": ["m", GAP, GAP]}
        assert block_columns(al, {"A": [0, 0, 0], "B": [0, 0, 0], "C": [0]}) == set()
        assert block_columns(al) == {1, 2}


class TestRule:
    def test_bench_case(self):
        spec = importlib.util.spec_from_file_location("tied_blocks", BENCH / "tied_blocks.py")
        mod = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)
        rows = mod.run()
        assert len(rows) == 64
        assert all(r["output"] == r["expected"] for r in rows), [
            r for r in rows if r["output"] != r["expected"]
        ]

    def test_only_drops(self):
        """Version 3 is version 2 with some tied columns dropped: a subsequence."""
        rng = random.Random(20261224)
        trees = [(("A", "B"), ("C", "D")), ("A", "B", "C", "D"), ((("A", "B"), "C"), "D")]
        stems = [list("kelu"), list("pato"), list("sira")]
        tails = [[], ["s", "i"], ["n"], ["m", "a", "u"]]
        for _ in range(200):
            tree = rng.choice(trees)
            stem = rng.choice(stems)
            forms = {x: stem + rng.choice(tails) for x in "ABCD"}
            two = reconstruct_by_columns(forms, tree, V2)
            three = reconstruct_by_columns(forms, tree, V3)
            assert _subsequence(three, two)
            an2 = _quiet(reconstruct_by_correspondences, {"g": forms}, tree, V2)
            an3 = _quiet(reconstruct_by_correspondences, {"g": forms}, tree, V3)
            assert an2.proto_forms["g"] == two
            assert an3.proto_forms["g"] == three

    def test_alternative_1_is_version_2_on_a_star(self):
        rng = random.Random(7)
        star = ("A", "B", "C", "D", "E", "F")
        for _ in range(100):
            forms = {x: list("tiro") + rng.choice([[], ["n", "a"], ["e"]]) for x in star}
            assert reconstruct_by_columns(forms, star, A1) == reconstruct_by_columns(
                forms, star, V2
            )

    def test_boundaries_without_plus_are_version_2(self):
        rng = random.Random(3)
        tree = (("A", "B"), ("C", "D"))
        for _ in range(60):
            forms = {x: list("kelu") + rng.choice([[], ["s", "i"], ["a"]]) for x in "ABCD"}
            assert reconstruct_by_columns(forms, tree, V3, boundaries=True) == (
                reconstruct_by_columns(forms, tree, V2)
            )

    def test_pooled_tie_by_attestations(self):
        """A set group tied in its counts keeps the segment when its single
        attestations are at least as many as those in a block."""
        tree = (("A", "B"), ("C", "D"))
        single = {"A": list("pas"), "B": list("pas"), "C": list("pa"), "D": list("pa")}
        block = {"A": list("tosi"), "B": list("tosi"), "C": list("to"), "D": list("to")}
        # s: one single attestation (group 1) and one in a block (group 2): kept
        # in both; i has only its attestation in the block: dropped
        an = _quiet(reconstruct_by_correspondences, {"g1": single, "g2": block}, tree, V3)
        assert an.proto_forms["g1"] == list("pas")
        assert an.proto_forms["g2"] == list("tos")
        # s: one single, two in blocks: dropped everywhere
        block2 = {"A": list("rusi"), "B": list("rusi"), "C": list("ru"), "D": list("ru")}
        an = _quiet(
            reconstruct_by_correspondences, {"g1": single, "g2": block, "g3": block2}, tree, V3
        )
        assert an.proto_forms["g1"] == list("pa")
        assert an.proto_forms["g3"] == list("ru")
        assert an.proto_forms["g2"] == list("to")

    def test_tree_note_version_3(self):
        tree = ((((("A", "B"), "C"), "D"), "E"), "F")
        groups = {
            "lone-vowel": {x: list("saku") + (["e"] if x == "F" else []) for x in "ABCDEF"},
            "lone-block": {x: list("pelo") + (["m", "i"] if x == "F" else []) for x in "ABCDEF"},
        }
        with warnings.catch_warnings(record=True) as caught:
            warnings.simplefilter("always", TreeShapeWarning)
            an = reconstruct_by_correspondences(groups, tree, V3)
        assert an.proto_forms == {"lone-vowel": list("sakue"), "lone-block": list("pelo")}
        note = an.tree_note
        assert note.presence == "counted-blocks" and note.threshold == 1
        assert note.lone_columns == 3 and note.lone_kept == 1 and note.tree_driven == 1
        assert note.tree_driven_by_language == {"F": 1}
        assert "version 3" in str(caught[0].message)

    def test_boundaries_in_pooled_and_columns(self):
        tree = ("A", "B", "C", "D")
        forms = {"A": ["t", "a", "+", "n"], "B": ["t", "a", "+", "n"], "C": ["t", "a"],
                 "D": ["t", "a"]}
        an = _quiet(reconstruct_by_correspondences, {"g": forms}, tree, V3, boundaries=True)
        assert an.proto_forms["g"] == ["t", "a"]
        assert "+" not in [x for al in an.aligned["g"].values() for x in al]
        assert reconstruct_by_columns(forms, tree, V3, boundaries=True) == ["t", "a"]

    def test_gap_is_gap(self):
        assert GAP == ""
