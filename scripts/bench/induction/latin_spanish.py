"""I0c: a Latin > Spanish cascade from Penny (2002) on IE-CoR's cognate pairs.

The real-data check of the induction plan (docs/v2/INDUCTION-PLAN.md, I0c).
Three measurements:

1. the cascade's regular rate on every Latin–Spanish pair that IE-CoR codes
   as cognate (exact match of the whole form, stress marks aside);
2. which of its laws the data can test: a law is testable when removing it
   breaks at least ``min_support`` (2) pairs the full cascade derives;
3. C3's knock-outs on real data: each testable law is removed and
   ``induce_laws`` is asked to find it again from the residue.

Every law carries the page of Penny 2002 it formalises (A History of the
Spanish Language, 2nd ed., CUP; the quotes are in histling
foundations/f1a/penny-laws.md). Laws marked ``ancillary`` carry no locus and
are not counted as Penny's. The cascade was written with the 108 pairs in
view: these are development numbers, not a test.

Three declared steps sit outside the laws:

* notation: IE-CoR writes /kw/ as kʷ in both languages, the second part of
  ae as e̯, and the Latin single r without the tap/trill distinction;
  kʷ is read as k w, e̯ as j, and a single r as the tap ɾ;
* morphology: IE-CoR cites Latin nouns in the nominative, while Spanish
  continues the accusative, and cites -ĕre infinitives that Spanish moved to
  -ēre. Three mechanical substitutions on the citation form (-us > -um,
  -is > -em, unstressed -ere > -ēre) are applied and counted; every other
  morphological difference (third-declension stems, suffixes, other
  lexemes) is left to fail and is classified in the report;
* comparison: stress marks are removed from the derived form (IE-CoR's
  Spanish is unmarked).

With ``--collatinus PATH`` (the Collatinus lemma file, bin/data/lemmes.la),
the morphology step is the fuller one of ``latin_morphology``: Penny's
etyma, the -ir verb class, and third-declension oblique stems. Collatinus
is GPL and stays local; the report counts the forms built from it but does
not print them.

IE-CoR is CC BY 4.0 (Heggarty et al. 2023); its forms may be quoted with
attribution. Index Diachronica is not used here.

    PYTHONPATH=. python scripts/bench/induction/latin_spanish.py \
        [--iecor /home/user/data/iecor/cldf] [--collatinus lemmes.la] [--report docs/v2/bench/induction-I0c.md]
"""

from __future__ import annotations

import argparse
import csv
import json
import time
from collections import Counter
from pathlib import Path

from alteruphono.derivation import Cascade, Law
from alteruphono.induction import DEFAULT_ENVIRONMENTS, DEFAULT_KINDS, induce_laws

try:
    import latin_morphology
except ImportError:  # run as a module path
    from scripts.bench.induction import latin_morphology

LATIN, SPANISH = "112", "68"
OUT = Path("bench/induction/out")
MIN_SUPPORT = 2
SEED = 20261222

