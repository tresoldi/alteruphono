"""Tests for alteruphono.comparative.correspondence (reconstruction by correspondence sets)."""

import pytest

from alteruphono.comparative.correspondence import (
    GAP,
    ChangeCosts,
    SetGroup,
    align_forms,
    collect_correspondences,
    column_environments,
    known_splits,
    plain_form,
    reconstruct_by_columns,
    reconstruct_by_correspondences,
    sankoff,
    tree_languages,
)

COSTS = ChangeCosts(system_name="ipa")


class TestChangeCosts:
    def test_identity_is_free(self):
        assert COSTS.cost("k", "k") == 0.0
        assert COSTS.cost("ˈe", "e") == 0.0

    def test_natural_direction_is_cheaper(self):
        assert COSTS.cost("k", "tʃ") < COSTS.cost("tʃ", "k")  # palatalisation
        assert COSTS.cost("t", "d") < COSTS.cost("d", "t")  # voicing
        assert COSTS.cost("tː", "t") < COSTS.cost("t", "tː")  # degemination
        assert COSTS.cost("b", "v") < COSTS.cost("v", "b")  # spirantisation
        assert COSTS.cost("ɛ", "j·e") < COSTS.cost("j·e", "ɛ")  # diphthongisation

    def test_rhotics_are_neutral(self):
        assert COSTS.direction("r", "ʁ") == 0
        assert COSTS.direction("ʁ", "r") == 0

    def test_loss_and_gain(self):
        assert COSTS.cost("s", GAP) == COSTS.deletion
        assert COSTS.cost(GAP, "s") == COSTS.consonant_insertion
        assert COSTS.cost(GAP, "e") == COSTS.insertion
        assert COSTS.epenthetic().cost(GAP, "e") == COSTS.epenthesis < COSTS.insertion

    def test_vowel_consonant(self):
        assert COSTS.cost("a", "k") == COSTS.cv


class TestSankoff:
    def test_branch_votes(self):
        tree = (("A", "B", "C"), "D", "E")
        leaves = {"A": "b", "B": "b", "C": "b", "D": "p", "E": "p"}
        table = sankoff(tree, leaves, ["b", "p"], COSTS)
        assert table["p"] < table["b"]  # two independent branches against one

    def test_missing_leaves_cost_nothing(self):
        table = sankoff(("A", "B"), {"A": "k", "B": None}, ["k", "t"], COSTS)
        assert table["k"] == 0.0

    def test_tree_languages(self):
        assert tree_languages((("A", "B"), "C")) == ["A", "B", "C"]


class TestAlignment:
    def test_keeps_segments_and_length(self):
        al = align_forms(
            {"A": ["k", "a", "s", "a"], "B": ["k", "a", "s"], "C": ["k", "j·e", "s"]}, COSTS
        )
        assert len({len(v) for v in al.values()}) == 1
        assert [s for s in al["B"] if s != GAP] == ["k", "a", "s"]
        assert [s for s in al["C"] if s != GAP] == ["k", "j·e", "s"]

    def test_unit_aligns_on_nucleus(self):
        al = align_forms({"A": ["p", "ɛ", "d", "e"], "B": ["p", "j·e", "d", "e"]}, COSTS)
        assert al["A"].index("ɛ") == al["B"].index("j·e")

    def test_environments(self):
        al = align_forms({"A": ["k", "ˈi", "t", "a"], "B": ["tʃ", "ˈi", "t", "a"]}, COSTS)
        envs = column_environments(al, COSTS)
        assert envs[0] == "C#_F"
        assert envs[1].startswith("VS")
        assert envs[3] == "VU_#"


def _family(split=("B", "C"), keep=("A", "D")):
    """Proto *k becomes tʃ before i in the ``split`` languages; *t never does."""
    words = ["ka", "ki", "kaki", "kita", "ta", "ti", "tati", "kika"]
    groups = {}
    for n, w in enumerate(words):
        a = list(w)
        b = [
            "tʃ" if s == "k" and i + 1 < len(a) and a[i + 1] == "i" else s for i, s in enumerate(a)
        ]
        groups[f"g{n}"] = {**{x: list(a) for x in keep}, **{x: list(b) for x in split}}
    return groups


