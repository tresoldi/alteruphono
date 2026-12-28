# Chapter 6: Morphological Conditioning, Boundary Blocking, and Vanished Phonemes

So far, almost every sound law we wrote acted on pure phonology — segments,
natural classes, syllables, and tones. Yet historical linguists have debated
since the nineteenth century how **phonology and morphology interact in
language change**. Strict Neogrammarians (Osthoff & Brugmann 1878; Paul 1880)
and modern stratal phonologists (Kiparsky 1982; Labov 1994; Hale 2007;
Bermúdez-Otero 2015) hold that **primary phonetic sound change is blind to
morphology** — and that apparent morphological conditioning arises through
four concrete historical pathways:

1. **Morphological operations feeding or bleeding a purely phonological law**
   (as when Hausa broken-plural infixation breaks up a consonant cluster and
   bleeds Klingenheben's Law);
2. **Analogical restoration, leveling, or recomposition** across a transparent
   prefix boundary (as in Classical Latin *dēsinō* 'cease' beside unprefixed
   *sinō*);
3. **Morphologization** along the life cycle of phonological processes
   (Bermúdez-Otero 2015), where an originally phonetic rule becomes restricted
   to a grammatical paradigm; and
4. **Lexical stratification and borrowing** (as in Southern Min *wén/bái*
   literary vs. colloquial readings from Chapter 5).

Conversely, sound change often **erases its own phonological or morphological
conditioning**: a Proto-Indo-European laryngeal (`*h₁, *h₂, *h₃`) or a
Proto-Vietic laryngeal coda (`*ʔ, *h`) can vanish completely while leaving
indirect fingerprints on neighboring vowels (coloring, compensatory
lengthening, or tone), and a morpheme boundary `+` can later fuse and
disappear, leaving an apparent "exception" that only makes sense once the
vanished boundary is reconstructed (Hoenigswald 1960).

This chapter covers AlteruPhono 2.0's tools for boundaries (`#`, `##`, `+`),
opaque boundary blocking (`block_morpheme=True`), morphological tags
(`only`/`unless`), and **trace-licensed latent backward recovery**
(`allow_latents=True`), illustrated with non-rhotic English linking-*r*, Cusco
Quechua suffixation, Hausa Klingenheben's Law, Southern Min *wén/bái* strata,
Old → Classical Latin rhotacism, PIE laryngeals, and Proto-Vietic coda
tonogenesis.

---

## 6.1 Utterance Edges (`##`), Word Boundaries (`#`), and Morpheme Boundaries (`+`)

Historical phonology frequently separates **three boundary tiers** (Selkirk
1984; Nespor & Vogel 1986; recall from the Preface that AlteruPhono inverts
classic SPE's `#`/`##` convention):

- **`#` (word boundary):** Matches *any* word boundary — both the outer edges
  of a form (supplied automatically by `Cascade`) and any interior `#` placed
  between words in a phrase.
- **`##` (utterance edge / pause):** Matches *only* the very start or end of
  the utterance, never an interior `#`. *(Write `##` strictly in **rules** —
  never in input forms, where `"##"` is parsed as an unknown segment!)*
- **`+` (morpheme boundary):** By default, laws that mention neither `+` nor
  non-local `...` (which expands to `!(#|+)*`) and leave `block_morpheme=False`
  **see right through `+`** and restore `+` in its aligned position afterward.
  Laws that explicitly write `+` (or `...`) or set `block_morpheme=True` keep
  `+` visible in the segment stream, block cross-boundary matches, and **split
  syllabification domains** at `+`.

### Phrase Sandhi (`#` vs. `##`) and Agglutinative Suffixation (`+`)

In non-rhotic English (Wells 1982; here `/r/` stands for postalveolar `[ɹ]`,
after pre-rhotic vowel lengthening/backing), `/r/` deleted before any consonant
(both word-internally, *cart*, and across a word boundary, *car door*) and
before an utterance pause (*car*), yet survived as **linking-*r*** across an
interior word boundary before a vowel-initial word (*car is*). Pairing `/ _ C`
and `/ _ # C` with `/ _ ##` captures this three-way phrase-sandhi contrast
cleanly.

Moving from phrase-level word boundaries to word-internal morphology, consider
pre-lenition **Cusco–Collao Quechua** (`max_onset=1`, Chapter 2; Mannheim
1991; Adelaar & Muysken 2004, §3.2.5 — noting that coda `*p` weakened along
`[ɸ ~ h ~ x]` before merging with `*k > [x]` in many varieties). When a
single-consonant suffix attaches to a vowel-final stem — agentive `-q` in
`taki+q` ('one who sings') or genitive `-p` in `wasi+p` ('of the house') —
default **`+`-transparency** syllabifies the suffix consonant into the coda of
the stem's final syllable (`ta.ki+q`, `wa.si+p`), so coda lenition fires across
`+` while preserving the boundary! Setting `block_morpheme=True` instead splits
syllabification at `+`, blocking coda lenition on the suffix while still
leniting stem-internal codas (`up.ja+n`, `ʎaq.ta+kuna`):

```python
from alteruphono.derivation import Cascade

# 1. Non-rhotic English linking-r (three-way contrast: pause ## vs. # C vs. # V)
eng = (
    Cascade("Non-rhotic English linking-r")
    .add("r > :null: / _ C", id="pre-c")
    .add("r > :null: / _ # C", id="pre-word-c")
    .add("r > :null: / _ ##", id="pre-pause")
)
for phrase in ("k ɑː r", "k ɑː r # d ɔː", "k ɑː r # ɪ z", "k ɑː r t"):
    print(f"Eng '{phrase}' -> '{' '.join(eng.derive(phrase).output)}'")

# 2. Cusco Quechua stem+suffix: transparent (+) vs. domain-splitting (block_morpheme=True)
# taki+q 'one who sings', wasi+p 'of the house', upja+n 'drinks (3sg)', ʎaqta+kuna 'towns'
qu_trans = Cascade("Cusco (+ transparent)", max_onset=1).add("p|k > x / _.coda").add("q > χ / _.coda")
qu_block = (
    Cascade("Cusco (+ opaque)", max_onset=1)
    .add("p|k > x / _.coda", block_morpheme=True)
    .add("q > χ / _.coda", block_morpheme=True)
)
for form in ("t a k i + q", "w a s i + p", "u p j a + n", "ʎ a q t a + k u n a"):
    t = " ".join(qu_trans.derive(form).output)
    b = " ".join(qu_block.derive(form).output)
    print(f"Quechua {form} | trans: {t} | block: {b}")
# => Eng 'k ɑː r' -> 'k ɑː'
# => Eng 'k ɑː r # d ɔː' -> 'k ɑː # d ɔː'
# => Eng 'k ɑː r # ɪ z' -> 'k ɑː r # ɪ z'
# => Eng 'k ɑː r t' -> 'k ɑː t'
# => Quechua t a k i + q | trans: t a k i + χ | block: t a k i + q
# => Quechua w a s i + p | trans: w a s i + x | block: w a s i + p
# => Quechua u p j a + n | trans: u x j a + n | block: u x j a + n
# => Quechua ʎ a q t a + k u n a | trans: ʎ a χ t a + k u n a | block: ʎ a χ t a + k u n a
```

*(Note: Southern Quechua `ʎaqta` 'town' is Quechua II — Quechua I has `marka`
— and uvular vowel lowering `[takeχ]` is omitted here to isolate coda
lenition.)*

---

## 6.2 Morphological Conditioning (`only` / `unless`): Paradigms and Correlated Strata

When a rule applies only to specific grammatical cells, morphological classes,
or lexical strata — or excludes specific classes such as recent loans — `Law`
accepts `only` (a tag or tuple of tags, evaluated OR-disjunctively: the form
must carry at least one) and `unless` (tags the form must *not* carry, which
override `only` if both match).

Two sharply different historical mechanisms illustrate `only` and `unless`:

1. **Morphology bleeding a purely phonological law — Hausa Klingenheben's Law
   (Chadic, Afroasiatic; Klingenheben 1927/28; Newman 2000, pp. 448–450):**
   In Hausa (`max_onset=1`), the inherited singular of 'itinerant trader' was
   disyllabic **`*fàtkē`**, where coda `*t` underwent **Klingenheben's Law**
   (coda coronal obstruents shifting to rolled alveolar `r̃` `[r]`, distinct
   from native retroflex flap `/ɽ/`), yielding **`fàrkē`** (Sokoto `fàlkē`).
   Its Class 7 **broken plural `fatā̀kē`** was formed morphologically by
   *inserting* the internal long **`-ā-`** plural infix (`CàCCē → CaCā̀Cē`; cf.
   *kàskō ~ kasā̀kē*), which broke up the `-tk-` cluster and **bled**
   Klingenheben's Law! *(Later, as Schuh 1972 famously argued, speakers
   reanalyzed the resulting `r̃ ~ t` alternation via synchronic rule
   inversion.)* Tagging the morphological plural infix with `only="pl"` and
   protecting recent borrowings with `unless="loan"` models the entire
   interaction without inventing a false sound law.
2. **Correlated multi-law strata — Southern Min *wén/bái* (*bûn/pe̍h*, Norman
   1988):** Recall from Chapter 5 Formal Note #2 that stacking two
   `optional=True` laws for the same stratum generates spurious chimeras.
   Tagging both correspondence rules of the Tang/Song literary prestige stratum
   with `only="wen"` ensures that initial and rime correspondences apply
   **together** on literary forms (`放 paŋ → hɔŋ`), while remembering that
   this encodes a **correspondence across correlated borrowing strata**, not an
   unconditional internal sound law `p > h / # _`:

```python
from alteruphono.derivation import Cascade

# 1. Hausa: broken-plural -aː- infixation (only="pl") bleeds Klingenheben's Law (unless="loan")
hausa = (
    Cascade("Hausa broken plural & Klingenheben's Law", max_onset=1)
    .add(":null: > aː / V C _ C V #", id="broken-pl-infix", only="pl", source="Newman 2000")
    .add("t > r / _.coda", id="klingenheben", unless="loan", source="Klingenheben 1927/28")
)
print("Hausa sg (fàrkē):", " ".join(hausa.derive("f a t k e", tags="sg").output))
print("Hausa pl (fatā̀kē):", " ".join(hausa.derive("f a t k e", tags="pl").output))
print("Hausa loan:", " ".join(hausa.derive("f a t k e", tags="loan").output))

# 2. Correlated multi-law Southern Min wen/bai correspondence via tags
smin_strata = (
    Cascade("Southern Min correlated wen/bai strata")
    .add("p > h / # _", id="wen-init", only="wen")
    .add("a > ɔ / _ ŋ #", id="wen-rime", only="wen")
)
print("SMin bai (放):", " ".join(smin_strata.derive("p a ŋ", tags="bai").output))
print("SMin wen (放):", " ".join(smin_strata.derive("p a ŋ", tags="wen").output))
# => Hausa sg (fàrkē): f a r k e
# => Hausa pl (fatā̀kē): f a t aː k e
# => Hausa loan: f a t k e
# => SMin bai (放): p a ŋ
# => SMin wen (放): h ɔ ŋ
```

---

## 6.3 Boundary Blocking and Recovering Vanished Boundaries: Old → Classical Latin Rhotacism

In 4th-century BCE **Old Latin → Classical Latin** (Sihler 1995; Weiss 2020),
intervocalic `*s` voiced and rhotacized (`*s > *z > r / V _ V`, a telescoped
two-step change we will diagnose in Chapter 7), creating famous stem
alternations across inflectional suffixes (Old Latin 3rd-declension genitive
singular `-es`, later weakened to Classical `-is`):
- *flōs* (nom.) ~ Old Latin `*flōs-es` > `*flōr-es` > Classical *flōris* ('flower')
- Old Latin *honōs* (nom., later analogically leveled to *honor*) ~ `*honōs-es` > *honōris* ('honor')

Yet in transparent prefixed compounds such as ***dēsinō*** ('cease', `< dē +
sinō`) and ***reserō*** ('unbolt, unlock', `< re + serō`) — as well as
*resideō* (`< re + sedeō`, with medial vowel weakening `e > i`) — stem-initial
`s` survived un-rhotacized! Crucially, prefix-final `-s` in opaque lexicalized
compounds *did* rhotacize across the prefix boundary (e.g., **`dīrimō`** `<
*dis- + emō` 'separate', **`dīribeō`** `< *dis- + habeō` 'sort out'), showing
that stem-initial `s-` survival in *dēsinō* / *reserō* reflects either a
stratal boundary barrier during recomposition or analogical restoration from
simplex *sinō*, *serō* (Sihler 1995; Weiss 2020).

Setting `block_morpheme=True` on `s > r / V _ V` models that opaque barrier
cleanly. Now look at backward search on fused Classical Latin `d eː s i n oː`:
- With `allow_latents=False`, `d eː s i n oː` has **zero valid antecedents**
  (`[]`) — it looks like an impossible violation of rhotacism!
- With **`allow_latents=True`**, AlteruPhono's trace-licensed latent search
  discovers that restoring a vanished `+` boundary right beside `s`
  counterfactually blocks rhotacism — and because licensing checks **minimal
  counterfactual necessity** for every inserted boundary, even with
  `max_latents=2` it automatically rejects the redundant double-blocker
  `d eː + s + i n oː`, returning *only* `d eː + s i n oː` and `d eː s + i n oː`!

```python
from alteruphono.derivation import Cascade

latin = (
    Cascade("Old -> Classical Latin rhotacism")
    .add("s > r / V _ V", id="rhotacism", block_morpheme=True, source="Weiss 2020")
    .add("+ > :null:", id="boundary-fusion")
)

for form in ("f l oː s e s", "h o n oː s e s", "d eː + s i n oː", "r e + s e r oː"):
    print(f"*{form} -> {' '.join(latin.derive(form).output)}")

# Backward on fused Classical Latin dēsinō:
no_lat = latin.antecedents("d eː s i n oː", allow_latents=False)
with_lat = latin.antecedents_prob("d eː s i n oː", allow_latents=True, max_latents=2)
print("No latents:", [" ".join(f) for f in no_lat.forms])
print("With latents:", [(" ".join(f), round(p, 3)) for f, p, _ in with_lat.entries], f"H={with_lat.entropy:.3f}")
# => *f l oː s e s -> f l oː r e s
# => *h o n oː s e s -> h o n oː r e s
# => *d eː + s i n oː -> d eː s i n oː
# => *r e + s e r oː -> r e s e r oː
# => No latents: []
# => With latents: [('d eː + s i n oː', 0.5), ('d eː s + i n oː', 0.5)] H=1.000
```

Notice that `block_morpheme=True` acts symmetrically on both sides of `+`
(hence both `d eː + s i n oː` and `d eː s + i n oː` get equal `0.5` weight
under the uniform prior), while Latin morphology (`dē-` + `sinō`) immediately
selects `d eː + s i n oː`.

---

## 6.4 Trace-Licensed Recovery of Vanished Phonemes: PIE Laryngeals and Tonogenetic Codas

Why can't standard backward search invert a **context-free deletion** like
`h₁|h₂|h₃ > :null:`? Because allowing a vanished segment to be re-inserted
*anywhere* would turn a two-segment word like `a k` into an infinite forest of
unconstrained ghost strings (`*h₁ a k`, `*h₁ h₃ a h₂ k`, …).

AlteruPhono's **`allow_latents=True`** solves this via **counterfactual
trace-licensing**: a deleted segment from a context-free deletion law is
restored *only* where removing it would counterfactually change the output of
an earlier law — triggering a change, feeding into deletion, or blocking a
`block_morpheme=True` law. Every surviving candidate is verified forward
through the whole cascade, eliminating arbitrary ghost hallucination.

### Case A: Proto-Indo-European Laryngeals (`*h₁, *h₂, *h₃`)

In the crowning triumph of comparative reconstruction, Saussure (1879 [1878])
deduced **two** vanished PIE *coefficients sonantiques* (`*A`, `*O`) from
comparative ablaut patterns; **Möller (1880)** added the third (`*E` = `*h₁`)
and reinterpreted all three as consonantal laryngeals; and **Kuryłowicz
(1927)** dramatically confirmed `*h₂` against surviving Anatolian Hittite `ḫ`
(*ḫanti* 'in front' `< *h₂ent-i`, Gk. *antí*, Lat. *ante*; Beekes 2011; Ringe
2017).

In core (non-Anatolian) Indo-European, consonantal laryngeals vanished, leaving
two classic traces on adjacent `*e` (setting aside interconsonantal vocalization
`*CH̥C` and word-final `*VH#`):
1. **Vowel coloring:** `*h₂` colored adjacent `*e > a` (`*h₂eḱ-` 'sharp' >
   Lat. *acus* 'needle', *aciēs* 'sharp edge', Gk. *ákros* 'tip'), and `*h₃`
   colored adjacent `*e > o` (`*h₃ekʷ-` 'eye, see' > Lat. *oculus*, Gk. *ósse*
   'both eyes', *ómma* 'eye'), while `*h₁` left `*e` uncolored.
2. **Compensatory lengthening before a consonant:** `*Vh₁|h₂|h₃ C > Vː C`
   (e.g., `*stéh₂-mn̥` > Doric Gk. *stā́mōn*, Lat. *stāmen* 'warp';
   `*bʰéh₂-meh₂` > Doric Gk. *phā́mā*, Lat. *fāma* 'report'; `*déh₃-t-` > Lat.
   *dōs, dōtis* 'dowry', Gk. *dṓtōr* 'giver').

Watch `antecedents_prob(..., allow_latents=True, max_latents=1)` recover
vanished laryngeals strictly where coloring or lengthening licenses them:

```python
from alteruphono.derivation import Cascade

pie = (
    Cascade("PIE laryngeals -> core IE")
    .add("e > a / h₂ _", id="h2-color-post")
    .add("e > o / h₃ _", id="h3-color-post")
    .add("e > a / _ h₂", id="h2-color-pre")
    .add("e > o / _ h₃", id="h3-color-pre")
    .add("V > @1[+long] / _ h₁|h₂|h₃ C", id="comp-len")
    .add("h₁|h₂|h₃ > :null:", id="laryngeal-loss")
)

for reflex in ("a k", "o kʷ", "s t aː m", "e k"):
    p = pie.antecedents_prob(reflex, allow_latents=True, max_latents=1)
    print(f"{reflex} ->", [(" ".join(f), round(pr, 3)) for f, pr, _ in p.entries], f"H={p.entropy:.3f}")
# => a k -> [('a k', 0.5), ('h₂ e k', 0.5)] H=1.000
# => o kʷ -> [('h₃ e kʷ', 0.5), ('o kʷ', 0.5)] H=1.000
# => s t aː m -> [('s t a h₁ m', 0.2), ('s t a h₂ m', 0.2), ('s t a h₃ m', 0.2), ('s t aː m', 0.2), ('s t e h₂ m', 0.2)] H=2.322
# => e k -> [('e k', 1.0)] H=0.000
```

Read those four outputs critically as an Indo-Europeanist:
- **`a k`** recovers **`*h₂ e k`** (zero unlicensed `*h₁` or `*h₃`) and
  **`o kʷ`** recovers **`*h₃ e kʷ`** (zero `*h₁` or `*h₂`), while **`e k`**
  hallucinates zero laryngeals (`1.0`).
- **Why do `*a k` and `*s t aː m / *s t a h₁ m / *s t a h₃ m` receive equal
  uniform probability (`0.5` / `0.2`)?** For two exact reasons: (1) under a
  deterministic cascade, every forward-verified pre-image has identical
  likelihood $1.0$ (with zero parsimony penalty for inserting a latent), and
  (2) the cascade encodes **no proto-inventory ban on PIE `*a` / `*aː`**! Once
  an Indo-Europeanist imposes the comparative inventory constraint that PIE had
  no (or marginal) non-laryngeal `*a`/`*aː` (Beekes 2011), `*a k`, `*s t aː m`,
  `*s t a h₁ m`, and `*s t a h₃ m` drop out immediately, leaving **`*h₂ e k`**
  and **`*s t e h₂ m`** uniquely!

### Case B: Recovering Vanished Tonogenetic Codas (`*ʔ`, `*h`)

The exact same counterfactual mechanism recovers vanished laryngeal codas from
Chapter 2's **Proto-Vietic Stage 1 tonogenesis** (Haudricourt 1954; Ferlus
2007 — omitting Chapter 2's open-syllable `33` rule so untoned `p a` stays
unmarked, and noting that Ferlus reconstructs sesquisyllabic `*ʔa-kaːʔ` >
Vietnamese *cá* `k a˧˥` 'fish', `*koh` > *cổ* `k o˧˩˧` 'neck', contrasting
with `*kɔh` > *cỏ* `k ɔ˧˩˧` 'grass', and `*paː` > *ba* 'three'):