FRONT = "{e|i|ɛ|ˈe|ˈi|ˈɛ|j}"  # IPA a is [+front] in the feature model: listed
# (id, rule, locus in Penny 2002; "ancillary" for laws with none)
# Cascade version 1: the list the I0c, I4 and morphology reports were run with.
# Kept as it was, so that those reports stay reproducible (the default).
LAWS_V1 = [
    # -- spoken Latin ------------------------------------------------------
    ("h-loss", "h > :null:", "p. 63 ('remembering that /h/ had been lost')"),
    ("accent-monosyllable", "V > @1[+stress] / # C* _ C* #", "p. 41, §2.3.1"),
    ("accent-long-penult", "V[+long] > @1[+stress] / _ C* V C* #", "p. 41, §2.3.1 (1)"),
    ("accent-closed-penult", "V > @1[+stress] / _ C C+ V C* #", "p. 41, §2.3.1 (2)"),
    ("accent-geminate-penult", "V > @1[+stress] / _ C[+long] V C* #", "p. 41, §2.3.1 (2)"),
    ("accent-antepenult", "V > @1[+stress] / _ C* V[-long] C? V C* #", "p. 41, §2.3.1 (3)"),
    ("accent-disyllable", "V > @1[+stress] / # C* _ C* V C* #", "p. 41, §2.3.1"),
    ("prothesis", ":null: > e / # _ s C", "pp. 43-44, §2.3.3 (spoken Latin)"),
    ("final-m", "m > :null: / V _ #", "p. 85, Table 2.19 (final -m)"),
    ("ae", "ˈa j > ˈɛ", "p. 54, §2.4.2.6 (ae)"),
    ("tonic-vowels",
     "ˈiː > ˈi ; ˈi > ˈe ; ˈeː > ˈe ; ˈe > ˈɛ ; ˈaː > ˈa ; ˈo > ˈɔ ; ˈoː > ˈo ; ˈu > ˈo ; ˈuː > ˈu",
     "p. 54, §2.4.2.6"),
    ("final-front", "{i|iː|eː} > {e|e|e} / _ C? #", "p. 57, §2.4.3.2"),
    ("final-back", "{u|uː|oː} > {o|o|o} / _ C? #", "p. 57, §2.4.3.2"),
    ("atonic-vowels", "iː > i ; i > e ; eː > e ; aː > a ; oː > o ; u > o ; uː > u",
     "p. 56, §2.4.3.1"),
    ("au-tonic", "ˈa w > ˈo / _ C", "p. 55 (au: mauru, moro)"),
    ("au-atonic", "a w > o / _ C", "p. 56 (au: pausāre, posar)"),
    ("hiatus-front", "{e|i} > {j|j} / _ V", "p. 60, §2.4.3.4"),
    ("hiatus-back", "{o|u} > {w|w} / C _ V", "p. 60, §2.4.3.4"),
    ("early-syncope", "V > :null: / V[+stress] C _ {l|ɾ} V", "p. 59, §2.4.3.3 (contact with /ɾ/ or /l/)"),
    ("early-syncope-after", "V > :null: / V[+stress] {l|ɾ} _ C V", "p. 59, §2.4.3.3 (viridis non virdis)"),
    # -- palatals ----------------------------------------------------------
    ("kt", "k t > j t", "p. 69, §2.5.2.4 (/kt/)"),
    ("lj", "l j > ʎ", "p. 63, §2.5.2.2(2)"),
    ("nj", "n j > ɲ", "p. 64, §2.5.2.2(3)"),
    ("cl-internal", "{k|ɡ} l > {ʎ|ʎ} / V _", "p. 69, §2.5.2.4 ((v)cl, (v)gl)"),
    ("metaphony", "{ˈɛ|ˈɔ} > {ˈe|ˈo} / _ C? {j|ʎ}", "p. 48, §2.4.2.1"),
    ("jt", "j t > tʃ", "p. 69, §2.5.2.4"),
    ("ʎ-early", "ʎ > ʒ", "p. 63, §2.5.2.2(2); p. 71 (§2.5.2.5)"),
    ("cl-initial", "{p|k|f} l > {ʎ|ʎ|ʎ} / # _", "p. 71, §2.5.2.6"),
    ("sk-front", f"s k > ts / _ {FRONT}", "p. 73, Table 2.4 (/sk/(e/i))"),
    ("k-front", f"k > ts / _ {FRONT}", "p. 65, §2.5.2.3"),
    # -- consonantal v, diphthongisation ------------------------------------
    ("v", "w > b / {#|V|l|ɾ} _", "p. 72, §2.5.3.1; p. 96, §2.6.1 (merger of /b/ and /β/)"),
    ("diphthongisation", "ˈɛ > j ˈe ; ˈɔ > w ˈe", "p. 54, §2.4.2.6 (ĕ, ŏ)"),
    # -- lenition (Table 2.6, p. 76; per place, pp. 77-81) ------------------
    ("lenition-voiced", "{d|ɡ} > {:null:|:null:} / V _ V", "p. 78, Table 2.10; p. 81, Table 2.14"),
    ("lenition-voicing", "{p|t|k|ts} > {b|d|ɡ|dz} / V _ {V|ɾ|l|w}",
     "p. 77, Table 2.7; p. 78, Table 2.10; p. 81, Table 2.14; p. 79, §2.5.3.2.6"),
    ("ll-nn", "{lː|nː} > {ʎ|ɲ}", "p. 71, §2.5.2.5"),
    ("lenition-geminates", "C[+long] > @1[-long]", "pp. 77-81, Tables 2.7-2.15"),
    ("tw-quattuor", "w > :null: / t _ o", "ancillary (Vulgar Latin quattor)"),
    ("late-syncope", "{e|i|o|u} > {:null:|:null:|:null:|:null:} / V C+ _ C+ V",
     "p. 59, §2.4.3.3 (intertonics other than /a/)"),
    # -- Old Spanish -------------------------------------------------------
    ("final-r", "V ɾ > @2 @1 / C _ #", "p. 85, Table 2.19 (final -r: quattuor, quatro)"),
    ("final-stop", "{t|d|k} > {:null:|:null:|:null:} / _ #", "p. 85, Table 2.19"),
    ("apocope", "e > :null: / V {l|n|ɾ|s|d|ts|dz} _ #", "p. 58, §2.4.3.2"),
    ("initial-r", "ɾ > r / # _", "p. 94, §2.5.7"),
    ("f-h", "f > h / # _ V", "p. 90, §2.5.6"),
    # -- since the Middle Ages ---------------------------------------------
    ("sibilant-affricates", "{ts|dz} > {θ|θ}", "p. 98, §2.6.2 (1)-(3)"),
    ("sibilant-prepalatal", "{ʒ|ʃ} > {x|x}", "p. 101, §2.6.2 (2)-(3)"),
    ("h-modern", "h > :null:", "p. 37, §2.1.3.1 ('the ultimate loss of /h/')"),
    ("yeismo", "ʎ > j", "p. 106, §2.6.6"),
]
LAWS = LAWS_V1

