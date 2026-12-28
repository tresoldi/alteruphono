# Chapter 5: Optional Change, Sporadic Processes, and Lexical Strata

Chapters 1–4 treated every sound law as **categorical**: wherever its
phonological environment holds, it applies with probability $1.0$. That
Neogrammarian idealization is the bedrock of the comparative method, yet
historical linguists have long recognized three fundamentally distinct
mechanisms that produce surface exceptions and competing variants:

1. **Phonetically gradual change in progress** (Labov 1981, 1994; Mannheim
   1991): while a regular sound change is still spreading across generations
   and social groups, speakers alternate variably between conservative and
   innovative pronunciations (`[uɸja-] ~ [uxja-]`).
2. **Lexically gradual diffusion and sporadic change** (Wang 1969; Hooper 1976;
   Kiparsky 1988; Hock 1991; Bybee 2001; Blevins & Garrett 2004; Campbell
   2013): abrupt phonological redistributions — as well as phonetically
   motivated but non-exceptionless processes like long-distance liquid
   metathesis, dissimilation, and haplology — often spread item by item across
   the lexicon or affect only a subset of eligible words, leaving historical
   residue.
3. **External contact and diglossic lexical strata** (Norman 1988; Branner
   2000; Penny 2002): in Sinitic languages, literary *wén* (文) pronunciations
   borrowed from prestige koinés coexist beside inherited colloquial *bái* (白)
   readings in doublets of the same etymon; in Romance, learned Latinisms
   (*cultismos*) re-borrowed centuries later and semi-learned forms sit beside
   inherited vernacular (*patrimonial*) words.

Linguists rightly keep these three historical mechanisms conceptually distinct,
even when a formal model summarizes their surface uncertainty with the same
numeric parameter. In AlteruPhono 2.0, `Law` accepts `optional=True` (default
`prob=0.5`), `sporadic=True` (default `prob=0.15`), or an explicit probability
`prob` in $(0.0, 1.0]$. Crucially, `Cascade.derive_prob()` does **not** run
noisy Monte Carlo coin flips: it computes the **exact discrete probability
distribution** over all reachable outcomes and its Shannon entropy $H$ — and
`Cascade.antecedents_prob()` uses those exact branching likelihoods to produce
**genuinely non-uniform Bayesian posteriors**.

---

## 5.1 Competing Strata and Non-Uniform Posteriors: Sinitic *Wén/Bái* Doublets

A classic showcase of stratified phonological history comes from **Southern Min
(Hokkien / Taiwanese / Xiamen)** (Norman 1988, Ch. 9, §9.4, pp. 233–239;
Branner 2000; Handel 2015). In Late Middle Chinese, labial initials — the
"light labial" (*qīngchún* 輕唇) series `*p-` (*fēi* 非), `*pʰ-` (*fū* 敷),
`*b-` (*fèng* 奉), and `*m-` (*wēi* 微) — labiodentalized to `/f, v/` in
Northern prestige varieties specifically in **Division III (*sānděng* 三等)**
finals with rounded/labialized medials (Division I and II rounded finals did
*not* labiodentalize: cf. 半 *puan* > Mandarin *bàn*, Hokkien *puànn*). When
Southern Min absorbed Northern literary prestige readings (*wén* 文), its
phonology lacked `/f/` and adapted borrowed syllables with glottal `h-`, while
inherited colloquial (*bái* 白) words retained bilabial `p-`:

| Character | Gloss *(colloquial / literary)* | Colloquial *bái* (白) | Literary *wén* (文) |
|---|---|---|---|
| 分 | 'divide, share' / 'minute, fraction' | `pun` | `hun` |
| 飛 | 'fly' | `pue` *(Xiamen/Quanzhou; Zhangzhou `pe`)* | `hui` |
| 放 | 'put, release' | `paŋ` | `hɔŋ` |

