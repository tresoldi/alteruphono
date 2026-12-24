"""Notation N3: stress, tone, and morphological conditioning (docs/guide.md 2.5)."""

import unicodedata

import pytest

from alteruphono.derivation import Cascade, Law, check


def nfc(text):
    return unicodedata.normalize("NFC", text)


def d(rule, form, **kw):
    """the output, composed (forms are kept decomposed, as merkmal reads them)"""
    return nfc(" ".join(Cascade("t").add(rule).derive(form, **kw).output))


def back(rule, form, **kw):
    return {nfc(" ".join(f)) for f in Cascade("t").add(rule).antecedents(form, **kw).forms}


# ---- stress -----------------------------------------------------------------


def test_stress_is_written_on_the_vowel_and_matched_as_a_feature():
    assert d("V[+stress] > @1[+close]", "p ˈa t a") == "p ˈi t a"
    assert d("V[-stress] > ə / _ #", "p ˈa t a") == "p ˈa t ə"


def test_stress_can_be_assigned_and_removed():
    assert d("V > @1[+stress] / # C? _", "p a t a") == "p ˈa t a"
    assert d("V[+stress] > @1[-stress]", "p ˈa") == "p a"
    assert d("V > @1[+secondary_stress]", "a") == "ˌa"


def test_stress_survives_a_quality_change():
    assert d("V > @1[+close] / _ #", "p ˈa") == "p ˈi"


def test_unstressed_vowel_class_excludes_stressed():
    # Verner's environment: a voiceless fricative after an unstressed vowel
    assert d("f > v / V[-stress] _", "a f ˈa") == "a v ˈa"
    assert d("f > v / V[-stress] _", "ˈa f a") == "ˈa f a"


def test_stress_backward():
    assert back("V > @1[+stress] / # C? _", "p ˈa t a") == {"p a t a", "p ˈa t a"}


def test_stress_mark_on_a_consonant_is_not_read():
    # the mark goes on the vowel; "ˈka" stays one unknown sound, as in 1.x
    assert d("V[+stress] > X", "ˈk a") == "ˈk a"


# ---- tone -------------------------------------------------------------------


@pytest.mark.parametrize("form", ["á", "a˦", "a⁴⁴"])
def test_high_tone_read_from_diacritic_letters_and_digits(form):
    assert d("V[H] > X", form) == "X"
    assert d("V[tone_44] > X", form) == "X"
    assert d("V[L] > X", form) == form


def test_contours_are_canonical():
    for form in ["a˥˩", "a⁵¹"]:
        assert d("V[tone_51] > X", form) == "X"
        assert d("V[falling] > X", form) == "X"
    assert d("V[tone_214] > X", "a²¹⁴") == "X"
    assert d("V[rising] > X", "ǎ") == "X"


def test_tone_is_written_as_the_form_wrote_it():
    assert d("V[H] > @1[L]", "m á") == "m à"
    assert d("V[tone_51] > @1[tone_53]", "m a˥˩") == "m a˥˧"
    assert d("V[tone_31] > @1[H]", "m a³¹") == "m a⁴⁴"


def test_tone_on_a_toneless_vowel_uses_a_common_diacritic_or_chao_letters():
    assert d("V > @1[H]", "m a") == "m á"
    assert d("V > @1[tone_35] / _ ʔ", "m a ʔ") == "m a˧˥ ʔ"


def test_tonogenesis_and_tone_loss():
    assert d("V[-tone] ʔ > @1[tone_35] :null:", "m a ʔ") == "m a˧˥"
    assert d("V[+tone] > @1[-tone]", "m a˧˥") == "m a"
    assert back("V[-tone] ʔ > @1[tone_35] :null:", "m a˧˥") == {"m a ʔ", "m a˧˥"}


def test_tone_survives_a_quality_change():
    assert d("V[H] > @1[+close]", "p á") == "p í"


def test_tone_is_a_vowel_feature_only():
    # an acute on a consonant is not a tone (ś is a consonant)
    assert d("C[H] > X", "ś a") == "ś a"


def test_onex_tone_labels_agree_with_the_contour():
    assert d("V[with_high_tone] > X", "á") == "X"
    assert d("V > @1[+with_falling_tone]", "a") == "â"


def test_unknown_contour_is_a_parse_error():
    # N6: tone_4 is the short level tone (a⁴), valid; a non-canonical or
    # out-of-range contour is refused in a match and in a modifier alike
    Law("V[tone_4] > X")
    with pytest.raises(Exception):
        Law("V[tone_444] > X")
    with pytest.raises(Exception):
        Law("V > @1[tone_444]")
    with pytest.raises(Exception):
        Law("V > @1[tone_6]")


# ---- morphological conditioning: tags ---------------------------------------


def test_law_with_only_applies_to_tagged_forms():
    c = Cascade("hausa").add("V > :null: / V C _ C V", id="syncope", only="sg")
    assert c.derive("m a t a k a", tags="sg").output == ("m", "a", "t", "k", "a")
    assert c.derive("m a t a k a", tags="pl").output == ("m", "a", "t", "a", "k", "a")
    assert c.derive("m a t a k a").output == ("m", "a", "t", "a", "k", "a")


def test_law_with_unless():
    c = Cascade("x").add("a > e", unless=("verb",))
    assert c.derive("p a", tags=("verb", "sg")).output == ("p", "a")
    assert c.derive("p a", tags="sg").output == ("p", "e")


def test_tags_reach_antecedents_and_check():
    c = Cascade("x").add("a > e", only="noun")
    assert {" ".join(f) for f in c.antecedents("p e", tags="noun").forms} == {"p a", "p e"}
    assert {" ".join(f) for f in c.antecedents("p e", tags="verb").forms} == {"p e"}
    assert check("p a", c, "p e", tags="noun").regular
    assert not check("p a", c, "p e", tags="verb").regular


def test_tags_round_trip_and_explain():
    c = Cascade("x").add("a > e", id="fronting", only=["noun", "adj"], unless="loan")
    again = Cascade.from_json(c.to_json())
    assert again.laws[0].only == ("noun", "adj") and again.laws[0].unless == ("loan",)
    assert again.derive("p a", tags="adj").output == ("p", "e")
    assert "[noun]" in c.derive("p a", tags="noun").explain()
    assert Law("a > e", only="noun").applies(["noun"]) and not Law("a > e", only="noun").applies([])


def test_bad_tags_are_refused():
    with pytest.raises(ValueError):
        Law("a > e", only=("",))
    with pytest.raises(ValueError):
        Cascade("x").add("a > e").derive("a", tags=[""])


# ---- the morpheme boundary -----------------------------------------------------


def test_a_law_that_writes_the_boundary_sees_it():
    assert d("t > d / _ +", "k a t + a") == "k a d + a"
    assert d("a > e / + _", "k a t + a") == "k a t + e"
    assert d("+ > :null:", "k a t + a") == "k a t a"


def test_other_laws_see_through_the_boundary():
    assert d("t > d / V _ V", "k a t + a") == "k a d + a"
    assert d("t > :null: / _ V", "k a t + a") == "k a + a"
    assert d(":null: > ə / t _ a", "k a t + a") == "k a t + ə a"


def test_a_morpheme_deleted_entirely_leaves_its_boundaries():
    assert d("V > :null: / C _ C V", "k a t + a + t a") == "k t + + t a"


def test_boundary_backward_is_verified():
    assert back("t > d / V _ V", "k a d + a") == {"k a d + a", "k a t + a"}


def test_law_apply_sees_through_the_boundary():
    assert Law("t > d / V _ V").apply(("k", "a", "t", "+", "a")) == ("k", "a", "d", "+", "a")