try:
    from cascade_v2 import LAWS_V2
except ImportError:  # run as a module path
    from scripts.bench.induction.cascade_v2 import LAWS_V2

CASCADES = {"v1": LAWS_V1, "v2": LAWS_V2}


def cascade(skip: str | None = None, laws=None) -> Cascade:
    laws = LAWS if laws is None else laws
    return Cascade("latin-spanish", [Law(rule, id=lid) for lid, rule, _ in laws if lid != skip])


def _latin(segs: list[str]) -> list[str]:
    out = []
    for s in segs:
        if s == "kʷ":
            out += ["k", "w"]
        elif s == "e̯":
            out.append("j")
        elif s == "r":
            out.append("ɾ")
        else:
            out.append(s)
    return out


def _morphology(segs: list[str]) -> tuple[list[str], str | None]:
    """The three mechanical substitutions on the citation form, and which applied."""
    tail = " ".join(segs[-3:])
    if segs[-2:] == ["u", "s"]:
        return segs[:-1] + ["m"], "-us → -um"
    if segs[-2:] == ["i", "s"]:
        return segs[:-2] + ["e", "m"], "-is → -em"
    if tail == "e ɾ e" and len(segs) > 4:
        return segs[:-3] + ["eː", "ɾ", "e"], "-ere → -ēre"
    return segs, None


def _spanish(segs: list[str]) -> str:
    out = []
    for s in segs:
        out += ["k", "w"] if s == "kʷ" else [s]
    return " ".join(out)


