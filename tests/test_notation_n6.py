"""N6: six tone faults found by histling's Sinitic cascades (Xiamen, Fuzhou).

1. A fusion onto a syllabic nasal dropped the tone: ``V ŋ > ŋ̍`` on ``ɔ⁵⁵ ŋ``
   gave ``ŋ̍``. Syllabic consonants now bear tone, so the N5 carry reaches them.
2. ``@1[tone_5]`` was ignored silently while ``V[tone_5]`` was a parse error.
   ``tone_N`` (one digit) is now Chao's short tone, written ``a⁵``, everywhere;
   a name of the ``tone_`` shape that is no contour is refused everywhere.
3. No tone pattern matched ``ŋ̍⁵⁵``: a syllabic consonant now carries the
   tone features its marks write.
4. ``i[tone_213]`` did not parse: a sound with a bracket is that sound so
   modified, matched by its features in any spelling.
5. ``V[...] > a`` dropped the vowel's tone: an equal-length rewrite now passes
   stress and tone position by position, as a fusion does, unless the source
   was matched as a literal (which states its marks).
6. An added tone was written ``a˨˦`` on a vowel but ``ŋ̌̍`` on a syllabic
   nasal: both now follow the same rule.
"""

import unicodedata

import pytest

from alteruphono import forward, parse_rule, parse_sequence
from alteruphono.derivation import Cascade, Law

ACUTE = "\u0301"


def _n(s):
    return unicodedata.normalize("NFD", s)


def _d(rule, form):
    return " ".join(Cascade("t").add(rule).derive(form).output)


def _f(rule, form):
    return " ".join(str(s) for s in forward(parse_sequence(form), parse_rule(rule)))


def _check(rule, form, expected):
    assert _n(_d(rule, form)) == _n(expected)
    assert _n(_f(rule, form)) == _n(expected)   # the same engine


def _feats(g):
    (s,) = parse_sequence(g)
    return s.features


# ---- 1. fusion onto a syllabic consonant ------------------------------------------

@pytest.mark.parametrize("rule,form,expected", [
    ("V ŋ > ŋ̍", "t ɔ⁵⁵ ŋ", "t ŋ̍⁵⁵"),               # before N6: t ŋ̍
    ("V m > m̩", "s a˧˩ m", "s m̩˧˩"),                 # in the source's style
    ("V ŋ > ŋ̍", "t ˈɔ ŋ", "t ˈŋ̍"),                   # stress too
    ("V ŋ > ŋ̍²⁴", "t ɔ⁵⁵ ŋ", "t ŋ̍²⁴"),              # the rule's own tone
    ("V ŋ > ŋ", "t ɔ⁵⁵ ŋ", "t ŋ"),                    # not syllabic: nothing bears it
])
def test_fusion_onto_syllabic(rule, form, expected):
    _check(rule, form, expected)


# ---- 2. one-digit tones ---------------------------------------------------------

def test_one_digit_tone_is_the_short_tone():
    assert {"tone_5", "H", "tone"} <= _feats("a⁵")
    assert "tone_55" not in _feats("a⁵")
    assert "tone_55" in _feats("a⁵⁵")
    assert {"tone_4", "H"} <= _feats("u⁴")
    assert "tone_2" in _feats("a²") and "L" in _feats("a²")
    assert "tone_55" in _feats("a˥")        # one Chao letter is the level tone, as IPA
    assert "tone_55" in _feats("a⁵⁵⁵")      # runs collapsed, as before


