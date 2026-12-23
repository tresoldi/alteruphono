"""Cascade version 2 of the Latin > Spanish check: Penny's laws, repaired.

Version 1 (``latin_spanish.LAWS_V1``) is the list the I0c, I4 and morphology
reports were run with, and it stays as it was. Version 2 repairs it with what
histling's two middle-of-the-cascade checks found: the Old Spanish
checkpoints (Penny's own medieval forms, foundations/f1a/osp-checkpoints.md)
and the exceptions ledger (foundations/f1a/exceptions-ledger.md). Every law
added, moved or restated carries the printed page of Penny 2002 that states
it; the verbatim quotes are in histling foundations/f1a/penny-laws.md
("Cascade v2"). Where Penny's statement admits more than one formalisation,
``READINGS`` says which one was taken. The changes from v1, law by law, are
in ``CHANGES`` (new, moved, restated, replaced), and the report
docs/v2/bench/induction-I0c-v2.md measures each one at both ends.

The laws were again written with the data in view (the 108 IE-CoR pairs and
Penny's ~300 Old Spanish forms): development numbers, not a test. The
standard kept is the one of v1: a law goes in only as Penny states it.
"""

FRONT = "{e|i|ɛ|ˈe|ˈi|ˈɛ|j}"  # as in v1 (IPA a is [+front] in the feature model)
FRONT_LONG = "{e|i|eː|iː|ˈe|ˈi|ˈeː|ˈiː}"  # before the vowel laws, quantity still marked
FRONT_LATE = "{e|i|ɛ|ˈe|ˈi|ˈɛ|j|eː|iː|ˈeː|ˈiː}"


def _identical(vowels: str = "ieaou") -> str:
    """Hiatus of two identical vowels: the weaker (unstressed) one is lost."""
    parts = []
    for v in vowels:
        parts.append(f"{{{v}|{v}ː}} > :null: / _ {{ˈ{v}|ˈ{v}ː|{v}|{v}ː}}")
        parts.append(f"{{{v}|{v}ː}} > :null: / {{ˈ{v}|ˈ{v}ː}} _")
    return " ; ".join(parts)


