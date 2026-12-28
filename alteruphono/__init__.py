"""AlteruPhono — Historical linguistics sound change library."""

from __future__ import annotations

__version__ = "2.0.0"

from alteruphono._core import (
    FeaturelessReport,
    FeaturelessWarning,
    version_info,
    watch_featureless,
)
from alteruphono import _core as _ap_core


def diagnose_rule(rule: str, *, model: object | None = None) -> dict[str, object]:
    """Diagnose a sound-change rule's naturalness, telescoping, and uncertainty.

    Optionally accepts a loaded ``alteruphono.model.ChangeModel`` (e.g. from a
    ``cms`` pack) to Bayesian-update the typological prior with empirical rates.
    """
    mcap = (
        getattr(model, "_model", getattr(model, "_handle", model))
        if model is not None
        else None
    )
    return dict(_ap_core._native.diagnose_rule(_ap_core.context(), rule, mcap))
from alteruphono.backward import backward
from alteruphono.forward import forward
from alteruphono.match import match_pattern
from alteruphono.parser import parse_rule, parse_sequence
from alteruphono.types import (
    BackRefToken,
    Boundary,
    BoundaryToken,
    ChoiceToken,
    EmptyToken,
    FocusToken,
    MatchResult,
    NegationToken,
    QuantifiedToken,
    Rule,
    SegmentToken,
    SetToken,
    Sound,
    SyllableCondToken,
)

__all__ = [
    "__version__",
    "version_info",
    # Primitives
    "Sound",
    "Boundary",
    # Tokens
    "SegmentToken",
    "BoundaryToken",
    "BackRefToken",
    "EmptyToken",
    "ChoiceToken",
    "SetToken",
    "FocusToken",
    "QuantifiedToken",
    "SyllableCondToken",
    "NegationToken",
    # Rule & result
    "Rule",
    "MatchResult",
    # Functions
    "parse_rule",
    "parse_sequence",
    "match_pattern",
    "forward",
    "backward",
    "diagnose_rule",
    # Diagnostics
    "watch_featureless",
    "FeaturelessReport",
    "FeaturelessWarning",
]