@pytest.mark.parametrize("rule,form,expected", [
    ("V[tone_5] > @1[tone_21]", "a⁵ a⁵⁵", "a²¹ a⁵⁵"),  # the short tone only
    ("V[tone_55] > @1[tone_21]", "a⁵ a⁵⁵", "a⁵ a²¹"),
    ("V[H] > @1[tone_21]", "a⁵ a⁵⁵", "a²¹ a²¹"),
    ("V > @1[tone_5]", "t a", "t a⁵"),                # before N6: t a (ignored)
    ("V > @1[tone_5]", "t a³¹", "t a⁵"),
    ("V > @1[tone_5]", "t a˧˩", "t a⁵"),              # written in digits whatever the source
    ("V > @1[tone_5]", "t á", "t a⁵"),
    ("V[tone_4] > @1[tone_44]", "t a⁴", "t a⁴⁴"),
    ("V[tone_5] > @1[-tone]", "p a⁵", "p a"),
])
def test_one_digit_tone_rules(rule, form, expected):
    _check(rule, form, expected)


@pytest.mark.parametrize("rule", [
    "V[tone_444] > e", "V > @1[tone_444]",            # not canonical
    "V[tone_6] > e", "V > @1[tone_6]", "V > @1[-tone_6]",   # no Chao level 6
    "V > @1[tone_]", "V > @1[tone_1234]",
])
def test_bad_tone_names_refused_everywhere(rule):
    with pytest.raises(ValueError):
        parse_rule(rule)


def test_modifier_and_match_agree():
    # the bug: a name a match refused, a modifier ignored
    for name in ("tone_5", "tone_4", "tone_1"):
        parse_rule(f"V[{name}] > e")
        parse_rule(f"V > @1[{name}]")


# ---- 3. tone on syllabic consonants ---------------------------------------------

def test_syllabic_consonant_features():
    assert {"syllabic", "tone_55", "H", "tone"} <= _feats("ŋ̍⁵⁵")
    assert {"syllabic", "tone_31", "falling"} <= _feats("m̩³¹")
    assert "stress" in _feats("ˈn̩")
    assert "tone" not in _feats("ŋ̍")
    assert "tone" not in _feats("ŋ⁵⁵")       # not syllabic: no tone, as for ś


@pytest.mark.parametrize("rule,form,expected", [
    ("[syllabic,tone_55] > x", "ŋ̍⁵⁵ ŋ̍²⁴", "x ŋ̍²⁴"),
    ("C[tone_55] > x", "ŋ̍⁵⁵", "x"),
    ("[nasal,tone_55] > x", "ŋ̍⁵⁵", "x"),
    ("[syllabic,H] > @1[tone_24]", "ŋ̍⁵⁵", "ŋ̍²⁴"),
    ("[syllabic,-tone] > x", "ŋ̍⁵⁵ ŋ̍", "ŋ̍⁵⁵ x"),
    ("V[tone_55] > x", "ŋ̍⁵⁵", "ŋ̍⁵⁵"),              # V is still vowels only
])
def test_tone_patterns_on_syllabic(rule, form, expected):
    _check(rule, form, expected)


# ---- 4. a sound with a feature bracket --------------------------------------------

@pytest.mark.parametrize("rule,form,expected", [
    ("i[tone_213] > e", "i²¹³ i˨˩˧ iː²¹³ i i²⁴", "e e iː²¹³ i i²⁴"),   # any spelling, these features only
    ("i[tone_213] > e[tone_213]", "i²¹³", "e˨˩˧"),
    ("i[tone_213] > @1[tone_21]", "i²¹³", "i²¹"),
    ("ɯ > i[tone_213]", "p ɯ", "p i˨˩˧"),
    ("V > a[-tone]", "p á", "p a"),
    ("á[-tone] > o", "p a á", "p o á"),             # a, written as á without its tone
    ("ŋ̍[tone_55] > m̩", "ŋ̍⁵⁵", "m̩"),
    ("x[+long] > h", "a xː x", "a h x"),
])
def test_sound_with_bracket(rule, form, expected):
    _check(rule, form, expected)


@pytest.mark.parametrize("rule", ["Hq[+long] > a", "i[nosuchfeature] > a", "i[tone_444] > a", "i[] > a"])
def test_sound_with_bracket_refused(rule):
    with pytest.raises(ValueError):
        parse_rule(rule)


