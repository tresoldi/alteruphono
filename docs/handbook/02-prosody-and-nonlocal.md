# Chapter 2: Syllable Structure, Stress, Tone, and Action at a Distance

In Chapter 1, every conditioning environment was **linear and strictly local**:
a segment changed because of the segment standing immediately to its left or
right (`V _ V`, `_ #`, `q _`). Real phonological change rarely lives on a flat
string of beads. Sounds belong to **syllables** (onsets behave very differently
from codas; open syllables behave differently from closed ones), bear
**stress** and **tone**, and interact **at a distance** across intervening
segments through harmony, umlaut, and dissimilation.

This chapter progresses from syllable-conditioned lenition and open-syllable
diphthongization through stress-conditioned voicing, non-local conditioning
(`...`), and two-stage tonogenesis, using attested evidence from Cusco Quechua,
Tuscan/Standard Italian, Proto-Germanic, Paraguayan Guaraní, Kikuyu (Bantu
E51), and Vietnamese / Mainland Southeast Asian tonogenesis.

---

## 2.1 Syllable Structure and Language-Specific Onset Limits

Why do stops weaken in one position and survive intact in another? Often the
decisive factor is not the identity of the following consonant, but whether the
stop sits in a **syllable onset** or a **syllable coda**. Cross-linguistically,
codas are classic sites of neutralization, lenition, and deletion (Vennemann
1988; Hock 1991; Blevins 2004).

### Cusco–Collao Quechua Coda Lenition and `max_onset`

Within Southern Peruvian Quechua, a sharp dialect isogloss separates
**Ayacucho–Chanka** (which preserves coda stops `/p, t, k/` while realizing
`/q/` as fricative `[χ]` in all positions) from **Cusco–Collao** and Bolivian
Quechua, which systematically lenited syllable-final stops into fricatives
(Torero 1964; Mannheim 1991; Adelaar & Muysken 2004, §3.2.5). In conservative
Cusco Quechua, coda `*p` weakened to `[ɸ]` (frequently shifting further to
`[h ~ x]` and merging with coda `*k > [x]`), coda `*t` assibilated to `[s]`,
and coda `*q` spirantized to `[χ]`, while Cusco's three-way laryngeal contrast
(plain / aspirated / ejective) neutralized completely in coda position:

| Proto-Quechua | Cusco Quechua (broad phonetic) | Standard Orthography | Gloss | Syllabification |
|---|---|---|---|---|
| `*upja-` | `[uxja-]` *(conservative `[uɸja-]`)* | `<upya->` | 'drink' | `up.ja` (`p` in coda) |
| `*pukju` | `[puxju]` | `<pukyu>` | 'spring, water source' | `puk.ju` (`k` in coda) |
| `*mutki-` | `[muski-]` | `<muski->` | 'smell' | `mut.ki` (`t` in coda) |
| `*ʎaqta` | `[ʎaχta]` | `<llaqta>` | 'town, village' | `ʎaq.ta` (`q` in coda) |
| `*puka` | `[puka]` | `<puka>` | 'red' | `pu.ka` (`p, k` in onset) |

Look closely at `*upja-` and `*pukju`. Under the **Maximal Onset Principle
(MOP)** paired with the Sonority Sequencing Principle (Kahn 1976; Clements
1990), a stop followed by a palatal glide (`p j`, `k j`) rises in sonority.
AlteruPhono's default syllabifier allows complex onsets of up to three
consonants (`max_onset=3`), which parses `u p j a` as **`u.pja`** and
`p u k j u` as **`pu.kju`** — placing `p` and `k` in the **onset**, where a
coda rule never touches them!

Native Quechua phonology, however, prohibits complex onsets: syllables follow
a strict `(C)V(C)` template. Setting `max_onset=1` on the `Cascade` encodes
that onset-arity constraint explicitly (note: verb-stem hyphens are omitted in
engine input):

```text
p|k > x / _.coda          (Cusco coda lenition, with max_onset=1)
t > s / _.coda
q > χ / _.coda
```

*(Historical note: Mannheim 1991 traces colonial orthography and dialect
geography to show that Cusco coda lenition spread gradually across places of
articulation rather than as a single instantaneous mutation. Note also that the
current browser WASM adapter does not yet expose a `max_onset` parameter, so
`max_onset=1` cascades currently run in C99 and Python.)*