```python
from alteruphono.derivation import Cascade

coda_tone = (
    Cascade("Proto-Vietic coda tonogenesis (Stage 1)")
    .add("V[-tone] > @1[+tone_35] / _ ʔ #", id="glottal-sắc")
    .add("V[-tone] > @1[+tone_313] / _ h #", id="laryngeal-hỏi")
    .add("ʔ|h > :null:", id="laryngeal-loss")
)

for reflex in ("k a˧˥", "k o˧˩˧", "p a"):
    p = coda_tone.antecedents_prob(reflex, allow_latents=True, max_latents=1)
    print(f"{reflex} ->", [(" ".join(f), round(pr, 3)) for f, pr, _ in p.entries], f"H={p.entropy:.3f}")
# => k a˧˥ -> [('k a ʔ', 0.5), ('k a˧˥', 0.5)] H=1.000
# => k o˧˩˧ -> [('k o h', 0.5), ('k o˧˩˧', 0.5)] H=1.000
# => p a -> [('p a', 1.0)] H=0.000
```

Again, the tone contours cleanly separate `*k a ʔ` (`k a˧˥`) from `*k o h`
(`k o˧˩˧`) while hallucinating zero codas on `p a` — and again, already-toned
`*k a˧˥` and `*k o˧˩˧` survive at `0.5` solely because the cascade has no
external constraint stating that Proto-Vietic was atonal!

