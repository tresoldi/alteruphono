# AlteruPhono: A Comprehensive Guide

*For graduate students and researchers in historical and comparative linguistics*

## 1. Introduction

AlteruPhono 2.0 is a C99-first library (with Python Stable-ABI, R, CLI, and
WASM bindings) for modeling phonological sound changes. Backed by the
`merkmal` feature-geometry engine, it provides a fast, formally sound pipeline
for historical phonology: rule parsing, forward application, backward
reconstruction, executable sound-law cascades with probabilities and
uncertainty propagation, rule naturalness diagnostics, relative chronology
inference, law induction from residue, and prosodic analysis.

*(Multi-language wordlist alignment, correspondence pooling, phylogeny, and
Bayesian comparative reconstruction live in the sibling C99 library
`historia`, which builds directly on `alteruphono` and `merkmal`.)*

**What you can do with AlteruPhono 2.0:**

- Define sound change rules in extended SPE-style notation (feature bundles,
  non-local `...` contexts, syllable/stress/openness predicates, tones,
  simultaneous push-chain laws, and morpheme boundaries)
- Apply rules forward (~0.21 µs in C99) and backward (~1.01 µs) with exact
  forward-verified soundness
- Propagate optional/sporadic laws and uncertain polymorphic inputs through
  cascades, obtaining exact posterior distributions and Shannon entropy
- Recover vanished phonemes (such as PIE laryngeals or tonogenetic codas) and
  fused morpheme boundaries via trace-licensed latent backward search
- Diagnose rule naturalness, phonological telescoping, and uncertainty
  (`diagnose_rule` / `ap_diagnose_rule`) with optional empirical `cms` models
- Infer relative chronologies, audit cognate regularity, and induce missing
  laws from residue
- Syllabify sequences using the Sonority Sequencing Principle

**Requirements:** Python 3.12+ (for the Python package) or a C99 compiler + CMake.

```bash
pip install alteruphono
```

### 1.1 For Historical Linguists Using the Space

This section is written for historical linguists who are using the Hugging Face
Space and are not primarily interested in programming details. The central
point is that AlteruPhono is a formal tool for testing hypotheses about
**regular sound change**. It does not replace philological judgment; it makes
your assumptions explicit and checks what follows from them.

In practice, the Space gives you three research actions. The **Forward**
operation asks what outcomes follow if a proposed rule is applied to a set of
forms. The **Backward** operation asks which earlier forms are compatible with
an attested form under that same rule. The **Validate** operation checks rule
well-formedness so that failures are not confused with notation errors.

Because the same rule can be tested quickly across many lexical items (one form
per line), the Space is useful for exploratory comparative work, internal
reconstruction, and refinement of conditioning environments.

#### Why this is not plain string replacement or regex

| Approach | Typical behavior | Limitation for historical phonology | AlteruPhono advantage |
|---------|-------------------|-------------------------------------|------------------------|
| Plain string replacement | Replaces exact character strings | No classes, no environment, no phonological conditioning | Uses classes (`V`, `C`, `N`, etc.) and environments (`V _ V`, `# _`) |
| Regex | Matches symbol patterns | Tracks symbols, not phonological structure; not reconstruction-oriented | Supports correspondence sets, back-references, and backward candidate generation |
| AlteruPhono | Applies phonological rules to segmented forms | Requires explicit segmentation and rule assumptions | Encodes regularity and conditioning environments directly |

Regex remains excellent for textual pattern search and corpus preprocessing, but
historical analysis usually requires more than symbol substitution. Sound
change proposals are about conditioned phonological behavior, class membership,
and structural position. AlteruPhono is designed for that analytical level.

#### How to work with results in the Space

A productive workflow is to begin with one explicit rule and a small but
representative form set. Run the same rule across multiple lines, inspect where
it succeeds and fails, then adjust conditioning only when necessary. If a rule
is failing unexpectedly, validate it first and then inspect segmentation and
context assumptions.

Interpret outputs as consequences of assumptions, not as historical proof.
Forward output answers: "what should happen if this rule is correct?" Backward
output answers: "which earlier forms remain possible under this rule?" Multiple
backward candidates are expected; that ambiguity is intrinsic to reconstruction,
not a software defect.

#### How to read outputs responsibly

When outputs overgenerate, that usually indicates underspecified conditioning,
missing rule ordering, or mixed strata in the dataset. Under-generation often
indicates that conditioning is too strict, segmentation is inconsistent, or the
hypothesis is wrong for part of the lexicon. In both cases, external evidence
remains decisive: correspondence structure, chronology, morphology, and
philological constraints must adjudicate among candidates.

#### Scope and limits (important)

AlteruPhono formalizes regular change, but historical language change includes
processes that are not fully rule-regular. The Space does not independently
model analogy, paradigm leveling, borrowing, areal convergence, or full
sociolinguistic lexical diffusion. It also does not decide chronology or
historical plausibility for you. Those decisions remain analytical tasks for
the researcher.

#### Typical use cases in historical linguistics

Typical strong uses include stress-testing proposed correspondences across
cognate sets, checking whether a rule inventory can derive observed daughter
forms, comparing competing analyses with different conditioning environments,
and exploring feeding/bleeding effects before committing to a relative
chronology. A practical discipline is to keep explicit labels in your notes for
`attested changes`, `reconstructed changes`, and `proposed changes`, so that
formal outputs are not conflated with evidential status.

If you keep that distinction clear, the Space functions as it should: a
transparent comparative instrument for evaluating hypotheses, not a black-box
reconstruction oracle.

---

## 2. Sound Change Rules: Theory and Notation

### 2.1 Background

The Neogrammarian hypothesis holds that sound changes are regular — they apply
without exception in a given phonological environment. AlteruPhono encodes this
principle directly: a rule either matches or it doesn't, and when it matches it
always applies (unless using gradient/probabilistic mode).

Rules follow the SPE (Sound Pattern of English) notation:

```
A > B / C _ D
```

Read as: "A becomes B in the environment after C and before D", where `_` marks
the position of the sound undergoing change.

### 2.2 Rule Syntax

AlteruPhono accepts rules in several equivalent formats:

| Syntax | Meaning |
|--------|---------|
| `p > b` | Unconditional: p becomes b everywhere |
| `p → b` | Same (Unicode arrow) |
| `p -> b` | Same (ASCII arrow) |
| `p > b / V _ V` | Conditional: p becomes b between vowels |
| `p > b / # _` | p becomes b after word boundary (word-initially) |

### 2.3 Notation Elements

