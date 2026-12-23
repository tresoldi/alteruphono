"""Morphology for the Latin > Spanish check: the Latin form Spanish continues.

IE-CoR cites Latin in the dictionary form: the nominative, the infinitive.
Spanish continues other forms. Penny (2002: 119) puts it this way: "the
surviving Spanish noun-forms more closely resemble the Classical Latin
accusative than any other case". He derives them from levelled oblique
endings, and some verbs moved to another class (p. 173). This module
replaces each citation form with the form Spanish continues, in order:

1. **Penny's etymon**, where he cites one for the word (a different
   formation or a spoken-Latin form: *ossum*, *vetulus*, *auricula*).
   ``PENNY`` holds the page and the words of the quote. The segments are
   our transcription into IE-CoR's notation, and the quantities follow
   Penny's marks where he gives them, else IE-CoR's.
2. **The verb class**: an -ēre or -ĕre infinitive with root ī or ū moves
   to -īre ("the few -ēre and -ĕre verbs which had root ī or ū moved to
   the latter conjugation. Thus, dīcere, rīdere ... became decir, reír",
   p. 173).
3. **The oblique stem** of a third-declension noun or adjective, from the
   Collatinus lemma file, with -em (p. 119). A neuter keeps its citation
   form, which is also its accusative (pectus > pecho), except the -men
   neuters, re-formed on the oblique stem ("nōmen/nōmina > ∗nōmine/nōmina
   > nombre(s)", p. 121). Collatinus marks length by
   position as well as by nature (sērpēnt-), so a vowel's quantity comes
   from Collatinus only in an open syllable, where a mark can only be
   natural. In a closed syllable it comes from IE-CoR's own form, at the
   vowel aligned with it, and only where none is aligned from Collatinus
   (counted).
4. The three substitutions of I0c (-us > -um, -is > -em, unstressed -ere >
   -ēre) for what is left.

Collatinus (Ouvrard 2011-2017, biblissima/collatinus, bin/data/lemmes.la)
is GPL. It is read as local input and never committed; the forms built
from it stay in the local output, and committed reports count them.
"""

from __future__ import annotations

import unicodedata
from difflib import SequenceMatcher
from pathlib import Path

MACRON, BREVE, DOT = "\u0304", "\u0306", "\u0323"
VOWELS = set("aeiouy")
LONG = {"a": "aː", "e": "eː", "i": "iː", "o": "oː", "u": "uː"}

# IE-CoR citation -> (Penny's etymon in IE-CoR segments, page, the words quoted)
PENNY = {
    "uetus": ("w e t u l u s", 41, "vetulus (> viejo)"),
    "os": ("o sː u m", 52, "ossum = /ɔ́sso/ > hueso"),
    "cortex": ("k o ɾ t i k e a", 56, "corticea > corteza"),
    "caput": ("k a p i t i a", 80, "capitia > cabeça"),
    "puluis": ("p u l w u s", 126, "pulvere > ∗ pulvus > early OSp. polvos > polvo"),
    "quīnque": ("k iː n k w e", 150, "cīnque (> cinco)"),
    "suere": ("k oː n s u e ɾ e", 183, "cōns(u)ere/cōns(u)ō > coser/cueso"),
    "auris": ("a w ɾ i k u l a", 296, "auricula (for auris) ‘ear’ ... (whence oveja, oreja, abeja)"),
    "morī": ("m o ɾ iː ɾ e", 173, "morĕre (CL morī) > morir ‘to die’"),
}
NOUN_RULE = (119, "the surviving Spanish noun-forms more closely resemble the Classical Latin accusative")
NEUTER_MEN = (121, "nōmen/nōmina > ∗ nōmine/nōmina > nombre(s) (masc)")
VERB_RULE = (173, "the few -ēre and -ĕre verbs which had root ī or ū moved to the latter conjugation")


def _plain(s: str) -> str:
    s = "".join(c for c in unicodedata.normalize("NFD", s) if unicodedata.category(c) != "Mn")
    return s.lower().replace("v", "u").replace("j", "i")


def lemmas(path: Path) -> dict[str, list[tuple[str, str, str, str]]]:
    """key -> [(lemma, model, oblique stem, morphology)], as Collatinus lists them."""
    out: dict[str, list[tuple[str, str, str, str]]] = {}
    for line in open(path, encoding="utf-8"):
        if line.startswith("!") or "|" not in line:
            continue
        f = line.rstrip("\n").split("|")
        key, _, lemma = f[0].partition("=")
        key = key.rstrip("0123456789")
        out.setdefault(_plain(key), []).append((lemma or key, f[1], f[2].split(",")[0], f[4]))
    return out


