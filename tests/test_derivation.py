"""Executable derivations (alteruphono.derivation).

The laws here are illustrative, not a statement of any language's history.
"""

import json

import pytest

from alteruphono.derivation import Cascade, Law, audit, check, segment_distance


def spanish_like(order="voicing-first"):
    c = Cascade("toy")
    if order == "voicing-first":
        c.add("p > b / V _ V", id="voicing").add("p p > p", id="degemination")
    else:
        c.add("p p > p", id="degemination").add("p > b / V _ V", id="voicing")
    return c.add("u > o / _ #", id="final-u")


class TestDerive:
    def test_steps_and_output(self):
        d = spanish_like().derive("l u p u")
        assert d.output == ("l", "u", "b", "o")
        assert [law.id for law in d.applied] == ["voicing", "final-u"]
        assert len(d.steps) == 3 and not d.steps[1].changed

    def test_order_is_chronology(self):
        # degemination before voicing feeds it: *kuppa > kupa > kuba
        assert spanish_like("voicing-first").derive("k u p p a").output == ("k", "u", "p", "a")
        assert spanish_like("degemination-first").derive("k u p p a").output == ("k", "u", "b", "a")

    def test_boundaries_are_internal(self):
        assert spanish_like().derive("# l u p u #").input == ("l", "u", "p", "u")

    def test_explain_names_laws(self):
        text = spanish_like().derive("l u p u").explain()
        assert "[voicing]" in text and "[final-u]" in text

    def test_empty_form_rejected(self):
        with pytest.raises(ValueError):
            spanish_like().derive("  ")

    def test_bad_rule_fails_at_law_creation(self):
        with pytest.raises(Exception):
            Law("p b")


class TestAntecedents:
    def test_every_antecedent_derives_the_reflex(self):
        c = spanish_like()
        ants = c.antecedents("l u b o")
        assert ants.complete and ants.forms
        for f in ants.forms:
            assert c.derive(f).output == ("l", "u", "b", "o")
        assert ("l", "u", "p", "u") in ants.forms

    def test_unverified_proposals_are_dropped(self):
        # backward proposes *apa for "a p a" under voicing, but voicing turns it into "a b a"
        c = Cascade().add("p > b / V _ V")
        assert c.antecedents("a p a").forms == ()
        assert set(c.antecedents("a b a").forms) == {("a", "b", "a"), ("a", "p", "a")}

    def test_limit_marks_incomplete(self):
        c = Cascade().add("t t > t")
        ants = c.antecedents("t a t a t a t a", limit=2)
        assert not ants.complete
        for f in ants.forms:
            assert c.derive(f).output == ("t", "a", "t", "a", "t", "a", "t", "a")


class TestCheck:
    def test_regular(self):
        ch = check("l u p u", spanish_like(), "l u b o")
        assert ch.regular and ch.residue == ()

    def test_residue_is_phonetically_aligned(self):
        ch = check("k u p p a", spanish_like(), "k o p a")
        assert [r.pattern for r in ch.residue] == [("u", "o")]
        r = ch.residue[0]
        assert (r.left, r.right) == ("k", "p")

    def test_residue_gap(self):
        ch = check("l u p u", spanish_like(), "l u b o s")
        assert [r.pattern for r in ch.residue] == [("-", "s")]


class TestAudit:
    def table(self):
        protos = {"wolf": "l u p u", "cup": "k u p p a", "rope": "r u p p a"}
        reflexes = {"wolf": {"a": "l u b o", "b": "l u p u"},
                    "cup": {"a": "k o p a", "b": "k u p p a"},
                    "rope": {"a": "r o p a"}}
        cascades = {"a": spanish_like(), "b": Cascade("b")}
        return audit(protos, cascades, reflexes), cascades

    def test_rates_and_missing(self):
        a, _ = self.table()
        assert a.regular_rate("b") == 1.0
        assert a.regular_rate("a") == pytest.approx(1 / 3)
        assert a.missing == [("rope", "b")]
        assert a.exceptions("a") == [("cup", "a"), ("rope", "a")]

    def test_residue_patterns_point_to_a_missing_law(self):
        a, _ = self.table()
        pats = a.residue_patterns("a")
        assert pats[0][0] == ("u", "o") and pats[0][1] == 2 and pats[0][2] == ["cup", "rope"]

    def test_law_work_and_idle_laws(self):
        a, cascades = self.table()
        assert a.law_work["a"]["degemination"] == ["cup", "rope"]
        assert a.idle_laws(cascades) == {"a": [], "b": []}
        c = Cascade("c").add("x > h", id="unused")
        b = audit({"wolf": "l u p u"}, {"c": c}, {"wolf": {"c": "l u p u"}})
        assert b.idle_laws({"c": c}) == {"c": ["unused"]}

    def test_summary_mentions_residue(self):
        a, _ = self.table()
        assert "residue u : o  x2" in a.summary()


class TestSerialisation:
    def test_round_trip_keeps_provenance(self):
        c = Cascade("toy", source="test").add("p > b / V _ V", id="voicing", source="Handbook", locus="§12")
        d = Cascade.from_json(c.to_json())
        assert d.to_dict() == c.to_dict()
        assert json.loads(c.to_json())["laws"][0]["locus"] == "§12"
        assert d.derive("a p a").output == ("a", "b", "a")


def test_segment_distance():
    assert segment_distance("p", "p") == 0.0
    assert segment_distance("p", "b") == segment_distance("b", "p")
    assert segment_distance("p", "b") < segment_distance("p", "o")
    assert segment_distance("p", "\u2603") == 1.0


class TestReconstruct:
    def cascades(self):
        return {"a": Cascade("a").add("p > b / V _ V", id="voicing").add("u > o / _ #"),
                "b": Cascade("b").add("p > f / # _", id="spirant"),
                "c": Cascade("c")}

    def test_intersection_derives_every_reflex(self):
        from alteruphono.derivation import reconstruct
        cs = self.cascades()
        r = reconstruct({"a": "l u b o", "b": "l u p u", "c": "l u p u"}, cs)
        assert r.forms == (("l", "u", "p", "u"),) and r.complete
        for b, refl in {"a": "l u b o", "b": "l u p u", "c": "l u p u"}.items():
            assert cs[b].derive(r.forms[0]).output == tuple(refl.split())

    def test_conflict_reports_the_daughter_that_fails(self):
        from alteruphono.derivation import reconstruct
        r = reconstruct({"a": "l u b o", "b": "l u b u", "c": "l u p u"}, self.cascades())
        assert r.forms == ()
        assert r.unexplained == {("l", "u", "b", "u"): ("c",), ("l", "u", "p", "u"): ("b",)}

    def test_missing_reflex_is_skipped(self):
        from alteruphono.derivation import reconstruct
        r = reconstruct({"a": "l u b o", "b": None, "c": "l u p u"}, self.cascades())
        assert r.forms == (("l", "u", "p", "u"),)
        with pytest.raises(ValueError):
            reconstruct({}, self.cascades())