| Element | Meaning | Example |
|---------|---------|---------|
| `#` | Word/morpheme boundary | `# _ V` (word-initial before vowel) |
| `##` | A pause: the edge of the form only, not a boundary inside it (2.0) | `r > :null: / _ ##` |
| `_` | Focus position in context | `V _ V` (between vowels) |
| `:null:` | Deletion (zero) | `C > :null:` (delete consonant) |
| `@1`, `@2` | Back-reference (1-indexed) | `@1` refers to first matched element |
| `@1[+voiced]` | Back-ref with feature modifier | Voice the matched consonant |
| `p\|b` | Choice (match either p or b) | `p\|b > f` |
| `{p\|b}` | Correspondence set | `{p\|b} > {f\|v}` (p↔f, b↔v) |
| `C+`, `C*`, `V?` | Quantifiers: one-or-more, zero-or-more, zero-or-one | `C+ > :null:` (delete cluster) |
| `...` | Non-local variable-span context (`!(#\|+)*`, does not cross boundaries) (2.0) | `k > ɣ / _ ... C[-voiced]` (Dahl's Law) |
| `_.onset`, `_.nucleus`, `_.coda` | Focus in a syllable onset, nucleus, or coda (2.0) | `C > :null: / V _.coda` |
| `_.open`, `_.closed`, `_.stressed`, `_.unstressed` | Open/closed or stressed/unstressed syllable predicate, combinable with dots (2.0) | `ɛ > j e / _.open.stressed` |
| `[-voice]`, `C[+long]` | A feature bundle as a pattern (2.0) | `a > ʌ / _ C[-voice]` |
| `ˈa`, `V[+stress]` | Stress, written on the vowel and matched as a feature (2.0) | `f > v / V[-stress] _` |
| `á`, `a˥˩`, `a³¹`, `V[H]`, `V[tone_51]` | Tone, a feature of the vowel (2.0) | `V > @1[tone_35] / _ ʔ` |
| `+` | Morpheme boundary in a form; laws that do not write it see through it (2.0) | `t > d / _ +` |
| `!V` | Negation (anything but a vowel) | `!V` matches consonants |
| `!p\|b` | Negation of choice | Matches anything except p or b |

### 2.4 Sound Classes

Sound classes are uppercase letters that match sets of sounds by feature:

| Class | Description | Features |
|-------|-------------|------------------|
| `V` | Vowels | `vowel` |
| `C` | Consonants | `consonant` |
| `N` | Nasal consonants | `consonant,nasal` |
| `S` | Plosives (stops) | `stop` |
| `SV`, `SVL` | Voiced, voiceless plosives | `stop,voiced`, `stop,voiceless` |
| `F` | Fricatives | `fricative` |
| `L` | Laterals | `lateral` |
| `R` | Resonants | `consonant,-stop` |
| `K` | Velars | `velar` |

The full list is in `resources/classes.tsv`. A class may carry a negative
feature (`R` is `consonant,-stop`: a consonant that is not a stop).

### 2.5 Notation added in 2.0

1.x refused each of the following forms, or accepted it and then never
matched it, so a rule that used it silently did nothing. Rules that worked in
1.x mean what they meant (the parity harness checks this; see
`docs/v2/PARITY.md`).

**Insertion.** `:null:` as the whole input inserts between its contexts:

```text
:null: > u / f _ r          f r e n t e  →  f u r e n t e   (anaptyxis)
:null: > e / # _ s C        s t a        →  e s t a         (prothesis)
```

**Feature bundles.** `[f,g]` matches any sound with features f and g;
`CLASS[f,g]` adds them to the class's own. `+f` (or bare `f`) requires a
feature, `-f` requires its absence; `+voice` and `-voice` are read as
`voiced` and `voiceless`. An unknown feature or class is a parse error, never
a pattern that matches nothing.

```text
a > ʌ / _ C[-voice]                       (a before a voiceless consonant)
[+stop,-voice] > @1[+voiced] / V _ V      (intervocalic voicing)
```

**Back-references in the match.** `@k` in the input matches the same sound
as token k (with a modifier, that sound so modified):

```text
V C @2 > @1 @2              a t t a  →  a t a   (degemination)
```

**The syllable position and prosodic status of the focus.** `_.onset`,
`_.nucleus`, `_.coda`, `_.open`, `_.closed`, `_.stressed`, and `_.unstressed`
in place of `_` require the focus to stand in a syllable satisfying that
predicate. Predicates can be dot-joined into compound conditions evaluated as
a bitmask conjunction:

```text
C > :null: / _.coda             p a s t a    →  p a t a
ɛ > j e / _.open.stressed       p ˈɛ d e     →  p j e d e    (open stressed syllable)
                                p ˈɛ r d e   →  p ˈɛ r d e   (closed stressed syllable: untouched)
V[-stressed] > ə / _.unstressed
```

**Non-local `...` contexts.** `...` stands for zero or more intervening
non-boundary segments (`!(#|+)*`), allowing action-at-a-distance rules such
as Dahl's Law (voicing dissimilation in Bantu), vowel harmony, and long-distance
assimilation or dissimilation. It works in both forward and backward search
without crossing word (`#`) or morpheme (`+`) boundaries:

```text
k > ɣ / _ ... C[-voiced]        k e k a  →  ɣ e k a    (Kikuyu Dahl's Law)
                                k e g a  →  k e g a    (voiced following C: untouched)
```

Running `backward` (or `Cascade.antecedents`) on `ɣ e k a` recovers both
`*ɣ e k a` and `*k e k a`.

**Tonogenesis and register-split backward recovery.** Combining voiced-onset
conditioning with tone-contour modifiers models Sino-Tibetan and Southeast
Asian Yin/Yang tone splits, while trace-licensed latent backward recovers both
earlier register tones and vanished tonogenetic codas (`*ʔ`, `*h`):

```text
V[+tone_55] > @1[+tone_21] / C[+voiced] _   # voiced onset lowers high tone (Yang register)
V[-tone] > @1[+tone_35] / _ ʔ               # glottal coda induces rising tone
ʔ > :null: / _ #                             # coda deletion (recovered via allow_latents=True)
```

**Simultaneous laws.** In a `Cascade` (and a `Law`), rules separated by `;`
are one change: every rule reads the same input, and at each position the
first rule that matches rewrites. This is the push chain that a sequence of
laws cannot state:

```text
aː > eː ; eː > iː           n aː m  →  n eː m   (in sequence: n iː m)
```

**Sets of sequences.** A set whose alternatives are sequences is the
simultaneous law of one rule per alternative:

```text
{n k|š k} > {h k|s k}       =  n k > h k ; š k > s k
```

Sets of sequences in one rule must have the same number of alternatives.
`ap_rule_parse` (and `parse_rule`) still read one rule: the `;` and set
expansion belong to laws.

A simultaneous law may contain quantified rules (`C+`, `C*`, `V?`; N5; before
N5 it was refused). Nothing changes in the semantics: at each position the
first rule that matches there rewrites, and a quantified rule's focus is as
long as what it matched at that position. A focus that matched nothing (`C*`
taking none) rewrites nothing; its output is written before the sound there,
as for an insertion. So the order of the rules decides where two of them
could match at the same position, as for fixed-length rules:

```text
C* a > ã ; t > ð            t a t  →  ã ð       (C* a takes "t a")
t > ð ; C* a > ã            t a t  →  ð ã ð     (the t goes first; C* a then matches a alone)
C+ > :null: / _ # ; a > ã / _ #
                            p a s t  →  p a     (in sequence: p ã)
```

**Boundaries inside a form.** A `Cascade` keeps a `#` inside a form (a word
or morpheme boundary), so sandhi can be stated: `k > g / m # _` gives
`a m # g a` from `a m # k a`. The outer boundaries are dropped and put back,
as before.

**A pause is not a word boundary.** `#` matches any boundary, inside the
form or at its edge, as in 1.x. `##` matches only the edges of the form, which
is the pause before and after an utterance. A phrase is then one form with
word boundaries inside it, and a law can tell the two apart. Non-rhotic
English lost r before a consonant and before a pause, but kept it before a
vowel-initial word:

```text
r > :null: / _ ##           k ɑː r # ɪ z  →  k ɑː r # ɪ z   (linking r kept)
                            k ɑː r        →  k ɑː
r > :null: / _ #            k ɑː r # ɪ z  →  k ɑː # ɪ z     (# is any boundary)
```

A form's interior boundaries survive backward too: the antecedents of
`a # x a` under `{p|t|k} > {f|θ|x} / V # _` are `a # k a` and `a # x a`.

**The longest onset is a property of the language.** `_.onset`, `_.nucleus`
and `_.coda` use a syllabifier that maximises onsets by sonority, up to three
consonants, as 1.x did. A language without complex onsets needs a limit of
one, or `u p j a` (Quechua) is syllabified u.pja and `b a k n a` (Hausa)
ba.kna. The limit is set on the cascade:

```python
Cascade("Cusco", max_onset=1).add("p > x / _.coda").derive("u p j a")   # u x j a
```

In C it is `ap_cascade_set_max_onset` (every law, including those added
later) or `ap_rule_set_max_onset` (one rule). A word-initial cluster is
still an onset whatever the limit.

**Graphemes the feature system does not know.** 1.x gave them no features,
so no class matched them. Now, in order: `ɚ` and `ɝ` are read as `ə˞` and
`ɜ˞`; combining accents, index digits (`h₃`), stress marks, tone letters and
superscript tone digits are set aside to find the segment (`h₃` is classed
as `h`, `a³¹` as a vowel, whose tone is then read as below); a sequence of vowels
(`aɪ`, `ai`) is a vowel, with the features its parts share. A grapheme none
of these resolves (`H`) still has no features. The grapheme itself is kept
as written.

Before all of these (N5), the Sinological spellings of the retroflex
affricates, `t` or `d` before `ʂ` or `ʐ` with or without a tie (`tʂ`, `tʂʰ`,
`dʐ`, `t͡ʂ`), are read as `ʈʂ`, `ʈʂʰ`, `ɖʐ`, whose features they then have
(modifier letters and length included: `tʂʷ` as `ʈʂʷ`). Every other stop and
fricative of one place and voicing is already found under its tie-less
spelling (`ts`, `tʃ`, `tɕ`, `tθ`, `tɬ`, `pf`, `kx`, `qχ` and their voiced
pairs). A pair whose voicing differs (`tʐ`) or whose places differ (`kʂ`) is
not read as an affricate. A modifier applied to such a sound writes the
feature system's spelling: `@1[-aspirated]` on `tʂʰ` gives `ʈʂ`.

A feature pattern (a class such as `V`, a bundle such as `[voiceless]`) never
matches a sound without features, so a rule that relies on one silently does
nothing there. To find such sounds, watch them (N5; off by default, and
matching is the same either way):

```python
from alteruphono import watch_featureless

with watch_featureless() as seen:          # warn=False to collect silently
    cascade.derive("Hq a")
seen.graphemes                             # ("Hq",), one FeaturelessWarning each
```

A literal atom (`Hq > x`) is not a feature test and is not noted. In C:
`ap_context_watch_featureless` and `ap_context_featureless_tested`.

**Stress and tone (N3).** Both are features of the vowel that carries them.
merkmal describes segments and leaves stress out on purpose (it is a property
of the syllable), and the 1.x projection keeps only five tone contours, so
alteruphono reads both from the written marks:

- stress: `ˈ` (primary) or `ˌ` (secondary) written before the vowel, `ˈa`;
  the features are `stress` and `secondary_stress`. The mark goes on the
  vowel, not before the onset: `p ˈa t a`. A mark on a consonant (`ˈka`) is
  not read, as in 1.x;
- tone: the Chao contour, `tone_NN` or `tone_NNN` (`tone_44`, `tone_51`,
  `tone_214`), read from IPA diacritics as merkmal reads them (`á` 44, `à`
  22, `ā` 33, `a̋` 55, `ȁ` 11, `â` 42, `ǎ` 24), from Chao letters (`a˥˩`) or
  from superscript digits (`a³¹`). A level tone is written twice (`tone_44`),
  and runs are collapsed (`a˥˥˩` is 51, `a⁵⁵⁵` is 55). One superscript digit
  alone (`a⁵`) is Chao's short tone of checked syllables, `tone_5` (N6),
  which is not `tone_55`: Xiamen's 陽入 5 and 陰平 55 are two tones. One
  Chao letter (`a˥`) is the level tone, 55, as IPA has it. From the contour
  come `tone` (any tone), `H` (level 4 or 5, short or not), `M` (3), `L` (1
  or 2), `rising` and `falling`, and 1.x's names (`with_high_tone` and the
  others) where the contour is one of 1.x's five. A name of the shape
  `tone_…` that is not one of these (`tone_444`, `tone_6`) is a parse error,
  in a match and in a modifier alike. Tone is read on vowels and on syllabic
  consonants (`ŋ̍⁵⁵`, `m̩³¹`; N6), not on other consonants: `ś` is a
  consonant.