*(Phonological precision: Real Southern Min doublets carry full tonal
paradigms, and literary borrowing adapted whole syllables — rimes and tones
together — rather than applying an internal segment-only sound law. The rule
`p > h / # _ u` below is therefore a deliberately simplified single-etymon
schematic modeling the initial correspondence on 分 `pun ~ hun`; notice also
that real Southern Min `h-` reflects Middle Chinese velar fricatives `*x-, *ɣ-`
as well as literary light labials `*p-, *pʰ-, *b-`, so real Sinitic
reconstruction always integrates rimes, tones, and sister dialects like
Mandarin `fēn` vs. `hūn`.)*

Suppose a mixed-stratum model assigns probability `0.6` to the literary *wén*
initial and `0.4` to colloquial retention. Watch how **forward propagation**
(`derive_prob`) and **backward Bayesian scoring** (`antecedents_prob`) behave
on `p u n` and `h u n`:

```python
from alteruphono.derivation import Cascade, Law

smin = Cascade("Southern Min wen/bai (schematic initial)").add(
    Law("p > h / # _ u", id="wen-labiodental-to-h", optional=True, prob=0.6)
)

# 1. Forward exact distribution from *p u n:
fwd = smin.derive_prob("p u n")
print("Forward *pun:", [(" ".join(f), round(p, 4)) for f, p, _ in fwd.entries], f"H={fwd.entropy:.3f}")

# 2. Backward exact Bayesian posterior from attested h u n vs. p u n:
back_hun = smin.antecedents_prob("h u n")
back_pun = smin.antecedents_prob("p u n")
print("Backward hun:", [(" ".join(f), round(p, 4)) for f, p, _ in back_hun.entries], f"H={back_hun.entropy:.3f}")
print("Backward pun:", [(" ".join(f), round(p, 4)) for f, p, _ in back_pun.entries], f"H={back_pun.entropy:.3f}")
# => Forward *pun: [('h u n', 0.6), ('p u n', 0.4)] H=0.971
# => Backward hun: [('h u n', 0.625), ('p u n', 0.375)] H=0.954
# => Backward pun: [('p u n', 1.0)] H=0.000
```

Look closely at the **non-uniform posterior** for `h u n` — fulfilling the
promise of Chapter 4's Bayes' rule:

- Under `smin`, `*h u n` derives `h u n` with likelihood
  $P(\text{hun} \mid \text{*hun}) = 1.0$ (the optional rule does not apply to
  `h`), whereas `*p u n` derives `h u n` only when the optional rule fires,
  with likelihood $P(\text{hun} \mid \text{*pun}) = 0.6$. Normalizing under a
  uniform prior over the two verified candidates gives:
  $$P(\text{*hun} \mid \text{hun}) = \frac{1.0}{1.0 + 0.6} = 0.625, \qquad P(\text{*pun} \mid \text{hun}) = \frac{0.6}{1.0 + 0.6} = 0.375$$
  with $H = 0.954$ bits (strictly lower than the $1.000$ bit of a categorical
  merger!).
- Meanwhile, `p u n` can come *only* from `*p u n` (likelihood $0.4$), so its
  posterior is `1.0` ($H = 0.000$ bits).