class TestCorrespondenceSets:
    tree = (("A", "D"), ("B", "C"))
    langs = ["A", "D", "B", "C"]

    def test_collect(self):
        _, _, corr = collect_correspondences(_family(), self.langs, COSTS, self.tree)
        assert ("k", "k", "tʃ", "tʃ") in corr
        assert corr[("k", "k", "tʃ", "tʃ")].support == 4
        assert set(corr[("k", "k", "tʃ", "tʃ")].environments) == {"C#_F", "CV_F"}

    def test_complementary_sets_merge_and_contrasting_sets_stay_apart(self):
        res = reconstruct_by_correspondences(_family(), self.tree, COSTS)
        gk = res.group_of[("k", "k", "k", "k")]
        assert res.group_of[("k", "k", "tʃ", "tʃ")] == gk
        assert [rel for _, rel in res.groups[gk].members] == ["complementary"]
        assert res.group_of[("t", "t", "t", "t")] != gk
        assert res.groups[gk].proto == "k"
        assert [s.replace("ˈ", "") for s in res.proto_forms["g1"]] == ["k", "i"]

    def test_missing_language_attaches_without_voting(self):
        groups = _family()
        groups["sparse"] = {"B": ["tʃ", "i"], "C": ["tʃ", "i"]}
        res = reconstruct_by_correspondences(groups, self.tree, COSTS)
        values = (None, None, "tʃ", "tʃ")
        g = res.groups[res.group_of[values]]
        assert (values, "missing") in g.members
        assert values not in g.voters()
        assert res.proto_forms["sparse"][0] == "k"

    def test_known_split(self):
        # only C splits: its k and tʃ, with A, B, D the same, are complementary
        fam = _family(split=("C",), keep=("A", "D", "B"))
        _, _, corr = collect_correspondences(fam, self.langs, COSTS, self.tree)
        assert known_splits(corr, self.langs)["C"] == {("k", "tʃ")}
        res = reconstruct_by_correspondences(fam, self.tree, COSTS)
        g = res.groups[res.group_of[("k", "k", "k", "k")]]
        assert res.group_of[("k", "k", "k", "tʃ")] == res.group_of[("k", "k", "k", "k")]
        assert [rel for _, rel in g.members] == ["split"]
        assert g.proto == "k"

    def test_voters(self):
        g = SetGroup(("a",), members=[(("b",), "gap"), (("c",), "missing")])
        assert g.voters() == [("a",), ("b",)]

    def test_deterministic(self):
        a = reconstruct_by_correspondences(_family(), self.tree, COSTS).proto_forms
        b = reconstruct_by_correspondences(_family(), self.tree, COSTS).proto_forms
        assert a == b

    def test_by_columns(self):
        out = reconstruct_by_columns(
            {"A": ["k", "i"], "D": ["k", "i"], "B": ["tʃ", "i"], "C": ["tʃ", "i"]},
            self.tree,
            COSTS,
        )
        assert [s.replace("ˈ", "") for s in out] == ["k", "i"]


def _stressed_units():
    """Forms with stress marks and a unit (j·e) that the reconstruction keeps."""
    return {
        "w1": {
            "A": ["p", "ˈj·e", "d", "e"],
            "D": ["p", "ˈj·e", "d", "e"],
            "B": ["p", "ˈj·e", "d", "e"],
            "C": ["p", "ˈɛ", "d", "e"],
        },
        "w2": {
            "A": ["t", "ˈj·e", "n", "e"],
            "D": ["t", "ˈj·e", "n", "e"],
            "B": ["t", "ˈj·e", "n", "e"],
            "C": ["t", "ˈɛ", "n", "e"],
        },
    }