def pairs(iecor: Path, lex=None) -> list[dict]:
    cog: dict[str, set[str]] = {}
    with open(iecor / "cognates.csv", encoding="utf-8") as f:
        for r in csv.DictReader(f):
            cog.setdefault(r["Form_ID"], set()).add(r["Cognateset_ID"])
    forms: dict[str, list[dict]] = {LATIN: [], SPANISH: []}
    with open(iecor / "forms.csv", encoding="utf-8") as f:
        for r in csv.DictReader(f):
            if r["Language_ID"] in forms and r["Phonemic_Segments"].strip():
                forms[r["Language_ID"]].append(r)
    latin: dict[str, list[dict]] = {}
    for r in forms[LATIN]:
        for c in cog.get(r["ID"], ()):
            latin.setdefault(c, []).append(r)
    out = []
    for r in forms[SPANISH]:
        for c in sorted(cog.get(r["ID"], ())):
            for lat in latin.get(c, []):
                segs = _latin(lat["Phonemic_Segments"].split())
                citation = list(segs)
                step, local, guessed = None, False, 0
                if lex is not None:
                    segs, step, info = latin_morphology.continued_form(lat["Form"], segs, lex)
                    local = step is not None and step.startswith("oblique")
                    guessed = info.get("guessed", 0)
                if step is None or step.startswith("Penny"):
                    segs, morph = _morphology(segs)
                    step = step or morph
                    if step and morph and step != morph:
                        step = f"{step}, {morph}"
                out.append({
                    "id": f"{lat['Parameter_ID']}:{c}", "concept": lat["Parameter_ID"],
                    "latin": lat["Form"], "spanish": r["Form"], "morph": step, "local": local,
                    "guessed": guessed, "citation": citation, "proto": " ".join(segs), "reflex": _spanish(r["Phonemic_Segments"].split()),
                })
    return sorted(out, key=lambda p: p["id"])


def _derive(c: Cascade, form: str) -> str:
    return " ".join(s.replace("ˈ", "") for s in c.derive(form).output)


def measure(ps: list[dict], laws=None) -> dict:
    table = LAWS if laws is None else laws
    full = cascade(laws=table)
    derived = {p["id"]: _derive(full, p["proto"]) for p in ps}
    good = {p["id"] for p in ps if derived[p["id"]] == p["reflex"]}
    laws = []
    for lid, rule, locus in table:
        reduced = cascade(skip=lid, laws=table)
        broken = sorted(p["id"] for p in ps if p["id"] in good and _derive(reduced, p["proto"]) != p["reflex"])
        gained = sorted(p["id"] for p in ps if p["id"] not in good and _derive(reduced, p["proto"]) == p["reflex"])
        laws.append({"id": lid, "rule": rule, "locus": locus, "broken": broken, "gained": gained,
                     "testable": len(broken) >= MIN_SUPPORT})
    return {"derived": derived, "good": good, "laws": laws, "table": table}


def _given(lid: str, laws=None) -> Cascade:
    """The cascade without one law, with stress marks removed at the end so
    candidate laws are scored against the unmarked Spanish."""
    c = cascade(skip=lid, laws=laws)
    c.add("V > @1[-stress]", id="unmark")
    return c