Classes use them like any feature, and back-references change them:

```text
f > v / V[-stress] _                 a f ˈa  →  a v ˈa      (Verner's environment)
V[+stress] > @1[-stress]             p ˈa    →  p a
V > @1[+stress] / # C+ _             p a t a →  p ˈa t a
V > @1[H] / _ ʔ                      t a ʔ   →  t á ʔ       (tonogenesis)
V[-tone] ʔ > @1[tone_35] :null:      m a ʔ   →  m a˧˥
V[tone_51] > @1[tone_53]             m a˥˩   →  m a˥˧
V[H] > @1[+close]                    p á     →  p í         (tone kept)
```

A back-reference that changes a vowel keeps its stress and tone, and a
modifier that sets a tone replaces the old one. The tone is written as the
form wrote it (diacritic, Chao letters or digits). On a vowel without tone,
a tone given by number (`tone_35`) is written in Chao letters, and one given
by name (`H`, `falling`) with one of the seven diacritics above where one
fits. A literal atom matches its grapheme, as in 1.x: `a > e` does not apply
to `á` or `ˈa`; write `V[...]` or the marked grapheme (`ˈaː > ˈoː`).

**Fusion keeps stress and tone (N5).** Stress and tone belong to the
syllable, and a rule that fuses segments says nothing about them, so they
are not lost with the segments it removes. When the focus of two or more
segments is rewritten as fewer, the stress and tone of the focus vowels that
no back-reference continues pass to the vowel the rule writes, provided it
writes exactly one vowel and that vowel has no stress or tone of its own:

```text
j V > y                  k j u˥   →  k y˥       (before N5: k y)
j V[close,back,rounded] > y      k j u˥˩  →  k y˥˩
V V > e                  p ˈa i   →  p ˈe
V C > o                  p á n    →  p ó
```

- The stress passed on is the strongest of the removed vowels (primary
  before secondary). The tone is the nucleus's: the stressed vowel among
  the toned ones, else the most open, else the first (`á ì` gives `é`,
  `á ˈì` gives `ˈè`). The tone is written in the nucleus's style
  (diacritic, Chao letters or digits).
- A vowel the rule writes with its own tone (`j V > ý`) keeps it, and a
  back-reference (`j V > @2[front]`) keeps its own as before.
- Nothing passes when the rule writes no vowel (`j V > w`) or more than one
  (`V V n > e o`): which vowel would carry it is not stated. A vowel the
  rule writes with its own tone counts (N6: `V V n > ý e` passes nothing to
  `e`; before, it did).
- A rewrite of the same length is aligned position by position (N6; before
  N6 it was applied as written, as in 1.x, and `V > e` on `á` gave `e`); see
  "An aligned rewrite keeps stress and tone (N6)" below.