class TestPlain:
    tree = (("A", "D"), ("B", "C"))

    def test_plain_form(self):
        assert plain_form(["p", "ˈj·e", "d", "e"]) == ["p", "j", "e", "d", "e"]
        assert plain_form(["ˈa", GAP, "·e", "ˈ"]) == ["a", "e"]  # no empty items
        assert plain_form([]) == []

    def test_default_unchanged(self):
        res = reconstruct_by_correspondences(_stressed_units(), self.tree, COSTS)
        assert res.proto_forms["w1"] == ["p", "ˈj·e", "d", "e"]
        assert res.plain is False

    def test_plain_sets(self):
        default = reconstruct_by_correspondences(_stressed_units(), self.tree, COSTS)
        res = reconstruct_by_correspondences(_stressed_units(), self.tree, COSTS, plain=True)
        assert res.plain is True
        assert res.proto_forms == {
            "w1": ["p", "j", "e", "d", "e"],
            "w2": ["t", "j", "e", "n", "e"],
        }
        assert res.proto_forms == default.plain_forms() == res.plain_forms()
        # only the proto-forms differ: the alignment, sets and proto-segments do not
        assert res.aligned == default.aligned
        assert res.environments == default.environments
        assert [g.proto for g in res.groups] == [g.proto for g in default.groups]
        assert res.group_of == default.group_of

    def test_plain_columns(self):
        forms = _stressed_units()["w1"]
        assert reconstruct_by_columns(forms, self.tree, COSTS) == ["p", "ˈj·e", "d", "e"]
        assert reconstruct_by_columns(forms, self.tree, COSTS, plain=True) == [
            "p",
            "j",
            "e",
            "d",
            "e",
        ]

    def test_plain_on_the_family(self):
        default = reconstruct_by_correspondences(_family(), TestCorrespondenceSets.tree, COSTS)
        res = reconstruct_by_correspondences(
            _family(), TestCorrespondenceSets.tree, COSTS, plain=True
        )
        assert res.proto_forms == {g: plain_form(f) for g, f in default.proto_forms.items()}
        assert all(
            "ˈ" not in s and "·" not in s and s for f in res.proto_forms.values() for s in f
        )


class TestPerGroupErrors:
    tree = (("A", "D"), ("B", "C"))

    def _with_bad(self):
        groups = _family()
        groups["bad"] = {"A": ["k", 3], "B": ["k", "a"]}  # a segment that is not a string
        return groups

    def test_default_raises_and_names_the_group(self):
        with pytest.raises((TypeError, AttributeError)) as info:
            reconstruct_by_correspondences(self._with_bad(), self.tree, COSTS)
        assert "in the group of forms 'bad'" in info.value.__notes__

    def test_record(self):
        res = reconstruct_by_correspondences(self._with_bad(), self.tree, COSTS, on_error="record")
        assert list(res.errors) == ["bad"]
        assert res.errors["bad"].split(": ")[0] in ("TypeError", "AttributeError")
        assert "'int'" in res.errors["bad"]
        assert "bad" not in res.proto_forms and "bad" not in res.aligned
        assert all(gid != "bad" for c in res.correspondences.values() for gid, _ in c.attestations)
        # the other groups are reconstructed exactly as without the bad group
        clean = reconstruct_by_correspondences(_family(), self.tree, COSTS)
        assert res.proto_forms == clean.proto_forms
        assert res.aligned == clean.aligned
        assert [(g.head, g.members, g.proto) for g in res.groups] == [
            (g.head, g.members, g.proto) for g in clean.groups
        ]

    def test_several_bad_groups(self):
        groups = self._with_bad()
        groups["bad2"] = {"A": 5}  # a form that is not a sequence
        groups["bad3"] = {"A": [["k"]], "B": ["k"]}  # a segment that is a list
        res = reconstruct_by_correspondences(groups, self.tree, COSTS, on_error="record")
        assert sorted(res.errors) == ["bad", "bad2", "bad3"]
        assert sorted(res.proto_forms) == sorted(_family())

    def test_no_errors(self):
        res = reconstruct_by_correspondences(_family(), self.tree, COSTS, on_error="record")
        assert res.errors == {}
        assert reconstruct_by_correspondences(_family(), self.tree, COSTS).errors == {}

    def test_on_error_checked(self):
        with pytest.raises(ValueError, match="on_error"):
            reconstruct_by_correspondences(_family(), self.tree, COSTS, on_error="ignore")