def test_sound_with_bracket_backward():
    c = Cascade("t").add("i[tone_213] > e")
    assert c.derive("p i˨˩˧").output == ("p", "e")
    assert ("p", "i˨˩˧") in c.antecedents("p e").forms


# ---- 5. an equal-length rewrite carries stress and tone ---------------------------------

@pytest.mark.parametrize("rule,form,expected", [
    ("V[close,front] > a", "t i²¹³", "t a²¹³"),       # before N6: t a
    ("V > e", "p á", "p e" + ACUTE),
    ("V > e", "p ˈa", "p ˈe"),
    ("V > y / j _", "j u˥", "j y˥"),
    ("j V > j e", "j a³¹", "j e³¹"),
    ("V V > e o", "p á ì", "p e" + ACUTE + " o\u0300"),
    ("{V[open]|V[close-mid,back]} > {e|u}", "p a³¹ o⁵", "p e³¹ u⁵"),   # a set of patterns
    ("V > ŋ̍ / _ ŋ", "ɔ⁵⁵ ŋ", "ŋ̍⁵⁵ ŋ"),
    ("V+ > œ", "i²¹³", "œ²¹³"),                       # quantified
    # kept as written
    ("{á|é} > {a|e}", "p á", "p a"),                   # a literal states its marks
    ("ˈa > a", "p ˈa", "p a"),
    ("V > é", "p a³¹", "p e" + ACUTE),                 # the rule's own tone
    ("V > a[-tone]", "p a³¹", "p a"),                  # stated: no tone
    ("V C > e @1", "p á n", "p e a" + ACUTE),          # continued by a back-reference
    ("V > j", "p á", "p j"),                           # not a tone-bearer
    ("V > e o", "p á", "p e o"),                       # one to two: not aligned, two written
])
def test_aligned_carry(rule, form, expected):
    _check(rule, form, expected)


def test_aligned_carry_in_simultaneous_law():
    assert _d("V[close] > e ; V[open] > o", "p i²¹³ a³¹") == "p e²¹³ o³¹"
    assert " ".join(Law("V[close] > e ; V[open] > o").apply(("p", "i²¹³", "a³¹"))) == "p e²¹³ o³¹"


def test_literal_in_fusion_states_its_marks():
    # N6 applies the literal rule to fusion too: ˈa ɯ > e removes the stress
    _check("ˈa ɯ > e", "p ˈa ɯ", "p e")
    _check("V ɯ > e", "p ˈa ɯ", "p ˈe")               # N5, unchanged


# ---- 6. rendering of an added tone ------------------------------------------------

@pytest.mark.parametrize("rule,form,expected", [
    # an untoned sound: a number in Chao letters, a name as a diacritic, vowel or not
    ("V > @1[tone_24]", "t a", "t a˨˦"),
    ("[syllabic] > @1[tone_24]", "ŋ̍", "ŋ̍˨˦"),       # before N6: ŋ̌̍
    ("V > @1[rising]", "t a", "t a\u030c"),
    ("[syllabic] > @1[rising]", "ŋ̍", "ŋ\u030c\u030d"),   # the diacritic on the first letter
    # a toned sound keeps its own style
    ("V > @1[tone_24]", "t a³¹", "t a²⁴"),
    ("[syllabic] > @1[tone_24]", "ŋ̍⁵⁵", "ŋ̍²⁴"),
    ("V > @1[tone_24]", "t a˧˩", "t a˨˦"),
    ("V > @1[tone_24]", "t á", "t a\u030c"),
    # a short tone has only the digit
    ("V > @1[tone_5]", "t a˧˩", "t a⁵"),
    ("V[tone_5] > @1[tone_24]", "t a⁵", "t a²⁴"),
])
def test_added_tone_rendering(rule, form, expected):
    _check(rule, form, expected)