def knockouts(ps: list[dict], m: dict, clean: bool = False, kinds=DEFAULT_KINDS,
              environments=DEFAULT_ENVIRONMENTS, place: bool = False, only: str | None = None) -> list[dict]:
    """``clean``: only the pairs the full cascade derives, so no other residue competes."""
    if clean:
        ps = [p for p in ps if p["id"] in m["good"]]
    protos = {p["id"]: p["proto"] for p in ps}
    reflexes = {p["id"]: p["reflex"] for p in ps}
    rows = []
    for law in m["laws"]:
        if not law["testable"] or (only is not None and law["id"] != only):
            continue
        given = _given(law["id"], m.get("table"))
        true_pos = [x.id for x in cascade(laws=m.get("table")).laws].index(law["id"])
        t0 = time.perf_counter()
        ind = induce_laws(given, protos, reflexes, held_out=0.3, seed=SEED, kinds=kinds,
                          environments=environments, place=place)
        seconds = time.perf_counter() - t0
        restored = []
        for cand in ind.candidates[:3]:
            gl = list(given.laws)
            at = cand.placement.position if cand.placement is not None else len(gl)
            c = Cascade("restored", gl[:at] + [cand.law] + gl[at:])
            right = {s for s in protos if " ".join(c.derive(protos[s]).output) == reflexes[s]}
            restored.append({"rule": cand.law.rule, "back": len(set(law["broken"]) & right),
                             "net": len(right) - len(m["good"] & set(protos)),
                             "held_net": cand.held_out.net if cand.held_out else None, "tied": cand.tied,
                             **({} if cand.placement is None else {
                                 "position": at, "positions": len(cand.placement.tied),
                                 "true_in_tie": true_pos in cand.placement.tied})})
        n = len(law["broken"])
        rows.append({
            "law": law["id"], "rule": law["rule"], "broken": n, "examined": ind.examined, "true_position": true_pos,
            "seconds": round(seconds, 3), "candidates": restored,
            "back@1": restored[0]["back"] / n if restored else 0.0,
            "back@3": max((r["back"] for r in restored), default=0) / n,
            "full@1": bool(restored) and restored[0]["back"] == n and restored[0]["net"] >= 0,
            "full@3": any(r["back"] == n and r["net"] >= 0 for r in restored),
        })
    return rows


def _distance(a: list[str], b: list[str]) -> int:
    row = list(range(len(b) + 1))
    for i, x in enumerate(a, 1):
        prev, row[0] = row[0], i
        for j, y in enumerate(b, 1):
            prev, row[j] = row[j], min(row[j] + 1, row[j - 1] + 1, prev + (x != y))
    return row[-1]


def _cause(p: dict, derived: str) -> str:
    """A coarse, mechanical label for a failing pair (no judgment per pair)."""
    a, b = derived.split(), p["reflex"].split()
    d = _distance(a, b)
    if p["morph"] is None and p["proto"].split()[-1] not in ("a", "e", "u", "o"):
        return "citation form with no mechanical oblique stem"
    if len(b) >= len(a) + 3:
        return "Spanish longer by 3+ segments (suffix, compound)"
    return "one segment off" if d == 1 else "two segments off" if d == 2 else "three or more off"


