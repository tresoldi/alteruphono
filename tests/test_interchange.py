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
