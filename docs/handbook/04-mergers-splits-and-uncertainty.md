# Chapter 4: Mergers, Splits, Backward Search, and Reconstruction Entropy

Up to now we have run sound laws **forward**: starting from a hypothesized
proto-form and checking what daughter reflexes follow. Historical linguists,
however, spend most of their time working in the **opposite direction** —
staring at attested daughter forms and asking which earlier proto-forms could
have produced them.

A newcomer to computational historical linguistics often expects a backward
reconstruction tool to output *one* clean proto-form. When AlteruPhono returns
two, four, or six candidates instead, it is tempting to think something went
wrong. In reality, **that ambiguity is a theorem of historical phonology**:
whenever sound changes merge distinct phonemes, information is permanently
erased along that single line of descent.

This chapter connects classical structural diachrony — Hoenigswald's (1960)
typology of mergers and splits and Garde's Principle (Garde 1961; Labov 1994)
— to AlteruPhono's forward-verified backward search (`antecedents`), posterior
probabilities and Shannon entropy (`antecedents_prob`), comparative
intersection across daughters (`reconstruct`), and forward propagation of
reconstructive uncertainty (`derive_dist`). Our case studies span Quechuan
sibilants (Cusco–Collao vs. Huanca), Polynesian mergers (Proto-Polynesian →
Hawaiian), Sanskrit Grassmann's Law and Kikuyu Dahl's Law, Sinitic / Mainland
Southeast Asian register splits, and Proto-Tupí-Guaraní.

---

## 4.1 Hoenigswald's Typology, Garde's Principle, and Cascade-Relative Entropy

Hoenigswald (1960) showed that every phonological change can be classified by
how it maps an earlier phonemic system onto a later one:

- **Unconditioned shift ($A > B$, into an empty phonemic slot):** A 1-to-1
  bijection; no contrast is lost, so if the linguist *knows* $B$ was previously
  absent from the proto-inventory, historical inversion is unique.
- **Unconditioned merger ($A, B > B$ or $A, B > C$):** A many-to-one mapping.
  Two formerly contrastive phonemes collapse everywhere, creating new
  homophones.
- **Deletion / merger with zero ($A > \emptyset$):** A phoneme vanishes
  unconditionally or in a specific environment (e.g., Proto-Nuclear-Polynesian
  `*h > ∅`, or PIE laryngeal loss in Chapter 6).
- **Primary split ($A > B / X \_ Y$, where $B$ already existed):** Allophones
  of $A$ in environment $X \_ Y$ merge conditionally with an existing phoneme
  $B$, while $A$ survives elsewhere (e.g., Latin intervocalic rhotacism
  `*s > r / V _ V`, Sanskrit Grassmann's Law, or Kikuyu Dahl's Law). Unlike
  unconditioned mergers, primary splits are often partially recoverable by
  **internal reconstruction** whenever morphophonemic alternations survive
  (such as Latin *honōs ~ honōris*).
- **Secondary split:** Conditioned allophones of $A$ become distinct phonemes
  when the conditioning environment disappears (e.g., Vietnamese/Sinitic
  tonogenesis in Chapter 2, or Classical Nahuatl `-tɬ` after absolutive `*-a`
  loss in Chapter 3).

From unconditioned mergers follows **Garde's Principle** (Garde 1961; Labov
1994, p. 311): *mergers are irreversible by purely internal linguistic means*
(complemented in dialectology by **Herzog's Principle**, Labov 1994, p. 313,
that mergers tend to expand geographically at the expense of distinctions).
Once a speech community merges two phonemes everywhere, later generations
cannot "unmerge" the historical lexical sets by regular sound change alone.

For backward search, Garde's Principle has an immediate consequence — together
with one crucial methodological distinction:

- **Cascade-relative entropy vs. inventory-constrained historical entropy:**
  AlteruPhono's backward search enforces *rule soundness*, not an external
  proto-inventory constraint. Given only the rule `A > B`, the engine does not
  know whether `B` was an empty slot in the proto-language — so it keeps both
  `*A` and unchanged `*B` unless an earlier law in the cascade (such as
  `B > C` or `B > :null:`) vacated `B`. Candidate-set size and entropy
  therefore measure **how much ambiguity remains given the cascade alone**;
  adding missing earlier shifts or intersecting sister daughters shrinks that
  entropy directly.