def report(ps, m, rows, kinds=DEFAULT_KINDS, environments=DEFAULT_ENVIRONMENTS, version="v1") -> str:
    n, k = len(ps), len(m["good"])
    LAWS = m["table"]
    lines = [
        "# I0c: Latin to Spanish (Penny 2002) on IE-CoR",
        "",
        "Generated by `scripts/bench/induction/latin_spanish.py`. Data: IE-CoR",
        "(Heggarty et al. 2023, CC BY 4.0), every Latin–Spanish pair coded as",
        "cognate. Development numbers: the cascade was written with these pairs",
        "in view.",
        "",
        *([] if version == "v1" else [f"* cascade: {version} (`cascade_v2.py`)"]),
        f"* pairs: {n}; with a morphological substitution: "
        + ", ".join(f"{v} {c}" for v, c in sorted(Counter(p['morph'] for p in ps if p['morph']).items())),
        f"* laws: {len(LAWS)} ({sum(1 for _, _, loc in LAWS if loc.startswith('ancillary'))} ancillary)",
        f"* **regular rate: {k}/{n} ({100 * k / n:.0f}%)** derive the attested Spanish exactly",
        "",
        "## Failing pairs, by coarse cause",
        "",
    ]
    causes = Counter(_cause(p, m["derived"][p["id"]]) for p in ps if p["id"] not in m["good"])
    lines += ["| cause | pairs |", "|---|---|"]
    lines += [f"| {c} | {v} |" for c, v in causes.most_common()]
    lines += ["", "<details><summary>The failing pairs</summary>", "",
              "| Latin (IE-CoR) | input | derived | Spanish (IE-CoR) | cause |", "|---|---|---|---|---|"]
    for p in ps:
        if p["id"] not in m["good"]:
            dv = m["derived"][p["id"]]
            if p.get("local"):  # built from Collatinus: not printed (GPL, local input)
                lines.append(f"| {p['latin']} | (oblique, local) | (local) | {p['reflex']} | {_cause(p, dv)} |")
            else:
                lines.append(f"| {p['latin']} | {p['proto']} | {dv} | {p['reflex']} | {_cause(p, dv)} |")
    lines += ["", "</details>"]
    lines += ["", "## Laws the data can test", "",
              f"A law is testable when removing it breaks at least {MIN_SUPPORT} pairs",
              "the full cascade derives.", "",
              "| law | Penny | breaks | gains when removed |", "|---|---|---|---|"]
    for law in sorted(m["laws"], key=lambda x: (-len(x["broken"]), x["id"])):
        lines.append(f"| {law['id']}{'' if law['testable'] else ' (untestable)'} | {law['locus']} "
                     f"| {len(law['broken'])} | {len(law['gained'])} |")
    t = sum(1 for x in m["laws"] if x["testable"])
    lines += ["", f"{t} of {len(LAWS)} laws are testable on these pairs.", "",
              "## C3 knock-outs on the real pairs", "",
              f"Kinds proposed: {', '.join(kinds)}; environments: {', '.join(environments)}.", "",
              "Each testable law removed; `induce_laws` (defaults: held out 0.3,",
              "min_support 2, top 3) runs on the residue. *back@k*: share of the",
              "broken pairs the best of the top k candidates restores; *full@k*: one",
              "of them restores all of them without losing a pair; *top restores*:",
              "broken pairs the top candidate restores, and its net change in",
              "derived pairs. Rule texts stay in the local output (the licence",
              "guard admits no rule text in a committed report). Two tables: on",
              f"all {n} pairs, where the residue of the {n - k} pairs the cascade",
              f"never derives competes with the knocked-out law, and on the {k}",
              "pairs it derives (a clean background)."]
    for title, rs in rows:
        lines += ["", f"### {title}", "",
                  "| law | breaks | back@1 | back@3 | full@3 | top restores | examined | s |",
                  "|---|---|---|---|---|---|---|---|"]
        for r in rs:
            top = (f"{r['candidates'][0]['back']}, net {r['candidates'][0]['net']:+d}"
                   if r["candidates"] else "no candidate")
            lines.append(f"| {r['law']} | {r['broken']} | {100 * r['back@1']:.0f}% | {100 * r['back@3']:.0f}% "
                         f"| {'yes' if r['full@3'] else 'no'} | {top} | {r['examined']} | {r['seconds']} |")
        if rs:
            lines += ["", f"full@1 {sum(r['full@1'] for r in rs)}/{len(rs)}, "
                          f"full@3 {sum(r['full@3'] for r in rs)}/{len(rs)}; "
                          f"mean back@1 {100 * sum(r['back@1'] for r in rs) / len(rs):.0f}%, "
                          f"back@3 {100 * sum(r['back@3'] for r in rs) / len(rs):.0f}%."]
    return "\n".join(lines) + "\n"