> **Quantitative & Formal Note — Context-Free Deletions, Latent Licensing, and Tag Scope**  
>
> 1. **Context-free vs. conditioned deletion (and historical trade-off):**
>    A conditioned deletion (`ʔ|h > :null: / _ #`) is inverted unconditionally
>    by standard `backward` at every `#` boundary (even without licensing tone).
>    A **context-free** deletion (`h₁|h₂|h₃ > :null:`, `+ > :null:`,
>    `ʔ|h > :null:`) is handled strictly by `allow_latents=True` via
>    counterfactual trace-licensing. *(Linguistic trade-off: Proto-Vietic lost
>    `*ʔ, *h` specifically in **coda** position while keeping onset `h-` in
>    `hai` 'two' and `hoa` 'flower'; writing `ʔ|h > :null:` unconditionally is
>    a formal device valid on `h`-initial-free stems like `kaʔ`, `koh`.)*
> 2. **What `allow_latents=True` restores:** Context-free **single-segment**
>    deletions of concrete literals, `|` choices (`h₁|h₂|h₃`), `{...}` sets, or
>    `;` single-segment deletions (`max_latents` defaults to `2`; multi-segment
>    deletions like `h₁ h₂ > :null:` and open classes like `C > :null:` are not
>    expanded into concrete segments). Each inserted latent must satisfy
>    **minimal counterfactual necessity** (triggering a rule, feeding into
>    deletion, or blocking a `block_morpheme=True` rule) and pass full forward
>    verification. *(Recall from Chapter 5 Formal Note #4: when combined with
>    `prob < 1.0` laws in `antecedents_prob`, latent paths that require
>    skipping an optional law are not enumerated.)*
> 3. **Boundary alignment (`+` and `...`):** Laws mentioning neither `+` nor
>    `...` with `block_morpheme=False` strip `+`, run, and re-insert `+` via
>    minimal-distance segment alignment (`merkmal`); insertions right at a
>    boundary are placed *after* `+`, and completely deleted morphemes leave
>    adjacent `+ +`. Laws mentioning `+` or `...` (or setting
>    `block_morpheme=True`) keep `+` visible and split syllabification domains.
> 4. **Tag-aware vs. untagged operations:** Pass `tags=...` to `derive()`,
>    `derive_prob()`, `derive_dist()`, `antecedents()`, `antecedents_prob()`,
>    and `check()`. By contrast, **`audit()`, `reconstruct()`, `induce_laws()`,
>    and `infer_chronology()` accept neither `tags` nor `allow_latents`**:
>    specifically, `audit()`, `reconstruct()`, `induce_laws()`, and C99
>    `ap_chronology_infer()` evaluate with empty tags (silently skipping any
>    law carrying `only=...`!), while Python `infer_chronology()` bypasses
>    tags on `+`-free forms.

