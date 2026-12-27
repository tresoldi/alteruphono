# Chapter 1: The Neogrammarian Hypothesis, Sound Laws, and Natural Classes

Every computational model of historical phonology starts from a foundational
empirical thesis formulated by the Leipzig *Junggrammatiker* (Osthoff &
Brugmann 1878, p. xiii): **sound change, insofar as it proceeds mechanically,
operates according to exceptionless laws** within a given dialect and time
period. When a sound $A$ shifts to $B$ in a phonological environment $X \_ Y$,
it does so across the lexicon wherever those phonological conditions hold —
independent of word meaning or grammatical function.

Historical linguists have debated the scope of that idealization since its
publication. Schuchardt (1885) pointed to dialect mixture and sporadic
processes; Wang (1969) documented **lexical diffusion**, in which a change
spreads word by word; Labov (1981, 1994) reconciled the two camps by showing
that low-level phonetic shifts tend to be Neogrammarian while abstract
phonemic redistributions often diffuse lexically; and usage-based research
(Hooper 1976; Bybee 2001) has shown that token frequency can accelerate
reductive shifts. Beyond phonology proper, analogy reshapes words and
paradigms, and loanwords enter before, during, or after a law's active period.

Yet the Neogrammarian principle remains the **analytical baseline** of the
comparative method (Hoenigswald 1960; Kiparsky 1988; Hock 1991; Campbell 2013;
Ringe & Eska 2013). Only because regular sound change is the default hypothesis
can an apparent exception become diagnostic evidence — evidence of an unstated
conditioning environment, a missed chronological step, morphological leveling,
or language contact.

AlteruPhono encodes this methodological stance directly. A `Law` states a
regular phonological hypothesis; a `Cascade` composes laws into an ordered
diachronic derivation; and running forms through a cascade shows, without
silent hand-waving, what your hypothesis actually predicts.

---

## 1.1 From Sound Correspondences to Formal Sound Laws

Suppose we compare basic vocabulary across two well-documented Tupí-Guaraní
languages — **Tupinambá** (Coastal Tupí, Subgroup III) and **Paraguayan
Guaraní** (Subgroup I). Aligning cognate words yields systematic **sound
correspondences** between the two daughters:

| Gloss | Tupinambá | Paraguayan Guaraní | Key Correspondence |
|---|---|---|---|
| 'meat, flesh' (3sg/R²) | `soʔo` | `hoʔo` | `s : h` |
| 'root' (3sg/R²) | `sapo` | `hapo` | `s : h` |
| 'seize, catch' | `pɨsɨk` | `pɨhɨ` | `s : h`, final `k : ∅` |
| 'mother' | `sɨ` | `sɨ` | `s : s` |
| 'flower' *(bound/poetic in PG)* | `potɨr-a` | `potɨ` | final `r : ∅` |
| 'night' | `pɨtun-a` | `pɨtũ` | final `Vn : Ṽ` |
| 'forest, herb' | `kaʔa` | `kaʔa` | identity |

Look at the first four rows. Where Tupinambá has `s`, Paraguayan Guaraní shows
a **split correspondence**: `h` in `hoʔo`, `hapo`, `pɨhɨ`, versus `s` in `sɨ`
— with no obvious conditioning environment distinguishing `sɨ` from `pɨhɨ`! In
Tupian historical phonology, the classical account by Rodrigues (1984/1985),
Rodrigues & Dietrich (1997), Jensen (1989, 1998), Mello (2000), and Carvalho
(2022) resolves this split by reconstructing **two distinct Proto-Tupí-Guaraní
(PTG) coronal affricates**, written `*c` (`*ts`) and `*č` (`*tʃ`), which merged
into `s` in Tupinambá but stayed distinct as `h` vs. `s` in Paraguayan Guaraní.
*(This remains an active scholarly debate: Lemle 1971 and Schleicher 1998
reconstruct a single proto-affricate `*c` and invoke secondary conditioning or
contact to explain the Guaranian split. Formalizing the two-affricate model
below lets us test its predictions explicitly — not settle the debate by fiat.)*

A few philological notes before writing rules, because good historical phonology
never hides morphological or orthographic detail:

- In `soʔo / hoʔo` and `sapo / hapo`, initial `*ts-` is the relational prefix
  $R^2$; Paraguayan Guaraní preserves the full paradigm (`toʔo / roʔo / hoʔo`,
  plus lexicalized `soʔo` 'meat as food/game'), while `*pɨtsɨk` shows `*ts`
  stem-internally.
- In Tupinambá, final `-a` on consonant-final nouns (`potɨr-a`, `pɨtun-a`) is
  the **referential/argument case suffix `-a`** (Rodrigues 1996, 2001), not a
  phonological epenthetic vowel; verbs like `pɨsɨk` lack it. (Colonial sources
  such as Anchieta 1595 wrote `<ç>/<s>` for Tupinambá's reflex, and scholars
  note possible early `[ts ~ s]` variation.)
- In Paraguayan Guaraní, word-final **oral** consonants delete (`*pɨtsɨk >
  pɨhɨ`, `*potɨr > potɨ`, where everyday 'flower' is `ɨβotɨ` `< PTG *ɨβotɨr`),
  whereas word-final **nasal** consonants (`*-m, *-n, *-ŋ`) do **not** vanish
  without trace — they nasalize the preceding vowel before deleting (`*pɨtun >
  pɨtũ`, `*meʔeŋ > meʔẽ`). Writing an unconditioned `C > :null: / _ #` would
  therefore be factually wrong; the deletion rule must exclude nasals
  (`C[-nasal]`), leaving nasal coda loss and nasal harmony for Chapter 2.

Under the two-affricate PTG reconstruction (`*ts-oʔo`, `*ts-apo`, `*pɨtsɨk`,
`*tʃɨ`, `*potɨr`, `*kaʔa`), we write each sound law in extended SPE-style
notation (*The Sound Pattern of English*, Chomsky & Halle 1968):

$$\text{Focus} > \text{Output} \;/\; \text{Left context} \; \_ \; \text{Right context}$$

Read `/` as "in the environment" and `_` as the focus position. AlteruPhono
accepts `>`, `→`, or `->` as the change arrow. Unconditioned changes omit
`/ ...`; deletion uses `:null:` as output; insertion uses `:null:` as focus;
`#` marks a word boundary (which `Cascade` supplies automatically around every
form). Thus our simplified Paraguayan Guaraní and Tupinambá laws are:

```text
# Paraguayan Guaraní (note: ts > h is temporarily telescoped from *ts > s > h)
ts > h                   (debuccalization of *ts)
tʃ > s                   (fronting and deaffrication of *tʃ)
C[-nasal] > :null: / _ # (word-final oral consonant deletion)

# Tupinambá
ts|tʃ > s                (merger of *ts and *tʃ into s)
```

In AlteruPhono, we assemble these laws into `Cascade` objects — ordered
diachronic lineages — and derive the reflexes side by side:

```python
from alteruphono.derivation import Cascade

ptg_guarani = (
    Cascade("PTG -> Paraguayan Guarani")
    .add("ts > h", id="ts-debucc", source="Rodrigues 1984/1985")
    .add("tʃ > s", id="tf-front-deaffric", source="Rodrigues 1984/1985")
    .add("C[-nasal] > :null: / _ #", id="oral-final-c-loss", source="Mello 2000")
)
ptg_tupinamba = Cascade("PTG -> Tupinamba").add(
    "ts|tʃ > s", id="sibilant-merger", source="Rodrigues 1984/1985"
)

for proto in ("ts o ʔ o", "ts a p o", "p ɨ ts ɨ k", "tʃ ɨ", "p o t ɨ r", "k a ʔ a"):
    gn = " ".join(ptg_guarani.derive(proto).output)
    tp = " ".join(ptg_tupinamba.derive(proto).output)
    print(f"*{proto}  |  Tupinamba: {tp}  |  Guarani: {gn}")
# => *ts o ʔ o  |  Tupinamba: s o ʔ o  |  Guarani: h o ʔ o
# => *ts a p o  |  Tupinamba: s a p o  |  Guarani: h a p o
# => *p ɨ ts ɨ k  |  Tupinamba: p ɨ s ɨ k  |  Guarani: p ɨ h ɨ
# => *tʃ ɨ  |  Tupinamba: s ɨ  |  Guarani: s ɨ
# => *p o t ɨ r  |  Tupinamba: p o t ɨ r  |  Guarani: p o t ɨ
# => *k a ʔ a  |  Tupinamba: k a ʔ a  |  Guarani: k a ʔ a
```

