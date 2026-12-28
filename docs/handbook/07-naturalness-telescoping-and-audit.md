# Chapter 7: Phonetic Naturalness, Telescoping, Auditing Exceptions, and Inducing Laws

Chapters 1–6 focused on **executing** sound laws you already proposed: forward
derivations, prosodic conditioning, relative chronology, backward uncertainty,
probabilistic branching, and vanished segments. This final chapter turns the
lens back onto the **sound-law grammar itself**, addressing three diagnostic
questions every historical linguist asks when evaluating a reconstructed
phonological history:

1. **Is a proposed law a plausible single diachronic step, or a telescoped
   multi-step shortcut?** (`diagnose_rule`)
2. **Which cognates in a wordlist does my cascade actually account for — which
   laws do real work, which are idle, and what systematic exceptions remain?**
   (`check` and `audit`)
3. **Can systematic residue propose missing sound laws — and place them in the
   right chronological slot — without overfitting small wordlists?**
   (`induce_laws`)

We close with a map showing where AlteruPhono's single-cascade sound-change
calculus ends and where multi-language comparative reconstruction in our
companion library `historia` begins.

---

## 7.1 Phonetic Naturalness, Telescoping, and Predictive Ambiguity (`diagnose_rule`)

Not every rule that fits a correspondence table is a plausible single
historical sound change. Historical phonologists distinguish **phonetically
natural single steps** — grounded in aerodynamic, articulatory, perceptual, and
transmission biases (Ohala 1993; Blevins 2004, arguing that phonological
"naturalness" emerges from diachronic transmission biases — *Change*, *Chance*,
and *Choice* — rather than synchronic universal constraints; Garrett & Johnson
2013) — from **telescoped rules**.

It is worth distinguishing two senses of *telescoping* in phonological
literature:
- **Synchronic rule telescoping** (termed by Wang 1968, p. 708, and theorized
  by Bach & Harms 1972 and Hyman 1975, pp. 173–175): speakers reanalyze a
  historical sequence $A > B > C$ as a single synchronic morphophonological
  alternation $A \to C$ (producing "crazy" synchronic rules such as English
  Velar Softening *electric ~ electricity*).
- **Diachronic / analytical telescoping:** A historical linguist writes `A > C`
  as one sound law in a cascade even though comparative or phonetic evidence
  points to intermediate `*B`:
  - **Uto-Aztecan & Cariban stop debuccalization (`p > h`):** In Corachol
    Uto-Aztecan (e.g., Huichol `*pa > ha` 'water'), Proto-Aztecan initial
    `*p > *ɸ > *h > ∅`, Parukotoan Cariban (Hixkaryana `*pana > hana` 'ear',
    alongside conditioned `/p, ɸ/` retentions; Derbyshire 1985; Meira &
    Franchetto 2005), and Old Japanese, `*p > h` passed through a bilabial
    fricative intermediate `*ɸ` (`*p > *ɸ > h`).
  - **Western Romance velar palatalization (`k > s / _ i`):** In French,
    Portuguese, Catalan, and *seseo* Spanish (before front vowels `e, i`;
    contrast Sardinian `k`, Italian/Romanian `tʃ`, Castilian `θ`), velar
    palatalization passed through palatal/affricate stages (`*k > *kʲ/*c > *ts
    > s`).
  - **Tupí-Guaraní & Latin multi-step shifts:** Paraguayan Guaraní `*ts > *s >
    h` (Chapter 3) and Old Latin intervocalic rhotacism `*s > *z > r`
    (Chapter 6).
- **Typologically unnatural changes:** Unconditioned fortition + devoicing
  (`v > p`) runs counter to cross-linguistic lenition asymmetries and crosses a
  large multi-feature gap.

AlteruPhono's `diagnose_rule()` scores a parsed rule using `merkmal`
feature-geometry distance, feature-count delta, typological directionality
(`+1` natural, `0` neutral, `-1` unnatural), and structural telescoping
heuristics. It reports a calibrated score $P(\text{natural single step}) \in
(0, 1)$ together with its **binary predictive entropy** (`uncertainty` =
$H(P) \in [0, 1]$ bits, measuring classification ambiguity near the $0.5$
boundary):