---

> **What the Engine Cannot Decide**  
>
> 1. **Trace-free vanished segments (`*h₁` before `e`):** Counterfactual
>    trace-licensing cannot recover a segment that left *zero* segmental trace
>    in the cascade (e.g., initial `*h₁` in `*h₁es-ti > Lat. est, Skt. ásti`).
>    Inferring `*h₁` there requires comparing full-grade `*h₁es-ti` against
>    zero-grade `*h₁s-énti` (`> Skt. sánti, Goth. sind, Doric Gk. entí`, beside
>    Latin analogical *o*-grade `sunt < *h₁s-ónti`) under PIE's `*CeC-`
>    root-shape constraint, or citing Greek prothetic `e-` (`*h₁reudʰ- > Gk.
>    eruthrós` vs. `Lat. ruber`) — comparative and paradigm-level inference
>    handled by our sibling library `historia`.
> 2. **Phonological blocking vs. analogical restoration:** In Latin *dēsinō*
>    and *reserō*, `block_morpheme=True` records that rhotacism failed to
>    surface across `+` — it cannot decide between stratal blocking during
>    recomposition and later **analogical leveling** from simplex *sinō*,
>    *serō* (cf. also *honōs → honor* and prefix-final rhotacism in *dīrimō*).
> 3. **Proto-inventory bans and morpheme cuts:** Local trace-licensing ranks
>    `d eː + s i n oː` equal to `d eː s + i n oː` and `*k a ʔ` equal to
>    `*k a˧˥`; identifying the true morpheme boundary (`dē-` + `sinō`) and
>    ruling out proto-tones or non-laryngeal PIE `*a` belongs to morphology and
>    comparative reconstruction.