def segments(word: str) -> list[tuple[str, bool | None]]:
    """A Collatinus spelling as (segment, long) pairs, in the notation the
    check uses after I0c's notation step (k w, j, ɾ). ``long`` is None for
    consonants."""
    chars: list[tuple[str, str]] = []  # (letter, marks)
    for c in unicodedata.normalize("NFD", word.lower()):
        if unicodedata.category(c) == "Mn" and chars:
            chars[-1] = (chars[-1][0], chars[-1][1] + c)
        else:
            chars.append((c, ""))
    out: list[tuple[str, bool | None]] = []
    i = 0
    while i < len(chars):
        c, m = chars[i]
        nxt = chars[i + 1][0] if i + 1 < len(chars) else ""
        prev_vowel = bool(out) and out[-1][1] is not None
        if c == "q" and nxt == "u":
            out += [("k", None), ("w", None)]
            i += 2
            continue
        if c == "u" and (DOT in m or (prev_vowel and not m and out[-1][0] in ("a", "e"))):
            out.append(("w", None))  # consonantal u, and the second part of au, eu
        elif c == "e" and prev_vowel and not m and out[-1][0] == "a":
            out.append(("j", None))  # ae
        elif c in VOWELS:
            out.append(("i" if c == "y" else c, MACRON in m and BREVE not in m))
        elif c == "v":
            out.append(("w", None))
        elif c == "x":
            out += [("k", None), ("s", None)]
        elif c in ("p", "t", "c") and nxt == "h":
            out.append(({"p": "f", "t": "t", "c": "k"}[c], None))
            i += 2
            continue
        else:
            seg = {"c": "k", "g": "ɡ", "r": "ɾ"}.get(c, c)
            if out and out[-1] == (seg, None) and seg not in ("k w",):
                out[-1] = ("rː" if seg == "ɾ" else seg + "ː", None)
            else:
                out.append((seg, None))
        i += 1
    return out


def _render(segs: list[tuple[str, bool | None]]) -> list[str]:
    return [LONG[s] if q and s in LONG else s for s, q in segs]


def _strip(s: str) -> str:
    return s.replace("ː", "")


ADJECTIVES = ("fortis", "prudens", "acer", "felix")


def third_declension(model: str, morph: str) -> bool:
    """A third-declension noun (genitive in -is, with a gender) or adjective;
    not a plural, not a verb."""
    parts = [p.strip() for p in morph.split(",")]
    if "pl." in morph or parts[0].endswith("um"):  # a plural (trēs, gen. trium)
        return False
    if model in ADJECTIVES:
        return True
    gender = len(parts) > 1 and parts[1].split(" ")[0] in ("m.", "f.", "n.")
    return gender and parts[0].endswith("is")


def neuter(morph: str) -> bool:
    parts = [p.strip() for p in morph.split(",")]
    return len(parts) > 1 and parts[1].split(" ")[0] == "n."


def oblique(entry: tuple[str, str, str, str], nominative: list[str]) -> tuple[list[str], int]:
    """The oblique stem with -em, and how many closed-syllable vowels had no
    IE-CoR vowel to take their quantity from."""
    stem = segments(entry[2]) + [("e", False), ("m", None)]
    plain_stem = [_strip(s) for s, _ in stem]
    plain_nom = [_strip(s) for s in nominative]
    aligned: dict[int, str] = {}
    for a, b, n in SequenceMatcher(None, plain_stem, plain_nom, autojunk=False).get_matching_blocks():
        for k in range(n):
            aligned[a + k] = nominative[b + k]
    out, guessed = [], 0
    for i, (s, q) in enumerate(stem):
        if q is None:
            out.append(s)
            continue
        after = 0
        for t, tq in stem[i + 1:]:
            if tq is not None:
                break
            after += 2 if t.endswith("ː") else 1
        if after <= 1 or i == len(stem) - 2:  # open syllable, or the ending
            out.append(LONG[s] if q and s in LONG else s)
        elif i in aligned:
            out.append(aligned[i])
        else:
            out.append(LONG[s] if q and s in LONG else s)
            guessed += 1
    return out, guessed


def choose(entries, nominative: list[str]):
    """The entry whose nominative agrees best with IE-CoR's (a lower-case
    lemma first; then vowel quantities that agree)."""
    def score(e):
        segs = _render(segments(e[0].split(",")[0]))
        same = sum(x == y for x, y in zip(segs, nominative)) if len(segs) == len(nominative) else -1
        return (e[0][:1].islower(), same, third_declension(e[1], e[3]))
    return max(entries, key=score)


def continued_form(citation: str, segs: list[str], lex) -> tuple[list[str], str | None, dict]:
    """The form Spanish continues for an IE-CoR citation (after the notation
    step), the step that gave it, and what the step used."""
    if citation in PENNY:
        form, page, _ = PENNY[citation]
        return form.split(), f"Penny's etymon (p. {page})", {}
    tail = segs[-3:]
    if len(segs) > 4 and tail[1:] == ["ɾ", "e"] and tail[0] in ("e", "eː"):
        root = next((s for s in reversed(segs[:-3]) if _strip(s) in LONG), None)
        if root in ("iː", "uː"):
            return segs[:-3] + ["iː", "ɾ", "e"], "-ir class (p. 173)", {}
    entries = lex.get(_plain(citation)) if lex is not None else None
    if entries:
        e = choose(entries, segs)
        if third_declension(e[1], e[3]) and e[2]:
            if neuter(e[3]) and segs[-3:] != ["m", "e", "n"]:
                return segs, None, {}  # the accusative is the nominative
            form, guessed = oblique(e, segs)
            step = "oblique stem, -men neuter (p. 121)" if neuter(e[3]) else "oblique stem (p. 119)"
            return form, step, {"guessed": guessed}
    return segs, None, {}


def converter_check(lex, citations) -> dict:
    """How often the Collatinus nominative, converted, gives IE-CoR's
    segments: exactly, and with lengths aside."""
    exact = plain = found = 0
    for cit, segs in citations:
        entries = lex.get(_plain(cit))
        if not entries:
            continue
        found += 1
        e = choose(entries, segs)
        conv, segs = _render(segments(e[0].split(",")[0])), list(segs)
        exact += conv == segs
        plain += [_strip(s) for s in conv] == [_strip(s) for s in segs]
    return {"citations": len(citations), "in_collatinus": found, "same_segments": plain, "same_with_length": exact}