---

## 4.2 Single-Daughter Ambiguity vs. Comparative Intersection: Quechuan Sibilants

Standard comparative Quechuan phonology (Torero 1964; Parker 1969, 1971;
Cerrón-Palomino 1987; Adelaar & Muysken 2004, §3.2.5, pp. 196–197) reconstructs
Proto-Quechua with **two contrastive sibilant fricatives**: an alveolar `*s`
and a postalveolar/alveopalatal **`*š` (`*ʃ`)**. *(Retroflex `[ʂ]` is a
localized **Huanca / Wanka** innovation from PQ `*ʃ`, not the Proto-Quechua
value itself; separately, 16th-century Colonial Southern Peruvian Quechua
preserved an apical-vs.-dorsal sibilant contrast analyzed by Landerman 1982 and
Mannheim 1991, Ch. 7, which does not align 1-to-1 with modern `*s` vs. `*ʃ`.)*

Because word-initial `*ʃ` is rare or absent in native Proto-Quechua roots
(`*simi` 'mouth, language', as in Chapter 1, reconstructs with `*s`, with
secondary palatalization to `shimi` in several northern and central varieties),
the consensus medial `*ʃ` vs. `*s` contrast is cleanest in indisputable roots
like **`*iʃkaj`** 'two', **`*puʃaq`** 'eight', and **`*muʃuq`** 'new' versus
**`*wasi`** 'house' and **`*sara`** 'maize':

| Gloss | Proto-Quechua | Cusco–Collao (Quechua II) | Huanca / Wanka (Quechua I) |
|---|---|---|---|
| 'two' | `*iʃkaj` | `iskaj` (`*ʃ > s` merger) | `iʂkaj` (`*ʃ > ʂ` retroflexion) |
| 'eight' | `*puʃaq` | `pusaq` *(phonetic `[pusaχ]`)* | `puʂaʔ` / `puʂa` *(`*q > ʔ/∅`)* |
| 'house' | `*wasi` | `wasi` | `wasi` *(retained `*s`)* |

Let us isolate the sibilant subsystem (`*iʃkaj` and `*wasi`, which contain no
uvular `*q`) and compare Cusco–Collao (`ʃ > s`) against Huanca (`ʃ > ʂ`).
First, deterministic `antecedents()` returns the raw verified candidate tuple
(matching what the browser WASM adapter returns); `antecedents_prob()` wraps
the same candidates in a `FormDistribution` with posterior probabilities and
Shannon entropy $H$:

```python
from alteruphono.derivation import Cascade, reconstruct

cusco_sib = Cascade("PQ -> Cusco (sibilants)").add("ʃ > s", id="cusco-merger")
huanca_sib = Cascade("PQ -> Huanca (sibilants)").add("ʃ > ʂ", id="huanca-retroflexion")

# Deterministic backward search (also exported in WASM):
print("Cusco raw:", [" ".join(f) for f in cusco_sib.antecedents("i s k a j").forms])

# Posterior-scored antecedents & Shannon entropy:
p_cusco = cusco_sib.antecedents_prob("i s k a j")
p_huanca = huanca_sib.antecedents_prob("i ʂ k a j")
print("Cusco 'iskaj':", [(" ".join(f), round(p, 3)) for f, p, _ in p_cusco.entries], f"H={p_cusco.entropy:.3f}")
print("Huanca 'iʂkaj':", [(" ".join(f), round(p, 3)) for f, p, _ in p_huanca.entries], f"H={p_huanca.entropy:.3f}")

# Intersect forward-verified antecedents across both daughters:
rec_two = reconstruct({"Cusco": "i s k a j", "Huanca": "i ʂ k a j"}, {"Cusco": cusco_sib, "Huanca": huanca_sib})
rec_house = reconstruct({"Cusco": "w a s i", "Huanca": "w a s i"}, {"Cusco": cusco_sib, "Huanca": huanca_sib})
print("Intersection (two):", [" ".join(f) for f in rec_two.forms])
print("Intersection (house):", [" ".join(f) for f in rec_house.forms])
# => Cusco raw: ['i s k a j', 'i ʃ k a j']
# => Cusco 'iskaj': [('i s k a j', 0.5), ('i ʃ k a j', 0.5)] H=1.000
# => Huanca 'iʂkaj': [('i ʂ k a j', 0.5), ('i ʃ k a j', 0.5)] H=1.000
# => Intersection (two): ['i ʃ k a j']
# => Intersection (house): ['w a s i']
```

