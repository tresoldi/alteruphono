"""Tests for correspondence-set reconstruction method version 5 (docs/v2/bench/v5-prereg.md)."""

from __future__ import annotations

import warnings

import pytest

from alteruphono.comparative import ComparativeAnalysis, reconstruct_proto
from alteruphono.comparative.correspondence import (
    DEFAULT_VERSION,
    ChangeCosts,
    _pair_score,
    align_forms,
    column_environments,
    reconstruct_by_columns,
    reconstruct_by_correspondences,
    versioned,
)


def test_default_is_version_5() -> None:
    assert DEFAULT_VERSION == 5
    c = ChangeCosts()
    assert (c.presence, c.members, c.pooling, c.align) == (
        "counted",
        "gap-free",
        "recurrent",
        "affine",
    )
    assert c == versioned(None, 5)
    # Explicit earlier options preserve their pre-v5 meaning byte-for-byte
    assert ChangeCosts(presence="weighted") == versioned(None, 1)
    assert ChangeCosts(presence="counted") == versioned(None, 2)
    assert ChangeCosts(presence="counted-blocks") == versioned(None, 3)
    assert ChangeCosts(members="gap-free") == versioned(None, 4)
    assert ChangeCosts(presence="counted", members="gap-free") == versioned(None, 4)
    for v in (1, 2, 3, 4):
        cv = versioned(None, v)
        assert cv.pooling == "legacy"
        assert cv.align == "linear"


def test_hapax_head_cannot_hijack_sparse_correspondence() -> None:
    """A one-off hapax with all languages present must not override a recurrent correspondence."""
    tree = (("A", "B"), ("C", "D"))
    forms = {
        # Regular *w -> w in A, B, C, D (missing A in 3 sets, so present=3, support=3)
        "r1": {"B": ["w", "a"], "C": ["w", "a"], "D": ["w", "a"]},
        "r2": {"B": ["w", "e"], "C": ["w", "e"], "D": ["w", "e"]},
        "r3": {"B": ["w", "o"], "C": ["w", "o"], "D": ["w", "o"]},
        # One-off hapax with all 4 languages where A, C have v and B, D have w (present=4, sup=1)
        "hapax": {"A": ["v", "u"], "B": ["w", "u"], "C": ["v", "u"], "D": ["w", "u"]},
        # Sparse set in B, D only: should NOT get turned into *v by the hapax!
        "sparse": {"B": ["w", "i"], "D": ["w", "i"]},
    }
    costs = ChangeCosts(system_name="ipa")
    an5 = reconstruct_by_correspondences(forms, tree, costs, version=5, plain=True)
    assert an5.proto_forms["sparse"][0] == "w"


def test_conflicting_ambiguous_heads_are_not_forced() -> None:
    """When two recurrent heads have conflicting protos, an ambiguous sparse set keeps its own."""
    tree = (("A", "B"), ("C", "D"))
    forms = {
        # Recurrent Head 1: (f, f, p, p) -> *p (support 3)
        "p1": {"A": ["f", "a"], "B": ["f", "a"], "C": ["p", "a"], "D": ["p", "a"]},
        "p2": {"A": ["f", "e"], "B": ["f", "e"], "C": ["p", "e"], "D": ["p", "e"]},
        "p3": {"A": ["f", "o"], "B": ["f", "o"], "C": ["p", "o"], "D": ["p", "o"]},
        # Recurrent Head 2: (f, f, f, f) -> *f (support 2)
        "f1": {"A": ["f", "u"], "B": ["f", "u"], "C": ["f", "u"], "D": ["f", "u"]},
        "f2": {"A": ["f", "i"], "B": ["f", "i"], "C": ["f", "i"], "D": ["f", "i"]},
        # Sparse set in A, B only: fits both *p and *f; v5 must not force it to *p
        "sp": {"A": ["f", "a", "n"], "B": ["f", "a", "n"]},
    }
    costs = ChangeCosts(system_name="ipa")
    an4 = reconstruct_by_correspondences(forms, tree, costs, version=4, plain=True)
    an5 = reconstruct_by_correspondences(forms, tree, costs, version=5, plain=True)
    assert an4.proto_forms["sp"][0] == "p"  # v4 forces higher-support head
    assert an5.proto_forms["sp"][0] == "f"  # v5 leaves conflicting ambiguous correspondence unforced


def test_tone_awareness_and_environments() -> None:
    """Under v5, Chao tone tokens are not treated as consonants and do not trigger VK clusters."""
    c4 = versioned(ChangeCosts(system_name="ipa"), 4)
    c5 = versioned(ChangeCosts(system_name="ipa"), 5)
    assert c5.is_tone("²¹")
    assert c5.is_tone("˥˩")
    assert c5.is_tone("55")
    assert not c5.is_tone("t")
    assert not c5.is_tone("a")

    # Alignment scoring: tones prefer aligning with tones over consonants
    assert _pair_score("²¹", "55", c5) == 0.5
    assert _pair_score("²¹", "t", c5) == -2.0
    assert c5.cost("²¹", "t") == c5.cv
    assert c5.cost("²¹", "55") == c5.floor
    # v4 preserves legacy behavior
    assert _pair_score("²¹", "55", c4) == -1.0

    # Environments: tone column gets "T" and does not make adjacent C+tone into a cluster VK
    aligned = {"A": ["p", "a", "²¹", "t"], "B": ["p", "a", "55", "t"]}
    env4 = column_environments(aligned, c4)
    env5 = column_environments(aligned, c5)
    assert "K" in env4[1]  # v4 mistakenly saw tone+t as a consonant cluster!
    assert env5[2] == "T"
    assert "K" not in env5[1]


def test_affine_gap_keeps_affix_contiguous() -> None:
    """Affine gaps prefer one contiguous gap run over split single-segment gaps."""
    c5 = versioned(ChangeCosts(system_name="ipa"), 5)
    tree = ("A", "B")
    forms = {"A": ["k", "a", "t", "a"], "B": ["k", "a", "t", "a", "s", "i"]}
    al = align_forms(forms, c5, tree)
    gaps_a = [s == "" for s in al["A"]]
    runs = sum(1 for i, g in enumerate(gaps_a) if g and (i == 0 or not gaps_a[i - 1]))
    assert runs == 1
    assert al["A"] == ["k", "a", "t", "a", "", ""]


def test_v1_to_v4_unchanged() -> None:
    """Versions 1-4 remain selectable and reject invalid pooling/align values."""
    with pytest.raises(ValueError, match="pooling"):
        ChangeCosts(pooling="invalid")
    with pytest.raises(ValueError, match="align"):
        ChangeCosts(align="invalid")
    forms = {"A": ["p", "a", "t", "a"], "B": ["p", "a", "d", "a"], "C": ["p", "a", "t", "a"]}
    tree = (("A", "B"), "C")
    for v in (1, 2, 3, 4, 5):
        out = reconstruct_by_columns(forms, tree, ChangeCosts(system_name="ipa"), version=v, plain=True)
        assert out == ["p", "a", "t", "a"]


def test_legacy_comparative_deprecation_warnings() -> None:
    with warnings.catch_warnings(record=True) as rec:
        warnings.simplefilter("always")
        reconstruct_proto({"A": ["p", "a"], "B": ["p", "a"]})
        ComparativeAnalysis()
    assert any(issubclass(w.category, DeprecationWarning) for w in rec)
    assert len([w for w in rec if issubclass(w.category, DeprecationWarning)]) >= 2
