"""Interchange records (alteruphono.interchange, docs/INTERCHANGE.md)."""

import json

import pytest

from alteruphono.derivation import Cascade
from alteruphono.hypotheses import Hypothesis
from alteruphono.interchange import (cascade_from_record, digest, record_audit, record_cascade,
                                     record_chronology, record_comparison, record_induction, validate)

WEST = (Cascade("West", source="handbook").add("p p > p", id="degemination", source="handbook", locus="§3")
        .add("p > b / V _ V", id="voicing").add("u > o / _ #", id="final-u"))
PROTOS = {"cup": "k u p p a", "wolf": "l u p u", "rope": "r u p p a", "foot": "p e d e"}
REFL = {"cup": "k u p a", "wolf": "l u b o", "rope": "r u p a", "foot": "p e d e"}


def roundtrip(rec):
    back = json.loads(json.dumps(rec, ensure_ascii=False))
    assert back == rec and validate(back) == []
    return back


def test_cascade_record_roundtrips_with_provenance_and_class_extension():
    rec = roundtrip(record_cascade(WEST))
    assert rec["kind"] == "cascade" and rec["role"] == "hypothesis"
    c = cascade_from_record(rec)
    assert c.to_dict() == WEST.to_dict() and c.laws[0].locus == "§3"
    assert "a" in rec["payload"]["classes"]["V"] and "p" not in rec["payload"]["classes"]["V"]
    assert rec["compute_record"]["class_pack"]["digest"].startswith("sha256:")


def test_audit_record():
    rec = roundtrip(record_audit(PROTOS, {"West": WEST}, {s: {"West": f} for s, f in REFL.items()}))
    p = rec["payload"]
    assert rec["role"] == "diagnostic" and p["regular"] == {"West": [2, 4]}
    assert p["tableau"]["role"] == "q" and p["tableau"]["grouping"] == "hypothesis"
    assert {r["set_ref"] for r in p["results"] if not r["regular"]} == {"cup", "rope"}
    assert rec["inputs"]["tableau_digest"] == digest(p["tableau"])


def test_chronology_record_states_its_rivals():
    rec = roundtrip(record_chronology(WEST, PROTOS, REFL))
    p = rec["payload"]
    assert p["rivals_tested"] == ["reverse_order"] and "fused_change" in p["rivals_not_tested"]
    (beat,) = [q for q in p["precedences"] if q["status"] == "beats_reverse"]
    assert (beat["earlier"], beat["later"], beat["in_given_order"]) == ("voicing", "degemination", False)


def test_induction_record_is_q():
    rec = roundtrip(record_induction(Cascade("West").add("u > o / _ #"), PROTOS, REFL, held_out=0))
    assert rec["role"] == "q" and rec["payload"]["held_out"] == []


_OLD_CANDIDATE_KEYS = {"law", "pattern", "left", "right", "classes", "generality", "tied", "support",
                       "train_score", "held_out_score", "direction_prior"}
METATHESIS_P = {"a": "a s k a", "b": "u s k u", "c": "i s k o", "d": "a s p a", "e": "o s t a"}
METATHESIS_R = {"a": "a k s a", "b": "u k s u", "c": "i k s o", "d": "a p s a", "e": "o t s a"}
ALL_KINDS = ("substitution", "deletion", "insertion", "merged", "multi-segment")


def test_induction_record_with_defaults_keeps_the_1_0_fields():
    rec = roundtrip(record_induction(Cascade("West").add("u > o / _ #"), PROTOS, REFL, held_out=0))
    assert rec["schema_version"] == "1.0.0" and "options" not in rec["payload"]
    assert all(set(c) == _OLD_CANDIDATE_KEYS for c in rec["payload"]["candidates"])


def test_induction_record_carries_kinds_rivals_and_placement():
    rec = roundtrip(record_induction(Cascade("x"), METATHESIS_P, METATHESIS_R, held_out=0, kinds=ALL_KINDS,
                                     place=True, reorder=1))
    p = rec["payload"]
    assert rec["schema_version"] == "1.1.0"
    assert p["options"] == {"kinds": sorted(ALL_KINDS), "environments": ["classes"], "place": True,
                            "reorder": 1, "max_reorder": 8}
    cands = p["candidates"]
    first = cands[0]
    assert first["kind"] == "merged" and first["members"] and first["placement"]["position"] == 0
    assert first["placement"]["reordering"] is not None and first["placement"]["alt_rule"] is None
    # the class-wide metathesis and the run on s k each account for the same sets
    assert first["rivals"] and all(cands[r]["kind"] == "multi-segment" for r in first["rivals"])
    assert all(0 in cands[r]["rivals"] for r in first["rivals"])


def test_validation_rejects_same_kind_rivals():
    rec = record_induction(Cascade("x"), METATHESIS_P, METATHESIS_R, held_out=0, kinds=ALL_KINDS)
    bad = json.loads(json.dumps(rec))
    bad["payload"]["candidates"][0]["rivals"] = [1]
    bad["bundle_id"] = digest({k: v for k, v in bad.items() if k != "bundle_id"})
    assert any("another kind" in e for e in validate(bad))


def test_comparison_record():
    a = Hypothesis("A", PROTOS, {"West": WEST}, source="handbook")
    b = Hypothesis("B", PROTOS, {"West": Cascade("West")})
    rec = roundtrip(record_comparison([a, b], {s: {"West": f} for s, f in REFL.items()}))
    assert len(rec["inputs"]["hypotheses"]) == 2 and rec["payload"]["ablation"] == "one_law_at_a_time"


def test_validation_catches_violations():
    rec = record_chronology(WEST, PROTOS, REFL)
    bad = dict(rec, bundle_id="sha256:0")
    assert "bundle_id does not match the content" in validate(bad)
    bad = json.loads(json.dumps(rec))
    bad["payload"]["precedences"][0]["status"] = "established"
    errs = validate(bad)
    assert any("beats_reverse" in e for e in errs)
    bad = dict(rec, claim_record={})
    assert "alteruphono records carry no claim_record" in validate(bad)
    bad = dict(rec, watermarks=[])
    assert "missing not_for_claim watermark" in validate(bad)
    bad = dict(rec, role="hypothesis")
    assert any("role" in e for e in validate(bad))


def test_bundle_id_is_stable():
    assert record_cascade(WEST)["bundle_id"] == record_cascade(WEST)["bundle_id"]


def test_not_a_cascade():
    with pytest.raises(ValueError):
        cascade_from_record(record_audit(PROTOS, {"West": WEST}, {"cup": {"West": "k u p a"}}))