Look closely at what just happened:

1. **Cascade-relative entropy in Huanca:** Even though Huanca's `*ʃ > ʂ` was an
   unconditioned shift into an empty slot (no contrast lost historically!),
   `huanca_sib` alone yields $H = 1.000$ bit (`i ʂ k a j` vs. `i ʃ k a j`)
   because AlteruPhono has no independent knowledge that Proto-Quechua lacked
   `*ʂ`.
2. **Comparative intersection eliminates both ambiguities at once:** Combining
   Cusco (`{i s k a j, i ʃ k a j}`) with Huanca (`{i ʂ k a j, i ʃ k a j}`) via
   `reconstruct()` rules out `*i ʂ k a j` (fails Cusco) and `*i s k a j` (fails
   Huanca), uniquely recovering **`*i ʃ k a j`** ('two') — while `wasi : wasi`
   uniquely recovers **`*w a s i`** ('house', since `*w a ʃ i` would have
   yielded Huanca `*waʂi`).

*(Note: `reconstruct()` is a Python-only deterministic helper that intersects
each daughter's `antecedents()` — ignoring tags, probabilities, and
`allow_latents` — and falls back to `rec.best` / `rec.unexplained` when no
proto-form satisfies every daughter. For full comparative reconstruction from
raw wordlists — inferring correspondences, phylogenies, and proto-inventories
jointly — see the sibling library `historia`.)*

---

## 4.3 Compound Mergers, Drag Chains, and Entropy: Hawaiian *hala*

When multiple mergers stack up along a single lineage, backward ambiguity grows
**multiplicatively**. Return to Chapter 3's **Proto-Polynesian (PPN) →
Hawaiian** cascade, where Proto-Nuclear-Polynesian merged `*r > l` (with
retained `*l`) and later Eastern Polynesian / Hawaiian shifts telescoped into
`f|s > h`. Because of those mergers, Hawaiian **`hala`** is famously
homophonous across distinct Proto-Polynesian etyma (Biggs 1978; Greenhill &
Clark 2011 / POLLEX):

- Hawaiian *hala* 'wrong, err, pass' `< PPN *sala` (Tongan *hala*, Samoan *sala*)
- Hawaiian *hala* 'pandanus tree' `< PPN *fara` (Tongan *fā* `< *r > ∅`, Samoan *fala*)

Crucially, Proto-Polynesian *also* had **`*hala`** 'path, road' (Tongan *hala*),
which did **not** become Hawaiian *hala*: Proto-Nuclear-Polynesian deleted
`*h > ∅` *before* `*f, *s > h`, yielding Samoan *ala* and Hawaiian *ala*!

Comparing the 5-law Hawaiian cascade (without PNP `*h`-loss) against the 6-law
cascade (prepending `h > :null:`) shows directly how **earlier chronological
knowledge reduces backward entropy**:

```python
from alteruphono.derivation import Cascade

haw_5 = (
    Cascade("PPN -> Hawaiian (5 laws)")
    .add("k > ʔ", id="k-glottal")
    .add("t > k", id="t-velar")
    .add("ŋ > n", id="ng-merge")
    .add("f|s > h", id="fs-debucc")
    .add("r > l", id="r-lateral")
)
haw_6 = (
    Cascade("PPN -> Hawaiian (with PNP *h-loss)")
    .add("h > :null:", id="pnp-h-loss")
    .add("k > ʔ", id="k-glottal")
    .add("t > k", id="t-velar")
    .add("ŋ > n", id="ng-merge")
    .add("f|s > h", id="fs-debucc")
    .add("r > l", id="r-lateral")
)

post_5 = haw_5.antecedents_prob("h a l a", limit=64)
post_6 = haw_6.antecedents_prob("h a l a", limit=64)

print(f"5-law: n={len(post_5)}, H={post_5.entropy:.3f} bits -> {[' '.join(f) for f, _, _ in post_5.entries]}")
print(f"6-law: n={len(post_6)}, H={post_6.entropy:.3f} bits -> {[' '.join(f) for f, _, _ in post_6.entries]}")
print("PPN *hala 'path' ->", " ".join(haw_6.derive("h a l a").output))
# => 5-law: n=6, H=2.585 bits -> ['f a l a', 'f a r a', 'h a l a', 'h a r a', 's a l a', 's a r a']
# => 6-law: n=4, H=2.000 bits -> ['f a l a', 'f a r a', 's a l a', 's a r a']
# => PPN *hala 'path' -> a l a
```

Look at that drop from **6 candidates ($H = 2.585$ bits)** down to **4
candidates ($H = 2.000$ bits, $2^H = 4.0$)**: prepending `h > :null:`
eliminates impossible `*hala` and `*hara` — even with `allow_latents=False` —
because forward verification rejects `*hala` (it derives `a l a` 'path', not
`h a l a`)! What remains (`*fala`, `*fara`, `*sala`, `*sara`) is the exact
irreducible 2 × 2 merger space predicted by Garde's Principle, containing both
genuine PPN etyma (`*fara` 'pandanus' and `*sala` 'wrong').

---

## 4.4 Primary Splits vs. Secondary Splits Under Backward Search

Backward inversion behaves strikingly differently on **primary splits**
(conditioned mergers) versus **secondary splits** (phonemicization after loss
of a conditioning segment or feature):

1. **Primary split — Sanskrit Grassmann's Law (genuinely unbounded `...`) and
   Kikuyu Dahl's Law (strictly transvocalic):**
   - In **Sanskrit Grassmann's Law** (Grassmann 1863; Hock 1991), an aspirated
     stop deaspirates when another aspirate follows later in the same root/word
     across intervening material (`*bʰudʰa > budʰa` 'awake, wise';
     `*dʰadʰaːti > dadʰaːti` 'puts, places'). Because Proto-Indo-Iranian
     already possessed plain voiced stops `/b, d, ɡ/`, Grassmann's Law is a
     **primary split (conditioned merger)** — and backward search on `b u dʰ a`
     rightly returns both `*bʰ u dʰ a` and `*b u dʰ a` ($H = 1.000$ bit).
   - In **Kikuyu Dahl's Law** (Armstrong 1940; Bennett 1967; Davy & Nurse
     1982), prefix `/k/` dissimilates to `[ɣ]` strictly **transvocalically**
     (`k > ɣ / _ V C[+voiceless]`, blocked by intervening voiced consonants;
     note that `[ɣotɛma]` *gũtema* 'to cut' omits lexical/grammatical tones).
     Because Kikuyu already has an independent phoneme `/ɣ/` (from Proto-Bantu
     `*g`), Dahl's Law is likewise a **primary split**, yielding `{*kotɛma,
     *ɣotɛma}` ($H = 1.000$ bit).
2. **Secondary split — Sinitic / Mainland Southeast Asian Yin/Yang register
   split:**
   - In our schematic two-step register split from Chapter 2 (Haudricourt 1954,
     1961; Matisoff 1973; recall that real Sinitic devoicing outcomes varied by
     tone and branch, e.g., Mandarin aspirated `pʰ` in *píng* vs. unaspirated
     `p` in oblique tones), voiced-stop onsets lower high tone `⁵⁵` to `²¹`,
     then devoice (`b > p`).
   - Historically, if tone `²¹` did not exist prior to the split, `p a²¹` had a
     **unique** ancestor `*b a⁵⁵` ($H = 0$ bits). Because AlteruPhono does not
     assume tone `²¹` was absent from the proto-inventory, `antecedents_prob`
     treats it like a primary split and returns all three sound pre-images
     (`*b a⁵⁵`, `*b a²¹`, `*p a²¹`, $H = \log_2 3 = 1.585$ bits) — successfully
     recovering both the vanished onset voicing and the earlier high tone
     `*b a⁵⁵` while excluding `*p a⁵⁵` via forward verification!

```python
from alteruphono.derivation import Cascade

