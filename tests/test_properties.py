"""Property-based tests using hypothesis."""

import hypothesis.strategies as st
from hypothesis import given, settings

from alteruphono.features import get_system
from alteruphono.features.geometry import GEOMETRY


class TestDistanceProperties:
    def test_triangle_inequality_basic(self) -> None:
        """Feature distance satisfies triangle inequality for known features."""
        sys = get_system("ipa")
        sounds = ["p", "b", "t", "d", "k", "m", "n", "s", "a", "i", "u"]
        for a in sounds:
            for b in sounds:
                for c in sounds:
                    fa = sys.grapheme_to_features(a)
                    fb = sys.grapheme_to_features(b)
                    fc = sys.grapheme_to_features(c)
                    if fa and fb and fc:
                        d_ab = sys.sound_distance(fa, fb)
                        d_bc = sys.sound_distance(fb, fc)
                        d_ac = sys.sound_distance(fa, fc)
                        assert d_ac <= d_ab + d_bc + 1e-9, (
                            f"Triangle inequality violated: "
                            f"d({a},{c})={d_ac} > d({a},{b})={d_ab} + d({b},{c})={d_bc}"
                        )

    def test_distance_symmetry(self) -> None:
        """d(a,b) == d(b,a) for all sound pairs."""
        sys = get_system("ipa")
        sounds = ["p", "b", "t", "d", "k", "m", "n", "s", "a", "i", "u"]
        for a in sounds:
            for b in sounds:
                fa = sys.grapheme_to_features(a)
                fb = sys.grapheme_to_features(b)
                if fa and fb:
                    d_ab = sys.sound_distance(fa, fb)
                    d_ba = sys.sound_distance(fb, fa)
                    assert abs(d_ab - d_ba) < 1e-9, (
                        f"Asymmetry: d({a},{b})={d_ab} != "
                        f"d({b},{a})={d_ba}"
                    )


# TestNWAlignmentProperties moved to historia alongside alteruphono.comparative.
# TestScalarRoundtrip tested 1.x's `distinctive` feature system, removed in 2.0
# (docs/v2/DESIGN.md 3.4).


_GEO_FEATURES = [
    "voiced", "voiceless", "nasal", "lateral", "rounded",
    "unrounded", "close", "open", "front", "back",
]


class TestGeometryProperties:
    @given(
        a=st.sampled_from(_GEO_FEATURES),
        b=st.sampled_from(_GEO_FEATURES),
    )
    @settings(max_examples=50)
    def test_feature_distance_non_negative(self, a: str, b: str) -> None:
        """Feature distance is always >= 0."""
        d = GEOMETRY.feature_distance(a, b)
        assert d >= 0

    @given(
        a=st.sampled_from(_GEO_FEATURES),
        b=st.sampled_from(_GEO_FEATURES),
    )
    @settings(max_examples=50)
    def test_feature_distance_symmetric(self, a: str, b: str) -> None:
        """Feature distance is symmetric."""
        assert GEOMETRY.feature_distance(a, b) == GEOMETRY.feature_distance(b, a)