*(Runtime note: In the browser WASM adapter and workbench, `@max_onset N`,
`[block-morpheme]`, `[optional]`/`[sporadic]`/`[prob=...]`,
`[only=...]`/`[unless=...]`, `allow_latents` (`max_latents`), and the
probabilistic methods `derive_prob`, `derive_dist`, and `antecedents_prob`
are all supported alongside C99 and Python.)*

---

## Further Reading

- Adelaar, W. F. H., with P. C. Muysken (2004). *The Languages of the Andes*.
  Cambridge University Press. (§3.2.5.)
- Beekes, R. S. P. (2011). *Comparative Indo-European Linguistics: An
  Introduction* (2nd ed., rev. M. de Vaan). John Benjamins.
- Bermúdez-Otero, R. (2015). Amphichronic explanation and the life cycle of
  phonological processes. In P. Honeybone & J. Salmons (Eds.), *The Oxford
  Handbook of Historical Phonology* (pp. 374–399). Oxford University Press.
- de Vaan, M. (2008). *Etymological Dictionary of Latin and the Other Italic
  Languages*. Brill.
- Ferlus, M. (2007). *Lexique de racines proto-viet-muong (Proto-Vietic
  lexicon)*. CRLAO / SEAlang Mon-Khmer Etymological Dictionary.