Notice two structural points already visible here. First, `ts|tʃ` in the
Tupinambá law matches *either* `ts` or `tʃ` and maps both onto `s`, encoding a
phonological merger. Second, writing `ts > h` in Paraguayan Guaraní is a
temporary shortcut: diachronically, `*ts` passed through an intermediate
sibilant `*s` before debuccalizing to `h`, which means `*tʃ > s` must have
occurred *after* `*s > h` to avoid feeding it (a counterfeeding chain shift —
the subject of Chapter 3).

---

## 1.2 Why Natural Classes Beat Symbol Replacement

Why not model sound changes with plain string replacement or regular
expressions? Because **sound changes target natural classes defined by shared
articulatory or acoustic features, and they frequently alter a single feature
while preserving all others.**

AlteruPhono uses IPA/CLTS-derived articulatory feature labels (`close`,
`close-mid`, `stop`, `voiced`, `voiceless`, `nasal`, …) projected from
`merkmal`'s `descriptive` system onto AlteruPhono's feature vocabulary — rather
than classic SPE's binary labels (`[+high, -low]`, `[-continuant]`). Two
classic phenomena show how natural classes work in practice.

### Case A: Quechuan Uvular Vowel Lowering

Proto-Quechua and most modern `/q/`-retaining varieties (such as Southern
Quechua) have a three-vowel phonemic inventory `/i, u, a/` alongside a contrast
between velar `/k/` and uvular `/q/` (Torero 1964; Parker 1969; Adelaar &
Muysken 2004, §3.2.5). Adjacent to `/q/`, high (close) vowels retract and lower
allophonically toward mid `[e, o]` (phonetically spanning `[ɪ~e~ɛ]` and
`[ʊ~o~ɔ]`, while `/a/` retracts toward `[ɑ]`):

| Phonemic / Proto-Quechua | Broad Allophonic Surface | Gloss | Conditioning |
|---|---|---|---|
| `*qipa` | `[qepa]` | 'behind, after' | following `/q/` |
| `*quʎqi` | `[qoʎqe]` | 'silver' *(colonial: 'money')* | both vowels follow `/q/` |
| `*atuq` | `[atoq]` | 'fox' | preceding `/q/` |
| `*puka` | `[puka]` | 'red' | velar `/k/` does *not* lower |
| `*simi` | `[simi]` | 'mouth, language' | no uvular context |

*(Dialect and phonological notes: In `/q/`-retaining Southern Quechua, this is
primarily an **active synchronic allophonic process**, not a uniform completed
sound change across the whole family — Northern Quechuan/Ecuadorian Kichwa
merged `*q > k/x` without lowering (`kipa`, `atuk`), and Huanca lost `*q`.
Moreover, in Cusco, Ayacucho, and Bolivian Quechua, lowering also operates
across intervening sonorants such as `/r, l, ʎ, n, m/` — e.g. `/urqu/` `[oɾqo]`
'mountain' — and in narrow transcription Cusco spirantizes coda `/q/` to `[χ]`
while Ayacucho spirantizes `/q/` everywhere. `*quʎqi` is also a classic
Quechua–Aymara areal item, with 'money' as a post-conquest semantic extension.)*

Notice the natural-class generalization: `i` and `u` undergo the exact same
shift because they are the **close vowels** (`V[+close]`), while velar `k`
fails to trigger it because only uvular `q` causes dorsal/pharyngeal
retraction. In AlteruPhono, we write a feature bundle `V[+close]` and a
back-reference modifier `@1[-close,+close-mid]`, which instructs AlteruPhono's
modifier engine (operating over `merkmal`-derived feature sets) to replace
`close` with `close-mid` while preserving frontness and rounding (`i → e`,
`u → o`). Because AlteruPhono does not use SPE's mirror-image `%` shorthand,
the left- and right-conditioned environments are written as two rules:

```text
V[+close] > @1[-close,+close-mid] / q _
V[+close] > @1[-close,+close-mid] / _ q
```

*(Here `@1[-close,+close-mid]` is purely descriptive notation: it states the
feature change without deriving it from `[+RTR]`/`[pharyngeal]` spreading in
feature geometry — cf. McCarthy 1994.)*

```python
from alteruphono.derivation import Cascade

quechua = (
    Cascade("Quechua uvular lowering (broad allophonic)")
    .add("V[+close] > @1[-close,+close-mid] / q _", id="post-q")
    .add("V[+close] > @1[-close,+close-mid] / _ q", id="pre-q")
)

for form in ("q i p a", "q u ʎ q i", "a t u q", "p u k a", "s i m i"):
    print(f"{form} -> {' '.join(quechua.derive(form).output)}")
# => q i p a -> q e p a
# => q u ʎ q i -> q o ʎ q e
# => a t u q -> a t o q
# => p u k a -> p u k a
# => s i m i -> s i m i
```

In `q u ʎ q i`, both vowels are lowered by `post-q` (since `ʎ` intervenes
before the second `q`); `a t u q` is what exercises `pre-q`. In Chapter 2,
non-local contexts will let us capture lowering across intervening sonorants as
well.

### Case B: Western Romance Intervocalic Voicing

The same feature-modification principle captures **Proto-Western Romance
intervocalic voicing**, where Late Latin voiceless stops `/p, t, k/` voiced
between vowels to `/b, d, ɡ/` (an intermediate stage that later underwent
spirantization in Ibero-Romance, `[ˈloβo], [ˈbiða], [aˈmiɣa]`, and deletion in
Gallo-Romance, Fr. *vie*, *amie*):

| Late / Proto-Western Romance | After Voicing | Spanish Reflex *(with later vowel/fricative changes)* | Gloss |
|---|---|---|---|
| `*lopo` (`< Lat. lupum`) | `*lobo` | *lobo* `[ˈloβo]` | 'wolf' |
| `*wita` (`< Lat. vītam`) | `*wida` | *vida* `[ˈbiða]` | 'life' |
| `*amika` (`< Lat. amīcam`) | `*amiɡa` | *amiga* `[aˈmiɣa]` | 'friend (f.)' |
| `*kupa` (`< Lat. cūpam`) | `*kuba` | *cuba* `[ˈkuβa]` | 'cask, barrel' |

*(Note: Spanish `padre` derives from accusative `patrem` > `*patre`, where `t`
stood before a liquid `V _ r`, not strictly `V _ V`.)*

One feature rule voices all three places of articulation while preserving
bilabial, alveolar, and velar place:

```text
C[+stop,+voiceless] > @1[-voiceless,+voiced] / V _ V
```

Notice that we write `@1[-voiceless,+voiced]` rather than bare `@1[+voiced]`.
Both produce the same forward output, because adding `voiced` replaces the
phonation category in AlteruPhono — **but** writing both `-voiceless` and
`+voiced` ensures that backward search (Chapter 4) cleanly inverts the modifier
to `+voiceless,-voiced` and recovers `*lopo`, `*wita`, `*amika`, `*kupa`!

```python
from alteruphono.derivation import Cascade

lenition = Cascade("Proto-Western Romance").add(
    "C[+stop,+voiceless] > @1[-voiceless,+voiced] / V _ V",
    id="intervocalic-voicing",
)

for form in ("l o p o", "w i t a", "a m i k a", "k u p a"):
    out = " ".join(lenition.derive(form).output)
    print(f"*{form} -> *{out}")
# => *l o p o -> *l o b o
# => *w i t a -> *w i d a
# => *a m i k a -> *a m i ɡ a
# => *k u p a -> *k u b a
```

Observe that AlteruPhono normalizes the voiced velar stop to IPA `ɡ` (`U+0261`)
in modifier output, and that word-initial `k` in `*kupa` is untouched because
it stands after `#`, not `V`.

---

## 1.3 Indexed Parallel Mappings, Deletions, Insertions, and Degemination