- Length is a feature of the segment (merkmal's `long`), not of the
  syllable, and is not passed on: `j V > y` on `uː` gives `y`; write `yː`.
- Backward does not undo the carry: the written vowel is a literal and
  matches only its own grapheme. `Cascade.antecedents` verifies every
  candidate forward, so it proposes nothing false, but it does not find
  `k j u˥` from `k y˥`.
- Gradient application below strength 1 (`engine.gradient`) runs 1.x's
  Python matcher, which knows neither N3's prosody nor this.

**Tone-bearing consonants, one-digit tones, sounds with brackets (N6).**
Six faults that histling's Sinitic cascades met, each fixed so that a rule
either does what it says or is refused:

- *Syllabic consonants bear tone.* `ŋ̍⁵⁵` has `tone_55`, `H` and `tone`, so
  `[syllabic,tone_55]`, `C[tone_55]` and `[nasal,tone_55]` match it, and a
  modifier changes its tone as on a vowel. `V` is still vowels only. Stress
  written on one (`ˈn̩`) is read too. A fusion onto one keeps the tone as onto
  a vowel: `V ŋ > ŋ̍` on `t ɔ⁵⁵ ŋ` gives `t ŋ̍⁵⁵` (before N6: `t ŋ̍`).
- *One-digit tones are valid everywhere.* `V[tone_5]` matches `a⁵` and not
  `a⁵⁵`; `@1[tone_5]` writes `a⁵`. Before N6 the match was a parse error
  and the modifier was silently ignored. Neither Chao letters nor diacritics
  write a short tone, so it is always written in digits.
- *A sound with a bracket* is that sound so modified, read as a modifier
  reads the bracket. `i[tone_213]` is i with tone 213: in a match it
  matches by its features, whatever the spelling (`i²¹³`, `i˨˩˧`), and
  never a sound with other features (`iː²¹³`, `i²⁴`, plain `i`); in an
  output it is written as a modifier writes it (`e[tone_213]` gives `e˨˩˧`,
  `a[-tone]` gives `a`). Every feature must be known, as in a bundle, and
  the sound must have features (`Hq[+long]` is refused).

**An aligned rewrite keeps stress and tone (N6).** The N5 reasoning applies
to a rewrite that keeps the number of segments: the rule writes a vowel
without saying anything about its tone, so the tone of the sound it replaces
is not lost. The focus and the output are aligned position by position, and
a vowel or syllabic consonant written there without stress or tone of its
own takes those of the sound it replaces:

```text
V[close,front] > a       t i²¹³      →  t a²¹³    (before N6: t a)
V > e                    p á         →  p é
V ŋ > ŋ̍ ŋ                ɔ⁵⁵ ŋ       →  ŋ̍⁵⁵ ŋ
V V > e o                p á ì       →  p é ò
```

What a rule states is kept as stated, here and in a fusion:

- a sound matched as a literal states its marks, so nothing passes from it:
  `{á|é} > {a|e}` and `ˈa > a` remove the tone and the stress, and
  `ˈa ɯ > e` gives `e` (N5 gave `ˈe`). A class, a bundle or a negation is a
  pattern and states only the features it names: `V[tone_5] > e` on `a⁵`
  gives `e⁵`;
- a sound written with its own tone (`V > é`) or with a bracket
  (`V > a[-tone]`, `V > e[tone_33]`) keeps what it writes;
- a sound a back-reference continues keeps its own (`V C > e @1` passes
  nothing to `e`), and a consonant that is not syllabic bears nothing
  (`V > j`).

A rewrite to more segments than the focus (`V > e o`) is not aligned and
passes nothing; a diphthongisation that should keep the stress is written
with a back-reference (`V[+stress,open-mid] > j @1[close-mid]`). As for
fusion, backward does not undo the carry, and `engine.gradient` below
strength 1 does not do it.

**How an added tone is written (N6).** A modifier rewrites one sound and does
not see the others, so the tone it writes follows that sound: on a sound
that has a tone, in the style its tone was written in (`a³¹` > `a²⁴`, `a˧˩`
> `a˨˦`, `á` > `ǎ`); on a sound without one, a tone given by number in Chao
letters (`a˨˦`) and one given by name as a diacritic where one fits (`ǎ`); a
short tone always in digits (`a⁵`). Vowels and syllabic consonants follow
the same rule (before N6, `[syllabic] > @1[tone_24]` wrote `ŋ̌̍`, now
`ŋ̍˨˦`). A cascade that writes its forms in digits should therefore give its
forms a tone to replace, rather than add one to an untoned sound, or
normalise the spelling of its outputs.

**Morphological conditioning (N3).** A law can be restricted to forms with
given morphological tags. `only` lists tags of which a form needs one (all
forms if empty), `unless` tags of which it may have none:

```python
c = Cascade("Hausa", max_onset=1)
c.add("V > :null: / V C _ C V #", id="syncope", only="sg")
c.add("t > r / _.coda", id="Klingenheben")
c.derive("f a t a k e", tags="sg").output    # f a r k e   (fàrkē, singular)
c.derive("f a t a k e", tags="pl").output    # f a t a k e (fatàkē, plural)
```

The tags are names, which alteruphono does not interpret; they reach
`derive`, `antecedents` and `check`, and a form given none has none. In C:
`ap_cascade_set_law_tags`, and `ap_cascade_derive_tagged`,
`ap_cascade_antecedents_tagged`, `ap_cascade_check_tagged`.

**The morpheme boundary (N3).** `+` in a form is a morpheme boundary. A law
that writes `+` in its rule sees it as a segment (`t > d / _ +`); every other
law applies as if it were not there, and the boundary is put back after the
segments of the morpheme before it:

```text
t > d / V _ V          k a t + a        →  k a d + a
t > d / _ +            k a t + a        →  k a d + a
:null: > ə / t _ a     k a t + a        →  k a t + ə a   (an insertion at the boundary follows it)
V > :null: / C _ C V   k a t + a + t a  →  k t + + t a   (a deleted morpheme leaves its boundaries)
```

The boundary is put back by aligning the form before and after the law, a
changed segment with what it most resembles (merkmal's distance); where a law
fuses segments across a boundary, the boundary goes on one side of the
result. This is the cascade's behaviour (`Cascade`, `Law.apply`, the
`ap_cascade_*` calls); 1.x's `forward` and `backward` keep reading `+` as a
segment.

**Copying place.** This was already notation: a back-reference with a
modifier keeps the features it does not change, so a prestop copies the
place of its nasal:

```text
N > @1[-nasal,+stop] @1 / V _ V     a m a n a ŋ a  →  a b m a d n a ɡ ŋ a
```

Note that IPA `y` is the close front rounded vowel. The Australianist and
Americanist palatal glide is IPA `j`.

---

## 3. Getting Started: Forward and Backward

### 3.1 Parsing Rules and Sequences

```python
from alteruphono import parse_rule, parse_sequence

# Parse a sound change rule
rule = parse_rule("p > b / V _ V")

# Parse a phonological sequence
seq = parse_sequence("# a p a #")
# Returns: (Boundary(), Sound("a"), Sound("p"), Sound("a"), Boundary())
```

The parser normalizes Unicode (NFD), collapses whitespace, and accepts `>`,
`→`, and `->` as the rule operator. Each element in the parsed sequence is
either a `Sound` (with grapheme and features) or a `Boundary`.

### 3.2 Forward Application

Forward application simulates language evolution — given a proto-form and a
rule, produce the daughter form:

```python
from alteruphono import parse_rule, parse_sequence, forward

# Intervocalic voicing: p > b between vowels
rule = parse_rule("p > b / V _ V")
seq = parse_sequence("# a p a #")
result = forward(seq, rule)
print(" ".join(str(e) for e in result))
# → # a b a #
```

More examples:

```python
# Final devoicing: voiced stops become voiceless word-finally
rule = parse_rule("b > p / _ #")
seq = parse_sequence("# a b #")
result = forward(seq, rule)
# → # a p #

# Consonant deletion: delete consonant between vowels
rule = parse_rule("C > :null: / V _ V")
seq = parse_sequence("# a t a #")
result = forward(seq, rule)
# → # a a #

# Cluster simplification with quantifier
rule = parse_rule("C+ > :null: / _ #")
seq = parse_sequence("# a s t #")
result = forward(seq, rule)
# → # a #

# Feature modification with back-reference
rule = parse_rule("C > @1[+voiced] / V _ V")
seq = parse_sequence("# a t a #")
result = forward(seq, rule)
# → # a d a #
```

### 3.3 Backward Reconstruction

Backward application reverses a rule: given a daughter form and the rule that
produced it, reconstruct possible proto-forms:

```python
from alteruphono import parse_rule, parse_sequence, backward

rule = parse_rule("p > b / V _ V")
daughter = parse_sequence("# a b a #")
protos = backward(daughter, rule)
for proto in protos:
    print(" ".join(str(e) for e in proto))
# → # a b a #    (no change — daughter form is also valid proto)
# → # a p a #    (proto-form before the rule applied)
```

`backward()` returns a list of possible proto-form tuples, since a daughter
form may be the result of the rule applying or may be unchanged.

### 3.4 Correspondence Sets

Correspondence sets let you model systematic sound correspondences:

```python
rule = parse_rule("{p|b} > {f|v}")
# p maps to f, b maps to v (by index)

seq = parse_sequence("# p a b a #")
result = forward(seq, rule)
# → # f a v a #
```

---

## 4. Feature Systems

### 4.1 Theory

Phonological features are the atomic properties of sounds. A voiceless
bilabial stop [p] has features like `consonant`, `voiceless`, `bilabial`,
`stop`. Feature systems define how graphemes map to feature bundles and how
feature bundles map back to graphemes.

AlteruPhono ships with three systems that share a 7,356-sound inventory
from `sounds.tsv`.

### 4.2 Using Feature Systems

```python
from alteruphono.features import sound, get_system, list_systems, set_default

# List available systems
print(list_systems())  # → ['ipa', 'tresoldi', 'distinctive']

# Create a Sound with feature lookup (uses default system)
s = sound("p")
print(s.features)
# → frozenset({'consonant', 'voiceless', 'bilabial', 'stop'})

# Sound classes return partial sounds
v = sound("V")
print(v.partial)   # → True
print(v.features)  # → frozenset({'vowel'})

# Get a specific system
sys = get_system("ipa")

# Look up features for a grapheme
feats = sys.grapheme_to_features("t")
# → frozenset({'consonant', 'voiceless', 'alveolar', 'stop'})

# Reverse lookup: features to grapheme
grapheme = sys.features_to_grapheme(frozenset({"consonant", "voiced", "bilabial", "stop"}))
# → 'b'

# Compute phonological distance between two sounds
dist = sys.sound_distance(
    sys.grapheme_to_features("p"),
    sys.grapheme_to_features("b"),
)
# → small float (differ only in voicing)

# Switch the default system
set_default("tresoldi")
```

### 4.3 The Three Systems

**IPA Categorical (`ipa`)** — The default system. Features are categorical
strings extracted from the NAME column of `sounds.tsv` (e.g., `consonant`,
`voiced`, `bilabial`, `stop`). Supports negative features in class matching
(e.g., `-stop` excludes stops). Sound distance uses the feature geometry tree.

**Tresoldi (`tresoldi`)** — A broader feature set preserving the full IPA
description including all modifiers, secondary articulations, and tonal
features. Same 7,356-sound inventory, richer feature representation.
Geometry-based sound distance.

**Distinctive (`distinctive`)** — Maps categorical features to 32 scalar
dimensions (`ScalarDimension` objects), each ranging from -1.0 to +1.0.
Dimensions are organized by geometry node: Laryngeal (voice, spread glottis,
constricted glottis, breathy voice, creaky voice), Manner (sonorant,
continuant, nasal, lateral, strident, delayed release, tap, syllabic), Labial
(labial, round), Coronal (coronal, anterior, distributed, apical), Dorsal
(dorsal, high, low, back), TongueRoot (ATR), and Prosodic (long, nasalized,
labialized, palatalized, pharyngealized, ejective, stress, tone). Dimension
weights are computed from inverse tree depth for geometry-aware distance.

### 4.4 Feature Geometry

The feature geometry tree (`alteruphono.features.geometry.GEOMETRY`) implements
the Clements & Hume (1995) hierarchical model. The tree organizes features
into a hierarchy that captures phonological naturalness:

```
Root
├── Laryngeal
│   ├── voice (voiced / voiceless)
│   ├── spread_glottis (aspirated)
│   ├── constricted_glottis (glottalized)
│   ├── breathy_voice (breathy)
│   └── creaky_voice (creaky)
├── Manner
│   ├── sonorant (sonorant / obstruent)
│   ├── continuant
│   ├── nasal
│   ├── lateral
│   ├── strident (sibilant)
│   ├── delayed_release (affricate)
│   ├── tap_feature (tap)
│   └── syllabic (syllabic / non-syllabic)
├── Place
│   ├── Labial
│   │   └── round (rounded / unrounded)
│   ├── Coronal
│   │   ├── anterior
│   │   └── distributed
│   ├── Dorsal
│   │   ├── high (close / open)
│   │   ├── low (near-open / near-close)
│   │   └── back (back / front)
│   ├── Pharyngeal
│   │   ├── pharyngeal
│   │   └── epiglottal
│   └── Glottal
│       └── glottal
├── TongueRoot
│   └── ATR (advanced-tongue-root / retracted-tongue-root)
└── Prosodic
    ├── long
    ├── nasalized
    ├── labialized
    ├── palatalized
    ├── pharyngealized
    ├── ejective
    └── primary-stress
```

The tree provides:
- **Feature distance**: Tree-edge distance between two feature values
- **Mutual exclusivity**: Sibling features under the same parent are mutually exclusive
- **Weighted sound distance**: Features deeper in the tree contribute less to overall distance

### 4.5 Custom Feature Systems

Any object satisfying the `FeatureSystem` protocol can be registered:

```python
from alteruphono.features import register
from alteruphono.features.protocol import FeatureSystem

class MySystem:
    @property
    def name(self) -> str:
        return "custom"

    def grapheme_to_features(self, grapheme: str) -> frozenset[str] | None: ...
    def features_to_grapheme(self, features: frozenset[str]) -> str | None: ...
    def is_class(self, grapheme: str) -> bool: ...
    def class_features(self, grapheme: str) -> frozenset[str] | None: ...
    def add_features(self, base: frozenset[str], added: frozenset[str]) -> frozenset[str]: ...
    def partial_match(self, pattern: frozenset[str], target: frozenset[str]) -> bool: ...
    def feature_distance(self, feat_a: str, feat_b: str) -> float: ...
    def sound_distance(self, feats_a: frozenset[str], feats_b: frozenset[str]) -> float: ...

register("custom", MySystem())
```

---

## 5. Pattern Matching

### 5.1 The Match Engine

`match_pattern()` is the core matching function. It checks whether a sequence
of elements matches a pattern of tokens:

```python
from alteruphono import parse_rule, parse_sequence, match_pattern

rule = parse_rule("V C V > @1 @2[+voiced] @3")
seq = parse_sequence("# a t a #")

# Match the ante pattern against a subsequence
result = match_pattern(seq[1:4], rule.ante)
print(result.matched)   # → True
print(result.bindings)  # → (Sound("a"), Sound("t"), Sound("a"))
print(result.span)      # → 3
```

### 5.2 Sound Classes and Partial Matching

Sound classes like `V`, `C`, `N` create partial sounds — their features must
be a subset of the target sound's features:

```python
from alteruphono.features import sound

# V matches any sound with 'vowel' in its features
v = sound("V")  # Sound(grapheme="V", features=frozenset({"vowel"}), partial=True)

# So V matches "a" because {"vowel"} ⊆ {"vowel", "open", "front", "unrounded"}
```

### 5.3 Negation

Negation tokens match anything that does NOT match the inner pattern:

```python
rule = parse_rule("!V > :null: / _ #")
# Matches any non-vowel before word boundary and deletes it
```

### 5.4 Quantifiers

Quantified patterns support variable-length matching:

```python
# C+ matches one or more consonants (greedy)
rule = parse_rule("C+ > :null: / _ #")
seq = parse_sequence("# a n t #")
result = forward(seq, rule)
# → # a #  (both n and t are deleted)

# V? matches zero or one vowel
rule = parse_rule("V? C > :null: @1")
# Optionally matches a vowel before a consonant

# C* matches zero or more consonants (greedy); the Latin accent on a long
# penult, whatever the consonants around it
rule = parse_rule("V[+long] > @1[+stress] / _ C* V C* #")
```

The matching engine uses recursive backtracking: `+` and `*` are greedy (try
most matches first; `*` tries none last), `?` tries skip-first (0 matches, then 1).

### 5.5 Syllable Conditions

Rules can be conditioned on syllable position, openness, and stress — including
dot-joined compounds such as `_.open.stressed`:

```python
# Voice consonants only in onset position
rule = parse_rule("C > @1[+voiced] / _.onset")

# Italian open stressed syllable diphthongization
rule = parse_rule("ɛ > j e / _.open.stressed")
```

This builds a syllable map from the sequence automatically whenever syllable
predicates (`_.onset`, `_.nucleus`, `_.coda`, `_.open`, `_.closed`,
`_.stressed`, `_.unstressed`) appear in a rule.

---

## 6. The Sound Change Engine

### 6.1 Rule Types

The engine provides structured rule types with metadata:

```python
from alteruphono.engine import CategoricalRule, GradientRule, RuleSet

# Categorical: always applies at full strength
rule = CategoricalRule(source="p > b / V _ V", name="intervocalic voicing")

# Gradient: applies with a probability (0.0 to 1.0)
rule = GradientRule(
    source="p > b / V _ V",
    strength=0.7,    # 70% probability at each match site
    name="lenition",
    seed=42,          # for reproducibility
)
```

### 6.2 Rule Sets and the Engine

```python
from alteruphono.engine import SoundChangeEngine, CategoricalRule, RuleSet
from alteruphono import parse_sequence

# Build a rule set (rules apply in order)
rs = RuleSet(name="Grimm's Law")
rs.add(CategoricalRule(source="p > f", name="p→f"))
rs.add(CategoricalRule(source="t > θ", name="t→θ"))
rs.add(CategoricalRule(source="k > x", name="k→x"))

# Apply the entire rule set
engine = SoundChangeEngine()
seq = parse_sequence("# p a t e r #")
result = engine.apply_ruleset(seq, rs)
print(" ".join(str(e) for e in result))
# → # f a θ e r #
```

### 6.3 Trajectories

Track each rule's effect step by step:

```python
trajectory = engine.apply_with_trajectory(seq, rs)
for step in trajectory.steps:
    if step.changed:
        print(f"{step.rule_name}: {step.input_str} → {step.output_str}")
# → p→f: # p a t e r # → # f a t e r #
# → t→θ: # f a t e r # → # f a θ e r #
# → k→x: (no change)
```

### 6.4 Gradient Application

Gradient rules apply probabilistically, useful for modeling sound changes
in progress or variable application:

```python
from alteruphono.engine import apply_gradient

# Apply with 50% probability at each match site
result = apply_gradient(seq, "p > b", strength=0.5, seed=42)
```

At `strength >= 1.0`, every match site is changed. At `strength <= 0.0`,
no changes occur. Between 0 and 1, each match site gets an independent
coin flip.

### 6.5 Rule Ordering Analysis

Rule ordering is a central concern in phonological theory. AlteruPhono
can analyze pairwise rule interactions:

```python
from alteruphono.engine import analyze_interactions, recommend_ordering, RuleSet, CategoricalRule

rs = RuleSet()
rs.add(CategoricalRule(source="t > s / _ i", name="palatalization"))
rs.add(CategoricalRule(source="s > h / _ #", name="debuccalization"))

interactions = analyze_interactions(rs)
for ri in interactions:
    print(f"{ri.rule_a} / {ri.rule_b}: {ri.interaction.value}")
    # → FEEDING, BLEEDING, COUNTERFEEDING, COUNTERBLEEDING, or INDEPENDENT

recommendations = recommend_ordering(interactions)
for r in recommendations:
    print(r)
# → "FEEDING: 't > s / _ i' feeds 's > h / _ #' — apply ... before ..."
# → "Suggested order: 't > s / _ i' → 's > h / _ #'"
```

**Interaction types:**

- **Feeding**: Rule A creates the environment for Rule B to apply
- **Bleeding**: Rule A removes the environment for Rule B
- **Counterfeeding**: Rule B could feed Rule A, but doesn't in A→B order
- **Counterbleeding**: Rule A could bleed Rule B, but doesn't in A→B order
- **Independent**: Rules don't interact

The `recommend_ordering()` function also attempts a topological sort to
suggest a consistent rule ordering.

---

## 7. Cascades, Morpheme-Boundary Blocking, Latent Antecedents, and Law Induction

*(Multi-language wordlist alignment, correspondence pooling, phylogeny, and
proto-form reconstruction previously in `alteruphono.comparative` were
extracted into the sibling C99 library `historia` prior to 2.0.0 so that
AlteruPhono stays strictly focused as the C99 sound-change and derivation
engine.)*

### 7.1 Morpheme-Boundary Blocking (`block_morpheme` / `AP_LAW_BLOCK_MORPHEME`)

By default, a law that does not write `+` sees through morpheme boundaries.
Setting `block_morpheme=True` on a `Law` (in C: `ap_cascade_set_law_flags(cas,
idx, AP_LAW_BLOCK_MORPHEME)`; in CLI/WASM/R rule files: `[block-morpheme]`
prefix) makes `+` an opaque barrier that blocks cross-morpheme matches and
splits syllabification domains (`_.onset`, `_.nucleus`, `_.coda`):

```python
from alteruphono.derivation import Cascade

cas = (
    Cascade("Romance")
    .add("p > b / V _ V", id="voicing", block_morpheme=True)
    .add("+ > :null:", id="fusion")
)
cas.derive("r e + p u t a").output   # ("r", "e", "p", "u", "t", "a")
cas.derive("r e + p a p a").output   # ("r", "e", "p", "a", "b", "a")
cas.derive("l u p u").output         # ("l", "u", "b", "u")
```

### 7.2 Trace-Licensed Latent Backward (`allow_latents` / `ap_cascade_antecedents_latent`)

Single-rule `backward` cannot invert a context-free deletion (`h₂ > :null:`,
`+ > :null:`) without inventing infinitely many preimages. Passing
`allow_latents=True, max_latents=2` to `Cascade.antecedents()` (in C:
`ap_cascade_antecedents_latent`; in CLI: `alteruphono antecedents --latents 2`)
restores deleted segments strictly where an earlier law in the cascade
counterfactually licenses each insertion — either triggering a change (such as
PIE laryngeal colouring or compensatory lengthening) or blocking a
`block_morpheme` law before boundary fusion. Unlicensed insertions are dropped
and every survivor is verified forward through the entire cascade:

```python
pie = (
    Cascade("PIE")
    .add("e > a / h₂ _", id="h2-color")
    .add("e > o / h₃ _", id="h3-color")
    .add("V > @1[+long] / _ h₁|h₂|h₃ C", id="comp-len")
    .add("h₁|h₂|h₃ > :null:", id="loss")
)
pie.antecedents("a k", allow_latents=True, max_latents=1).forms      # includes ("h₂", "e", "k")
cas.antecedents("r e p u t a", allow_latents=True, max_latents=1).forms  # recovers ("r", "e", "+", "p", "u", "t", "a")
```

### 7.3 Probabilistic, Optional, and Sporadic Laws & Uncertainty Propagation

Regular sound laws (`prob=1.0`, the default) coexist in real language history
with optional changes, sporadic changes, and competing dialectal strata (such
as Sinitic literary *wen* vs. colloquial *bai* readings). A `Law` accepts
`optional=True` (default `prob=0.5`), `sporadic=True` (default `prob=0.15`),
or an explicit `prob` in `(0.0, 1.0]`:

- `Cascade.derive_prob(form)` computes the **exact** discrete probability
  distribution (`FormDistribution`) over derived outcomes, along with Shannon
  entropy $H = -\sum p \log_2 p$ in bits (no Monte Carlo sampling noise).
- `Cascade.derive_dist(inputs)` propagates an uncertain or polymorphic input
  distribution `[(form, prior), ...]` through any deterministic or
  probabilistic cascade.
- `Cascade.antecedents_prob(reflex, allow_latents=...)` scores every
  forward-verified antecedent by exact cascade likelihood
  $P(\text{reflex} \mid \text{antecedent}, \text{cascade})$, returning
  normalized posterior probabilities and reconstruction entropy
  $H(\text{antecedent} \mid \text{reflex})$ in bits.

```python
from alteruphono.derivation import Cascade

# Sinitic wen/bai optional labiodentalization (60% literary, 40% colloquial)
cas = Cascade("Sinitic").add("p > f / _ u", id="wen-bai", optional=True, prob=0.6)

dist = cas.derive_prob("p u")
dist.probs       # {("f", "u"): 0.6, ("p", "u"): 0.4}
dist.entropy     # 0.97095... bits

# Propagate an uncertain philological input (70% *p u, 30% *b u)
uncertain = cas.derive_dist([("p u", 0.7), ("b u", 0.3)])
uncertain.probs  # {("f", "u"): 0.42, ("b", "u"): 0.30, ("p", "u"): 0.28}

# Posterior-scored antecedents under a merger or optional law
post = cas.antecedents_prob("f u")
post.probs       # {("f", "u"): 0.625, ("p", "u"): 0.375}
post.entropy     # 0.95443... bits
```

In C99 (`include/alteruphono.h`): `AP_LAW_OPTIONAL`, `AP_LAW_SPORADIC`,
`ap_cascade_set_law_prob`, `ap_cascade_derive_prob`, `ap_cascade_derive_dist`,
and `ap_cascade_antecedents_prob`.

### 7.4 Rule Naturalness, Telescoping, and Uncertainty Diagnostics

`diagnose_rule` (C99: `ap_diagnose_rule`; CLI: `alteruphono diagnose`; WASM:
`alteruphono_diagnose_rule`) evaluates whether a proposed rule is a plausible
single diachronic step or a likely telescoped multi-step shortcut, and reports
both a calibrated probability and its binary Shannon entropy:

```python
from alteruphono import diagnose_rule

d1 = diagnose_rule("p > b / V _ V")
# d1["direction"] == +1, d1["likely_telescoped"] == False
# d1["naturalness_prob"] ≈ 0.859, d1["uncertainty"] ≈ 0.587 bits

d2 = diagnose_rule("p > h")
# d2["likely_telescoped"] == True, d2["suggested_intermediate"] == "p > f > h"
# d2["naturalness_prob"] ≈ 0.198, d2["uncertainty"] ≈ 0.718 bits
```

Passing an empirical `alteruphono.model.ChangeModel` (`model=...`, e.g. from a
`cms` pack) applies a Bayesian logit update on top of the typological prior and
populates `has_empirical`, `empirical_eta`, and `empirical_logprob`.

### 7.5 Law Induction from Residue

`alteruphono.induction.induce_laws` proposes laws for what a daughter's cascade
leaves unexplained (ROADMAP C3). The cognate sets are split, seeded, into
training and held-out sets. Candidates `x > y / L _ R` come from the training
residue only, ranked on training, and scored once on the held-out sets. The
held-out numbers never feed back into the ranking. Environments the training
sets cannot tell apart are counted as ties, not resolved.

```python
from alteruphono.derivation import Cascade
from alteruphono.induction import induce_laws

ind = induce_laws(Cascade("West").add("u > o / _ #"), protos, reflexes, seed=1)
for c in ind.best():
    print(c.law.rule, c.train, c.held_out, c.tied)
```

The search runs in the C engine (`ap_induce`, include/alteruphono.h), so
callers outside Python get the same induction. With the same split, C and
Python give identical results. The Python wrapper passes its seeded split as
explicit set ids. A C caller can instead ask for a fraction and a seed;
that split is drawn with SplitMix64 and differs from Python's.

`kinds` chooses the kinds of law proposed: `"substitution"`, `"deletion"`
and `"insertion"` (`AP_INDUCE_*` bits in C). The default is the first two,
as before insertions were added. An insertion, `:null: > y / L _ R`, has at
least one slot conditioned: with both unconditioned, it would insert between
any two segments. A correspondence of a kind not asked for is listed in
`ind.uninduced`. The kinds share one ranking, but they are rivals side by
side, and `ind.best(kind)` takes one kind:

```python
ind = induce_laws(Cascade("given"), protos, reflexes, seed=3,
                  kinds=("substitution", "deletion", "insertion"))
print(ind.best("insertion")[0].law.rule)  # prothesis, e.g. :null: > e / # _ F
```

`Candidate.rivals` links them: the indices of the candidates of another
kind that derive in full one of the same training sets (at their
placements, with `place`). Each of the two alone accounts for that set's
whole residue, so they are two readings of the same change, such as a
metathesis over a class and the metathesis of one pair. The link is
symmetric. It decides nothing: which reading to prefer is not the
induction's call.

Each slot is still one segment wide. A condition beyond the neighbour, such
as English intrusive r (`:null: > ɹ / {ɔː|ɑː} _ # V`, conditioned on the
next word's vowel), is out of reach (tests/test_induction_insertions.py).

`environments` chooses a slot's options beside no condition, `#` and the
observed neighbours. `"classes"`, the default, adds the sound classes
holding an observed neighbour. `"bundles"` adds the features all observed
neighbours share, as `C[...]`, `V[...]` or `[...]`, and each relaxation of
that bundle by one feature. A feature that changes nothing in the universe
is dropped: nasals are all voiced, so the bundle is `C[+nasal]`, not
`C[+nasal,+voiced]`. Where the forms carry stress, a vowel bundle can also
say `V[-stress]`, which Verner's law needs. A bundle's generality is the
number of graphemes of the universe it admits, as a class's is its members,
so the two compete on one scale.

The `"merged"` kind groups correspondences into one law over the members'
minimal bundle, proposed beside the members' own laws:

- the same feature change, as p:b, t:d and k:g give
  `C[+stop,+voiceless] > @1[+voiced] / V _ V`;
- deletions of consonants, or of vowels, as `C[+nasal] > :null: / # _`;
- one target, as `C[+nasal] > m / _ #`;
- a shared core change whose members differ in other features, as
  Grimm's p:f, t:θ, k:x (all lose stop and gain fricative, but p and t
  change place too). The modifier of the core change is tried first;
  where it does not map every member, the group falls back to a set law
  over the members, `{k|p|t} > {x|f|θ}`.

A group is kept only if its law, applied alone, maps every member.
`Candidate.members` gives each member's gains, among the training and
held-out sets showing that member:

```python
ind = induce_laws(Cascade("given"), protos, reflexes, seed=1,
                  kinds=("substitution", "deletion", "merged"),
                  environments=("classes", "bundles"))
for c in ind.best("merged"):
    print(c.law.rule, [(m.pattern, m.held_out_gained) for m in c.members])
```

A merged law whose gains come from one member is no better evidence than
that member's own law, and the breakdown shows it. A set law and a
modifier can both be proposed for overlapping groups (Verner's four
fricatives as a set, the three that change only voicing as a modifier);
they are scored side by side.

The `"multi-segment"` kind reads adjacent residue in one form as a single
change, a run, and proposes it beside its one-segment parts:

- two to two, `n t > l d`;
- fusion, `a i > e`;
- fission, `o > w a` (`o > w o` is an insertion of w, and is induced as one);
- metathesis, written `a r > @2 @1`.

A run's sides are its segments without the alignment's gaps, so a change
the alignment writes in two ways is one pattern. Where a metathesis comes
out as an insertion and a deletion (`t a k a > t a a k`, the moved vowel
equal to its other neighbour), it is read back as the swap. With
`"merged"` also asked for, metatheses of segments of the same kinds are
grouped over each position's bundle: the pairs of a final
consonant-vowel swap give `C V > @2 @1 / _ #`.

By default a candidate is scored after the cascade's last law. With
`place=True` every candidate is also tried before each law, and the
ranking uses its best position. This matters for a law that a later law
counterfeeds or counterbleeds: palatalisation before a raising `e > i`
leaves the raised vowels' `k` alone, so `k > tʃ / _ i` breaks those sets
when added at the end and none when placed first.

```python
given = Cascade("given", [Law("e > i", id="raise"), Law("p > f", id="spir")])
ind = induce_laws(given, protos, reflexes, seed=1, place=True, reorder=3)
c = ind.candidates[0]
p = c.placement
print(c.law.rule, p.position, p.tied, p.train, p.later)
# k > tʃ / _ i 0 (0,) 8 gained, 0 broken of 18; ... {'counterfeeding': 6, ...}
```

`Placement.position` is the best position (k: before law k; the number
of laws: after the last), the latest when several tie, and `tied` lists
every tying position. A law that interacts with nothing on these forms
ties everywhere; the data cannot date it. `earlier` and `later` count the
training sets on which the candidate feeds, bleeds, counterfeeds or
counterbleeds the law before and the law after it, classified as
`alteruphono.chronology` does.

With `reorder=k` the first k candidates are also re-ordered. The laws in
the candidate's interaction closure (those interacting with it, those
interacting with them, and so on) are permuted with it, exhaustively,
in the slots they hold; the other laws keep their places. Up to
`max_reorder` laws (8) are permuted, and beyond that nothing is.
`Placement.reordering` gives the best order (the candidate as `*`), how
many orders tie, its scores, and whether it does better than the
placement. A re-ordering is a proposal about the given chronology and is
never applied. A misorder among laws unconnected to the candidate is
outside its reach: that is `infer_chronology`'s question.