```python
from alteruphono.derivation import Cascade

cusco_default = (
    Cascade("Cusco (default max_onset=3)")
    .add("p|k > x / _.coda", id="pk-coda")
    .add("t > s / _.coda", id="t-coda")
    .add("q > χ / _.coda", id="q-coda")
)
cusco = (
    Cascade("Cusco (max_onset=1)", max_onset=1)
    .add("p|k > x / _.coda", id="pk-coda")
    .add("t > s / _.coda", id="t-coda")
    .add("q > χ / _.coda", id="q-coda")
)

for form in ("u p j a", "p u k j u", "m u t k i", "ʎ a q t a", "p u k a"):
    w = " ".join(cusco_default.derive(form).output)
    c = " ".join(cusco.derive(form).output)
    print(f"*{form} | max_onset=3: {w} | max_onset=1: {c}")
# => *u p j a | max_onset=3: u p j a | max_onset=1: u x j a
# => *p u k j u | max_onset=3: p u k j u | max_onset=1: p u x j u
# => *m u t k i | max_onset=3: m u s k i | max_onset=1: m u s k i
# => *ʎ a q t a | max_onset=3: ʎ a χ t a | max_onset=1: ʎ a χ t a
# => *p u k a | max_onset=3: p u k a | max_onset=1: p u k a
```

