"""Python tests for A3: probabilistic/optional/sporadic rules and uncertain distributions."""

from __future__ import annotations

import pytest

from alteruphono.derivation import Cascade, Law


def test_probabilistic_forward_and_polymorphic_input_distribution() -> None:
    cas = Cascade(
        "prob-rom",
        [
            Law("p > b / V _ V", id="len", optional=True, prob=0.7),
            Law("r > l / _ ... r", id="liq", sporadic=True, prob=0.2),
        ],
    )
    d = cas.derive_prob("a p a")
    assert d.probs[("a", "b", "a")] == pytest.approx(0.7, abs=1e-9)
    assert d.probs[("a", "p", "a")] == pytest.approx(0.3, abs=1e-9)
    assert d.map_form == ("a", "b", "a")
    assert 0.85 < d.entropy < 0.90

    # Polymorphic uncertain input (e.g. philological reading 60% a p a, 40% a b a)
    d2 = cas.derive_dist([("a p a", 0.6), ("a b a", 0.4)])
    assert d2.probs[("a", "b", "a")] == pytest.approx(0.82, abs=1e-9)
    assert d2.probs[("a", "p", "a")] == pytest.approx(0.18, abs=1e-9)

    # Combined 2-rule branching on p e r e g r i n u -> 4 outcomes summing to 1.0
    d4 = cas.derive_prob("a p e r a r a")
    assert len(d4) == 4
    assert sum(d4.probs.values()) == pytest.approx(1.0, abs=1e-9)
    assert d4.probs[("a", "b", "e", "r", "a", "r", "a")] == pytest.approx(0.7 * 0.8, abs=1e-9)
    assert d4.probs[("a", "b", "e", "l", "a", "r", "a")] == pytest.approx(0.7 * 0.2, abs=1e-9)


def test_posterior_scored_antecedents_with_optional_and_latent_laws() -> None:
    cas = Cascade("opt", [Law("p > b / V _ V", id="len", optional=True, prob=0.7)])
    post = cas.antecedents_prob("a b a")
    assert post.complete is True
    assert post.probs[("a", "b", "a")] == pytest.approx(1.0 / 1.7, abs=1e-6)
    assert post.probs[("a", "p", "a")] == pytest.approx(0.7 / 1.7, abs=1e-6)
    assert post.entropy > 0.95

    # Unlenited reflex still gets valid posterior (optional law skipped with prob 0.3)
    post_p = cas.antecedents_prob("a p a")
    assert post_p.probs[("a", "p", "a")] == pytest.approx(1.0, abs=1e-9)
    assert post_p.entropy == pytest.approx(0.0, abs=1e-9)

    # Works seamlessly with trace-licensed latent backward too (PIE laryngeals)
    pie = Cascade(
        "pie",
        [
            Law("e > a / h₂ _", id="col2"),
            Law("h₂ > :null:", id="loss"),
        ],
    )
    post_pie = pie.antecedents_prob("a k", allow_latents=True, max_latents=1)
    assert ("h₂", "e", "k") in post_pie.probs
    assert ("a", "k") in post_pie.probs
    assert sum(post_pie.probs.values()) == pytest.approx(1.0, abs=1e-9)