- Hale, M. (2007). *Historical Linguistics: Theory and Method*. Blackwell.
- Haudricourt, A.-G. (1954). De l'origine des tons en viêtnamien. *Journal
  Asiatique*, 242, 69–82.
- Hoenigswald, H. M. (1960). *Language Change and Linguistic Reconstruction*.
  University of Chicago Press.
- Kiparsky, P. (1982). Lexical morphology and phonology. In I.-S. Yang (Ed.),
  *Linguistics in the Morning Calm* (pp. 3–91). Hanshin.
- Klingenheben, A. (1927/28). Die Silbenauslautgesetze des Hausa.
  *Zeitschrift für Eingeborenensprachen*, 18, 272–297.
- Kuryłowicz, J. (1927). `ə` indoeuropéen et `ḫ` hittite. In *Symbolae
  grammaticae in honorem Ioannis Rozwadowski*, Vol. 1 (pp. 95–104).
- Labov, W. (1994). *Principles of Linguistic Change, Vol. 1: Internal Factors*.
  Blackwell.
- Mannheim, B. (1991). *The Language of the Inka since the European Invasion*.
  University of Texas Press.
- Möller, H. (1880). Review of F. Kluge (1879), *Beiträge zur Geschichte der
  germanischen Conjugation*. *Englische Studien*, 3, 148–164.