# 1. Primary split with unbounded non-local ... (Sanskrit Grassmann's Law)
grassmann = Cascade("Sanskrit Grassmann's Law").add(
    "{bʰ|dʰ|ɡʰ} > {b|d|ɡ} / _ ... C[+aspirated]", id="grassmann"
)
p_gr = grassmann.antecedents_prob("b u dʰ a")
print("Grassmann:", [(" ".join(f), round(p, 3)) for f, p, _ in p_gr.entries], f"H={p_gr.entropy:.3f}")

# 2. Primary split with transvocalic conditioning (Kikuyu Dahl's Law)
dahl = Cascade("Kikuyu Dahl's Law").add("k > ɣ / _ V C[+voiceless]", id="dahl")
p_da = dahl.antecedents_prob("ɣ o t ɛ m a")
print("Dahl:", [(" ".join(f), round(p, 3)) for f, p, _ in p_da.entries], f"H={p_da.entropy:.3f}")

# 3. Schematic Sinitic / MSEA Yin/Yang register split + onset devoicing
reg = (
    Cascade("Yin/Yang register split")
    .add("V[+tone_55] > @1[+tone_21] / # C[+stop,+voiced] _", id="yang-split")
    .add("C[+stop,+voiced] > @1[-voiced,+voiceless] / # _", id="devoicing")
)
p_reg = reg.antecedents_prob("p a²¹")
print("Register:", [(" ".join(f), round(p, 3)) for f, p, _ in p_reg.entries], f"H={p_reg.entropy:.3f}")
# => Grassmann: [('b u dʰ a', 0.5), ('bʰ u dʰ a', 0.5)] H=1.000
# => Dahl: [('k o t ɛ m a', 0.5), ('ɣ o t ɛ m a', 0.5)] H=1.000
# => Register: [('b a²¹', 0.333), ('b a⁵⁵', 0.333), ('p a²¹', 0.333)] H=1.585
```

*(Note on notation: `p a²¹` uses superscript digits, so `uncarry` preserves
digit notation and recovers `b a⁵⁵`; Chao letters `p a˨˩` recover `b a˥`.)*

---

## 4.5 Propagating Reconstructive Uncertainty Forward (`derive_dist`)

So far `antecedents_prob()` has mapped an attested reflex **backward** into a
probability distribution over candidate proto-forms. The mirror operation —
`Cascade.derive_dist()` — maps an **uncertain or polymorphic input
distribution** `[(form, prior), ...]` **forward** through a cascade. Indeed,
you can feed the backward posterior obtained from Daughter A directly into
`derive_dist()` on Daughter B to predict Daughter B's expected cognates!

Consider **Proto-Tupí-Guaraní** under the two-affricate reconstruction
(Rodrigues 1984/1985; Jensen 1998; recalling from Chapter 1 that Lemle 1971 and
Schleicher 1998 favor a single-affricate reconstruction). In **Tupinambá**
(where Anchieta 1595, fol. 1r, systematically wrote `<ç>` for the already-merged
single sibilant `/s/`, noting that 16th-century Portuguese apico-alveolar `<s>`
was absent in Tupinambá), two distinct PTG forms became homophonous as
**`soʔo`**:
- bimorphemic **`*ts-oʔo`** (`3SG.REL-flesh` → Tupinambá `s-oʔo` 'his/her/its
  flesh', Paraguayan Guaraní `h-oʔo`), and
- monomorphemic **`*tʃoʔo`** (unpossessed `'game animal, meat'` → Tupinambá
  `soʔo`, Paraguayan Guaraní `soʔo`).

Suppose an analyst studying a Tupinambá attestation `<çoó>` (`soʔo`) carries a
70%/30% reconstructive uncertainty between `*ts-oʔo` and `*tʃoʔo` (input entropy
$H(X) = -0.7\log_2 0.7 - 0.3\log_2 0.3 = 0.881$ bits) and projects that
distribution forward through both daughter cascades with `derive_dist()`:

```python
from alteruphono.derivation import Cascade