def morphology_section(ps, m, lex) -> str:
    """What the morphology step changed (counts only for the Collatinus forms)."""
    by = Counter((p["morph"] or "citation form").split(" (")[0] for p in ps)
    good_by = Counter((p["morph"] or "citation form").split(" (")[0] for p in ps if p["id"] in m["good"])
    check = latin_morphology.converter_check(lex, sorted({(p["latin"], tuple(p["citation"])) for p in ps}))
    lines = ["# Morphology step (latin_morphology.py)", "",
             "The form Spanish continues, in place of IE-CoR's citation form: Penny's etymon where",
             f"he cites one (p. and quote in `PENNY`); the -ir class (p. {latin_morphology.VERB_RULE[0]});",
             f"third-declension oblique stems from Collatinus (p. {latin_morphology.NOUN_RULE[0]}; -men",
             f"neuters p. {latin_morphology.NEUTER_MEN[0]}); else I0c's three substitutions.", "",
             "| step | pairs | derived |", "|---|---|---|"]
    lines += [f"| {k} | {v} | {good_by.get(k, 0)} |" for k, v in by.most_common()]
    lines += ["", f"Closed-syllable vowels with no IE-CoR vowel to take quantity from: "
                  f"{sum(p.get('guessed', 0) for p in ps)}.", "",
              f"The converter, on the {check['citations']} distinct citation forms: {check['in_collatinus']} are in",
              f"Collatinus; for {check['same_segments']} the converted Collatinus nominative gives IE-CoR's segments",
              f"(lengths aside), and for {check['same_with_length']} with lengths too (Collatinus also marks",
              "length by position, which is why closed syllables take IE-CoR's).", "", ""]
    return "\n".join(lines)


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--iecor", type=Path, default=Path("/home/user/data/iecor/cldf"))
    ap.add_argument("--report", type=Path)
    ap.add_argument("--no-knockouts", action="store_true")
    ap.add_argument("--kinds", default=",".join(DEFAULT_KINDS),
                    help="kinds of law induce_laws proposes (I1 adds insertion, I2 merged)")
    ap.add_argument("--environments", default=",".join(DEFAULT_ENVIRONMENTS),
                    help="environment slot options (I2 adds bundles)")
    ap.add_argument("--place", action="store_true", help="I4: place each candidate in the cascade")
    ap.add_argument("--only", help="one law id (timing)")
    ap.add_argument("--collatinus", type=Path, help="Collatinus lemmes.la: the fuller morphology step")
    ap.add_argument("--cascade", choices=sorted(CASCADES), default="v1",
                    help="law list: v1 (the I0c/I4/morphology reports; default) or v2 (repaired, cascade_v2.py)")
    args = ap.parse_args()
    kinds = tuple(args.kinds.split(","))
    environments = tuple(args.environments.split(","))
    lex = latin_morphology.lemmas(args.collatinus) if args.collatinus else None
    ps = pairs(args.iecor, lex)
    m = measure(ps, CASCADES[args.cascade])
    rows = [] if args.no_knockouts else [
        (f"All {len(ps)} pairs", knockouts(ps, m, kinds=kinds, environments=environments, place=args.place,
                                           only=args.only)),
        (f"The {len(m['good'])} derived pairs only", knockouts(ps, m, clean=True, kinds=kinds, environments=environments,
                                                               place=args.place, only=args.only))]
    OUT.mkdir(parents=True, exist_ok=True)
    tag = ("-morph" if lex is not None else "") + ("" if args.cascade == "v1" else f"-{args.cascade}")
    with open(OUT / f"latin-spanish{tag}.jsonl", "w", encoding="utf-8") as f:
        for p in ps:
            f.write(json.dumps({**p, "derived": m["derived"][p["id"]],
                                "regular": p["id"] in m["good"]}, ensure_ascii=False) + "\n")
    suffix = tag + ("" if kinds == DEFAULT_KINDS else "-" + "-".join(sorted(kinds)))
    suffix += "" if environments == DEFAULT_ENVIRONMENTS else "-" + "-".join(sorted(environments))
    suffix += "-placed" if args.place else ""
    suffix += f"-{args.only}" if args.only else ""
    with open(OUT / f"latin-spanish-knockouts{suffix}.jsonl", "w", encoding="utf-8") as f:
        for title, rs in rows:
            for r in rs:
                f.write(json.dumps({"table": title, **r}, ensure_ascii=False) + "\n")
    text = report(ps, m, rows, kinds, environments, args.cascade)
    if lex is not None:
        text = morphology_section(ps, m, lex) + text
    print(text)
    if args.report:
        args.report.write_text(text, encoding="utf-8")


if __name__ == "__main__":
    main()
