"""Python tests for A1: non-local `...` contexts, syllable openness/stress, and tonogenesis."""

from __future__ import annotations

from alteruphono import backward, forward, parse_rule, parse_sequence
from alteruphono.derivation import Cascade, Law


def _fwd(seq: str, rule: str) -> str:
    return " ".join(str(x) for x in forward(parse_sequence(seq), parse_rule(rule)))


def _bwd(seq: str, rule: str) -> set[str]:
    return {" ".join(str(x) for x in c) for c in backward(parse_sequence(seq), parse_rule(rule))}


def test_nonlocal_grassmann_dahl_liquid_harmony() -> None:
    grassmann = "C[+aspirated] > @1[-aspirated] / _ ... C[+aspirated]"
    assert _fwd("# tʰ i tʰ eː m i #", grassmann) == "# t i tʰ eː m i #"
    assert _fwd("# tʰ eː m i #", grassmann) == "# tʰ eː m i #"
    assert "# tʰ i tʰ eː m i #" in _bwd("# t i tʰ eː m i #", grassmann)

    dahl = "k > ɣ / _ ... C[-voiced]"
    assert _fwd("# k e k a #", dahl) == "# ɣ e k a #"
    assert _fwd("# k e g a #", dahl) == "# k e g a #"
    assert "# k e k a #" in _bwd("# ɣ e k a #", dahl)

    liq = "r > l / _ ... r"
    assert _fwd("# p e r e g r i n u #", liq) == "# p e l e g r i n u #"
    assert "# p e r e g r i n u #" in _bwd("# p e l e g r i n u #", liq)

    vh = "a > e / e ... _"
    assert _fwd("# e k t a #", vh) == "# e k t e #"
    assert "# e k t a #" in _bwd("# e k t e #", vh)


def test_morpheme_blocked_nonlocal() -> None:
    cas = Cascade(
        "mb-nonlocal",
        [Law("r > l / _ ... r", id="liq", block_morpheme=True), Law("+ > :null:", id="fuse")],
    )
    assert cas.derive("p e r + r i").output == ("p", "e", "r", "r", "i")
    assert cas.derive("p e r i r i").output == ("p", "e", "l", "i", "r", "i")


def test_syllable_open_closed_stressed_predicates() -> None:
    assert _fwd("# p ˈɛ d e #", "ˈɛ > j ˈe / _.open.stressed") == "# p j ˈe d e #"
    assert _fwd("# f ˈɛ r r o #", "ˈɛ > j ˈe / _.open.stressed") == "# f ˈɛ r r o #"
    assert _fwd("# k aː r t a #", "aː > a / _.closed") == "# k a r t a #"
    assert _fwd("# k aː r a #", "aː > a / _.closed") == "# k aː r a #"
    assert _fwd("# ˈa m a #", "V[+open] > ə / _.unstressed") == "# ˈa m ə #"

    cas = Cascade("it", [Law("ˈɛ > j ˈe / _.open.stressed", id="diph")])
    ants = cas.antecedents("p j ˈe d e")
    assert ("p", "ˈɛ", "d", "e") in ants.forms


def test_tonogenesis_and_yin_yang_register_split() -> None:
    cas = Cascade(
        "sinitic-tono",
        [
            Law("V[+tone_55] > @1[+tone_21] / C[+voiced] _", id="yang-reg"),
            Law("{b|d|g} > {p|t|k}", id="devoice"),
            Law("V > @1[+rising] / _ ʔ", id="glottal-rise"),
            Law("V > @1[+falling] / _ h", id="fric-fall"),
            Law("ʔ|h > :null:", id="coda-loss"),
        ],
    )
    assert cas.derive("b a⁵⁵").output == ("p", "a²¹")
    assert cas.derive("p a⁵⁵").output == ("p", "a⁵⁵")
    assert ("b", "a⁵⁵") in cas.antecedents("p a²¹").forms
    assert ("p", "a", "ʔ") in cas.antecedents("p ǎ", allow_latents=True).forms
    assert ("p", "a", "h") in cas.antecedents("p â", allow_latents=True).forms