With `place`, a law's environment is read at every stage of the
derivation as well as after the last law. Each residue segment is aligned
back to the earlier forms, and where it is still there its neighbours
give slot options of their own. So `k > tʃ / _ e`, followed by `e > i`, is
proposed as such, although no `e` is left after the last law: it removes
no residue there, and is kept because it removes residue at its best
position. The focus is read the same way: where a residue segment was
another segment at an earlier stage, the change is also proposed on that
segment. A palatalisation of long l followed by a degemination leaves
`l : ʎ` after the last law, and any law on `l` also catches the old single
l; read where it was still long, the law is `lː > ʎ`. Such changes form
patterns of their own, and merge only with each other.

So is the output. Read after the last law, the Spanish palatalisation of
long l comes out as `lː > j`, because a later law turned the palatal
lateral into j. When the output is one segment or a set of them, each is
replaced in turn by the segments of the training forms and of the
cascade's own laws, at any of the candidate's tying positions. A variant
that scores better replaces the output, and `Placement.end_rule` keeps
the reading after the last law. A variant that scores as well, and is the
only such segment, is not taken: a law and its detour through a later
law's input fit the data equally unless an intervening law acts on the
intermediate segment, so the data do not choose. It is reported as
`Placement.alt_rule`, with its tying positions in `alt_tied`: for Latin
long l, `lː > j`, with `lː > ʎ` beside it, tying only before yeísmo and
after the law that would have turned the palatal into ʒ. This holds for
substitutions, deletions and insertions; merged and multi-segment laws
keep the environments of the derived forms.