ptg_tupinamba = Cascade("PTG -> Tupinamba").add("ts|tʃ > s", id="sibilant-merger")
ptg_guarani = (
    Cascade("PTG -> Paraguayan Guarani")
    .add("ts > h", id="ts-debucc")
    .add("tʃ > s", id="tf-front")
)

# Reconstructive uncertainty: 70% *ts-oʔo ('3sg-flesh') vs. 30% *tʃoʔo ('game/meat')
uncertain_proto = [("ts o ʔ o", 0.7), ("tʃ o ʔ o", 0.3)]

d_tp = ptg_tupinamba.derive_dist(uncertain_proto)
d_gn = ptg_guarani.derive_dist(uncertain_proto)

print("Tupinamba:", [(" ".join(f), round(p, 3)) for f, p, _ in d_tp.entries], f"H={d_tp.entropy:.3f}")
print("Guarani:  ", [(" ".join(f), round(p, 3)) for f, p, _ in d_gn.entries], f"H={d_gn.entropy:.3f}")
# => Tupinamba: [('s o ʔ o', 1.0)] H=0.000
# => Guarani:   [('h o ʔ o', 0.7), ('s o ʔ o', 0.3)] H=0.881
```

For any deterministic cascade $f$, the Shannon chain rule gives the exact
identity (Cover & Thomas 2006, §2.8):

$$H(f(X)) = H(X) - H(X \mid f(X)) \le H(X)$$

That single equation unifies the entire chapter:
- In **Tupinambá**, the merger collapses input uncertainty from $0.881$ bits to
  **$H(f(X)) = 0.000$ bits**, which means all $0.881$ bits have moved into
  conditional backward uncertainty $H(X \mid f(X)) = 0.881$ bits!
- In **Paraguayan Guaraní**, no merger occurs on `*ts` vs. `*tʃ`:
  $H(f(X)) = H(X) = 0.881$ bits and $H(X \mid f(X)) = 0.000$ bits — which is
  precisely why Paraguayan Guaraní is diagnostic for distinguishing `*ts-oʔo`
  (`h-oʔo`) from `*tʃoʔo` (`soʔo`) while Tupinambá is not.
- *(As we will see in Chapter 5, a **probabilistic** cascade with optional or
  sporadic laws can actually increase output entropy $H(Y) > H(X)$, even while
  still obeying the Data Processing Inequality on mutual information.)*

> **Quantitative & Formal Note — Posteriors, `FormDistribution`, and Truncation Bounds**  
>
> 1. **Exact posterior formula in `antecedents_prob`:** Let $\mathcal{A}$ be
>    the finite set of forward-verified antecedents enumerated for reflex $y$
>    under cascade $\mathcal{C}$ (up to `limit`, default `1000` in Python).
>    For each $x \in \mathcal{A}$, AlteruPhono evaluates the forward likelihood
>    $P(y \mid x, \mathcal{C})$ (via internal forward propagation capped at
>    `max_states=256` states per candidate) and normalizes via Bayes' rule
>    under an **implicit uniform prior** over $\mathcal{A}$:
>    $$P(x \mid y, \mathcal{C}) = \frac{P(y \mid x, \mathcal{C})}{\sum_{x' \in \mathcal{A}} P(y \mid x', \mathcal{C})}$$
>    For deterministic cascades, $P(y \mid x, \mathcal{C}) = 1.0$ for every
>    verified $x \in \mathcal{A}$, so the posterior is uniform ($1/|\mathcal{A}|$)
>    and $H = \log_2 |\mathcal{A}|$; the full Bayesian weighting becomes
>    non-uniform once optional/sporadic rules enter in Chapter 5.
> 2. **Reading `FormDistribution` and Shannon entropy $H$:** Each entry in
>    `dist.entries` is `(segments, prob, log_prob)`, sorted descending by
>    `prob` (tie-broken lexicographically), where **`log_prob` is natural log
>    $\ln p$** while **`entropy` is base-2 $H = -\sum p \log_2 p$ (bits)**
>    (`dist.probs` and `dist.map_form` provide dict and MAP access).
>    - **$H = 0$ bits** means a unique ancestor **only when `len(post) == 1`**
>      (or all mass sits on one candidate). When a reflex is **impossible**
>      under the cascade (e.g., `cusco_sib.antecedents_prob("i ʃ k a j")`),
>      AlteruPhono returns `len(post) == 0`, `map_form is None`, and
>      `entropy == 0.0` — always check `len(post) > 0`!
>    - **$H = 1$ bit** means uncertainty *equivalent* to two equally likely
>      ancestors ($2^H = 2$ effective ancestors, or perplexity); it implies
>      $|\mathcal{A}| = 2$ only when the posterior is uniform.
> 3. **Asymmetry between `complete` and `total_mass`:**
>    - In `antecedents` / `antecedents_prob`, inspect `post.complete`. When
>      `complete == False`, the search hit `limit` at some stage. For a
>      **deterministic** cascade (uniform posterior), truncated $H$ is a
>      guaranteed lower bound on true cascade entropy; for a **probabilistic**
>      cascade, dropping a high-likelihood branch can bias $H$ *upward* as well
>      as downward!
>    - In `derive_dist` / `derive_prob`, `dist.complete` is **always `True`**;
>      pruning beyond `max_states` (default `256`) is signaled instead by
>      `dist.total_mass < 1.0` (the surviving entries are renormalized to sum
>      to `1.0` before `log_prob` and `entropy` are computed).
> 4. **Engine boundaries of single-rule backward inversion:** With default
>    `allow_latents=False`, context-free deletions (`h > :null:`) are not
>    inverted (Chapter 6 adds trace-licensed `allow_latents=True`). In
>    addition, single-rule `backward` does not invert **insertions**
>    (`:null: > e / # _ s C`), does not expand **open-class deletions**
>    (`C[+nasal] > :null:`) into concrete segments, and does not undo forward
>    **prosodic carry** (Chapter 2). Explicit category-replacement modifiers
>    (`V[+tone_55] > @1[+tone_21]`) invert cleanly because `ante` names the
>    positive category constraint `+tone_55` explicitly; generic
>    `V > @1[+tone_21]` only strips tone.

