# Historical Phonology with AlteruPhono

*A handbook for linguists using formal, probabilistic sound-change modeling*

---

## Preface: Why Formalize Sound Change?

Historical linguistics has always been a formal discipline — long before computers
entered the picture. When the Neogrammarians argued that mechanical sound laws
operate without exception within a given dialect and time period, when Saussure
(1879) deduced vanished Proto-Indo-European *coefficients sonantiques* from
comparative Indo-European ablaut and root-structure alternations (across Greek,
Sanskrit, Latin, Germanic, Balto-Slavic, and other branches — later
reinterpreted as consonantal laryngeals by Möller, Cuny, and Kuryłowicz 1927),
or when Rodrigues, Lemle, Parker, and Torero worked out the consonantal
histories of Tupí-Guaraní and Quechuan, they were building **deductive
phonological models**: given a hypothesized earlier state and an ordered
sequence of sound changes, certain daughter forms *must* follow, and anything
that fails to follow becomes an explicit analytical problem (a missing law, a
misordered chronology, morphological analogy, dialect borrowing, or an error in
cognacy).

What a formal engine like **AlteruPhono** adds is not an oracle that replaces
philology or linguistic judgment. It adds **exactness, exhaustiveness, and
reproducibility**:

- **Testing hypotheses at scale:** Writing a sound-law cascade as an executable
  object forces every conditioning environment, syllable boundary, and ordering
  assumption into the open, where a cognate table can falsify it immediately.
- **Making ambiguity measurable:** Backward reconstruction under a merger does
  not yield one "right" proto-form — it yields a constrained space of possible
  ancestors. AlteruPhono enumerates forward-verified antecedents and computes
  normalized posterior probabilities (under an explicit uniform prior over the
  enumerated antecedent set) and Shannon entropy over that space.
- **Separating phonology from speculation:** Every example in this handbook is
  evaluated deterministically against a transparent phonological feature theory,
  with explicit statements of what the formalism can establish and what *must*
  be adjudicated by comparative, morphological, or historical evidence.

---

## Where AlteruPhono Sits in the Comparative-Method Stack

AlteruPhono 2.0 is deliberately focused on **one layer** of historical
linguistics: the calculus of phonological sound change along a line of descent.
Two companion C99 libraries handle the layers immediately below and above it:

