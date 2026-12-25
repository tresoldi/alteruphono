"""The guard on empty proto-forms (docs/v2/bench/empty-forms-diagnosis.md).

probatio's case: a two-language set, ʔ e v a / h e v a, came back empty. Its
four correspondences have material in both languages and no gap, but each
joins, by the *missing* relation (it lacks the other languages), a set group
whose head is a column of a long form where most languages have the gap; a
missing member does not vote, and the head's decision (the gap) is applied to
it. The guard does not change that decision: it refuses to return a proto-form
with no segment.
"""

from __future__ import annotations

import warnings

import pytest

from alteruphono.comparative import (
    ChangeCosts,
    TreeShapeWarning,
    reconstruct_by_columns,
    reconstruct_by_correspondences,
)
from alteruphono.comparative import correspondence as cr
from alteruphono.comparative.correspondence import GAP, EmptyProtoFormError

RULES = ("weighted", "counted", "counted-blocks", "counted-languages", "counted-gap")
EVA = {"R": ["h", "e", "v", "a"], "S": ["ʔ", "e", "v", "a"]}  # probatio's reflexes


def _groups(others: tuple[str, ...]) -> dict:
    """A long form, with h e v a / ʔ e v a in R and S only, beside the short set."""
    long = {lang: ["t", "u"] for lang in others}
    long |= {"R": ["t", "u", "h", "e", "v", "a"], "S": ["t", "u", "ʔ", "e", "v", "a"]}
    return {"long": long, "eva": dict(EVA)}


STAR = ("A", "B", "C", "D", "R", "S")
STAR_GROUPS = _groups(("A", "B", "C", "D"))
# material confined to one child of a binary root: a tie, kept by version 2
TIE = (("A", "B", "C"), ("R", "S"))
TIE_GROUPS = _groups(("A", "B", "C"))


def _run(groups, tree, presence, **kw):
    with warnings.catch_warnings():
        warnings.simplefilter("ignore", TreeShapeWarning)
        return reconstruct_by_correspondences(groups, tree, ChangeCosts(presence=presence), **kw)


def _unguarded(groups, tree, presence):
    """The proto-forms as the reconstruction decides them, before the guard."""
    an = _run(groups, tree, presence, on_error="record")
    out = dict(an.proto_forms)
    for gid in an.errors:
        out[gid] = [
            p for i in range(len(an.environments[gid])) if (p := an.column_proto(gid, i)) != GAP
        ]
    return out


class TestTheCase:
    @pytest.mark.parametrize("presence", RULES[1:])
    def test_star_empties_every_counted_rule(self, presence):
        assert _unguarded(STAR_GROUPS, STAR, presence)["eva"] == []

    def test_star_version_1_keeps(self):
        an = _run(STAR_GROUPS, STAR, "weighted")
        assert an.proto_forms["eva"] == ["ʔ", "e", "v", "a"]
        assert not an.errors

    @pytest.mark.parametrize("presence", ["counted-blocks", "counted-languages", "counted-gap"])
    def test_tie_empties_the_tie_rules(self, presence):
        assert _unguarded(TIE_GROUPS, TIE, presence)["eva"] == []

    def test_tie_version_2_keeps(self):
        an = _run(TIE_GROUPS, TIE, "counted")
        assert an.proto_forms["eva"] == ["ʔ", "e", "v", "a"]

    @pytest.mark.parametrize("presence", RULES)
    def test_columns_alone_keep_every_column(self, presence):
        for tree in (STAR, TIE):
            got = reconstruct_by_columns(EVA, tree, ChangeCosts(presence=presence))
            assert got == ["ʔ", "e", "v", "a"]

    def test_the_cause_is_the_missing_relation(self):
        an = _run(STAR_GROUPS, STAR, "counted", on_error="record")
        for i in range(4):
            values = an.column_values("eva", i)
            g = an.groups[an.group_of[values]]
            assert dict(g.members)[values] == "missing"
            assert values not in g.voters()
            assert g.proto == GAP
            assert all(v not in (None, GAP) for v in values if v is not None)


class TestGuard:
    @pytest.mark.parametrize("presence", RULES[1:])
    def test_default_raises(self, presence):
        with pytest.raises(EmptyProtoFormError, match="removed every column") as e:
            _run(STAR_GROUPS, STAR, presence)
        assert isinstance(e.value, ValueError)
        assert any("'eva'" in n for n in e.value.__notes__)

    @pytest.mark.parametrize("presence", RULES[1:])
    def test_record(self, presence):
        an = _run(STAR_GROUPS, STAR, presence, on_error="record")
        assert "eva" not in an.proto_forms
        assert an.errors["eva"].startswith("EmptyProtoFormError: the presence rule")
        assert "removed every column" in an.errors["eva"]
        assert presence in an.errors["eva"]
        assert an.proto_forms["long"] == ["t", "u"]
        assert "eva" in an.aligned  # its columns were pooled; only the output is refused

    def test_record_plain(self):
        an = _run(TIE_GROUPS, TIE, "counted-languages", on_error="record", plain=True)
        assert "eva" in an.errors and "eva" not in an.proto_forms
        assert an.proto_forms["long"] == ["t", "u"]

    def test_tie_raises_only_where_empty(self):
        assert _run(TIE_GROUPS, TIE, "counted").proto_forms["eva"] == ["ʔ", "e", "v", "a"]
        with pytest.raises(EmptyProtoFormError):
            _run(TIE_GROUPS, TIE, "counted-languages")

    @pytest.mark.parametrize("presence", RULES)
    def test_non_empty_outputs_unchanged(self, presence):
        # the other groups' outputs are those of a run without the empty group
        # in the output, and the guard never adds a segment
        an = _run(STAR_GROUPS, STAR, presence, on_error="record")
        before = _unguarded(STAR_GROUPS, STAR, presence)
        for gid, form in an.proto_forms.items():
            assert form == before[gid]
        assert set(an.errors) == {g for g, f in before.items() if not f}

    def test_columns_raise_on_an_empty_output(self, monkeypatch):
        monkeypatch.setattr(cr, "_column_choice", lambda *a, **k: GAP)
        with pytest.raises(EmptyProtoFormError, match="removed every column"):
            reconstruct_by_columns(EVA, STAR, ChangeCosts())
