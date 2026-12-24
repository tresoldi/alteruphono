"""N5: three silent failures found by a Sinitic cascade (Qieyun to Beijing).

1. A fusion dropped the tone: ``j V > y`` on ``j u˥`` gave ``y``. A focus of
   two or more segments rewritten as fewer now passes the stress and tone of
   the vowels it removes to the one vowel the rule writes without them.
2. The spellings tʂ, tʂʰ, dʐ had no features, so ``[voiceless]`` never matched
   tʂʰ. They now read as ʈʂ, ʈʂʰ, ɖʐ. ``watch_featureless`` reports any
   featureless sound a feature pattern was tested against.
3. A simultaneous law refused quantified rules (``C*``). It now takes them.
"""

import warnings

import pytest

from alteruphono import (
    FeaturelessWarning,
    forward,
    parse_rule,
    parse_sequence,
    watch_featureless,
)
from alteruphono.derivation import Cascade, Law


def _d(rule, form):
    return " ".join(Cascade("t").add(rule).derive(form).output)


def _f(rule, form):
    return " ".join(str(s) for s in forward(parse_sequence(form), parse_rule(rule)))


# ---- 1. fusion keeps stress and tone -----------------------------------------------

ACUTE, GRAVE = "\u0301", "\u0300"

FUSION = [
    ("j V > y", "k j u˥", "k y˥"),
    ("j V[close,back,rounded] > y", "k j u˥˩", "k y˥˩"),
    ("j V > y", "k j u³⁵", "k y³⁵"),
    ("j V > y", "k j ú", "k y" + ACUTE),                # written in the source's style
    ("V V > e", "p ˈa i", "p ˈe"),                       # stress
    ("V V > e", "p á ì", "p e" + ACUTE),                 # nucleus: the more open vowel
    ("V V > e", "p á ˈì", "p ˈe" + GRAVE),               # nucleus: the stressed vowel
    ("V C > o", "p á n", "p o" + ACUTE),
    ("V V > :null: e", "p á i", "p e" + ACUTE),
    ("j V+ > y", "k j u˥", "k y˥"),                      # quantified
    ("j V+ > y", "k j u˥ a˥˩", "k y˥˩"),                 # two toned: the more open
    ("{j|w} V > {y|ɥ}", "k j u˥", "k y˥"),               # a set's choice is written
]

KEPT_AS_WRITTEN = [
    # N6: an equal-length rewrite now carries position by position
    # (tests/test_notation_n6.py); N5 gave "p e", "j y" and "p e o u"
    ("V > e", "p á", "p e" + ACUTE),
    ("V > y / j _", "j u˥", "j y˥"),
    ("j V > ý", "k j u˥˩", "k y" + ACUTE),      # the rule's own tone
    ("j V > @2[front]", "k j u˥", "k y˥"),      # a back-reference keeps its own
    ("j V > w", "k j u˥", "k w"),               # no vowel written
    ("V V > e o", "p á i u", "p e" + ACUTE + " o u"),   # N6: aligned, á to e
    ("V V n > e o", "p á i n", "p e o"),        # fewer, but two vowels written: no choice made
    ("V V > e", "p a i", "p e"),
    ("j u > y", "k j u˥", "k j u˥"),            # a literal does not match a toned vowel
]


@pytest.mark.parametrize("rule,form,expected", FUSION + KEPT_AS_WRITTEN)
def test_fusion(rule, form, expected):
    import unicodedata

    nfd = unicodedata.normalize("NFD", expected)
    assert unicodedata.normalize("NFD", _d(rule, form)) == nfd
    assert unicodedata.normalize("NFD", _f(rule, form)) == nfd   # the same engine


def test_fusion_features():
    out = Cascade("t").add("j V > y").derive("k j u˥˩").output
    (y,) = parse_sequence(out[1])
    assert {"vowel", "front", "rounded", "tone_51", "falling"} <= y.features


def test_fusion_in_simultaneous_law():
    assert _d("j V > y ; a > e", "k j u˥ a") == "k y˥ e"


# ---- 2. tʂ-type spellings ---------------------------------------------------------

@pytest.mark.parametrize("spelling,ipa", [
    ("tʂ", "ʈʂ"), ("tʂʰ", "ʈʂʰ"), ("dʐ", "ɖʐ"), ("t͡ʂ", "ʈʂ"), ("tʂʷ", "ʈʂʷ"),
])
def test_retroflex_affricate_spellings(spelling, ipa):
    (a,) = parse_sequence(spelling)
    (b,) = parse_sequence(ipa)
    assert a.features == b.features and a.features
    assert a.grapheme == spelling


@pytest.mark.parametrize("rule,form,expected", [
    ("[voiceless] > x", "tʂʰ a", "x a"),
    ("[voiced] > x", "dʐ a", "x a"),
    ("C[+aspirated] > @1[-aspirated] / _ a", "tʂʰ a", "ʈʂ a"),  # rendered from the features
])
def test_retroflex_affricates_match(rule, form, expected):
    assert _d(rule, form) == expected


def test_mismatched_voicing_is_not_an_affricate():
    (s,) = parse_sequence("tʐ")
    assert "affricate" not in s.features


def test_watch_featureless():
    c = Cascade("t").add("[voiceless] > x")
    with warnings.catch_warnings():
        warnings.simplefilter("error")
        assert c.derive("Hq a").output == ("Hq", "a")   # off by default: silent
    with pytest.warns(FeaturelessWarning, match="Hq"), watch_featureless() as seen:
        assert c.derive("Hq a Hq p").output == ("Hq", "a", "Hq", "x")
    assert seen.graphemes == ("Hq",)
    with watch_featureless(warn=False) as seen:
        Cascade("t").add("Hq > y").derive("Hq")       # a literal is not a feature test
    assert seen.graphemes == ()


def test_watch_featureless_nested():
    c = Cascade("t").add("V > e")
    with watch_featureless(warn=False) as outer:
        with watch_featureless(warn=False) as inner:
            c.derive("Hq")
        c.derive("Zq")
    assert inner.graphemes == ("Hq",)
    assert outer.graphemes == ("Hq", "Zq")


# ---- 3. quantified rules in a simultaneous law --------------------------------------

@pytest.mark.parametrize("law,form,expected", [
    ("a > e / # C* _ ; o > u", "s t a o", "s t e u"),
    ("C+ > :null: / _ # ; a > e", "p a s t", "p e"),
    ("a > e ; C+ > x / _ #", "p a s t", "p e x"),
    # the first rule that matches at a position rewrites
    ("C* a > ã ; t > ð", "t a t", "a\u0303 ð"),          # output written decomposed
    ("t > ð ; C* a > ã", "t a t", "ð a\u0303 ð"),             # C* matches none before a
])
def test_simultaneous_quantified(law, form, expected):
    assert _d(law, form) == expected
    assert " ".join(Law(law).apply(tuple(form.split()))) == expected


def test_simultaneous_quantified_is_not_sequential():
    # in sequence the first feeds the second; simultaneously it does not
    seq = Cascade("s").add("C+ > :null: / _ #").add("a > ã / _ #")
    sim = Cascade("m").add("C+ > :null: / _ # ; a > ã / _ #")
    assert seq.derive("p a s t").output == ("p", "a\u0303")
    assert sim.derive("p a s t").output == ("p", "a")


def test_simultaneous_quantified_antecedents():
    # each rule undone in turn, verified forward (a deletion is not undone:
    # backward cannot invent what C+ removed)
    c = Cascade("m").add("C+ > :null: / _ # ; a > e")
    assert c.antecedents("p e").forms == (("p", "a"), ("p", "e"))
