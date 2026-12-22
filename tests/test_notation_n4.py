"""N4: the zero-or-more quantifier ``*``, beside ``+`` and ``?``.

Before N4, ``C*`` parsed as a grapheme named "C*", which matches nothing,
so a rule using it silently never applied. The Latin accent (Penny 2002
§2.3.1) is the motivating case: its environments count syllables from the
word's end over any number of consonants.
"""

import pytest

from alteruphono import parse_rule
from alteruphono.derivation import Cascade

LATIN_ACCENT = [
    ("V > @1[+stress] / # C* _ C* #", "monosyllable"),
    ("V[+long] > @1[+stress] / _ C* V C* #", "long penult"),
    ("V > @1[+stress] / _ C C+ V C* #", "penult closed by a cluster"),
    ("V > @1[+stress] / _ C[+long] V C* #", "penult closed by a geminate"),
    ("V > @1[+stress] / _ C* V[-long] C? V C* #", "antepenult before a light penult"),
    ("V > @1[+stress] / # C* _ C* V C* #", "disyllable"),
]


def accent():
    c = Cascade("latin-accent")
    for rule, name in LATIN_ACCENT:
        c.add(rule, id=name)
    return c


@pytest.mark.parametrize("latin,stressed", [
    ("m a l u s", "m ˈa l u s"),
    ("f r iː ɡ i d u s", "f r ˈiː ɡ i d u s"),
    ("b i b e r e", "b ˈi b e r e"),
    ("m o r d eː r e", "m o r d ˈeː r e"),
    ("s p iː r aː r e", "s p iː r ˈaː r e"),
    ("o k u l u s", "ˈo k u l u s"),
    ("o s", "ˈo s"),
    ("k a d e r e", "k ˈa d e r e"),
    ("k a t eː n a", "k a t ˈeː n a"),
    ("p u e l l a", "p u ˈe l l a"),
    ("k a p i t tː u", "k a p ˈi t tː u"),  # closed by a cluster ending in a geminate
])
def test_latin_accent(latin, stressed):
    assert " ".join(accent().derive(latin).output) == stressed


def test_star_parses_as_a_quantifier():
    assert str(parse_rule("V > e / # C* _")) == "V > e / # C* _"
    tok = parse_rule("V > e / # C* _").ante[1]
    assert type(tok).__name__ == "QuantifiedToken" and tok.quantifier == "*"


def test_star_matches_none_one_and_many():
    c = Cascade("t").add("a > e / # C* _")
    assert c.derive("a t a").output == ("e", "t", "a")
    assert c.derive("t a").output == ("t", "e")
    assert c.derive("s t r a").output == ("s", "t", "r", "e")
    assert c.derive("t a a").output == ("t", "e", "a")


def test_star_in_the_focus_is_greedy():
    c = Cascade("t").add("a C* > @1 / _ #")
    assert c.derive("p a").output == ("p", "a")
    c = Cascade("t").add("C* > :null: / V _ #")
    assert c.derive("p a n t").output == ("p", "a")


def test_star_backward():
    c = accent()
    forms = c.antecedents("m ˈa l u s").forms
    assert ("m", "a", "l", "u", "s") in forms