# (id, rule, locus in Penny 2002; "ancillary" for laws with none)
LAWS_V2 = [
    # -- spoken Latin ------------------------------------------------------
    ("h-loss", "h > :null:", "p. 63 ('remembering that /h/ had been lost')"),
    ("accent-monosyllable", "V > @1[+stress] / # C* _ C* #", "p. 41, §2.3.1"),
    ("accent-long-penult", "V[+long] > @1[+stress] / _ C* V C* #", "p. 41, §2.3.1 (1)"),
    ("accent-closed-penult", "V > @1[+stress] / _ C C+ V C* #", "p. 41, §2.3.1 (2)"),
    ("accent-geminate-penult", "V > @1[+stress] / _ C[+long] V C* #", "p. 41, §2.3.1 (2)"),
    ("accent-antepenult", "V > @1[+stress] / _ C* V[-long,-stress] C? V C* #", "p. 41, §2.3.1 (3)"),
    ("accent-disyllable", "V > @1[+stress] / # C* _ C* V C* #", "p. 41, §2.3.1"),
    ("accent-hiatus", "{ˈi|ˈe|ˈiː|ˈeː} {e|o|a|eː|oː|aː} > j @2[+stress] / _ C+ V",
     "p. 42, §2.3.1 (muliere, /muljέre/)"),
    ("assimilation", "p t > tː ; p s > sː ; ɾ s > sː ; m n > nː", "p. 75, Table 2.5"),
    ("ns", "n s > s", "p. 75 ('the group ns was reduced to the simple consonant /s/')"),
    ("hiatus-front", "{e|i|eː|iː} > {j|j|j|j} / _ V", "p. 60, §2.4.3.4"),
    ("hiatus-back", "{o|u|oː|uː} > {w|w|w|w} / C _ V", "p. 60, §2.4.3.4"),
    ("g-front-loss", f"ɡ > :null: / V _ {FRONT_LONG}", "p. 68 (digitu, dedo; frīgidu, frío)"),
    ("hiatus-identical", _identical(), "p. 60, §2.4.3.4 (identical vowels in hiatus)"),
    ("prothesis", ":null: > e / # _ s C", "pp. 43-44, §2.3.3 (spoken Latin)"),
    ("final-m", "m > :null: / V _ #", "p. 85, Table 2.19 (final -m)"),
    ("ae", "ˈa j > ˈɛ", "p. 54, §2.4.2.6 (ae)"),
    ("ae-atonic", "a j > e", "p. 56, §2.4.3.1 (ae as /e/: praecōne, pregón)"),
    ("tonic-vowels",
     "ˈiː > ˈi ; ˈi > ˈe ; ˈeː > ˈe ; ˈe > ˈɛ ; ˈaː > ˈa ; ˈo > ˈɔ ; ˈoː > ˈo ; ˈu > ˈo ; ˈuː > ˈu",
     "p. 54, §2.4.2.6"),
    ("final-front", "{i|iː|eː} > {e|e|e} / _ C? #", "p. 57, §2.4.3.2"),
    ("final-back", "{u|uː|oː} > {o|o|o} / _ C? #", "p. 57, §2.4.3.2"),
    ("atonic-vowels", "iː > i ; i > e ; eː > e ; aː > a ; oː > o ; u > o ; uː > u",
     "p. 56, §2.4.3.1"),
    ("au-tonic", "ˈa w > ˈo / _ C", "p. 55 (au: mauru, moro)"),
    ("au-atonic", "a w > o / _ C", "p. 56 (au: pausāre, posar)"),
    # -- consonant + yod (§2.5.2.2) -------------------------------------------
    ("yod-tts", "{tː|kː} j > {tsː|tsː} ; {k t|s k} j > tsː", "p. 63, §2.5.2.2(1) (geminate [tts])"),
    ("yod-dj-cons", "d j > ts / C _", "p. 65, §2.5.2.2(4) (d + [j] after a consonant)"),
    ("yod-ts", "{t|k} j > {ts|ts}", "p. 63, §2.5.2.2(1)"),
    ("yod-dj", "{d|ɡ} j > {jː|jː}", "p. 64, §2.5.2.2(4)"),
    ("early-syncope", "V > :null: / V[+stress] C _ {l|ɾ} V", "p. 59, §2.4.3.3 (contact with /ɾ/ or /l/)"),
    ("tl", "t > k / V _ l", "p. 70, §2.5.2.4 (-t(v)l-: vetulu, viejo)"),
    # -- syllable-final velars, palatals --------------------------------------
    ("kt", "k t > j t", "p. 69, §2.5.2.4 (/kt/)"),
    ("ks", "k s > j s", "p. 69, §2.5.2.4 (-x-: [ɪs])"),
    ("gn", "ɡ n > ɲ / _ V", "p. 70, §2.5.2.4 (-gn- as /ɲ/)"),
    ("ult", "l > j / {o|u|ˈo|ˈu} _ t", "p. 70, §2.5.2.4 ((u)lt-); p. 50 ([moɫto], [moɪto])"),
    ("lj", "l j > ʎ", "p. 63, §2.5.2.2(2)"),
    ("nj", "n j > ɲ", "p. 64, §2.5.2.2(3)"),
    ("cl-internal", "{k|ɡ} l > {ʎ|ʎ} / V _", "p. 69, §2.5.2.4 ((v)cl, (v)gl)"),
    ("metaphony",
     "{ˈɛ|ˈɔ} > {ˈe|ˈo} / _ {j|jː|ʎ} ; {ˈɛ|ˈɔ} > {ˈe|ˈo} / _ C {j|ʎ} ; ˈa > ˈe / _ j ; "
     "ˈo > ˈu / _ {j|ɲ} ; {ˈe|ˈo} > {ˈi|ˈu} / _ {b|m|w} j ; {ˈe|ˈo} > {ˈi|ˈu} / _ {b ɾ|t ɾ|m p} j",
     "p. 48, §2.4.2.1; pp. 49-50 (the table of five environments)"),
    ("ict", "j > :null: / {i|ˈi} _ t", "p. 70, §2.5.2.4 (frīctu, frito)"),
    ("jt", "j t > tʃ", "p. 69, §2.5.2.4"),
    ("ʎ-early", "ʎ > ʒ", "p. 63, §2.5.2.2(2); p. 71 (§2.5.2.5)"),
    ("cons-cl", "{p|k|f} l > {tʃ|tʃ|tʃ} / C _", "p. 72, §2.5.2.6 ((cons.)pl-, cl-, fl-)"),
    ("cl-initial", "{p|k|f} l > {ʎ|ʎ|ʎ} / # _", "p. 71, §2.5.2.6"),
    ("sk-front", f"s k > tsː / _ {FRONT_LATE}", "p. 73, Table 2.4 (/sk/(e/i)); pp. 66-67, §2.5.2.3 (geminate /tts/: pascēre, pascer)"),
    ("kk-front", f"kː > tsː / _ {FRONT}", "pp. 66-67, §2.5.2.3 (/kk/ and /sk/ gave a geminate /tts/: flaccidu)"),
    ("k-front", f"k > ts / _ {FRONT}", "p. 65, §2.5.2.3"),
    ("g-initial", f"ɡ > j / # _ {FRONT}", "p. 67, §2.5.2.3 (gypsu, yesso)"),
    # -- consonantal v, lenition (Table 2.6, p. 76), diphthongisation ---------
    ("v", "w > b / {#|V|l|ɾ} _", "p. 72, §2.5.3.1; p. 96, §2.6.1 (merger of /b/ and /β/)"),
    ("lenition-fricative", "{d|ɡ} > {ð|ɣ} / V _ V", "p. 76, Table 2.6 (3); p. 78, Table 2.10; p. 81, Table 2.14"),
    ("lenition-voicing", "{p|t|k|ts} > {b|d|ɡ|dz} / V _ {V|ɾ|l|w}",
     "p. 77, Table 2.7; p. 78, Table 2.10; p. 81, Table 2.14; p. 79, §2.5.3.2.6"),
    ("lenition-f", "f > b / V _ {V|ɾ|l}", "p. 77, Table 2.8 (prōfectu, provecho); p. 83, Table 2.17 (/fɾ/)"),
    ("lenition-s", "s > z / V _ V", "p. 76 (casa = /káza/); p. 79, Table 2.11"),
    ("kw", "w > :null: / k _ {e|i|o|u|ˈe|ˈi|ˈo|ˈu|ɛ|ɔ|ˈɛ|ˈɔ} ; w > :null: / # k _ a",
     "p. 81, §2.5.3.2.8 (internal: kept before /a/); pp. 95-96, §2.5.7 (initial: kept before tonic /a/)"),
    ("diphthongisation", "ˈɛ > j ˈe ; ˈɔ > w ˈe", "p. 54, §2.4.2.6 (ĕ, ŏ)"),
    ("ll-nn", "{lː|nː} > {ʎ|ɲ}", "p. 71, §2.5.2.5"),
    ("lenition-geminates", "C[+long] > @1[-long]", "pp. 77-81, Tables 2.7-2.15"),
    ("yod-front-loss", "j > :null: / {e|i|ˈe|ˈi} _ V", "p. 64, §2.5.2.2(4) (sedeam, sea)"),
    ("early-syncope-after", "V > :null: / V[+stress] {l|ɾ} _ C V",
     "p. 59, §2.4.3.3 (viridis non virdis); p. 87, §2.5.5 (after lenition); p. 90 (salice, salze)"),
    ("tw-quattuor", "w > :null: / t _ o", "ancillary (Vulgar Latin quattor)"),
    ("late-syncope", "{e|i|o|u} > {:null:|:null:|:null:|:null:} / V C+ _ C+ V",
     "p. 59, §2.4.3.3 (intertonics other than /a/)"),
    # -- secondary groups (§2.5.5) and the loss of the voiced fricatives ------
    ("lenition-loss", "{ð|ɣ} > {:null:|:null:} / V _ V", "p. 76, Table 2.6 (4); p. 87 (judgar: grouped before the loss)"),
    ("fricative-notation", "{ð|ɣ} > {d|ɡ}", "ancillary (OSp. /d/ = [ð], /ɡ/ = [ɣ]: one phoneme each, p. 78, p. 81)"),
    ("ks-palatal", "j s > ʃ / _ V", "p. 69 (-x- as /ʃ/); p. 70 (not before a third consonant: freisno)"),
    ("sec-nasal", "m > n / _ {t|d|tʃ}", "p. 88, §2.5.5 (m't: sēmita, senda); p. 72 (amplu, ancho)"),
    ("sec-mn", "m n > m ɾ", "p. 89, §2.5.5 (m'n as /mɾ/)"),
    ("sec-ngn", "ɡ n > ɡ ɾ / n _", "p. 89, §2.5.5 (ng'n as /nɡɾ/: sanguine, sangre)"),
    ("sec-mr", "m ɾ > m b ɾ", "p. 90, §2.5.5 (m'r as /mbɾ/; m'n as /mɾ/, then /mbɾ/)"),
    ("sec-devoice", "{b|d|ɡ|dz} > {p|t|k|ts} / {n|m|ɾ|s|l} {p|t|k} _",
     "p. 89, §2.5.5 ('devoicing of the third consonant (if the second is voiceless)')"),
    ("sec-middle", "{p|t|k|b|d|ɡ} > :null: / {n|m|ɾ|s|l} _ {p|t|k|ts|b|d|ɡ|dz}",
     "p. 89, §2.5.5 ('followed by loss of the middle consonant')"),
    ("sec-ddz", "d dz > dz", "p. 89, §2.5.5 (d'ć as /ddz/, then /dz/: duodecim, doze)"),
    # -- Old Spanish -------------------------------------------------------
    ("final-r", "V ɾ > @2 @1 / C _ #", "p. 85, Table 2.19 (final -r: quattuor, quatro)"),
    ("apocope", "e > :null: / V {l|n|ɾ|s|z|d|ts|dz|ʎ} _ #",
     "p. 58, §2.4.3.2; p. 83, Table 2.16 (mīlle, mil; pelle, piel); p. 86, Table 2.20 (mēnse, mes)"),
    ("final-stop", "{t|d|k} > {:null:|:null:|:null:} / _ #",
     "p. 85, Table 2.19; p. 84 (-t still pronounced in the early 13th c.)"),
    ("final-neutral", "{ʎ|ɲ|r|z} > {l|n|ɾ|s} / _ {C|#}",
     "p. 82, §2.5.3.2.9 (/ʎ/, /ɲ/, /r/); p. 79, §2.5.3.2.5 (/z/)"),
    ("initial-r", "ɾ > r / # _", "p. 94, §2.5.7"),
    ("nr", "ɾ > r / n _", "p. 88, §2.5.5 (honōrāre, onrrar)"),
    ("g-atonic-loss", "j > :null: / # _ e", "p. 67, §2.5.2.3 (∗yermano, ermano; ∗yenero, enero)"),
    ("f-h", "f > h / # _ V", "p. 90, §2.5.6"),
    ("hiatus-late", _identical("e"), "p. 86, Table 2.20 (pede, pie); p. 233 (seer∼ser, veer∼ver)"),
    # -- since the Middle Ages ---------------------------------------------
    ("sibilant-affricates", "{ts|dz} > {θ|θ}", "p. 98, §2.6.2 (1)-(3)"),
    ("sibilant-devoicing", "z > s", "p. 98, §2.6.2 (2)"),
    ("sibilant-prepalatal", "{ʒ|ʃ} > {x|x}", "p. 101, §2.6.2 (2)-(3)"),
    ("h-modern", "h > :null:", "p. 37, §2.1.3.1 ('the ultimate loss of /h/')"),
    ("yeismo", "ʎ > j", "p. 106, §2.6.6"),
]