Not every systematic shift preserves all remaining features identically. In the
first stage of **Grimm's Law** (pre-Proto-Germanic voiceless stops — after the
centum merger of PIE `*ḱ` with `*k`, leaving aside `*kʷ` — spirantizing to
voiceless fricatives), `*p > *ɸ > f` shifts bilabial to labiodental, `*t > θ`
becomes dental, and `*k > x` stays velar (later debuccalizing word-initially to
`h`). When several segments shift in parallel with slight place adjustments, an
**indexed parallel mapping** `{A|B|C} > {X|Y|Z}` pairs each member by index
*(note: AlteruPhono's technical API calls `{...}` a `SetToken`, distinct from a
comparative correspondence set across daughter languages)*:

```text
{p|t|k} > {f|θ|x}
```

Applied to genuine barytone pre-Proto-Germanic etyma — where initial accent
exempts them from Verner's Law (unlike oxytone PIE `*ph₂tḗr` 'father', whose
`*t` voiced to `*ð` in PGmc. `*faðēr`!) — we obtain the early Germanic
spirantized reflexes (`*péḱu` 'livestock, wealth' > PGmc. `*fehu`, `*tréyes`
'three' > early `*θrejes` > PGmc. `*þrīz`, `*ḱḗr(d)-` 'heart' > `*xerd-` >
PGmc. `*hertōn`):

Three further structural operations recur throughout historical phonology:

- **Deletion (`:null:` as output):** `C[-nasal] > :null: / _ #` deletes one
  final oral consonant; `C+ > :null: / _ #` deletes an entire cluster
  (`+` = one or more; `*` = zero or more; `?` = zero or one).
- **Insertion / Epenthesis (`:null:` as focus):** `:null: > e / # _ s C` models
  Proto-Western Romance prothesis before word-initial `s` + consonant (e.g.,
  Late Latin `*stare` > `*estare`, later Spanish *estar*; `*skɔla` > `*eskɔla`,
  later Spanish *escuela*; Italo-Romance lacked unconditional initial
  prothesis).
- **Intervocalic degemination (left-hand back-reference):** Writing `@k` inside
  the focus matches an identical copy of the $k$-th earlier focus token (1-indexed
  within the focus; it cannot reference a context token). Thus
  `C @1 > @1 / V _ V` simplifies intervocalic geminates (`*k u p p a > *k u p a`,
  later Spanish *copa* — contrasting with single-stop `*k u p a > *k u b a`,
  Spanish *cuba*) while leaving non-intervocalic clusters untouched:

```python
from alteruphono.derivation import Cascade

grimm = Cascade("Grimm (voiceless stops)").add("{p|t|k} > {f|θ|x}", id="spirantization")
prothesis = Cascade("Proto-Western Romance prothesis").add(":null: > e / # _ s C", id="e-prothesis")
degem = Cascade("Intervocalic degemination").add("C @1 > @1 / V _ V", id="degemination")

print(" ".join(grimm.derive("p e k u").output))        # => f e x u
print(" ".join(grimm.derive("t r e j e s").output))    # => θ r e j e s
print(" ".join(prothesis.derive("s t a r e").output))  # => e s t a r e
print(" ".join(degem.derive("k u p p a").output))      # => k u p a
print(" ".join(degem.derive("a t t").output))          # => a t t
```