---

## 8. Prosody and Syllabification

### 8.1 Sonority Sequencing Principle

AlteruPhono syllabifies sequences using the Sonority Sequencing Principle
(SSP): onsets rise in sonority toward the nucleus, and codas fall. The
default sonority scale is:

| Sonority Level | Sound Types |
|:-:|---|
| 5 | Vowels |
| 4 | Approximants, Laterals |
| 3 | Trills, Taps |
| 2 | Nasals |
| 1 | Fricatives |
| 0 | Stops, Affricates, Clicks, Implosives |

### 8.2 Basic Syllabification

```python
from alteruphono.prosody import syllabify, ProsodicWord, Syllable
from alteruphono.features import sound

sounds = tuple(sound(g) for g in ["p", "a", "t", "a"])
word = syllabify(sounds)

print(f"Syllables: {len(word)}")  # → 2
for syl in word.syllables:
    onset  = "".join(str(s) for s in syl.onset)
    nuc    = "".join(str(s) for s in syl.nucleus)
    coda   = "".join(str(s) for s in syl.coda)
    print(f"  σ: onset={onset or '∅'} nucleus={nuc} coda={coda or '∅'}")
# → σ: onset=p nucleus=a coda=∅
# → σ: onset=t nucleus=a coda=∅
```

### 8.3 Syllable Constraints

