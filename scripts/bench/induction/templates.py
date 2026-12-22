"""Templated and catalogue laws for the induction benchmark (INDUCTION-PLAN.md I1).

blindrec's change mixture holds no insertions and no multi-segment laws
(I0b, §2.3), so the benchmark could not measure I1 or I3. These laws are
mixed into the families beside the blindrec ones (Tiago, 2026-12-22):

* six templates, each instantiated from a sequence the family's own words
  contain, so that it does work: prothesis, anaptyxis, consonant
  epenthesis, metathesis, fusion and fission;
* the 70 multi-segment rules of alteruphono's catalogue
  (``resources/sound_changes.tsv``: more than one segment on a side, or an
  insertion).

Both are licence-clean (written here, or shipped with alteruphono), so
unlike the blindrec laws they may appear in committed reports.
"""

from __future__ import annotations

import random
from collections import Counter
from functools import cache

from alteruphono.model.fit import is_vowel
from alteruphono.resources import load_sound_changes

GLIDES = {"j", "w", "ɥ", "ɰ"}  # vocoids in the feature model, but not syllabic
TEMPLATES = ("prothesis", "anaptyxis", "epenthesis", "metathesis", "fusion", "fission")


@cache
def catalogue_multi() -> tuple[str, ...]:
    """The catalogue's rules with more than one segment on a side, or an insertion."""
    out = []
    for row in load_sound_changes():
        rule = row["RULE"]
        sides = rule.split("/")[0].split(">")
        if len(sides) != 2:
            continue
        ante, post = sides[0].split(), sides[1].split()
        if len(ante) > 1 or len(post) > 1 or ante == [":null:"]:
            out.append(rule)
    return tuple(out)


MIN_WORDS = 3  # a template is instantiated on a sequence in at least this many words


def _inventory(words: list[str]) -> tuple[list[str], list[str], Counter, Counter]:
    """Consonants and vowels of the words, the words each two-segment
    sequence occurs in, and the words each word-initial pair begins."""
    segs = Counter(s for w in words for s in w.split())
    vows = sorted(s for s in segs if is_vowel(s) and s not in GLIDES and "\u032f" not in s)
    cons = sorted(s for s in segs if s not in vows)
    pairs, initial = Counter(), Counter()
    for w in words:
        ss = ["#", *w.split(), "#"]
        pairs.update(set(zip(ss, ss[1:], strict=False)))
        if len(ss) > 3:
            initial[(ss[1], ss[2])] += 1
    return cons, vows, pairs, initial


def _pick(rng: random.Random, pairs: Counter, test) -> tuple[str, str] | None:
    """A two-segment sequence in at least MIN_WORDS words, passing ``test``,
    weighted by the words it occurs in."""
    cands = sorted(p for p in pairs if pairs[p] >= MIN_WORDS and test(*p))
    if not cands:
        return None
    return rng.choices(cands, weights=[pairs[p] for p in cands])[0]


def templated(rng: random.Random, words: list[str], kind: str) -> str | None:
    """One law of the given template, instantiated on the family's words."""
    cons, vows, pairs, initial = _inventory(words)
    if not cons or not vows:
        return None
    c = set(cons)
    v = set(vows)
    vowel = rng.choice(vows)
    if kind == "prothesis":  # a vowel before a word-initial cluster, or else a word-initial consonant
        p = _pick(rng, initial, lambda a, b: a in c and b in c)
        if p is not None:
            return f":null: > {vowel} / # _ {p[0]} {p[1]}"
        p = _pick(rng, pairs, lambda a, b: a == "#" and b in c)
        return None if p is None else f":null: > {vowel} / # _ {p[1]}"
    if kind == "anaptyxis":  # a vowel inside a cluster
        p = _pick(rng, pairs, lambda a, b: a in c and b in c)
        return None if p is None else f":null: > {vowel} / {p[0]} _ {p[1]}"
    if kind == "epenthesis":  # a consonant inside a cluster, or breaking a hiatus
        p = _pick(rng, pairs, lambda a, b: a in c and b in c) or _pick(rng, pairs, lambda a, b: a in v and b in v)
        if p is None:
            return None
        return f":null: > {rng.choice(cons)} / {p[0]} _ {p[1]}"
    if kind == "metathesis":  # two adjacent segments swap
        p = _pick(rng, pairs, lambda a, b: a != b and a != "#" and b != "#")
        return None if p is None else f"{p[0]} {p[1]} > @2 @1"
    if kind == "fusion":  # two segments become one
        p = _pick(rng, pairs, lambda a, b: a != "#" and b != "#")
        if p is None:
            return None
        out = rng.choice(vows if p[0] in v and p[1] in v else cons)
        return f"{p[0]} {p[1]} > {out}"
    if kind == "fission":  # one segment becomes two (a vowel breaks, a consonant gains a glide)
        seg = rng.choice(vows + cons)
        glide = rng.choice(["j", "w"])
        return f"{seg} > {glide} {seg}" if seg in v else f"{seg} > {seg} {glide}"
    raise ValueError(kind)


def extra(rng: random.Random, words: list[str]) -> dict | None:
    """One extra law: a template (two thirds) or a catalogue multi-segment rule."""
    if rng.random() < 2 / 3:
        kind = rng.choice(TEMPLATES)
        rule = templated(rng, words, kind)
        return None if rule is None else {"rule": rule, "source": f"tpl:{kind}"}
    return {"rule": rng.choice(catalogue_multi()), "source": "cat"}
