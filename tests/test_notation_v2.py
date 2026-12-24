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
    "a > b / _ Hq[+long]",         # Hq is neither a class nor a known sound (N6: x[+long] is x so modified)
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


def test_simultaneous_law_takes_quantifiers():
    # N5: refused before; see test_notation_n5.py
    assert Law("C+ > :null: / _ # ; a > e").apply(("p", "a", "s", "t")) == ("p", "e")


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


# ---- a pause is not a word boundary ("##") -----------------------------------------

@pytest.mark.parametrize("form,expected", [
    ("k ɑː r # ɪ z", "k ɑː r # ɪ z"),   # before a word: linking r kept
    ("k ɑː r", "k ɑː"),                 # before a pause: lost
    ("ɪ z # k ɑː r", "ɪ z # k ɑː"),
])
def test_pause_matches_the_form_edges_only(form, expected):
    assert _d("r > :null: / _ ##", form) == expected


def test_single_boundary_still_matches_both():
    assert _d("r > :null: / _ #", "k ɑː r # ɪ z") == "k ɑː # ɪ z"
    assert _d("r > :null: / _ #", "k ɑː r") == "k ɑː"


def test_pause_at_the_left_edge():
    assert _d("k > g / ## _", "k a # k a") == "g a # k a"


def test_pause_in_the_rule_json():
    from alteruphono import _core
    _, tree = _core._native.parse_rule(_core.context(), "r > :null: / _ ##")
    assert '"pause":true' in tree
    _, tree = _core._native.parse_rule(_core.context(), "r > :null: / _ #")
    assert "pause" not in tree


def test_antecedents_keep_word_boundaries():
    # before the fix, any form with "#" inside had no antecedents at all
    c = Cascade("t").add("r > :null: / _ ##")
    assert [" ".join(f) for f in c.antecedents("k ɑː # ɪ z").forms] == ["k ɑː # ɪ z", "k ɑː # ɪ z r"]
    c = Cascade("t").add("{p|t|k} > {f|θ|x} / V # _")
    assert [" ".join(f) for f in c.antecedents("a # x a").forms] == ["a # k a", "a # x a"]


def test_antecedents_add_no_word_boundaries():
    # an edge the pattern matched is not made into a new word ("r # k ɑː")
    forms = [" ".join(f) for f in Cascade("t").add("r > :null: / _ #").antecedents("k ɑː").forms]
    assert forms == ["k ɑː", "k ɑː r"]


# ---- syllable onsets as a property of the language ----------------------------------

@pytest.mark.parametrize("rule,form,default,one", [
    ("p > x / _.coda", "u p j a", "u p j a", "u x j a"),           # Quechua up.ja
    ("k > u / _.coda", "b a k n a", "b a k n a", "b a u n a"),     # Hausa bak.na
    ("q > χ / _.coda", "s i n q a", "s i n q a", "s i n q a"),     # sin.qa either way
    ("q > χ / _.coda", "a t u q", "a t u χ", "a t u χ"),
    ("t > d / _.onset", "a t r a", "a d r a", "a t r a"),          # a.tra against at.ra
])
def test_max_onset(rule, form, default, one):
    assert " ".join(Cascade("t").add(rule).derive(form).output) == default
    assert " ".join(Cascade("t", max_onset=1).add(rule).derive(form).output) == one


def test_max_onset_keeps_word_initial_clusters():
    assert " ".join(Cascade("t", max_onset=1).add("t > d / _.onset").derive("t r a").output) == "d r a"


def test_max_onset_round_trips_and_validates():
    c = Cascade("q", max_onset=1).add("p > x / _.coda")
    assert Cascade.from_json(c.to_json()).max_onset == 1
    assert "max_onset" not in Cascade("q").to_dict()
    with pytest.raises(ValueError):
        Cascade("q", max_onset=0)


def test_max_onset_change_rebuilds():
    c = Cascade("q").add("p > x / _.coda")
    assert " ".join(c.derive("u p j a").output) == "u p j a"
    c.max_onset = 1
    assert " ".join(c.derive("u p j a").output) == "u x j a"