---

> **What the Engine Cannot Decide**  
>
> 1. **Proto-inventory constraints and informative priors:** Because backward
>    search has no external proto-inventory prior, it keeps `*i ʂ k a j` in
>    Huanca and `*b a²¹, *p a²¹` in the register split alongside the true
>    ancestors. Ruling out unattested proto-phonemes requires either encoding
>    earlier shifts in the cascade (like PNP `h > :null:` above), intersecting
>    multiple daughters, or using a phylogenetic/typological prior in `historia`.
> 2. **Homophony resolution:** When Hawaiian *hala* reflects both PPN `*sala`
>    ('wrong') and PPN `*fara` ('pandanus'), or Tupinambá *soʔo* reflects both
>    `*ts-oʔo` ('its flesh') and `*tʃoʔo` ('game/meat'), phonology alone cannot
>    assign a specific token — semantics, morphosyntax, and comparative
>    distribution decide.
> 3. **Near-mergers and dialect contact:** Garde's Principle governs completed
>    mergers within a single homogeneous lineage; sociolinguistic near-mergers
>    (Labov 1994), spelling pronunciations, and dialect borrowing can produce
>    apparent reversals outside pure single-cascade phonology.

*(Runtime note: `antecedents` and `allow_latents` run across C99, Python, and
WASM; `antecedents_prob` and `derive_dist` run in C99 and Python;
`reconstruct()` is a Python-only helper.)*

---

## Further Reading

- Adelaar, W. F. H., with P. C. Muysken (2004). *The Languages of the Andes*.
  Cambridge University Press. (§3.2.5, pp. 196–197.)
- Anchieta, J. de (1595). *Arte de grammatica da lingoa mais usada na costa do
  Brasil*. Coimbra: Antonio de Mariz.
- Armstrong, L. E. (1940). *The Phonetic and Tonal Structure of Kikuyu*.
  Oxford University Press.
- Bennett, P. R. (1967). Dahl's Law and Thagicũ. *African Language Studies*,
  8, 127–159.
