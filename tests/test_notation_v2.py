"""Notation added in 2.0 for forms 1.x refused or silently never matched.

Each block is one gap that the histling casebook's drafters hit (casebook
REVIEW.md, "Gaps in the engine and notation"). 1.x behaviour on rules that
already worked is pinned elsewhere (test_forward, test_simultaneous, the
parity harness); these tests only cover the added notation.
"""
import unicodedata

import pytest

import alteruphono as a
from alteruphono.derivation import Cascade, Law


def _f(seq, rule):
    return " ".join(str(x) for x in a.forward(a.parse_sequence(seq), a.parse_rule(rule)))


def _d(rule, form):
    return " ".join(Cascade("t").add(rule).derive(form).output)


# ---- insertion ---------------------------------------------------------------

@pytest.mark.parametrize("rule,form,expected", [
    (":null: > u / f _ r", "f r e n t e", "f u r e n t e"),   # anaptyxis
    (":null: > v / # _ ə", "ə k ə", "v ə k ə"),               # prothesis
    (":null: > e / # _ s C", "s t a", "e s t a"),             # Romance e-prothesis
    (":null: > p / m _ r", "a m r a", "a m p r a"),           # epenthetic stop
    (":null: > ə / C _ #", "a t", "a t ə"),                    # paragoge
])
def test_insertion(rule, form, expected):
    assert _d(rule, form) == expected


def test_insertion_reads_the_input_simultaneously():
    # one insertion per site, never fed by its own output
    assert _d(":null: > ə / C _ C", "a p t k a") == "a p ə t ə k a"


def test_insertion_antecedents():
    assert Cascade("t").add(":null: > u / f _ r").antecedents("f u r e n t e").forms == (
        ("f", "r", "e", "n", "t", "e"),
        ("f", "u", "r", "e", "n", "t", "e"),
    )


# ---- back-reference inside the match ------------------------------------------

@pytest.mark.parametrize("rule,form,expected", [
    ("V C @2 > @1 @2", "a t t a", "a t a"),          # degemination
    ("V C @2 > @1 @2", "a t k a", "a t k a"),        # not a geminate
    ("C @1 > @1", "a s s a p p", "a s a p"),         # @1: the first token
    ("C @1[+long] > @2", "a t tː a", "a tː a"),      # modified back-reference
])
def test_backreference_in_match(rule, form, expected):
    assert _d(rule, form) == expected


# ---- feature bundles as patterns ------------------------------------------------

@pytest.mark.parametrize("rule,form,expected", [
    ("a > ʌ / _ [-voice]", "a t", "ʌ t"),
    ("a > ʌ / _ [-voice]", "a d", "a d"),
    ("a > ʌ / _ C[-voice]", "a t", "ʌ t"),
    ("a > aː / _ C[+long]", "a tː", "aː tː"),
    ("a > aː / _ C[+long]", "a t", "a t"),
    ("[+stop,-voice] > @1[+voiced] / V _ V", "a t a k a", "a d a ɡ a"),
    ("V[+front] > i / _ #", "k e", "k i"),
    ("V[-front] > u / _ #", "k o", "k u"),
])
def test_feature_bundles(rule, form, expected):
    assert _d(rule, form) == expected


@pytest.mark.parametrize("rule", [
    "a > b / _ [nosuchfeature]",   # unknown feature: refused, never a silent no-match
    "a > b / _ x[+long]",          # x is not a class
    "a > b / _ [+]",
])
def test_feature_bundles_refused(rule):
    with pytest.raises(ValueError):
        a.parse_rule(rule)


# ---- syllable position on the focus ---------------------------------------------

@pytest.mark.parametrize("rule,form,expected", [
    ("C > :null: / _.coda", "a t", "a"),
    ("C > :null: / _.coda", "a t a", "a t a"),         # t is an onset
    ("C > :null: / _.coda", "p a s t a", "p a t a"),   # s is a coda
    ("S > @1[+voiced] / _.onset", "p a t", "b a t"),
])
def test_focus_syllable_position(rule, form, expected):
    assert _d(rule, form) == expected


# ---- simultaneous laws and sets of sequences ------------------------------------

def test_set_of_sequences():
    assert _d("{n k|š k} > {h k|s k}", "a n k a š k") == "a h k a s k"


def test_set_of_sequences_with_context():
    assert _d("{n k|š k} > {h k|s k} / V _", "n k a n k a š k") == "n k a h k a s k"


def test_set_of_sequences_must_correspond():
    with pytest.raises(ValueError):
        Law("{n k|š k} > {h k|s k|x k}")


def test_simultaneous_law_is_not_sequential():
    # a feeding order run sequentially: aː > eː feeds eː > iː
    seq = Cascade("seq").add("aː > eː").add("eː > iː")
    sim = Cascade("sim").add("aː > eː ; eː > iː")
    assert seq.derive("n aː m").output == ("n", "iː", "m")
    assert sim.derive("n aː m").output == ("n", "eː", "m")
    assert sim.derive("m eː t").output == ("m", "iː", "t")


def test_simultaneous_law_antecedents_invert_it():
    gvs = Cascade("gvs").add("iː > əɪ ; eː > iː ; aː > eː")
    assert gvs.antecedents("m iː t").forms == (("m", "eː", "t"),)
    assert gvs.antecedents("n eː m iː").forms == (("n", "aː", "m", "eː"),)


def test_law_rules_and_apply():
    law = Law("{n k|š k} > {h k|s k}")
    assert law.rules == ("n k > h k", "š k > s k")
    assert law.apply(("a", "š", "k")) == ("a", "s", "k")
    assert Law("e > i ; o > u").rules == ("e > i", "o > u")
    assert Law("p > b / V _ V").rules == ("p > b / V _ V",)


def test_simultaneous_law_refuses_quantifiers():
    with pytest.raises(ValueError):
        Law("C+ > :null: / _ # ; a > e")


# ---- graphemes outside the feature system ---------------------------------------

@pytest.mark.parametrize("rule,form,expected", [
    ("t > ɾ / V _ V", "aɪ t ə", "aɪ ɾ ə"),     # a diphthong is a vowel
    ("t > ɾ / V _ V", "a t ɚ", "a ɾ ɚ"),       # ɚ is ə˞
    ("t > ɾ / V _ V", "a t á", "a ɾ á"),       # an accent does not unclass a vowel
    ("C > :null: / _ #", "a h₃", "a"),          # an index digit does not unclass h
])
def test_unknown_graphemes_classed(rule, form, expected):
    # forms come back decomposed (NFD), as they always have
    assert unicodedata.normalize("NFC", _d(rule, form)) == expected


def test_unknown_grapheme_stays_unclassed():
    # nothing to fall back on: no features, as in 1.x
    assert _d("C > :null: / _ #", "a H") == "a H"


# ---- boundaries inside a form ----------------------------------------------------

def test_internal_boundary_kept():
    assert _d("k > g / m # _", "a m # k a") == "a m # g a"


def test_internal_boundary_blocks_word_internal_rule():
    # "V _ V" does not see across the boundary
    assert _d("t > d / V _ V", "a t # a") == "a t # a"


def test_outer_boundaries_still_trimmed():
    assert Cascade("t").add("p > b").derive("# a p a #").output == ("a", "b", "a")


# ---- the prestop place copy is already notation ----------------------------------

def test_prestop_copies_place():
    assert _d("N > @1[-nasal,+stop] @1 / V _ V", "a m a n a ŋ a") == "a b m a d n a ɡ ŋ a"