> **Quantitative & Formal Note — SPE Simultaneous Application, Negation, and Validation**  
> In AlteruPhono 2.0, every single rule applies **simultaneously** across the
> input form (classic SPE semantics): left and right contexts are read from the
> unchanged input and are *not* consumed by the match. Thus
> `p > b / V _ V` applied to `a p a p a` yields `a b a b a` in one pass — the
> middle `a` acts simultaneously as right context for the first `p` and left
> context for the second `p`.
>
> Sound classes (`V`, `C`, `N`, `S`, `F`, `L`, `R`, `K`, `H`, …) and feature
> bundles (`C[+stop,+voiceless]`, `[+nasal]`) are evaluated over AlteruPhono's
> `alteruphono-1` projection of `merkmal`'s `descriptive` (`cc-by`) feature
> descriptions (covering 7,353 of AlteruPhono 1.x's 7,356-grapheme rendering
> universe, plus fallback resolution for diphthongs, diacritics, and tie-less
> retroflex affricates). Three sharp technical caveats prevent silent mistakes:
>
> 1. **Negation (`!V`, `!p|b`) matches word boundaries `#` and featureless
>    segments.** Never write `!V` when you mean "any consonant" — write `C`.
> 2. **Validation differs between bundles and modifiers:** Unknown feature
>    names inside a feature bundle (`C[+stpo]`, `[+foo]`) or bracketed sound
>    (`i[+foo]`) raise an immediate parse error. However, back-reference
>    modifiers (`@1[...]`) accept arbitrary label names without validation (and
>    require `voiced`/`voiceless`, never `voice`), and bare unknown uppercase
>    letters (`Z`) are parsed as literal graphemes rather than errors.
> 3. **Built-in single-letter classes:** Twenty uppercase symbols are reserved
>    classes in `resources/classes.tsv` (including `H` = glottal, `L` =
>    lateral, `R` = resonant `consonant,-stop`). Do **not** use `H`, `L`, or
>    `R` as arbitrary unknown cover symbols in forms or rules!

---

## 1.4 Checking Transcription Hygiene: Archival and Unknown Symbols

When working with philological editions, preliminary fieldwork, or
reconstructed cover symbols, datasets often contain graphemes whose articulatory
value is uncertain or non-standard (say `X` for an undeciphered consonant).
Because feature-based rules (`V[+close]`, `C[+stop]`) can only match segments
with known features, a featureless symbol silently fails feature tests while
still matching literal rules (`X > s`).

To prevent silent misses when auditing a transcription, wrap a derivation in
`watch_featureless()`. It reports every featureless grapheme that a feature
pattern actually reached and tested during matching (note: it is a
process-global diagnostic helper and is not thread-safe):

```python
from alteruphono import watch_featureless
from alteruphono.derivation import Cascade

cas = Cascade("Transcription audit").add(
    "C[+stop,+voiceless] > @1[-voiceless,+voiced] / V _ V"
)
with watch_featureless(warn=False) as seen:
    out = " ".join(cas.derive("a X a p a").output)

print(out)              # => a X a b a
print(seen.graphemes)   # => ('X',)
```

One important convention to keep in mind for Chapter 6: PIE laryngeal symbols
with subscript digits (`h₁`, `h₂`, `h₃`) are resolved by stripping index digits
onto base `h`, so they do **not** trigger featureless warnings. That convenience
carries a phonological caveat: it assigns all three laryngeals the features of
voiceless glottal `[h]` (so they also match `H` and `C`). That is fine for
**literal** rules (`e > a / h₂ _`), which is how we model laryngeals in
Chapter 6, but it would misrepresent `*h₃` (widely reconstructed as voiced
`[ʕʷ]`/`[ɣʷ]`) under a feature-based voicing rule.

---

> **What the Engine Cannot Decide**  
> Writing a clean `Cascade` proves only that a proposed set of sound laws is
> **formally consistent** with the forms you tested. It does *not* decide:
>
> 1. **Single step vs. telescoping:** Whether a change occurred in one phonetic
>    step or compressed intermediate stages (e.g., oral stop debuccalization
>    `p > h` passing through `p > f > h`, or PTG `*ts > s > h`; Chapter 7
>    introduces `diagnose_rule` to flag likely telescoped jumps);
> 2. **Shared innovation vs. parallel drift:** Debuccalization of sibilants to
>    `h` and deletion of word-final consonants recur independently across
>    unrelated families and cannot by themselves establish subgrouping;
> 3. **Synchronic allophony vs. completed sound change:** A formal rule looks
>    identical whether it models active Quechua uvular allophony or completed
>    diachronic phonemicization;
> 4. **Exceptions vs. borrowings:** An unpredicted form might be a loanword, an
>    analogical remodeling, or simply evidence of a missing conditioning
>    environment — a distinction that belongs to the comparative audit
>    (Chapter 7) and philological analysis.

---

## Further Reading

- Adelaar, W. F. H., with the collaboration of P. C. Muysken (2004). *The
  Languages of the Andes*. Cambridge University Press. (§3.2.5, Quechuan
  phonology.)