- Notice also what happened to forward entropy: starting from a **single
  certain input** ($H(X) = 0.000$ bits), the optional law *created*
  $H(Y) = 0.971$ bits of output uncertainty ($H(Y) > H(X)$, impossible under
  Chapter 4's deterministic cascades!).

---

## 5.2 Change in Progress: Cusco Quechua Coda `*p` Variation

In Chapter 2, we modeled Cusco–Collao Quechua coda stop lenition categorically
with `max_onset=1` (reflecting native Quechua `(C)V(C)` syllable structure,
which prohibits complex `pj`/`kj` onsets and puts `*p`/`*k` in coda position).
In empirical reality, **Mannheim (1991, Ch. 9; 1991b)** documented that
Southern Peruvian Quechua coda lenition unfolded as a gradual **change in
progress** across regions and generations (cf. Labov 1994): coda `*k`
spirantized early to `[x]` (`*pukju > [puxju]` 'spring'), while coda `*p`
weakened to bilabial **`[ɸ]`** (`*upja- > [uɸja-]` 'drink') and then **variably
merged into `[x]`** (`[uɸja-] ~ [uxja-]`, alongside `[uhja-]`).

Ordering `k > x / _.coda` first to match the historical chronology, followed by
categorical `p > ɸ / _.coda` and **optional** `ɸ > x / _.coda` (`prob=0.7`),
lets us compute exact forward variant distributions, joint input+cascade
uncertainty (`derive_dist`), and non-uniform backward posteriors for innovative
`[uxja-]`:

```python
from alteruphono.derivation import Cascade

cusco_var = (
    Cascade("Cusco Quechua coda *p variation", max_onset=1)
    .add("k > x / _.coda", id="k-spirant", source="Mannheim 1991")
    .add("p > ɸ / _.coda", id="p-spirant", source="Mannheim 1991")
    .add("ɸ > x / _.coda", id="coda-merger-in-progress", optional=True, prob=0.7)
)

for form in ("u p j a", "p u k j u"):
    d = cusco_var.derive_prob(form)
    print(f"*{form} ->", [(" ".join(x), round(p, 3)) for x, p, _ in d.entries], f"H={d.entropy:.3f}")

# Joint polymorphic input + probabilistic cascade via derive_dist:
poly = cusco_var.derive_dist([("u p j a", 0.5), ("u k j a", 0.5)])
print("Polymorphic 50/50:", [(" ".join(x), round(p, 3)) for x, p, _ in poly.entries], f"H={poly.entropy:.3f}")

# Backward from innovative u x j a:
post_uxja = cusco_var.antecedents_prob("u x j a")
print("Backward uxja:", [(" ".join(x), round(p, 4)) for x, p, _ in post_uxja.entries], f"H={post_uxja.entropy:.3f}")
# => *u p j a -> [('u x j a', 0.7), ('u ɸ j a', 0.3)] H=0.881
# => *p u k j u -> [('p u x j u', 1.0)] H=0.000
# => Polymorphic 50/50: [('u x j a', 0.85), ('u ɸ j a', 0.15)] H=0.610
# => Backward uxja: [('u k j a', 0.2941), ('u x j a', 0.2941), ('u p j a', 0.2059), ('u ɸ j a', 0.2059)] H=1.977
```

Pause and examine `Backward uxja` critically — just as a real Andeanist
would!

1. **Cascade-relative vs. inventory-constrained posterior (cf. Chapter 4):**
   **Proto-Quechua had neither `*x` nor `*ɸ`** (its fricative inventory was
   `*s, *ʃ, *h`, with `*h` restricted to onsets). Because AlteruPhono has no
   external proto-inventory prior, it assigns **50% of the posterior mass**
   (`0.2941 + 0.2059`) to phonologically impossible proto-forms (`*u x j a`,
   `*u ɸ j a`), inflating entropy by a full bit (`1.977` vs. `0.977` bits)!
2. **Restricting to the valid Proto-Quechua coda inventory `{*p, *k}`:**
   Conditioning on the two phonologically possible proto-forms gives:
   $$P(\text{*ukja} \mid \text{uxja}) = \frac{1.0}{1.0 + 0.7} = 0.5882, \qquad P(\text{*upja} \mid \text{uxja}) = \frac{0.7}{1.0 + 0.7} = 0.4118 \quad (H = 0.977\text{ bits})$$
   Notice the sobering lesson: even after filtering out impossible `*x` and
   `*ɸ`, the **true etymon `*upja-` still receives the *lower* single-daughter
   posterior (`0.4118` vs. `0.5882`)** because the deterministic `*k` pathway
   has higher single-branch likelihood ($1.0 > 0.7$)! Only comparative evidence
   from conservative sister varieties (such as Ayacucho Quechua `upya-`, which
   retains coda `p`) overrides that single-lineage bias.

---

## 5.3 Sporadic Metathesis and Probabilistic Feeding: Ibero-Romance

Some sound changes are perceptually or articulatorily motivated yet apply
**sporadically** rather than sweeping the entire lexicon (Hock 1991; Blevins &
Garrett 2004; Campbell 2013). *(Contrast Blevins & Garrett 1998 on regular
consonant–vowel metathesis, and Holt 2004 on local adjacent syllable-contact
metathesis in Old Spanish such as `cadnado > candado` and `espadla > espalda`,
with perceptual **long-distance liquid metathesis** across intervening
material.)*

A celebrated Romance example of sporadic long-distance liquid metathesis
(`ɾ ... l > l ... ɾ`, with Spanish alveolar tap `ɾ`) occurred in medieval
Ibero-Romance (Penny 2002; Alkire & Rosen 2010):

- Lat. *mīrācŭlum* → syncopated semi-learned `*miɾaklo` → medieval *miraglo*
  ~ ***milagro*** ('miracle')
- Lat. *pĕrīcŭlum* → syncopated semi-learned `*peɾiklo` → medieval *periglo*
  ~ ***peligro*** ('danger')
- Lat. *parabŏla* → syncopated `*paɾabla` → Spanish ***palabra*** ('word')

Crucially, this metathesis was genuinely **sporadic**: many eligible Spanish
words with `ɾ` and `l` never metathesized (e.g., *regla* `< rēgŭla`, *perla*,
*burla*, *corral*), and medieval Castilian texts show *miraglo / milagro* and
*periglo / peligro* competing in variation prior to standardization.

*(Romance philological note: Fully inherited vernacular Spanish palatalized
medial `-kŭl- > -kl-` to `[ʎ] > [ʒ] > [x]`, as in Lat. `ŏcŭlum` > Spanish
`ojo` 'eye'; `miraglo/milagro` and `periglo/peligro` are **semi-learned**
outcomes that escaped palatalization yet still underwent voicing `k > ɡ` before
`l`. Fully learned Latinisms (`cultismos`) did not even undergo Vulgar Latin
syncope — cf. `miráculo`, `perículo`, and `cátedra` 'academic chair',
re-borrowed from written Latin centuries later beside inherited `cadera` 'hip',
which lost primary Latin `-d-` before `ɾ`, distinct from retained secondary
`d < -t-` in `padre`, `madre`.)*

When an optional voicing rule (`prob=0.8`, illustrating a mixed corpus where
80% of syncopated forms undergo voicing) precedes a **sporadic** liquid
metathesis rule (`sporadic=True`, using its default `prob=0.15`, generalized
over voiced stops `C[+stop,+voiced]` so it covers both `ɡ l` and `b l`), we
observe **probabilistic feeding** across a branching derivation tree:

```python
from alteruphono.derivation import Cascade

ibero = (
    Cascade("Ibero-Romance voicing + sporadic liquid metathesis")
    .add("C[+stop,+voiceless] > @1[-voiceless,+voiced] / V _ V|l|ɾ", id="voicing", optional=True, prob=0.8)
    .add("ɾ V C[+stop,+voiced] l > l @2 @3 ɾ", id="rl-metathesis", sporadic=True)  # default prob=0.15
)

for form in ("m i ɾ a k l o", "p e ɾ i k l o", "p a ɾ a b l a"):
    d = ibero.derive_prob(form)
    print(f"*{form} ->", [(" ".join(x), round(p, 4)) for x, p, _ in d.entries], f"H={d.entropy:.3f}")
# => *m i ɾ a k l o -> [('m i ɾ a ɡ l o', 0.68), ('m i ɾ a k l o', 0.2), ('m i l a ɡ ɾ o', 0.12)] H=1.210
# => *p e ɾ i k l o -> [('p e ɾ i ɡ l o', 0.68), ('p e ɾ i k l o', 0.2), ('p e l i ɡ ɾ o', 0.12)] H=1.210
# => *p a ɾ a b l a -> [('p a ɾ a b l a', 0.85), ('p a l a b ɾ a', 0.15)] H=0.610
```

Trace the exact probability tree on `*m i ɾ a k l o`:

```text
                       *m i ɾ a k l o
                        /          \
           voicing (0.80)          skip (0.20)
                /                      \
         m i ɾ a ɡ l o             m i ɾ a k l o  (0.20; unvoiced — metathesis not fed)
          /         \
  skip (0.85)   metathesis (0.15)
      /               \
m i ɾ a ɡ l o     m i l a ɡ ɾ o
    (0.68)            (0.12)
```

Notice how `voicing` **feeds** `rl-metathesis` only down the `0.80` branch
(`0.80 × 0.15 = 0.12`, yielding competing medieval variants `m i ɾ a ɡ l o` at
`0.68` and `m i l a ɡ ɾ o` at `0.12`), while `*p a ɾ a b l a` (already voiced)
branches directly into `p a ɾ a b l a` (`0.85`) vs. `p a l a b ɾ a` (`0.15`).

---

## 5.4 Cross-Branch Comparative Priors: Cariban `*p > h`

Probabilistic cascades can also express a **cross-branch comparative prior**
over deeply diverged daughter languages of a family before you know which
branch a newly documented wordlist belongs to. In the **Cariban** family
(Derbyshire 1979, 1985; Meira 1999; Meira & Franchetto 2005; Gildea 2012),
mutually unintelligible languages from distinct branches split cleanly on
Proto-Cariban `*p`: Taranoan (**Tiriyó**) and Guianan (**Kari'nja**) retain
`*p`, whereas Parukotoan (**Hixkaryana**) underwent categorical debuccalization
`*p > h`:

| Gloss | Proto-Cariban | Tiriyó / Kari'nja | Hixkaryana |
|---|---|---|---|
| 'ear' | `*pana` | `pana` | `hana` *(poss. `-hanarɨ`)* |
| 'to, toward' | `*pona` | `pona` | `hona` |
| 'stone' | `*tôpu` *(Meira, Gildea & Hoff 2010)* | `təpu` (Tiriyó) / `topu` (Kari'nja) | `tohu` *(with `*ô > o`)* |

Modeling a 50/50 cross-branch prior on `*p > h` with `optional=True, prob=0.5`
tracks exact mixture weights — and `Cascade.to_json()` / `Cascade.from_json()`
preserve `optional`, `sporadic`, and `prob` losslessly for reproducible
sharing:

```python
from alteruphono.derivation import Cascade

carib = Cascade("Cariban *p > h cross-branch prior").add(
    "p > h", id="p-debucc", optional=True, prob=0.5, source="Derbyshire 1985; Meira & Franchetto 2005"
)

# Round-trip JSON serialization preserves optional/sporadic flags and prob:
reloaded = Cascade.from_json(carib.to_json())
print("Preserved:", reloaded.laws[0].optional, reloaded.laws[0].prob)
for form in ("p a n a", "p o n a"):
    d = reloaded.derive_prob(form)
    print(f"*{form} ->", [(" ".join(x), round(p, 3)) for x, p, _ in d.entries], f"H={d.entropy:.3f}")
# => Preserved: True 0.5
# => *p a n a -> [('h a n a', 0.5), ('p a n a', 0.5)] H=1.000
# => *p o n a -> [('h o n a', 0.5), ('p o n a', 0.5)] H=1.000
```

> **Quantitative & Formal Note — Whole-Law Branching, Cross-Law Independence, and Deterministic Traps**  
>
> 1. **Whole-law branching (and `;` simultaneous laws):** When a law has
>    probability $p \in (0, 1)$, `derive_prob` and `derive_dist` apply the
>    entire law (including all sub-rules of a `;` simultaneous law) to the form
>    with probability $p$ and skip it on that form with probability $1 - p$. If
>    the law does not alter the form (`after == before`), both branches merge
>    immediately with mass $p + (1 - p) = 1.0$, creating zero spurious
>    branching.
> 2. **CRITICAL — Cross-law independence vs. correlated lexical strata:**
>    Successive optional laws in a single `Cascade` branch **independently**
>    (independent Bernoulli($p_k$) trials conditioned only on the current
>    form). A single optional law faithfully represents a 2-stratum mixture,
>    **but stacking two optional laws for the same stratum** (say `p > h` at
>    `0.6` and `a > ɔ / _ ŋ` at `0.6` for Southern Min 放 `paŋ ~ hɔŋ`) yields
>    four independent outcomes (`0.36, 0.24, 0.24, 0.16`), generating spurious
>    half-*wén*/half-*bái* hybrids! To model **correlated multi-law strata**,
>    either run separate categorical cascades per stratum and combine their
>    distributions ($\pi_1 \mathcal{C}_{\text{bái}} + \pi_2
>    \mathcal{C}_{\text{wén}}$), or tag strata with `only`/`unless`
>    (Chapter 6).
> 3. **Flags, defaults, and deterministic methods that ignore `prob`:**
>    `optional=True` defaults `prob` to `0.5`; `sporadic=True` defaults `prob`
>    to `0.15` (if both are set without `prob`, `sporadic` takes precedence);
>    an explicit `prob` in `(0.0, 1.0]` works with or without either flag
>    (`prob=0.0` raises `ValueError`: omit an inactive rule instead).
>    **Important trap:** *All* deterministic cascade operations — `derive()`,
>    **`antecedents()`**, `check()`, `audit()`, `reconstruct()`,
>    `infer_chronology()`, and `induce_laws()` — ignore `prob` and run every
>    law at `prob=1.0`. In particular, `smin.antecedents("p u n")` returns `()`
>    (0 candidates) because deterministic `antecedents()` never explores
>    skipped optional branches; always use **`antecedents_prob()`** on cascades
>    containing `prob < 1.0` laws!
> 4. **Pruning (`max_states`) and `allow_latents` interaction:** A cascade with
>    $k$ independent optional laws firing on one word can reach up to $2^k$
>    outputs. `derive_prob` / `derive_dist` retain the top `max_states`
>    (default `256`) forms after each law, signal pruning via
>    `dist.total_mass < 1.0` (`dist.complete` is always `True`), and
>    renormalize surviving entries to sum to `1.0`. Conversely,
>    `antecedents_prob` signals `limit` truncation via `post.complete == False`
>    (hardcoding `total_mass=1.0`), evaluates each candidate's forward
>    likelihood with a 256-state internal cap (exact whenever a candidate stays
>    within $\le 256$ reachable states), and when `allow_latents=True` is set,
>    latent proposals come from the categorical latent engine (so latent paths
>    relying on *skipping* an optional law are not enumerated).

---

> **What the Engine Cannot Decide**  
>
> 1. **Where the probability $p$ comes from:** Setting `prob=0.6` for Southern
>    Min *wén/bái* or `prob=0.15` for Spanish liquid metathesis is a modeling
>    assumption or corpus estimate, not an inherent phonetic constant.
>    AlteruPhono propagates whatever weights you provide; it does not infer
>    stratum proportions from raw wordlists.
> 2. **Change in progress vs. lexical diffusion vs. contact strata:** An
>    optional rule `prob=0.6` yields the exact same formal distribution whether
>    it summarizes Labovian generational variation, Wangian lexical diffusion,
>    or diglossic borrowing. Distinguishing a **loan stratum** from internal
>    optional change requires checking whether the *same* lexical items
>    systematically skip a correlated block of earlier sound laws together — a
>    multi-law chronological signature handled by our companion comparative
>    library `historia`.
> 3. **Token frequency and lexical conditioning:** Word-level probabilities in
>    `derive_prob` treat every eligible item uniformly; frequency-driven
>    lexical diffusion (Wang 1969; Hooper 1976; Bybee 2001) or grammatical
>    category splits require explicit morphological tags (Chapter 6).

---

## Further Reading

- Alkire, T., & Rosen, C. (2010). *Romance Languages: A Historical
  Introduction*. Cambridge University Press.
- Blevins, J., & Garrett, A. (1998). The origins of consonant-vowel
  metathesis. *Language*, 74(3), 508–556.
- Blevins, J., & Garrett, A. (2004). The evolution of metathesis. In B. Hayes,
  R. Kirchner, & D. Steriade (Eds.), *Phonetically Based Phonology*
  (pp. 117–156). Cambridge University Press.
- Branner, D. P. (2000). *Problems in Comparative Chinese Dialectology: The
  Classification of Miin and Hakka*. Mouton de Gruyter.
- Bybee, J. (2001). *Phonology and Language Use*. Cambridge University Press.
- Campbell, L. (2013). *Historical Linguistics: An Introduction* (3rd ed.).
  Edinburgh University Press / MIT Press.
- Derbyshire, D. C. (1979). *Hixkaryana* (Lingua Descriptive Studies, 1).
  North-Holland.
- Derbyshire, D. C. (1985). *Hixkaryana and Linguistic Typology*. SIL /
  University of Texas at Arlington.
- Gildea, S. (2012). Linguistic studies in the Cariban family. In L. Campbell
  & V. Grondona (Eds.), *The Indigenous Languages of South America*
  (pp. 441–494). De Gruyter Mouton.
- Handel, Z. (2015). The classification of Chinese: Sinitic (The Chinese
  language family). In W. S.-Y. Wang & C. Sun (Eds.), *The Oxford Handbook of
  Chinese Linguistics* (pp. 34–44). Oxford University Press.
- Hock, H. H. (1991). *Principles of Historical Linguistics* (2nd ed.). Mouton
  de Gruyter.
- Holt, D. E. (2004). Optimization of syllable contact in Old Spanish via the
  sporadic sound change metathesis. *Probus*, 16(1), 43–61.
- Hooper, J. B. (1976). Word frequency in lexical diffusion and the source of
  morphophonological change. In W. M. Christie (Ed.), *Current Progress in
  Historical Linguistics* (pp. 95–105). North-Holland.
- Kiparsky, P. (1988). Phonological change. In F. J. Newmeyer (Ed.),
  *Linguistics: The Cambridge Survey*, Vol. 1 (pp. 363–415). Cambridge
  University Press.
- Labov, W. (1981). Resolving the Neogrammarian controversy. *Language*,
  57(2), 267–308.
- Labov, W. (1994). *Principles of Linguistic Change, Vol. 1: Internal Factors*.
  Blackwell.
- Mannheim, B. (1991). *The Language of the Inka since the European Invasion*.
  University of Texas Press. (Ch. 9, coda lenition.)
- Mannheim, B. (1991b). Southern Peruvian Quechua consonant lenition. In
  M. R. Key (Ed.), *Language Change in South American Indian Languages*
  (pp. 111–141). University of Pennsylvania Press.
- Meira, S. (1999). *A Grammar of Tiriyó*. PhD dissertation, Rice University.
- Meira, S., & Franchetto, B. (2005). The Southern Cariban languages and the
  Cariban family. *International Journal of American Linguistics*, 71(2),
  127–192.
- Meira, S., Gildea, S., & Hoff, B. J. (2010). The story of `*ô` in the Cariban
  family. *International Journal of American Linguistics*, 76(4), 477–515.
- Norman, J. (1988). *Chinese*. Cambridge University Press. (Ch. 9, §9.4,
  pp. 233–239.)
- Penny, R. (2002). *A History of the Spanish Language* (2nd ed.). Cambridge
  University Press.
- Wang, W. S.-Y. (1969). Competing changes as a cause of residue. *Language*,
  45(1), 9–25.