```python
from alteruphono.prosody import SyllableConstraints

constraints = SyllableConstraints(
    allow_s_cluster=True,   # Allow sC onsets (e.g., English /st/)
    max_onset=3,
    max_coda=3,
    sonority_scale=tuple({   # Custom sonority scale
        "vowel": 5,
        "approximant": 4,
        "lateral": 4,
        "trill": 3,
        "tap": 3,
        "nasal": 2,
        "fricative": 1,
        "stop": 0,
    }.items()),
)

word = syllabify(sounds, constraints=constraints)
```

### 8.4 Syllable-Conditioned Rules

Syllable structure feeds back into rule application. Use syllable condition
tokens in rules:

```python
from alteruphono import parse_rule, parse_sequence, forward

# Voice consonants only in onset position
rule = parse_rule("C > @1[+voiced] / _.onset")
seq = parse_sequence("# a p t a #")
result = forward(seq, rule)
```

When a rule contains syllable predicates (`_.onset`, `_.nucleus`, `_.coda`,
`_.open`, `_.closed`, `_.stressed`, `_.unstressed`, or compounds like
`_.open.stressed`), the engine automatically syllabifies the sequence and
builds a syllable-attribute map before matching.

---

## 9. Worked Case Study: Proto-Romance to Daughter Languages