- Bybee, J. (2001). *Phonology and Language Use*. Cambridge University Press.
- Campbell, L. (2013). *Historical Linguistics: An Introduction* (3rd ed.).
  Edinburgh University Press / MIT Press.
- Carvalho, F. O. de (2022). On the Guaranian evidence for two
  Proto-Tupi-Guarani affricates. *Diachronica*, 39(4), 489–521.
- Chomsky, N., & Halle, M. (1968). *The Sound Pattern of English*. Harper & Row.
- Hock, H. H. (1991). *Principles of Historical Linguistics* (2nd ed.). Mouton
  de Gruyter.
- Hoenigswald, H. M. (1960). *Language Change and Linguistic Reconstruction*.
  University of Chicago Press.
- Hooper, J. B. (1976). Word frequency in lexical diffusion and the source of
  morphophonological change. In W. M. Christie (Ed.), *Current Progress in
  Historical Linguistics* (pp. 95–105). North-Holland.
- Jensen, C. (1989). *O desenvolvimento histórico da língua Wayampi*. Editora
  da Unicamp.
- Jensen, C. (1998). Comparative Tupí-Guaraní morphosyntax. In D. C.
  Derbyshire & G. K. Pullum (Eds.), *Handbook of Amazonian Languages*, Vol. 4
  (pp. 489–618). Mouton de Gruyter.
- Kiparsky, P. (1988). Phonological change. In F. J. Newmeyer (Ed.),
  *Linguistics: The Cambridge Survey*, Vol. 1 (pp. 363–415). Cambridge
  University Press.
- Labov, W. (1981). Resolving the Neogrammarian controversy. *Language*,
  57(2), 267–308.
- Labov, W. (1994). *Principles of Linguistic Change, Vol. 1: Internal Factors*.
  Blackwell.
- Lemle, M. (1971). Internal classification of the Tupi-Guarani linguistic
  family. In D. Bendor-Samuel (Ed.), *Tupi Studies I* (pp. 107–129). SIL.
- McCarthy, J. J. (1994). The phonetics and phonology of Semitic pharyngeals.
  In P. A. Keating (Ed.), *Phonological Structure and Phonetic Form*
  (pp. 191–233). Cambridge University Press.
- Mello, A. A. S. (2000). *Estudo histórico da família lingüística Tupí-Guaraní:
  aspectos fonológicos e lexicais*. PhD dissertation, UFSC.
- Osthoff, H., & Brugmann, K. (1878). *Morphologische Untersuchungen auf dem
  Gebiete der indogermanischen Sprachen*, Vol. 1. Hirzel.
- Parker, G. J. (1969). Comparative Quechua phonology and grammar I–IV.
  *University of Hawaii Working Papers in Linguistics*, 1(1): 65–87; 1(2):
  123–147; 1(4): 1–61; 1(9): 149–204.
- Ringe, D., & Eska, J. F. (2013). *Historical Linguistics: Toward a
  Twenty-First Century Reintegration*. Cambridge University Press.
- Rodrigues, A. D. (1984/1985). Relações internas na família lingüística
  Tupí-Guaraní. *Revista de Antropologia*, 27/28, 33–53.
- Rodrigues, A. D. (1996). Argumento e predicado em Tupinambá. *Boletim da
  ABRALIN*, 19, 57–66.
- Rodrigues, A. D., & Dietrich, W. (1997). On the linguistic relationship
  between Mawé and Tupí-Guaraní. *Diachronica*, 14(2), 265–304.
- Schleicher, C. O. (1998). *Comparative and Internal Reconstruction of the
  Tupi-Guarani Language Family*. PhD dissertation, University of
  Wisconsin–Madison.
- Schuchardt, H. (1885). *Über die Lautgesetze: Gegen die Junggrammatiker*.
  Oppenheim.
- Torero, A. (1964). Los dialectos quechuas. *Anales Científicos de la
  Universidad Agraria*, 2(4), 446–478.
- Wang, W. S.-Y. (1969). Competing changes as a cause of residue. *Language*,
  45(1), 9–25.