| Layer | Library | Linguistic Scope |
|---|---|---|
| **Phonological features** | [`merkmal`](https://github.com/tresoldi/merkmal) | IPA segment parsing, articulatory/distinctive feature systems, feature geometry, and segment dissimilarities. |
| **Sound-change calculus** | **`alteruphono` (this handbook)** | Extended SPE-style, prosodic, and non-local sound laws, ordered cascades, forward derivation, verified & trace-licensed backward search, probabilistic & optional changes, naturalness/telescoping diagnostics, relative chronology, regularity audits, and residue law induction. |
| **Comparative reconstruction** | `historia` *(sibling C99 library)* | Multi-daughter sequence alignment, abstract correspondence algebra, phylogenetic tree & MCMC reconstruction, algorithmic discovery of vanished-phoneme and analogy hypotheses, and loan-stratum chronology. |

If you want to inspect feature definitions or compare feature theories, consult
`merkmal`. If you want to align multi-language wordlists and reconstruct a
proto-language across a phylogeny (with vetted cognacy and philological
control), `historia` builds directly on what you learn here.

---

## Chapters

1. **[The Neogrammarian Hypothesis, Sound Laws, and Natural Classes](01-regularity-and-rules.md)**  
   Regularity, conditioning environments, natural classes, feature bundles, and
   indexed parallel mappings — illustrated with Proto-Tupí-Guaraní, Quechuan
   uvular lowering, Western Romance lenition, and Grimm's Law.
2. **[Syllable Structure, Stress, Tone, and Action at a Distance](02-prosody-and-nonlocal.md)**  
   Syllable roles (`_.onset`, `_.coda`), openness and stress predicates
   (`_.open.stressed`), language-specific onset limits (`max_onset`), non-local
   `...` conditioning, and tonogenesis — illustrated with Cusco Quechua,
   Tupí-Guaraní nasal harmony, Bantu Dahl's Law, Italian, and Sino-Tibetan.
3. **[Rule Ordering, Chain Shifts, and Relative Chronology](03-ordering-chains-and-chronology.md)**  
   Feeding, bleeding, counterfeeding, counterbleeding, pull chains vs.
   simultaneous push chains (`;`, a formal macro-approximation for coordinated
   contrast-preserving shifts), and proving relative chronology from cognate
   data — illustrated with Polynesian, Classical Nahuatl, Tupí-Guaraní, and
   Romance.
4. **[Mergers, Splits, Backward Search, and Reconstruction Entropy](04-mergers-splits-and-uncertainty.md)**  
   Hoenigswald's typology, Garde's Principle, why backward search yields sets of
   ancestors, exact posterior probabilities (under a uniform prior over
   forward-verified antecedents) and Shannon entropy (`antecedents_prob`), and
   propagating reconstructive uncertainty (`derive_dist`) — illustrated with
   Quechuan sibilants (Cusco vs. Huanca), Hawaiian mergers, Sanskrit Grassmann's
   Law, Kikuyu Dahl's Law, Sinitic/MSEA register splits, and Proto-Tupí-Guaraní.
5. **[Optional Change, Sporadic Processes, and Lexical Strata](05-optional-sporadic-and-strata.md)**  
   Lexical diffusion, sporadic sound changes, and competing dialectal or
   literary strata modeled with exact discrete distributions (`derive_prob`) —
   illustrated with Sinitic *wén/bái* doublets, Cusco Quechua coda variation,
   Ibero-Romance sporadic metathesis, and Cariban `*p > h` cross-branch priors.
6. **[Morphological Conditioning, Boundary Blocking, and Vanished Phonemes](06-morphology-and-vanished-segments.md)**  
   Word vs. utterance boundaries (`#` vs. `##`), morpheme boundaries (`+`),
   opaque blocking (`block_morpheme`), paradigm tags (`only`/`unless`), and
   trace-licensed latent backward recovery (`allow_latents`) — illustrated with
   non-rhotic English sandhi, Cusco Quechua suffixation, Hausa Klingenheben's
   Law, correlated Sinitic *wén/bái* strata, Latin rhotacism, PIE laryngeals,
   and Proto-Vietic coda tonogenesis.
7. **[Phonetic Naturalness, Telescoping, Auditing Exceptions, and Inducing Laws](07-naturalness-telescoping-and-audit.md)**  
   Evaluating proposed rules (`diagnose_rule`), detecting multi-step
   telescoping, Bayesian updates with empirical `cms` models, auditing cognate
   tables (`check`, `audit`), inducing missing laws with held-out validation
   (`induce_laws`), and bridging into `historia`.

For exhaustive function signatures, C99 declarations, CLI options, and WASM
entrypoints, see the technical [API Reference](../api_reference.md).

---

## Conventions Used in This Handbook

- **Transcription and segmentation:** Forms are written in tie-less IPA with
  spaces separating segments (e.g., `q u ʎ q i`, `p ɨ ts ɨ k`, `kʷ a t t u o r`).
  Affricates (`ts`, `tʃ`, `tɬ`), length (`aː`), stress marks (`ˈɛ`, placed on
  the **vowel**, not the onset), and tone marks (IPA diacritics `á`, Chao tone
  letters `a˥˩`, or Chao superscript digits `a³¹`) belong to a single
  space-delimited segment. Note that `y` is the close front rounded vowel; the
  palatal glide is `j`. Feature-modifier outputs normalize ASCII `g` to IPA `ɡ`
  (`U+0261`).
- **Boundaries (note SPE inversion):** `#` marks any word boundary; `##` marks
  utterance edges (pause) only — the **inverse** of classic SPE (`##` = word,
  `#` = stem/clitic). `Cascade` automatically wraps outer `#` boundaries around
  input forms while preserving interior `#` boundaries (standalone
  `parse_sequence`/`forward`/`backward` do not auto-wrap `#`). `+` marks a
  morpheme boundary and is transparent to laws that neither write `+` nor set
  `block_morpheme=True`.
- **Linguistics first, code second:** Every phenomenon is introduced in plain
  historical-linguistic notation and cognate tables before any code appears.
  The Python snippets use AlteruPhono 2.0's declarative high-level objects
  (`Cascade`, `Law`, `audit` from `alteruphono.derivation`; `diagnose_rule`
  from `alteruphono`; `infer_chronology` from `alteruphono.chronology`;
  `induce_laws` from `alteruphono.induction`). Single-rule and cascade
  operations (`forward`, `backward`, `derive`, `derive_prob`, `derive_dist`,
  `antecedents`/`allow_latents`/`antecedents_prob`, `check`, `audit`,
  `infer_chronology`, `diagnose_rule`, `@max_onset`, `[block-morpheme]`,
  `[optional]`/`[sporadic]`/`[prob=...]`, and `[only=...]`/`[unless=...]`)
  are exposed in the C99 WebAssembly adapter (`web/alteruphono_wasm.c`) and
  browser workbench (`web/index.html`); `induce_laws` and runtime empirical
  `ChangeModel` packs run in C99 and Python. Every `# => ...` output
  annotation in Python blocks is verified automatically by
  `tests/test_handbook_examples.py`.
- **Two recurring callout boxes:**
  - **Quantitative & Formal Note** — unpacks the probability, entropy, or
    formal semantics behind a linguistic claim for readers who want the exact
    mathematics.
  - **What the Engine Cannot Decide** — flags where formal phonological
    execution ends and philology, comparative judgment, or external historical
    evidence must take over.