This section demonstrates a complete workflow: defining sound changes,
applying them to Latin forms, comparing daughter languages, and
reconstructing proto-forms.

### 9.1 Define Sound Changes

```python
from alteruphono import parse_rule, parse_sequence, forward
from alteruphono.engine import SoundChangeEngine, CategoricalRule, RuleSet

# Some simplified Latin-to-Spanish sound changes
latin_to_spanish = RuleSet(name="Latin → Spanish")
latin_to_spanish.add(CategoricalRule(
    source="t > d / V _ V",
    name="intervocalic voicing (t)",
))
latin_to_spanish.add(CategoricalRule(
    source="p > b / V _ V",
    name="intervocalic voicing (p)",
))
latin_to_spanish.add(CategoricalRule(
    source="k > ɡ / V _ V",
    name="intervocalic voicing (k)",
))

engine = SoundChangeEngine()
```

### 9.2 Apply Rules to Latin Forms

```python
# Latin PATER → Spanish padre
pater = parse_sequence("# p a t e r #")
spanish_pater = engine.apply_ruleset(pater, latin_to_spanish)
print(" ".join(str(e) for e in spanish_pater))
# → # p a d e r #

# Track the trajectory
trajectory = engine.apply_with_trajectory(pater, latin_to_spanish)
for step in trajectory.steps:
    if step.changed:
        print(f"  {step.rule_name}: {step.input_str} → {step.output_str}")
```

### 9.3 Executable Derivations, Audit, and Chronology

```python
from alteruphono.chronology import infer_chronology
from alteruphono.derivation import Cascade, audit

west = (
    Cascade("WestRomance")
    .add("p > b / V _ V", id="p-voicing", block_morpheme=True)
    .add("t > d / V _ V", id="t-voicing", block_morpheme=True)
    .add("+ > :null:", id="boundary-fusion")
)

protos = {"pater": "p a t e r", "lupu": "l u p u", "reputa": "r e + p u t a"}
reflexes = {"pater": "p a d e r", "lupu": "l u b u", "reputa": "r e p u d a"}

aud = audit(protos, {"W": west}, {k: {"W": v} for k, v in reflexes.items()})
print(aud.summary())
print(infer_chronology(west, protos, reflexes).summary())
```

*(Multi-language wordlist alignment, correspondence pooling, phylogeny, and
proto-form reconstruction from `alteruphono.comparative` were extracted into
the sibling C99 library `historia` prior to 2.0.0.)*

---

## 10. Command-Line Interface

AlteruPhono provides both a Python CLI (`alteruphono.cli`, 6 subcommands) and
a standalone native C99 CLI (`build/alteruphono`, 10 subcommands). All commands
support `--json` for machine-readable output.

### 10.1 Forward Application

```bash
alteruphono forward "p > b / V _ V" "# a p a #"
# → # a b a #

alteruphono --json forward "p > b / V _ V" "# a p a #"
# → {"rule": "p > b / V _ V", "input": "# a p a #", "output": "# a b a #"}
```

### 10.2 Backward Reconstruction

```bash
alteruphono backward "p > b" "# a b a #"
# → # a b a #
# → # a p a #
```

### 10.3 Feature Lookup

```bash
alteruphono features p
# → Grapheme: p
# → Partial: False
# → Features: bilabial, consonant, stop, voiceless

alteruphono features p --system tresoldi
# → (Tresoldi feature set for p)
```

### 10.4 List Feature Systems

```bash
alteruphono systems
# → ipa
# → tresoldi
# → distinctive
```

### 10.5 Validate a Rule

```bash
alteruphono validate "p > b / V _ V"
# → Valid rule: p > b / V _ V
# → Ante tokens: 3
# → Post tokens: 3
```

### 10.6 Apply Rules from File

```bash
alteruphono apply-file rules.tsv "# a p a #"
```

The file can be plain text (one rule per line) or TSV format. Lines starting
with `#` are treated as comments. In TSV format, the RULE column (second
column) is used.

### 10.7 Native C99 CLI Cascade & Diagnostic Subcommands

The C99 `alteruphono` binary additionally exposes executable cascades,
trace-licensed latent backward search, regularity checks, and rule diagnostics:

```bash
# Diagnose rule naturalness, telescoping, and uncertainty (optional cms model)
alteruphono diagnose "p > h"
alteruphono --json diagnose "p > b / V _ V" --model cms.pack

# Run a cascade file step by step, search verified antecedents, or check residue
alteruphono derive laws.txt "k e k a"
alteruphono antecedents --latents 1 laws.txt "a k"
alteruphono check laws.txt "l u p u" "l u b u"
```

---

## 11. TSV Resources

AlteruPhono ships with TSV data files in the `resources/` directory:

| File | Records | Columns |
|------|---------|---------|
| `sounds.tsv` | 7,356 | GRAPHEME, NAME |
| `features.tsv` | 126 | VALUE, FEATURE |
| `classes.tsv` | 20 | SOUND_CLASS, DESCRIPTION, FEATURES, GRAPHEMES |
| `sound_changes.tsv` | 801 | ID, RULE, WEIGHT, TEST_ANTE, TEST_POST |

Access programmatically:

```python
from alteruphono.resources import (
    load_sounds,
    load_features,
    load_classes,
    load_sound_changes,
)

sounds = load_sounds()          # {grapheme: name}
features = load_features()      # [(value, feature), ...]
classes = load_classes()         # {class: (desc, feats, [graphemes])}
rules = load_sound_changes()    # [{"ID": ..., "RULE": ..., ...}, ...]
```

All loaders use `@cache` — data is loaded once and reused across the session.

Additional convenience functions:

```python
from alteruphono.resources import feature_values, sound_class_graphemes, sound_class_features

# FEATURE -> set of VALUES
fv = feature_values()  # {"manner": {"stop", "fricative", ...}, ...}

# SOUND_CLASS -> frozenset of graphemes
scg = sound_class_graphemes()  # {"V": frozenset({"a", "e", "i", ...}), ...}

# SOUND_CLASS -> FEATURES string
scf = sound_class_features()   # {"V": "vowel", "C": "consonant", ...}
```