```python
from alteruphono import diagnose_rule

rules = (
    "p > b / V _ V",  # Western Romance intervocalic voicing
    "s > h / _ #",    # coda sibilant debuccalization
    "e > a",          # unconditioned vowel shift (ambiguous)
    "k > s / _ i",    # telescoped Western Romance palatalization + deaffrication
    "p > h",          # telescoped stop debuccalization (Cariban, Uto-Aztecan, Japanese)
    "s > r / V _ V",  # Latin rhotacism (near-0.5 classification ambiguity)
    "v > p",          # unnatural devoicing + fortition
)

for rule in rules:
    d = diagnose_rule(rule)
    inter = f" -> {d['suggested_intermediate']}" if d["suggested_intermediate"] else ""
    print(
        f"{rule:13s} | dir={d['direction']:+d} | tele={str(d['likely_telescoped']):5s} "
        f"| P={d['naturalness_prob']:.3f} | H={d['uncertainty']:.3f}{inter}"
    )
# => p > b / V _ V | dir=+1 | tele=False | P=0.859 | H=0.587
# => s > h / _ #   | dir=+1 | tele=False | P=0.746 | H=0.817
# => e > a         | dir=+0 | tele=False | P=0.608 | H=0.966
# => k > s / _ i   | dir=+1 | tele=True  | P=0.210 | H=0.741 -> k > tʃ > s
# => p > h         | dir=+1 | tele=True  | P=0.198 | H=0.718 -> p > f > h
# => s > r / V _ V | dir=+0 | tele=False | P=0.381 | H=0.959
# => v > p         | dir=-1 | tele=True  | P=0.017 | H=0.127 -> multi-step (high feature delta)
```

Read **`P` and `H`** together, while keeping two critical caveats in mind:
- **`p > b / V _ V`** (`P = 0.859, H = 0.587`) is scored as a strongly natural
  single step; **`v > p`** (`P = 0.017, H = 0.127`) is scored with high
  confidence as unnatural/multi-step.
- **`k > s / _ i`** (`P = 0.210`) and **`p > h`** (`P = 0.198`) have natural
  directionality (`+1`) yet are flagged as `likely_telescoped=True`, with
  typological templates `k > tʃ > s` and `p > f > h`. Treat those suggestions
  strictly as **typological templates**, not language-specific reconstructions:
  Western Romance front-vowel palatalization passed through `*ts` rather than
  `*tʃ`, and Cariban, Uto-Aztecan, and Old Japanese `*p > h` passed through
  bilabial `*ɸ` rather than labiodental `f`!
- **`e > a`** (`P = 0.608, H = 0.966`) and **`s > r / V _ V`** (`P = 0.381,
  H = 0.959`) sit right near the $0.5$ decision boundary ($H \approx 1.0$ bit).
  Note carefully what $H(P)$ is — and is not: binary Shannon entropy $H(P)$ of
  a point score measures **classification ambiguity (aleatoric entropy of a
  Bernoulli draw with bias $P$)**, *not* true Bayesian epistemic uncertainty
  from sample size! Even with infinite data, an inherently equivocal shift like
  `e > a` keeps high $H(P)$; conversely, `v > p`'s low $H = 0.127$ reflects a
  strong typological prior, not a large empirical count.

*(Empirical adjustment: Passing a loaded empirical rate model
`alteruphono.model.ChangeModel` — e.g., fitted from a corpus of attested sound
changes — via `diagnose_rule(rule, model=cm)` adds a tempered empirical
log-odds adjustment, `logit += 0.35 * empirical_eta`, and populates
`has_empirical`, `empirical_eta`, and `empirical_logprob`.)*

---

## 7.2 Auditing a Cognate Table: Regularity, Residue, and Idle Laws (`check`, `audit`)

In practice, historical linguists evaluate a cascade across an entire cognate
table rather than one word at a time. AlteruPhono provides two auditing
functions in `alteruphono.derivation`:

- **`check(proto, cascade, attested, tags=())`:** Derives `proto` through
  `cascade`, aligns derived vs. attested forms using `merkmal` segment
  dissimilarity (gap cost `0.55`), and returns `Check.regular` plus
  `Check.residue` (each misaligned position, with its derived/attested segments
  and the **derived** form's left/right neighbors).
- **`audit(protos, cascades, reflexes)`:** Runs `check()` across every cognate
  set and daughter branch (recording skipped `None`/empty cells in
  `aud.missing`), reporting:
  - `regular_rate(branch)`: fraction of checked reflexes derived regularly;
  - `residue_patterns(branch)`: unexplained `(derived, attested)` mismatches
    ranked by frequency. **Caution:** Recurrent residue often signals a missing
    sound law, *but* morphological analogy and systematically adapted loan
    strata also produce recurrent residue — while a genuinely rare conditioned
    sound law (like Verner's Law in a small wordlist!) can appear as a
    singleton;
  - `idle_laws(cascades)`: laws that changed zero forms anywhere in the table
    (untested hypotheses).

Let us audit a six-item **Proto-Tupí-Guaraní → Paraguayan Guaraní &
Tupinambá** cognate table (Rodrigues 1984/1985; recalling from Chapter 1 that
the two-affricate PTG reconstruction `*ts` vs. `*tʃ` is actively debated
against single-affricate analyses by Lemle 1971 and Schleicher 1998; cf. Mello
2000). Notice that `"3sg_flesh"` (`*ts-oʔo` → PG `ho'o`, Tup. `so'o`,
bimorphemic with 3rd-person relational prefix `*ts-`) and `"game_meat"`
(`*tʃoʔo` → PG `so'o`, Tup. `so'o`, unpossessed noun) form a near-minimal
comparative pair, and Tupinambá `potɨr` / `pɨsɨk` are cited as bare stems
(without the nominal referential suffix `-a`; broad `r` = tap `[ɾ]`).

Here we deliberately **omit** `*tʃ > s` from Paraguayan Guaraní and include
Paraguayan Guaraní's real palatal fortition `j > dʒ` (e.g., PTG `*jawar`
'jaguar' > PG *jagua* `[dʒaˈɣʷa]` 'dog', Estigarribia 2020 — where `<gu>` is a
voiced labialized velar approximant `/ɰʷ/`, not a plosive), which is untested
by these six cognates:

```python
from alteruphono.derivation import Cascade, audit, check

ptg_guarani_partial = (
    Cascade("PTG -> Paraguayan Guarani (incomplete)")
    .add("ts > h", id="ts-debucc")
    .add("C[-nasal] > :null: / _ #", id="oral-final-loss")
    .add("j > dʒ", id="j-fortition")  # genuine PG shift, untested on this 6-word table
)
ptg_tupinamba = Cascade("PTG -> Tupinamba").add("ts|tʃ > s", id="sibilant-merger")

protos = {
    "3sg_flesh": "ts o ʔ o",
    "seize": "p ɨ ts ɨ k",
    "flower": "p o t ɨ r",
    "mother": "tʃ ɨ",
    "game_meat": "tʃ o ʔ o",
    "forest": "k a ʔ a",
}
reflexes = {
    "3sg_flesh": {"Guarani": "h o ʔ o", "Tupinamba": "s o ʔ o"},
    "seize":     {"Guarani": "p ɨ h ɨ", "Tupinamba": "p ɨ s ɨ k"},
    "flower":    {"Guarani": "p o t ɨ", "Tupinamba": "p o t ɨ r"},
    "mother":    {"Guarani": "s ɨ",     "Tupinamba": "s ɨ"},
    "game_meat": {"Guarani": "s o ʔ o", "Tupinamba": "s o ʔ o"},
    "forest":    {"Guarani": "k a ʔ a", "Tupinamba": "k a ʔ a"},
}

ch = check("tʃ ɨ", ptg_guarani_partial, "s ɨ")
print("check(mother):", ch.regular, [(r.pattern, r.left, r.right) for r in ch.residue])

cascades = {"Guarani": ptg_guarani_partial, "Tupinamba": ptg_tupinamba}
aud = audit(protos, cascades, reflexes)
print(f"regularity: Guarani={aud.regular_rate('Guarani'):.3f}, Tupinamba={aud.regular_rate('Tupinamba'):.3f}")
print("Guarani residue:", aud.residue_patterns("Guarani"))
print("idle laws:", aud.idle_laws(cascades))
# => check(mother): False [(('tʃ', 's'), '#', 'ɨ')]
# => regularity: Guarani=0.667, Tupinamba=1.000
# => Guarani residue: [(('tʃ', 's'), 2, ['game_meat', 'mother'])]
# => idle laws: {'Guarani': ['j-fortition'], 'Tupinamba': []}
```

Three diagnostic facts pop right out: Tupinambá is `1.000` regular, Paraguayan
Guaraní is `4/6 = 0.667` with a single recurrent residue `('tʃ', 's') × 2`
(`game_meat`, `mother`), and `j-fortition` is flagged as idle on this table.

---

## 7.3 Inducing Missing Laws from Residue with Held-Out Discipline (`induce_laws`)

When an audit reveals recurrent residue, `induce_laws()` (in
`alteruphono.induction`) proposes candidate missing laws under strict **train /
held-out discipline** so small wordlists are not overfit:

1. It partitions the cognate sets deterministically (`seed=...`) into a
   **training** set and a **held-out** test set (default 30% held out).
2. Candidate laws `x > y / L _ R` (default `kinds=("substitution", "deletion")`,
   `environments=("classes",)`, `min_support=2`, optionally adding
   `"insertion"`, `"merged"`, `"multi-segment"`, and `"bundles"`) are proposed
   and ranked **strictly on training residue**.
3. Each retained top candidate (default `top=3` per correspondence) is scored
   **once** on the held-out sets; held-out scores never feed back into ranking,
   and indistinguishable conditioning environments are counted in `c.tied`.
4. With **`place=True`**, each candidate is tested at every insertion slot in
   the cascade — essential when a missing law **counterfeeds** or
   **counterbleeds** a later law already in the cascade (Kiparsky 1968, 1971;
   Martinet 1955)!

Watch `induce_laws(..., place=True)` on a 14-word **Proto-Polynesian (PPN) →
Hawaiian** table of authentic POLLEX cognates (Biggs 1978; Marck 2000;
Greenhill & Clark 2011). Notice three careful design details:
- The four given laws are ordered in **true historical Polynesian sequence**:
  Proto-Nuclear-Polynesian `*r > l` and `*ŋ > n` / `*f|s > h` (noting `f|s > h`
  telescopes later shifts; cf. §7.1) precede Hawaiian's youngest shift,
  `t > k`, while **`k > ʔ`** is omitted;
- Genuine PPN `*r > l` is attested by `*rua > lua` ('two') and `*roŋo > lono`
  ('hear, news', Tongan *ongo* `< *r > ∅`; note PPN 'five' was `*lima`, not
  Eastern Polynesian `*rima`); and
- Both **initial `*k`** (`*kai, *kutu, *kili, *keli`) and **medial `*k`**
  (`*ika > iʔa` 'fish', `*waka > waʔa` 'canoe') are included so the data
  genuinely distinguish unconditioned `k > ʔ` from word-initial `k > ʔ / # _`:

```python
from alteruphono.derivation import Cascade
from alteruphono.induction import induce_laws

haw_incomplete = (
    Cascade("PPN -> Hawaiian (missing k > ʔ)")
    .add("r > l", id="r-lateral")
    .add("ŋ > n", id="ng-merge")
    .add("f|s > h", id="fs-debucc")
    .add("t > k", id="t-velar")
)

# 14 POLLEX PPN -> Hawaiian cognates (with both initial and medial *k)
ppn_protos = {
    "eat": "k a i", "louse": "k u t u", "skin": "k i l i", "dig": "k e l i",
    "fish": "i k a", "canoe": "w a k a", "person": "t a ŋ a t a",
    "eye": "m a t a", "house": "f a l e", "wrong": "s a l a",
    "sky": "l a ŋ i", "two": "r u a", "hear": "r o ŋ o", "sacred": "t a p u",
}
ppn_reflexes = {
    "eat": "ʔ a i", "louse": "ʔ u k u", "skin": "ʔ i l i", "dig": "ʔ e l i",
    "fish": "i ʔ a", "canoe": "w a ʔ a", "person": "k a n a k a",
    "eye": "m a k a", "house": "h a l e", "wrong": "h a l a",
    "sky": "l a n i", "two": "l u a", "hear": "l o n o", "sacred": "k a p u",
}

ind = induce_laws(haw_incomplete, ppn_protos, ppn_reflexes, seed=1, place=True)
top = ind.best()[0]
pl = top.placement
later = {k: v for k, v in pl.later.items() if v}
print(f"proposed: {top.law.rule}")
print(f"placement: pos={pl.position}, tied={pl.tied}")
print(f"train at pos: +{pl.train.gained} gained, {pl.train.broken} broken (end broken: {len(top.train.broken)})")
print(f"held-out at pos: +{pl.held_out.gained} gained, {pl.held_out.broken} broken")
print(f"with later law (t-velar): {later}")
# => proposed: k > ʔ
# => placement: pos=3, tied=(0, 1, 2, 3)
# => train at pos: +4 gained, 0 broken (end broken: 3)
# => held-out at pos: +2 gained, 0 broken
# => with later law (t-velar): {'counterfeeding': 3}
```

Look at what `pos=3, tied=(0, 1, 2, 3)` and `later={'counterfeeding': 3}`
establish simultaneously:
1. Appending `k > ʔ` *after* `t > k` (slot 4) breaks **3 previously regular
   training sets** containing `*t` (`end broken: 3`, and adds a second error to
   `*kutu`);
2. Placing `k > ʔ` at **`pos=3`** (immediately before `t-velar`, gaining `+4`
   training and `+2` held-out cognates with `0` broken) identifies the exact
   **counterfeeding drag chain** (`{'counterfeeding': 3}`, counting the 3
   training sets where `t > k` would have fed `k > ʔ` in the reverse order);
3. Reporting **`tied=(0, 1, 2, 3)`** is equally illuminating: internal
   phonological ordering (Kiparsky 1968) proves `k > ʔ` preceded `t > k`, while
   honestly reporting that ordering `k > ʔ` relative to the earlier
   non-interacting laws (`r > l`, `ŋ > n`, `f|s > h`) requires **comparative
   subgrouping** (Hoenigswald 1960; Biggs 1978; Marck 2000)!

> **Quantitative & Formal Note — Calibration, Scope Limits, and Induction Safeguards**  
>
> 1. **Inside `diagnose_rule()`:** The typological prior is a logistic score
>    over `merkmal` phonological distance, feature-count delta (over
>    AlteruPhono's ~125-label articulatory vocabulary), typological
>    directionality (`+1 / 0 / -1`), structural telescoping penalties (oral
>    stops `p > h`, `k > s`, direct voiceless-stop deletions `p > :null:`, or
>    high feature jumps with `merkmal_distance >= 0.45` and
>    `feature_delta >= 4`), and a conditioning bonus (`has_context`), mapped to
>    predictive entropy $H(P) = -P\log_2 P - (1-P)\log_2(1-P)$. Key scope
>    limits:
>    - Simultaneous `;` laws (`ɛː > eː ; eː > iː`) are not accepted (diagnose
>      each sub-rule individually);
>    - Choice/set rules (`{p|t|k} > {b|d|ɡ}`) evaluate only the first concrete
>      alternative, and abstract class/bundle rules (`C[+stop] > ...`) receive a
>      generic prior (`P = 0.731` with context, `0.634` without);
>    - With `model=cm`, empirical scoring applies only to concrete
>      substitutions and deletions (`logit += 0.35 * empirical_eta`, where
>      class contexts like `V`, `C`, `N`, `F` map to canonical exemplars `a`,
>      `t`, `n`, `s` so intervocalic and consonantal asymmetries are
>      preserved). Note that `empirical_eta`
>      is a multinomial change-rate log-odds relative to retention (`x > x`),
>      not a binary Bayes factor.
> 2. **Placement scores & ties in `induce_laws()`:** When `place=True`, read
>    **`top.placement.train`** and **`top.placement.held_out`** (`Counts` at
>    `placement.position`) rather than `top.train` / `top.held_out` (`Score`
>    objects evaluated *after the last law*, as seen in `end broken: 3` above).
>    Note also that `top.tied` is an `int` (tying conditioning environments),
>    whereas `pl.tied` is a `tuple[int, ...]` (tying insertion slots), and
>    `Candidate.rivals` links indices of *other-kind* candidates (e.g.,
>    substitution vs. insertion or merged) that individually solve at least one
>    of the same training sets in full.
> 3. **Deterministic, untagged evaluation & single-segment context:** Both
>    `audit()` and `induce_laws()` evaluate laws at `prob=1.0` with empty
>    morphological tags (`only=...` laws appear in `idle_laws()`). Environments
>    in `induce_laws()` are one segment wide (`L _ R`, classes or feature
>    bundles); non-local `...` rules are outside single-step induction.

---

## 7.4 Where AlteruPhono Ends and `historia` Begins

Across these seven chapters, we started from hypothesized **proto-forms and
single-lineage sound-law cascades**. Here is how the three layers of the
comparative-method stack fit together in linguistic terms:

```text
  merkmal        Phonological features, natural classes, and segment dissimilarities
     │
     ▼
  alteruphono    Executable sound-change calculus (this handbook):
                 • forward derivation, prosody, non-local ..., ; push chains
                 • backward & trace-licensed latent search (allow_latents)
                 • probabilistic/optional/sporadic cascades & entropy
                 • rule diagnostics, relative chronology, audits, law induction
     │
     ▼
  historia       Multi-language Computational Comparative Method:
                 • multi-daughter cognate alignment & abstract correspondence
                   sets (*P1, *P2, ... with contrastive split witnesses)
                 • phylogenetic reconstruction across caller-supplied trees
                   and Bayesian tree ensembles (ancestral posteriors & Bayes factors)
                 • automated vanished-phoneme (laryngeal) & analogy discovery
                   tested by compression gain against permutation baselines
                 • chronological loanword stratification & structured scholarly
                   provenance reports
```

Whenever your question is *"Given these sound laws, what reflexes follow, what
chronology is forced, what ancestors remain possible, and how uncertain are
they?"* — stay in **AlteruPhono**. Whenever your question is *"Given raw
cognate wordlists across multiple daughters and a phylogeny (or tree
posterior), what are the proto-phonemes, which residues are loans or analogies,
and does a vanished laryngeal justify its complexity across the lexicon?"* —
step up to **`historia`**.

---

> **What the Engine Cannot Decide**  
>
> 1. **Diagnostic probability is not historical proof:** A low `diagnose_rule`
>    score warns you to check for intermediate stages or a transcription error
>    — it never forbids a genuinely telescoped or rare change backed by secure
>    comparative correspondences (Hixkaryana `*p > h` and Western Romance
>    `k > s` before front vowels really happened).
> 2. **Recurrent residue can still be a loan stratum or analogy:** `audit()`
>    and `induce_laws()` treat every recurrent `(derived, attested)` mismatch
>    as a candidate missing sound law. Twenty Spanish borrowings in Paraguayan
>    Guaraní or Quechua sharing a systematic adaptation will happily induce a
>    bogus "sound law" unless separated by lexical, cultural, and chronological
>    analysis (see `historia`).
> 3. **Small-wordlist induction is noisy:** Splitting 14 cognates into training
>    and held-out items illustrates the methodology cleanly, but real
>    comparative grammars require substantial, vetted cognate corpora and
>    philological scrutiny before adopting any induced rule.

*(Runtime note: `diagnose_rule` runs in C99, Python, the native CLI
`alteruphono diagnose <rule> [--model <pack>]`, and WASM
`alteruphono_diagnose_rule` [prior-only subset, no model pack]. Note also that
Python `check()`/`audit()` and C99 `ap_induce` use alignment `GAP = 0.55`,
whereas the native CLI `alteruphono check` and WASM `alteruphono_check`
currently use `gap = 1.0`, which can change substitution-vs.-gap alignments;
and Python `induce_laws(seed=...)` uses Python's RNG while C99 `ap_induce` uses
SplitMix64 unless explicit held-out IDs are passed.)*

---

## Further Reading

- Bach, E., & Harms, R. T. (1972). How do languages get crazy rules? In R. P.
  Stockwell & R. K. S. Macaulay (Eds.), *Linguistic Change and Generative
  Theory* (pp. 1–21). Indiana University Press.
- Biggs, B. (1978). The history of Polynesian phonology. In S. A. Wurm &
  L. Carrington (Eds.), *Second International Conference on Austronesian
  Linguistics: Proceedings* (Pacific Linguistics, C-61, pp. 691–716).
  Australian National University.
- Blevins, J. (2004). *Evolutionary Phonology: The Emergence of Sound
  Patterns*. Cambridge University Press.
- Campbell, L., & Langacker, R. W. (1978). Proto-Aztecan vowels: Parts I–III.
  *International Journal of American Linguistics*, 44(2): 85–102; 44(3):
  197–210; 44(4): 262–279.
- Derbyshire, D. C. (1985). *Hixkaryana and Linguistic Typology*. SIL /
  University of Texas at Arlington.
- Estigarribia, B. (2020). *A Grammar of Paraguayan Guarani*. UCL Press.
- Garrett, A., & Johnson, K. (2013). Phonetic bias in sound change. In A. C. L.
  Yu (Ed.), *Origins of Sound Change: Approaches to Phonologization*
  (pp. 51–97). Oxford University Press.
- Greenhill, S. J., & Clark, R. (2011). POLLEX-Online: The Polynesian Lexicon
  Project Online. *Oceanic Linguistics*, 50(2), 551–559.
- Hoenigswald, H. M. (1960). *Language Change and Linguistic Reconstruction*.
  University of Chicago Press.
- Hyman, L. M. (1975). *Phonology: Theory and Analysis*. Holt, Rinehart and
  Winston. (pp. 173–175, rule telescoping.)
- Kiparsky, P. (1968). Linguistic universals and linguistic change. In E. Bach
  & R. T. Harms (Eds.), *Universals in Linguistic Theory* (pp. 170–202).
  Holt, Rinehart and Winston.
- Kiparsky, P. (1971). Historical linguistics. In W. O. Dingwall (Ed.),
  *A Survey of Linguistic Science* (pp. 576–649). University of Maryland.
- Lemle, M. (1971). Internal classification of the Tupi-Guarani linguistic
  family. In D. Bendor-Samuel (Ed.), *Tupi Studies I* (pp. 107–129). SIL.
- Marck, J. (2000). *Topics in Polynesian Language and Culture History*
  (Pacific Linguistics, 504). Australian National University.
- Martinet, A. (1955). *Économie des changements phonétiques*. Francke.
- Meira, S., & Franchetto, B. (2005). The Southern Cariban languages and the
  Cariban family. *International Journal of American Linguistics*, 71(2),
  127–192.
- Mello, A. A. S. (2000). *Estudo histórico da família lingüística Tupí-Guaraní:
  aspectos fonológicos e lexicais*. PhD dissertation, UFSC.
- Ohala, J. J. (1993). The phonetics of sound change. In C. Jones (Ed.),
  *Historical Linguistics: Problems and Perspectives* (pp. 237–278). Longman.
- Rodrigues, A. D. (1984/1985). Relações internas na família lingüística
  Tupí-Guaraní. *Revista de Antropologia*, 27/28, 33–53.
- Schleicher, C. O. (1998). *Comparative and Internal Reconstruction of the
  Tupi-Guarani Language Family*. PhD dissertation, University of
  Wisconsin–Madison.
- Wang, W. S.-Y. (1968). Vowel features, paired variables, and the English
  vowel shift. *Language*, 44(4), 695–708. (Introduces the term "telescoping"
  in generative phonology.)