- Biggs, B. (1978). The history of Polynesian phonology. In S. A. Wurm &
  L. Carrington (Eds.), *Second International Conference on Austronesian
  Linguistics: Proceedings* (Pacific Linguistics, C-61, pp. 691–716).
  Canberra: Australian National University.
- Cerrón-Palomino, R. (1987). *Lingüística quechua*. Cusco: Centro de Estudios
  Rurales Andinos "Bartolomé de Las Casas".
- Cover, T. M., & Thomas, J. A. (2006). *Elements of Information Theory*
  (2nd ed.). Wiley. (§2.8.)
- Davy, J. I. M., & Nurse, D. (1982). Synchronic versions of Dahl's Law: The
  multiple applications of a phonological dissimilation rule. *Journal of
  African Languages and Linguistics*, 4(2), 157–195.
- Garde, P. (1961). Réflexions sur les différences phonétiques entre les
  langues slaves. *Word*, 17(1), 34–62.
- Grassmann, H. (1863). Über die Aspiraten und ihr gleichzeitiges Vorhandensein
  im An- und Auslaute der Wurzeln. *Zeitschrift für vergleichende
  Sprachforschung*, 12(2), 81–138.
- Greenhill, S. J., & Clark, R. (2011). POLLEX-Online: The Polynesian Lexicon
  Project Online. *Oceanic Linguistics*, 50(2), 551–559.
- Haudricourt, A.-G. (1954). De l'origine des tons en viêtnamien. *Journal
  Asiatique*, 242, 69–82.
- Haudricourt, A.-G. (1961). Bipartition et tripartition des systèmes de tons
  dans quelques langues d'Extrême-Orient. *Bulletin de la Société de
  Linguistique de Paris*, 56(1), 163–180.
- Hock, H. H. (1991). *Principles of Historical Linguistics* (2nd ed.). Mouton
  de Gruyter.
- Hoenigswald, H. M. (1960). *Language Change and Linguistic Reconstruction*.
  University of Chicago Press.
- Jensen, C. (1998). Comparative Tupí-Guaraní morphosyntax. In D. C.
  Derbyshire & G. K. Pullum (Eds.), *Handbook of Amazonian Languages*, Vol. 4
  (pp. 489–618). Mouton de Gruyter.
- Labov, W. (1994). *Principles of Linguistic Change, Vol. 1: Internal Factors*.
  Blackwell. (Garde's Principle, Herzog's Principle, and near-mergers, Part C.)
- Landerman, P. N. (1982). Las sibilantes castellanas, quechuas y aimaras en el
  siglo XVI: un enigma tridimensional. In R. Cerrón-Palomino (Ed.), *Aula
  quechua* (pp. 203–234). Lima: Signo Universitario.
- Lemle, M. (1971). Internal classification of the Tupi-Guarani linguistic
  family. In D. Bendor-Samuel (Ed.), *Tupi Studies I* (pp. 107–129). SIL.
- Mannheim, B. (1991). *The Language of the Inka since the European Invasion*.
  University of Texas Press. (Ch. 7, colonial sibilants.)
- Matisoff, J. A. (1973). Tonogenesis in Southeast Asia. In L. M. Hyman (Ed.),
  *Consonant Types and Tone* (pp. 71–95). Linguistics Program, University of
  Southern California.
- Parker, G. J. (1969). Comparative Quechua phonology and grammar I–IV.
  *University of Hawaii Working Papers in Linguistics*, 1(1): 65–87; 1(2):
  123–147; 1(4): 1–61; 1(9): 149–204.
- Parker, G. J. (1971). Comparative Quechua phonology and grammar V: The
  evolution of Quechua B. *University of Hawaii Working Papers in Linguistics*,
  3(3), 45–109.
- Rodrigues, A. D. (1984/1985). Relações internas na família lingüística
  Tupí-Guaraní. *Revista de Antropologia*, 27/28, 33–53.
- Schleicher, C. O. (1998). *Comparative and Internal Reconstruction of the
  Tupi-Guarani Language Family*. PhD dissertation, University of
  Wisconsin–Madison.
- Torero, A. (1964). Los dialectos quechuas. *Anales Científicos de la
  Universidad Agraria*, 2(4), 446–478.
