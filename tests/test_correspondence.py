"""Tests for alteruphono.comparative.correspondence (reconstruction by correspondence sets)."""

from alteruphono.comparative.correspondence import (
    GAP,
    ChangeCosts,
    SetGroup,
    align_forms,
    collect_correspondences,
    column_environments,
    known_splits,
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