# The changes from v1. Each is one repair, named by what the checkpoints or the
# ledger found; ``laws`` are the v2 laws it consists of; ``revert`` turns v2
# back into v1 for this change alone (ops: drop a law; restore a law's v1
# rule; move a law after another; add a v1 law after another), which is how
# each change is measured: what v2 loses at each end without it.
CHANGES = [
    {"id": "accent-hiatus", "kind": "new", "laws": ["accent-hiatus"],
     "what": "the accent moves to the more open vowel of a hiatus (mujer)",
     "revert": [("drop", "accent-hiatus")]},
    {"id": "accent-antepenult", "kind": "restated", "laws": ["accent-antepenult"],
     "what": "the antepenult rule no longer gives a second accent where a penult rule has placed one",
     "revert": [("v1", "accent-antepenult")]},
    {"id": "assimilation", "kind": "new", "laws": ["assimilation", "ns"],
     "what": "the spoken-Latin assimilations pt, ps, rs, mn and the reduction of ns",
     "revert": [("drop", "assimilation"), ("drop", "ns")]},
    {"id": "hiatus-early", "kind": "moved", "laws": ["hiatus-front", "hiatus-back"],
     "what": "glide formation in hiatus moved before the vowel mergers (and so before the loss of g), long vowels included",
     "revert": [("v1", "hiatus-front"), ("v1", "hiatus-back"), ("move", "hiatus-front", "au-atonic"),
                ("move", "hiatus-back", "hiatus-front")]},
    {"id": "g-front-loss", "kind": "new", "laws": ["g-front-loss", "hiatus-identical"],
     "what": "intervocalic g before a front vowel lost in spoken Latin, and identical vowels in hiatus reduced (frío)",
     "revert": [("drop", "g-front-loss"), ("drop", "hiatus-identical")]},
    {"id": "ae-atonic", "kind": "new", "laws": ["ae-atonic"],
     "what": "atonic ae gives /e/", "revert": [("drop", "ae-atonic")]},
    {"id": "yod-ts", "kind": "new", "laws": ["yod-tts", "yod-dj-cons", "yod-ts"],
     "what": "t, k + yod give [ts] (geminate [tts] from tt, kk, kt, sk + yod; d + yod after a consonant)",
     "revert": [("drop", "yod-tts"), ("drop", "yod-dj-cons"), ("drop", "yod-ts")]},
    {"id": "yod-dj", "kind": "new", "laws": ["yod-dj", "yod-front-loss"],
     "what": "d, g + yod give the geminate [ʝʝ], lost after a front vowel",
     "revert": [("drop", "yod-dj"), ("drop", "yod-front-loss")]},
    {"id": "tl", "kind": "new", "laws": ["tl"], "what": "-t(v)l- joins -cl- (vetulu)",
     "revert": [("drop", "tl")]},
    {"id": "ks", "kind": "new", "laws": ["ks", "ks-palatal"],
     "what": "/ks/ gives [ɪs], then /ʃ/ before a vowel", "revert": [("drop", "ks"), ("drop", "ks-palatal")]},
    {"id": "gn", "kind": "new", "laws": ["gn"], "what": "-gn- gives /ɲ/", "revert": [("drop", "gn")]},
    {"id": "ult", "kind": "new", "laws": ["ult"], "what": "(u)lt joins ct (multu, mucho)",
     "revert": [("drop", "ult")]},
    {"id": "metaphony", "kind": "restated", "laws": ["metaphony"],
     "what": "metaphony by Penny's table of five environments (the raising of o to u, of e to i and of a to e added; one process, no feeding)",
     "revert": [("v1", "metaphony")]},
    {"id": "ict", "kind": "new", "laws": ["ict"], "what": "the glide of -ct- absorbed after i (frito)",
     "revert": [("drop", "ict")]},
    {"id": "cons-cl", "kind": "new", "laws": ["cons-cl"], "what": "consonant + pl, cl, fl gives /tʃ/ (ancho)",
     "revert": [("drop", "cons-cl")]},
    {"id": "geminate-tts", "kind": "restated", "laws": ["sk-front", "kk-front"],
     "what": "sk and kk before a front vowel give the geminate [tts], which escapes voicing",
     "revert": [("v1", "sk-front"), ("drop", "kk-front")]},
    {"id": "g-initial", "kind": "new", "laws": ["g-initial", "g-atonic-loss"],
     "what": "initial g before a front vowel gives /ʝ/, lost before atonic /e/",
     "revert": [("drop", "g-initial"), ("drop", "g-atonic-loss")]},
    {"id": "lenition-before-diphthong", "kind": "moved", "laws": ["diphthongisation"],
     "what": "lenition before diphthongisation (dozientos)",
     "revert": [("move", "diphthongisation", "v")]},
    {"id": "lenition-table-2.6", "kind": "replaced", "laws": ["lenition-fricative", "lenition-loss", "fricative-notation"],
     "what": "v1's loss of -d-, -g- split into Penny's fricatisation (before voicing) and loss (after the late syncope)",
     "revert": [("v1rule", "lenition-fricative", "lenition-voiced"), ("drop", "lenition-loss"),
                ("drop", "fricative-notation")]},
    {"id": "lenition-f", "kind": "new", "laws": ["lenition-f"], "what": "intervocalic f lenited (provecho)",
     "revert": [("drop", "lenition-f")]},
    {"id": "lenition-s", "kind": "new", "laws": ["lenition-s", "sibilant-devoicing"],
     "what": "intervocalic s voiced to /z/, devoiced again in the sixteenth century",
     "revert": [("drop", "lenition-s"), ("drop", "sibilant-devoicing")]},
    {"id": "kw", "kind": "new", "laws": ["kw"], "what": "the glide of qu lost except before /a/ (tonic /a/ word-initially)",
     "revert": [("drop", "kw")]},
    {"id": "early-syncope-after", "kind": "moved", "laws": ["early-syncope-after"],
     "what": "the syncope after a stressed vowel and l, r moved after lenition (salze)",
     "revert": [("move", "early-syncope-after", "early-syncope")]},
    {"id": "secondary-groups", "kind": "new",
     "laws": ["sec-nasal", "sec-mn", "sec-ngn", "sec-mr", "sec-devoice", "sec-middle", "sec-ddz"],
     "what": "the secondary groups after the late syncope: nasal place, m'n, ng'n, m'r, three-consonant groups, d'ć",
     "revert": [("drop", x) for x in ("sec-nasal", "sec-mn", "sec-ngn", "sec-mr", "sec-devoice", "sec-middle", "sec-ddz")]},
    {"id": "final-geminates", "kind": "new", "laws": ["apocope", "final-neutral"],
     "what": "apocope also after /ʎ/ and /z/; syllable-final /ʎ/, /ɲ/, /r/, /z/ neutralised",
     "revert": [("v1", "apocope"), ("drop", "final-neutral")]},
    {"id": "final-stop", "kind": "moved", "laws": ["final-stop"], "what": "the loss of final -t after the apocope (dize)",
     "revert": [("move", "final-stop", "final-r")]},
    {"id": "nr", "kind": "new", "laws": ["nr"], "what": "r after n becomes the trill (onrrar)",
     "revert": [("drop", "nr")]},
    {"id": "hiatus-late", "kind": "new", "laws": ["hiatus-late"],
     "what": "the hiatus /ee/ left by the loss of -d- reduced (pie, ver)", "revert": [("drop", "hiatus-late")]},
]


def revert(laws: list, change: dict, v1: list) -> list:
    """v2 with one change undone (the v1 state of that change)."""
    rule1 = {lid: r for lid, r, _ in v1}
    loc1 = {lid: loc for lid, _, loc in v1}
    order = [tuple(x) for x in laws]
    for op in change["revert"]:
        ids = [x[0] for x in order]
        if op[0] == "drop":
            order = [x for x in order if x[0] != op[1]]
        elif op[0] == "v1":
            order = [(i, rule1[i], loc1[i]) if i == op[1] else x for x, i in zip(order, ids)]
        elif op[0] == "v1rule":  # a v2 law replaced by a v1 law of another id
            order = [(op[2], rule1[op[2]], loc1[op[2]]) if i == op[1] else x for x, i in zip(order, ids)]
        elif op[0] == "move":
            item = order[ids.index(op[1])]
            order.remove(item)
            order.insert([x[0] for x in order].index(op[2]) + 1, item)
    return order