- Nespor, M., & Vogel, I. (1986). *Prosodic Phonology*. Foris.
- Newman, P. (2000). *The Hausa Language: An Encyclopedic Reference Grammar*.
  Yale University Press. (pp. 448–450.)
- Norman, J. (1988). *Chinese*. Cambridge University Press. (Ch. 9, §9.4.)
- Osthoff, H., & Brugmann, K. (1878). *Morphologische Untersuchungen auf dem
  Gebiete der indogermanischen Sprachen*, Vol. 1. Hirzel.
- Paul, H. (1880). *Principien der Sprachgeschichte*. Niemeyer.
- Ringe, D. (2017). *From Proto-Indo-European to Proto-Germanic* (2nd ed.).
  Oxford University Press.
- Saussure, F. de (1879 [1878]). *Mémoire sur le système primitif des voyelles
  dans les langues indo-européennes*. Teubner.
- Schuh, R. G. (1972). Rule inversion in Chadic. *Studies in African
  Linguistics*, 3(3), 379–397.
- Selkirk, E. O. (1984). *Phonology and Syntax: The Relation between Sound and
  Structure*. MIT Press.
- Sihler, A. L. (1995). *New Comparative Grammar of Greek and Latin*. Oxford
  University Press.
- Weiss, M. (2020). *Outline of the Historical and Comparative Grammar of
  Latin* (2nd ed.). Beech Stave Press.
- Wells, J. C. (1982). *Accents of English* (3 vols.). Cambridge University
  Press.