Observe that `m u t k i` and `ʎ a q t a` lenite under either setting (because
`t k` and `q t` do not rise in sonority), whereas `u p j a` and `p u k j u`
behave accurately only once `max_onset=1` is declared. *(A word-initial cluster
— found in Quechua only in Spanish borrowings such as `plato`, `krus` — is
always assigned to the first syllable's onset regardless of `max_onset`.)*

---

## 2.2 Open vs. Closed Syllables and Stress: Compound Predicates

Many classic sound changes combine syllable structure with prominence,
requiring both an **open syllable** (no coda) and **primary stress**.

### Tuscan / Standard Italian Open-Syllable Diphthongization

In early Proto-Romance, vowel-length contrasts were replaced by **open-syllable
lengthening**: stressed vowels lengthened in open syllables (`*ˈpɛde → [ˈpɛːde]`,
`*ˈbɔno → [ˈbɔːno]`), while unstressed mid vowels merged to close-mid `[e, o]`
prior to Tuscan diphthongization. In Tuscan / Standard Italian, those
lengthened stressed open-mid vowels `/ˈɛː, ˈɔː/` then diphthongized to
`[ˈjɛː, ˈwɔː]`, leaving closed stressed syllables and unstressed syllables
untouched (Rohlfs 1966; Maiden 1995). In verbal paradigms, this produced the
famous ***dittongo mobile*** alternation (`siede` vs. `sedere`):

| Proto-Romance (post-unstressed merger) | Standard Italian (IPA) | Spelling | Gloss | Syllable Status of Focus |
|---|---|---|---|---|
| `*ˈpɛde` (`< Lat. pĕdem`) | `[ˈpjɛːde]` | *piede* | 'foot' | **open & stressed** → diphthong |
| `*ˈpɛrde` (`< Lat. pĕrdit`) | `[ˈpɛrde]` | *perde* | 'loses' | **closed & stressed** → unchanged |
| `*ˈbɔno` (`< Lat. bŏnum`) | `[ˈbwɔːno]` | *buono* | 'good' | **open & stressed** → diphthong |
| `*ˈpɔrta` (`< Lat. pŏrtam`) | `[ˈpɔrta]` | *porta* | 'door' | **closed & stressed** → unchanged |
| `*ˈsɛde` (`< Lat. sĕdet`) | `[ˈsjɛːde]` | *siede* | 'sits (3sg)' | **open & stressed** → diphthong |
| `*seˈdere` (`< Lat. sĕdēre`) | `[seˈdeːre]` | *sedere* | 'to sit (inf.)' | **open & unstressed** → unchanged |

*(Scholarly caveats: Maiden 1995 and Rohlfs 1966 review the longstanding debate
between open-syllable lengthening vs. northern-Italian metaphony as the trigger
of Tuscan diphthongization, as well as proparoxytonic and lexical exceptions
like `pècora`, `bène`, `nòve`, and modern Florentine monophthongization of
`wɔ > ɔː`.)*

AlteruPhono provides seven syllable/prosodic focus predicates — `_.onset`,
`_.nucleus`, `_.coda`, `_.open`, `_.closed`, `_.stressed`, and `_.unstressed` —
combinable with dots into conjunctive predicates such as `_.open.stressed`.
Remember our notation convention: while standard IPA places `ˈ` before the
syllable onset (`[ˈpɛde]`), AlteruPhono writes stress **on the vowel**
(`p ˈɛ d e`), and a literal vowel `ɛ` matches only unmarked `ɛ`, so we write
`ˈɛ` (or a feature bundle like `V[+open-mid,+front,-rounded,+stress]`):

```text
ˈɛ > j ˈɛ / _.open.stressed
ˈɔ > w ˈɔ / _.open.stressed
```

```python
from alteruphono.derivation import Cascade

italian = (
    Cascade("Tuscan / Standard Italian diphthongization")
    .add("ˈɛ > j ˈɛ / _.open.stressed", id="open-e-diph")
    .add("ˈɔ > w ˈɔ / _.open.stressed", id="open-o-diph")
)

for form in ("p ˈɛ d e", "p ˈɛ r d e", "b ˈɔ n o", "p ˈɔ r t a", "s ˈɛ d e", "s e d ˈe r e"):
    print(f"*{form} -> {' '.join(italian.derive(form).output)}")
# => *p ˈɛ d e -> p j ˈɛ d e
# => *p ˈɛ r d e -> p ˈɛ r d e
# => *b ˈɔ n o -> b w ˈɔ n o
# => *p ˈɔ r t a -> p ˈɔ r t a
# => *s ˈɛ d e -> s j ˈɛ d e
# => *s e d ˈe r e -> s e d ˈe r e
```

### Stress Conditioning Without Syllable Openness: Verner's Law

In Italian, diphthongization required stress *and* an open syllable. In the
paradigm triumph of the Neogrammarian *Ausnahmslosigkeit* hypothesis —
**Verner's Law** (Verner 1877 [1875]; Ringe 2017) — accent alone conditioned a
consonantal voicing split. After Grimm's Law spirantized PIE voiceless stops
(`*p, *t, *k, *kʷ > *f, *θ, *x, *xʷ`), medial voiceless fricatives (plus `*s`)
voiced whenever the immediately preceding syllabic nucleus did **not** carry
the inherited PIE mobile pitch accent — even across an intervening sonorant
(as in PIE `*ḱm̥tóm` > post-Grimm `*xunθˈa` > `*xunðˈa` 'hundred'), **except**
when adjacent to another voiceless obstruent (as in PIE `*kap-tó-s` > PGmc.
`*haftaz` 'captive', immune to voicing).

Proto-Germanic subsequently retracted dynamic stress onto the initial syllable
(word-initial in nominals, root-initial in prefixed verbs), erasing the
original accent contrast and leaving **counterbleeding opacity** — preserved
across Germanic verbal paradigms as *Grammatischer Wechsel* (English *was ~
were*, *seethe ~ sodden*):

```python
from alteruphono.derivation import Cascade

verner = (
    Cascade("Verner's Law (core fricatives)")
    .add("f|θ|x > @1[-voiceless,+voiced] / V[-stress] _ V|N|L|r|ɾ", id="verner-post-v")
    .add("f|θ|x > @1[-voiceless,+voiced] / V[-stress] N|L|r|ɾ _ V", id="verner-post-son")
)

# *faθˈeːr (< PIE *ph₂tḗr 'father'), *brˈoːθeːr (< *bʰréh₂tēr 'brother'),
# *swexrˈoː (< *swekrúh₂ 'mother-in-law'), *swˈexuraz (< *swéḱuros 'father-in-law'),
# *xunθˈa (< *ḱm̥tóm 'hundred'), *xaftˈaz (< *kap-tó-s 'captive', immune cluster)
for form in ("f a θ ˈeː r", "b r ˈoː θ eː r", "s w e x r ˈoː", "s w ˈe x u r a z", "x u n θ ˈa", "x a f t ˈa z"):
    print(f"*{form} -> *{' '.join(verner.derive(form).output)}")
# => *f a θ ˈeː r -> *f a ð ˈeː r
# => *b r ˈoː θ eː r -> *b r ˈoː θ eː r
# => *s w e x r ˈoː -> *s w e ɣ r ˈoː
# => *s w ˈe x u r a z -> *s w ˈe x u r a z
# => *x u n θ ˈa -> *x u n ð ˈa
# => *x a f t ˈa z -> *x a f t ˈa z
```

*(Phonetic note: Full Verner's Law also voiced `*xʷ > *ɣʷ` and `*s > *z`, and
the voiced reflex of `*f` in Proto-Germanic was bilabial `[β]` rather than
labiodental `[v]` — AlteruPhono's feature modifier turns labiodental `f` into
`v`, so a strict PGmc. cascade would write `f > β` explicitly.)*

---

## 2.3 Action at a Distance: Harmony, Dissimilation, and `...`

Many phonological processes bridge across intervening segments. AlteruPhono
separates **bounded skipping** (naming the exact transparent segments or
classes) from **unbounded non-local spans** (`...`, expanding to `!(#|+)*`,
matching zero or more intervening segments without crossing word `#` or
morpheme `+` boundaries). Choosing between them is a concrete phonological
hypothesis about **locality and opaque blockers**.

### Case A: Bounded Sonorant Transparency in Quechuan Uvular Lowering

In Chapter 1, we modeled **synchronic** Quechuan uvular allophony only under
immediate adjacency to `/q/`. In Cusco–Collao and Bolivian Quechua (and with
more lax/variable realizations alongside fricative `[χ]` in Ayacucho), lowering
also crosses an intervening **nasal or liquid** (`N|L|r|ɾ`), as in `/iɾqi/` →
`[eɾqe]` 'child', `/uɾqu/` → `[oɾqo]` 'mountain; male (animal)', `/sunqu/` →
`[sonqo]` 'heart', and `/sinqa/` → `[senqa]` 'nose' — while generally **not**
crossing an obstruent fricative such as `/s/` in `/isqun/` → `[isqon]` 'nine'
(Adelaar & Muysken 2004, §3.2.5).

*(Important class warning: Do **not** use AlteruPhono's built-in class `R` here!
In `resources/classes.tsv`, `R` is defined as `consonant,-stop`, which matches
all fricatives `s, ʃ, f, x, χ, h` as well as sonorants and would falsely lower
`i` across `s` in `isqun`. Writing `N|L|r|ɾ` explicitly restricts transparency
to nasals and liquids. Note also that this synchronic cascade isolates uvular
lowering from Cusco's coda spirantization `q > χ`, so `/atuq/` prints `[atoq]`
rather than narrow Cusco `[ˈatoχ]`.)*

```python
from alteruphono.derivation import Cascade

quechua_son = (
    Cascade("Quechua uvular lowering (synchronic, sonorant-transparent)")
    .add("V[+close] > @1[-close,+close-mid] / q _", id="post-q")
    .add("V[+close] > @1[-close,+close-mid] / _ q", id="pre-q")
    .add("V[+close] > @1[-close,+close-mid] / _ N|L|r|ɾ q", id="pre-q-sonorant")
)

# Glosses: child, mountain/male, heart, nose, fox, nine (s blocks!), red
for form in ("i ɾ q i", "u ɾ q u", "s u n q u", "s i n q a", "a t u q", "i s q u n", "p u k a"):
    print(f"/{form}/ -> [{' '.join(quechua_son.derive(form).output)}]")
# => /i ɾ q i/ -> [e ɾ q e]
# => /u ɾ q u/ -> [o ɾ q o]
# => /s u n q u/ -> [s o n q o]
# => /s i n q a/ -> [s e n q a]
# => /a t u q/ -> [a t o q]
# => /i s q u n/ -> [i s q o n]
# => /p u k a/ -> [p u k a]
```

### Case B: Paraguayan Guaraní Coda Nasalization and Regressive Nasal Harmony

Returning to Proto-Tupí-Guaraní from Chapter 1, word-final **nasal consonants**
(`*-m, *-n, *-ŋ`) underwent a classic two-step **transphonologization** (and
Kiparskian **counterbleeding opacity**) in Paraguayan Guaraní: they nasalized
the preceding vowel before deleting (`*pɨtun > pɨtũ` 'darkness, night',
`*meʔeŋ > meʔẽ` 'give'; Rodrigues 1984/1985; Mello 2000). On top of that
diachronic shift, Paraguayan Guaraní exhibits famous **nasal harmony**
(Gregores & Suárez 1967; Walker 1999; Estigarribia 2020): nasality spreads
regressively (and progressively into unstressed suffixes) from nasal syllables
across vowels, nasalizing prenasalized/voiced stops (`ᵐb, ⁿd, ᵑɡ, ᵈʒ → m, n, ŋ,
ɲ`) and tap `/ɾ/ → [ɾ̃]`, while voiceless stops (`p, t, k, ʔ`) remain
phonetically oral and transparent (`[pɨ̃ˈtũ]` 'darkness, night', `[põˈɾ̃ã]`
'beautiful', `[mẽˈʔẽ]` 'give').

Using non-local `...`, we can separate the diachronic coda nasalization + loss
from regressive vocalic spreading cleanly:

```text
V > @1[+nasalized] / _ C[+nasal] #          (diachronic pre-nasal vowel nasalization)
C[+nasal] > :null: / _ #                    (diachronic final nasal deletion — counterbleeds!)
V > @1[+nasalized] / _ ... V[+nasalized]    (regressive vocalic nasal harmony)
```

```python
from alteruphono.derivation import Cascade

guarani_nasal = (
    Cascade("PTG -> Paraguayan Guarani nasalization & vocalic harmony")
    .add("V > @1[+nasalized] / _ C[+nasal] #", id="pre-nasal-coda")
    .add("C[+nasal] > :null: / _ #", id="final-nasal-loss")
    .add("V > @1[+nasalized] / _ ... V[+nasalized]", id="regressive-harmony")
)

# PTG *pɨtun 'darkness/night', *poɾãŋ 'beautiful', *meʔeŋ 'give', *jakaɾe 'caiman'
for form in ("p ɨ t u n", "p o ɾ a ŋ", "m e ʔ e ŋ", "j a k a ɾ e"):
    print(f"*{form} -> {' '.join(guarani_nasal.derive(form).output)}")
# => *p ɨ t u n -> p ɨ̃ t ũ
# => *p o ɾ a ŋ -> p õ ɾ ã
# => *m e ʔ e ŋ -> m ẽ ʔ ẽ
# => *j a k a ɾ e -> j a k a ɾ e
```

*(Phonological caveats: This simplified vowel-only cascade omits consonant
nasalization (`ɾ > ɾ̃` in `[põˈɾ̃ã]`), progressive suffix harmony, and stress —
in full Paraguayan Guaraní, an intervening **stressed oral vowel** blocks
regressive spreading. Also note that AlteruPhono normalizes text to Unicode
NFD, so nasalized vowels emit combining tilde `U+0303`, e.g., `ã`.)*

### Case C: Kikuyu Dahl's Law — Unbounded `...` vs. Contiguous-Vowel Locality

In **Kikuyu** (Central Kenya / Thagicu Bantu, E51; Armstrong 1940; Davy &
Nurse 1982), **Dahl's Law** voices/lenites a prefix `/k/` to velar fricative
`[ɣ]` (written `<g>` in Kikuyu orthography — Kikuyu has no plain oral stop
`/ɡ/` outside prenasalized `[ᵑɡ]`) when the next syllable begins with a
voiceless consonant. The textbook locus is the Class 15 infinitive prefix
`ko-` (`<gũ->` / `<kũ->`):

- `ko-koma` → `[ɣokoma]` (*gũkoma* 'to sleep')
- `ko-tɛma` → `[ɣotɛma]` (*gũtema* 'to cut')
- `ko-rora` → `[korora]` (*kũrora* 'to look, watch' — voiced stem onset, no dissimilation)
- Multiple consecutive prefixes (`ko-ka-tɛma` → `[ɣoɣatɛma]`, Davy & Nurse 1982)
  both dissimilate!

Compare two formalizations: unbounded `...` (`k > ɣ / _ ... C[+voiceless]`)
versus a contiguous-vowel span `V+` (`k > ɣ / _ V+ C[+voiceless]`):

```python
from alteruphono.derivation import Cascade

dahl_unbounded = Cascade("Dahl (unbounded ...)").add("k > ɣ / _ ... C[+voiceless]")
dahl_vspan = Cascade("Dahl (contiguous V+)").add("k > ɣ / _ V+ C[+voiceless]")

# Kikuyu Class 15 forms: 'to sleep', 'to cut', 'to look', multi-prefix 'ko-ka-tɛma',
# plus PB *-kamata 'seize, grasp' (showing long-distance trigger across m)
for form in ("k o k o m a", "k o t ɛ m a", "k o r o r a", "k o k a t ɛ m a", "k a m a t a"):
    u = " ".join(dahl_unbounded.derive(form).output)
    v = " ".join(dahl_vspan.derive(form).output)
    print(f"*{form} | ...: {u} | V+: {v}")
# => *k o k o m a | ...: ɣ o k o m a | V+: ɣ o k o m a
# => *k o t ɛ m a | ...: ɣ o t ɛ m a | V+: ɣ o t ɛ m a
# => *k o r o r a | ...: k o r o r a | V+: k o r o r a
# => *k o k a t ɛ m a | ...: ɣ o ɣ a t ɛ m a | V+: ɣ o ɣ a t ɛ m a
# => *k a m a t a | ...: ɣ a m a t a | V+: k a m a t a
```

Look at the two analytical lessons in that single table:

1. **Multiple prefix chains (`k o k a t ɛ m a → ɣ o ɣ a t ɛ m a`):** Because
   AlteruPhono evaluates every single rule **simultaneously** (SPE style), both
   prefix `k`s see a following voiceless consonant in the unchanged input and
   both lenite in one pass — neatly matching Kikuyu's iterative chain behavior
   (whereas an alternating directional rule would feed/bleed one of them).
2. **Locality (`k a m a t a` 'seize, grasp'):** Unbounded `...` leaps right
   across intervening `a m a` to trigger dissimilation from distant `t`,
   whereas `V+` requires a strictly contiguous vowel span (no intervening
   consonant — which matches `CV.CV` stems but would also fail if a coda
   sonorant intervened, as in `k a n t a`, and would bridge hiatus like
   `k a i u k a`). Writing the rule forces you to state your locality theory
   explicitly and test it against counterexamples.

---

## 2.4 Tonogenesis and Voicing Register Splits

One of the landmark insights of twentieth-century historical phonology is
**tonogenesis**: lexical tone can arise from the loss of segmental laryngeal
contrasts. Haudricourt (1954) reconstructed this two-stage pathway for
**Vietnamese** (Austroasiatic) and quickly extended it to **Old Chinese**
(Haudricourt 1954b; cf. Matisoff 1973; Baxter & Sagart 2014; Kingston 2011):

1. **Stage 1 — Coda tonogenesis (secondary split via coda loss):** Open
   syllables (`*-∅`), glottal-stop codas (`*-ʔ`), and laryngeal-fricative
   codas (`*-h` `< *-s`) conditioned distinct voice qualities and pitch
   contours on the preceding vowel. When word-final `ʔ` and `h` deleted, three
   phonemic tones emerged where none had existed before (a **secondary split**,
   Hoenigswald 1960): e.g., Proto-Vietic `*pa` > Vietnamese *ba* (*ngang*,
   level), `*kaʔ` > *cá* (*sắc*, high rising `35`), `*kɔh` (`< *-s`) > *cổ*
   (*hỏi*, dipping `313`).
2. **Stage 2 — Onset voicing split (3 × 2 = 6 tones):** Voiced obstruent onsets
   depressed pitch and introduced breathy voice on the following syllable
   (low register), while voiceless onsets preserved the high register.
   Subsequent **onset devoicing** collapsed the voicing contrast and doubled
   the 3 tonal categories into 6 (in Vietnamese: *ngang/huyền*, *sắc/nặng*,
   *hỏi/ngã*; in Middle Chinese, the analogous *yīn* / *yáng* register split
   doubled 4 earlier categories into 8).

*(Theoretical debate — Haudricourt 1954 vs. Thurgood 2002: Haudricourt
originally framed Stage 1 in terms of direct $F_0$ perturbation — glottal
constriction raising pitch, aspiration lowering it. Thurgood 2002 revised this
model by showing that **phonation / voice quality** — tense/creaky voice from
`*-ʔ` vs. breathy voice from `*-h` and voiced onsets — was the primary
intermediary, explaining why modern Hanoi Vietnamese low-register *nặng*
(`[31ˀ]`, glottalized low falling) and *ngã* (`[3ˀ5]`, glottalized rising)
still retain glottalization and *huyền* (`[21]`) retains breathiness. Similarly,
in Middle Chinese → Mandarin, voiced obstruents behaved differently from voiced
sonorants and devoiced to aspirated stops in *píng* tone vs. unaspirated stops
in oblique tones, while Vietnamese implosives `*ɓ, *ɗ` patterned with the high
register — so a real family cascade must separate stop voicing from sonorants
and implosives.)*

Below is a **schematic two-stage 3 × 2 Haudricourt cascade** illustrating how
AlteruPhono composes Stage 1 (coda-conditioned contour split + coda loss) with
Stage 2 (voiced-stop onset lowering + onset devoicing). We pair attested
Proto-Vietic voiceless-onset etyma (`*kaʔ` 'fish' > *cá* `35`, `*kɔh` 'neck' >
*cổ* `313`, `*pa` 'three' > *ba* `33`, noting `*p > ɓ` separately) and
`*ba` 'grandmother/lady' (> *bà* `21`) alongside schematic voiced-velar
minimal counterparts (`*ɡaʔ`, `*ɡɔh`) to display all six outcomes cleanly:

```python
from alteruphono.derivation import Cascade

haudricourt = (
    Cascade("Two-stage 3x2 tonogenesis (schematic Haudricourt model)")
    # Stage 1: Coda laryngeal contrast -> 3 tone categories, then coda loss
    .add("V[-tone] > @1[+tone_33] / _ #", id="open-level")
    .add("V[-tone] > @1[+tone_35] / _ ʔ #", id="glottal-sắc")
    .add("V[-tone] > @1[+tone_313] / _ h #", id="laryngeal-hỏi")
    .add("ʔ|h > :null: / _ #", id="coda-loss")
    # Stage 2: Voiced-stop onset register split (3 -> 6), then onset devoicing
    .add("V[+tone_33] > @1[+tone_21] / # C[+stop,+voiced] _", id="low-huyền")
    .add("V[+tone_35] > @1[+tone_31] / # C[+stop,+voiced] _", id="low-nặng")
    .add("V[+tone_313] > @1[+tone_214] / # C[+stop,+voiced] _", id="low-ngã")
    .add("C[+stop,+voiced] > @1[-voiced,+voiceless] / # _", id="onset-devoicing")
)

for form in ("p a", "b a", "k a ʔ", "ɡ a ʔ", "k ɔ h", "ɡ ɔ h"):
    print(f"*{form} -> {' '.join(haudricourt.derive(form).output)}")
# => *p a -> p a˧
# => *b a -> p a˨˩
# => *k a ʔ -> k a˧˥
# => *ɡ a ʔ -> k a˧˩
# => *k ɔ h -> k ɔ˧˩˧
# => *ɡ ɔ h -> k ɔ˨˩˦
```

Look at all three voiceless/voiced minimal pairs after the cascade finishes:
the segmental codas (`ʔ`, `h`) and onset voicing (`b`, `ɡ`) have **both**
vanished, yet all six historical contrasts survive intact in the six Chao tone
contours (`˧`, `˨˩`, `˧˥`, `˧˩`, `˧˩˧`, `˨˩˦`). In Chapters 4 and 6, we will
run this cascade backward to see which vanished consonants and earlier tones
AlteruPhono can recover!

> **Formal Note — Prosodic Persistence, Locality Limits, and Tone Orthography**  
>
> 1. **Forward-only prosodic carry:** When a rule does not state a new stress
>    or tone, AlteruPhono 2.0 carries syllable prosody automatically in
>    **aligned same-length rewrites** (`V[+close,+front] > a` on `t i²¹³` →
>    `t a²¹³`) and **fusions** writing a single unmarked tone-bearing unit
>    (`j V > y` on `k j u˥` → `k y˥`; with multiple source vowels, primary
>    stress beats secondary, and nucleus tone picks stressed > most open >
>    first). Literal matches (`á > a`, `ˈa ɯ > e`), explicit target marks
>    (`V > a[-tone]`), expansions (`V > e o`), and length (`ː`, a segmental
>    feature) do not carry prosody. **Crucial caveat:** A class/bundle match
>    naming tone (`V[+tone_55] > a`) is *not* literal and still carries `⁵⁵`
>    (write `a[-tone]` to strip it), and **backward search does not undo
>    prosodic carry** — `Cascade.antecedents` never returns false positives
>    (it verifies forward), but it will not propose `k j u˥` from `k y˥`.
> 2. **Tone orthography & labels:** Replacing a tone preserves the input
>    notation where representable (`a⁵⁵ → a²¹`, `a˥ → a˨˩`; diacritics fall
>    back to Chao letters if the new contour lacks a single diacritic). Adding
>    a numeric tone to an untoned vowel writes Chao letters (level tones
>    collapse to one glyph: `tone_33 → a˧`), whereas adding a named tone
>    (`H, M, L, rising, falling`) writes a diacritic (`á` = `44`, `a̋` = `55`,
>    `ā` = `33`, `à` = `22`, `ȁ` = `11`, `â` = `42`, `ǎ` = `24`). One-digit
>    checked tones (`tone_5`) always print as superscript digits (`a⁵`,
>    distinct from level `a⁵⁵`). Note that `tone_21` is classified as
>    `falling` (not `L`).
> 3. **Syllable & stress predicate edge cases:** `_.stressed` checks **both**
>    primary (`ˈ`) and secondary (`ˌ`) stress, whereas `V[-stress]` tests only
>    the absence of primary stress (so `V[-stress]` matches `ˌa`). Only one
>    `_.<pred>` token is allowed per rule (on the focus), and contradictory
>    compounds (`_.open.closed`) silently match nothing. Syllabic consonants
>    (`ŋ̍⁵⁵`) carry tone/stress features, but are not treated as syllable nuclei
>    by `_.nucleus` / `_.open`.
> 4. **Non-local `...` in backward search:** `...` works in backward search for
>    fixed-length, non-deleting, non-inserting foci (within a 1,000,000-step
>    backtracking budget); standalone `backward()` ignores `_.<pred>`
>    predicates, which are enforced via forward verification in
>    `Cascade.antecedents()`.

---

> **What the Engine Cannot Decide**  
>
> 1. **Phonological vs. phonetic syllable structure:** `max_onset` and the SSP
>    capture canonical templates like Quechua `(C)V(C)` cleanly, but cannot
>    infer language-specific extrasyllabic clusters (such as `/s/+stop`) or
>    morphological re-syllabification unless encoded explicitly.
> 2. **Diachrony vs. synchrony:** The same formalism expresses completed
>    diachronic splits (Cusco coda lenition, Verner's Law, Vietnamese
>    tonogenesis) and active synchronic alternations (Quechua uvular lowering,
>    Guaraní nasal harmony); keeping that analytical status distinct belongs to
>    the linguist.
> 3. **Phonetic mechanisms and sociolinguistic spread:** Formal rules record
>    the phonological mapping between laryngeal segments and Chao contours or
>    between coda stops and fricatives; explaining *why* creaky vs. breathy
>    phonation mediated tonogenesis (Thurgood 2002; Kingston 2011) or how
>    coda lenition spread across colonial southern Peru (Mannheim 1991)
>    requires experimental phonetics, dialectology, and philology.

---

## Further Reading

- Adelaar, W. F. H., with P. C. Muysken (2004). *The Languages of the Andes*.
  Cambridge University Press. (§3.2.5.)
- Armstrong, L. E. (1940). *The Phonetic and Tonal Structure of Kikuyu*.
  Oxford University Press.
- Baxter, W. H., & Sagart, L. (2014). *Old Chinese: A New Reconstruction*.
  Oxford University Press.
- Blevins, J. (2004). *Evolutionary Phonology: The Emergence of Sound
  Patterns*. Cambridge University Press.
- Clements, G. N. (1990). The role of the sonority cycle in core
  syllabification. In J. Kingston & M. E. Beckman (Eds.), *Papers in
  Laboratory Phonology I* (pp. 283–333). Cambridge University Press.
- Davy, J. I. M., & Nurse, D. (1982). Synchronic versions of Dahl's Law: The
  multiple applications of a phonological dissimilation rule. *Journal of
  African Languages and Linguistics*, 4(2), 157–195.
- Estigarribia, B. (2020). *A Grammar of Paraguayan Guarani*. UCL Press.
- Gregores, E., & Suárez, J. A. (1967). *A Description of Colloquial Guaraní*.
  Mouton.
- Haudricourt, A.-G. (1954). De l'origine des tons en viêtnamien. *Journal
  Asiatique*, 242, 69–82.
- Haudricourt, A.-G. (1954b). Comment reconstruire le chinois archaïque.
  *Word*, 10(2–3), 351–364.
- Hock, H. H. (1991). *Principles of Historical Linguistics* (2nd ed.). Mouton
  de Gruyter.
- Hoenigswald, H. M. (1960). *Language Change and Linguistic Reconstruction*.
  University of Chicago Press.
- Kahn, D. (1976). *Syllable-Based Generalizations in English Phonology*. PhD
  dissertation, MIT.
- Kingston, J. (2011). Tonogenesis. In M. van Oostendorp, C. J. Ewen, E. Hume,
  & K. Rice (Eds.), *The Blackwell Companion to Phonology* (pp. 2304–2333).
  Wiley-Blackwell.
- Maiden, M. (1995). *A Linguistic History of Italian*. Longman.
- Mannheim, B. (1991). *The Language of the Inka since the European Invasion*.
  University of Texas Press. (See also Mannheim, B., 1991, "Southern Peruvian
  Quechua consonant lenition", in M. R. Key, Ed., *Language Change in South
  American Indian Languages*, University of Pennsylvania Press.)
- Matisoff, J. A. (1973). Tonogenesis in Southeast Asia. In L. M. Hyman (Ed.),
  *Consonant Types and Tone* (pp. 71–95). Linguistics Program, University of
  Southern California (Southern California Occasional Papers in Linguistics, 1).
- Mello, A. A. S. (2000). *Estudo histórico da família lingüística Tupí-Guaraní:
  aspectos fonológicos e lexicais*. PhD dissertation, UFSC.
- Ringe, D. (2017). *From Proto-Indo-European to Proto-Germanic* (2nd ed.).
  Oxford University Press.
- Rodrigues, A. D. (1984/1985). Relações internas na família lingüística
  Tupí-Guaraní. *Revista de Antropologia*, 27/28, 33–53.
- Rohlfs, G. (1966). *Grammatica storica della lingua italiana e dei suoi
  dialetti: Fonetica*. Einaudi.
- Thurgood, G. (2002). Vietnamese and tonogenesis: Revising the model and the
  analysis. *Diachronica*, 19(2), 333–363.
- Torero, A. (1964). Los dialectos quechuas. *Anales Científicos de la
  Universidad Agraria*, 2(4), 446–478.
- Vennemann, T. (1988). *Preference Laws for Syllable Structure and the
  Explanation of Sound Change: With Special Reference to German, Germanic,
  Italian, and Latin*. Mouton de Gruyter.
- Verner, K. (1877 [1875]). Eine Ausnahme der ersten Lautverschiebung.
  *Zeitschrift für vergleichende Sprachforschung*, 23(2), 97–130.
- Walker, R. (1999). Guaraní voiceless stops in oral versus nasal contexts: An
  acoustical study. *Journal of the International Phonetic Association*, 29(1),
  63–94.
