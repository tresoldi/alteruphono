# `alteruphono`: A Library for Reversible, Probabilistic, and Empirical Sound-Change Modelling

**Tiago Tresoldi**

Department of Linguistics and Philology, Uppsala University, 751 26 Uppsala, Sweden; tiago.tresoldi@lingfil.uu.se

---

## Abstract

Regular sound change is the primary inferential engine of the comparative method, yet in most historical-linguistic workflows sound laws remain informal prose statements or forward-only rewrite scripts whose feature inventory, prosodic assumptions, chronological commitments, and reconstruction ambiguities are never formally audited. This work presents `alteruphono` (version 2.0.0), an open-source software library for formalizing, executing, inverting, auditing, and probabilistically propagating phonological sound-change cascades. Built as a portable C99 library over the `merkmal` phonological feature engine, `alteruphono` exposes a single C99 core through C, Python, native command-line, zero-install WebAssembly, and core R interfaces. Its rule grammar covers feature-bundle manipulation, natural classes, simultaneous shifts, non-local dependencies, language-parameterized syllable and stress contexts, morphological conditioning, and opaque morpheme boundaries. Crucially, every backward, latent-backward, and probabilistic-backward search guarantees forward-verified soundness while quantifying merger and deletion ambiguity as exact Shannon entropy in bits, including counterfactual trace-licensed recovery of vanished segments (such as Proto-Indo-European laryngeals or tonogenetic codas) and fused morpheme boundaries. The library further provides exhaustive and local-search relative chronology inference, held-out-validated law induction from derivation residue, and rule naturalness and telescoping diagnostics optionally updated with empirical cross-linguistic change-rate models. Cross-family case studies across Oceanic, Niger-Congo, East/Southeast Asian, Andean, and Indo-European illustrate the library and its sub-microsecond C99 forward-application latency.

**Keywords:** historical linguistics; sound change; comparative method; phonological reconstruction; relative chronology; probabilistic modelling; computational phonology; WebAssembly

---

## 1. Introduction

The comparative method rests on the systematic correspondence of speech sounds across related languages, interpreted as the cumulative outcome of ordered, phonologically conditioned sound changes (Campbell, 2013; Crowley & Bowern, 2010; Hock, 1991; Ringe & Eska, 2013). In traditional historical linguistics, sound laws are stated in prose or quasi-formal *SPE* notation ($A > B \,/\, L \_ R$; Chomsky & Halle, 1968), tested mentally or by hand against small sets of cognates, and ordered into a relative chronology through pairwise feeding, bleeding, counterfeeding, and counterbleeding arguments (Kiparsky, 1968, 1971). When the number of laws grows into the dozens—as in Romance historical phonology (Penny, 2002)—or when reconstructions must be checked systematically against large lexical databases, manual execution becomes error-prone: subtle interactions between syllable structure, feature bundles, morphological boundaries, and rule ordering routinely go unnoticed, and the degree of ambiguity introduced by mergers or deletions is rarely quantified.

Computational sound-change appliers have a long history in historical linguistics, beginning with Phono (Hartman, 1981, 2003), which pioneered feature-based historical derivation, and continuing through string-rewrite tools used in teaching and constructed-language modelling, finite-state phonological compilers such as Foma (Hulden, 2009; Kaplan & Kay, 1994), and sequence-comparison platforms such as LingPy (List, 2014; List & Forkel, 2026). More recently, statistical and neural approaches have inferred sound correspondence patterns (List, 2019) or learned proto-form mappings directly from multilingual wordlists (Meloni et al., 2021). Each family of tools addresses an important slice of the workflow, yet none combines five capabilities required by a transparent, reproducible formalization of the comparative method:

1. **A single explicit feature-backed engine across research environments**, compiling one C99 core into Python, native CLI, offline browser (WebAssembly), and core R interfaces over a versioned, fingerprinted phonological feature layer (`merkmal`; Tresoldi, 2026a).
2. **Forward-verified backward inversion that handles real diachronic complexity**, including non-local dissimilation, prosodic conditioning, and counterfactual *trace-licensed* recovery of vanished segments and morpheme boundaries without unbounded search.
3. **First-class uncertainty quantification**, propagating optional changes, sporadic changes, and uncertain proto-forms as exact probability distributions whose ambiguity is reported in bits of Shannon entropy (Shannon, 1948).
4. **Data-driven auditing, relative chronology, and law induction**, separating chronological precedences that are mathematically forced by a cognate table from those that remain undetermined, and validating candidate laws against held-out cognates.
5. **Directional diachronic diagnostics separated from symmetric segment similarity**, distinguishing plausible single-step changes from telescoped multi-step shortcuts and optionally updating heuristic priors with empirical cross-linguistic change-rate models.

This article presents `alteruphono` 2.0.0, a library designed as the diachronic companion to `merkmal` (Tresoldi, 2026a). Whereas `merkmal` models static, symmetric segment dissimilarity and feature representation (drawing on articulatory descriptions and feature-geometric traditions such as Clements & Hume, 1995), `alteruphono` models contextual, directional, ordered phonological change. The library does not attempt to replace philological judgment or automate the comparative method end to end; rather, it turns sound-change hypotheses into executable, inspectable, and falsifiable formal objects whose consequences and uncertainties can be reported alongside linguistic arguments.

Section 2 outlines the design principles behind the library; Section 3 describes its architecture, rule grammar, forward/backward/probabilistic semantics, chronology and induction modules, and naturalness diagnostics; Section 4 evaluates the library across five typologically distinct language families alongside empirical model updates and throughput microbenchmarks; Section 5 summarizes conclusions and future integration with phylogenetic reconstruction pipelines; and Appendix A specifies the formal rule grammar, built-in sound classes, trace-licensing algorithm, and diagnostic equations.

---

## 2. Design Principles

The design of `alteruphono` follows five methodological principles drawn from historical phonology and formal language modelling.

### 2.1 Sound Laws as Formal Objects, Not Scripts

In computational workflows, sound changes are frequently implemented as ad hoc regular-expression pipelines. Such scripts conflate phonological hypotheses with string manipulation, obscure which segments belong to a natural class, and provide no structured way to audit individual laws or permute their order. In `alteruphono`, every sound law is a declarative object (`Law`) carrying both a formal rule expression and scholarly provenance (`id`, `source`, `locus`, `note`), organized into an ordered `Cascade`. Classical drag chains (such as Proto-Polynesian `*k > ʔ` preceding `*t > k`; Martinet, 1955; Labov, 1994) are naturally modelled as ordered counterfeeding laws; genuinely simultaneous swaps, flip-flops (`A > B ; B > A`), and co-occurring shifts are expressed explicitly with semicolon notation (`;`) rather than through temporary dummy symbols.

Equally important is the separation of concerns between static feature geometry and diachronic change. As discussed in Tresoldi (2026a), feature dissimilarity is static, context-free, and symmetric, whereas sound change is contextual, directional, and often driven by articulatory weakening or perceptual reinterpretation (Blevins, 2004; Ohala, 1993). Debuccalization (`/s/ > /h/`) is cross-linguistically common despite a substantial feature distance, whereas its reversal (`/h/ > /s/`) is rare. `alteruphono` therefore delegates transcription parsing, Unicode normalization, feature lookup, and alignment substitution costs to `merkmal` (built on CLTS 2.3.1; Anderson et al., 2018; List et al., 2026), while encoding directionality, context, ordering, and empirical transition rates in its own diachronic layer.

### 2.2 Reversibility, Soundness, and Garde's Asymmetry

A central insight of classical historical linguistics is the asymmetry between mergers and splits (Garde, 1961; Hoenigswald, 1960; Labov, 1994): a regular merger maps distinct proto-segments to a single daughter reflex deterministically in the forward direction, but destroys the information needed to recover the proto-segment uniquely from a single daughter alone. Backward application of a sound-change cascade is therefore inherently one-to-many.

`alteruphono` enforces two formal invariants on all backward operations (`antecedents`, `antecedents(..., allow_latents=True)`, and `antecedents_prob`):

- **Forward-verified soundness:** Every proposed antecedent $x$ returned for an attested reflex $y$ under cascade $\mathcal{C}$ is guaranteed to derive $y$ (with strictly positive probability $P(y \mid x, \mathcal{C}) > 0$ in probabilistic cascades) when passed forward through $\mathcal{C}$. Spurious backward proposals that fail forward re-application—for example because an intermediate context would have triggered an intervening law—are discarded automatically.
- **Explicit completeness reporting:** Every backward query returns a Boolean `complete` flag indicating whether the search space was exhausted within the caller's candidate `limit` or truncated. When `complete` is false, returned candidates remain 100% sound but are explicitly marked as non-exhaustive, and any reported posterior entropy is a lower bound on the untruncated ambiguity.

Context-free deletions (such as Proto-Indo-European laryngeal loss `*h₂ > ∅` or coda loss `*ʔ > ∅`) pose a classic formal hazard for backward search: without constraints, a deleted segment could be re-inserted arbitrarily many times at every position in a word. `alteruphono` resolves this via **counterfactual trace licensing** (Section 3.4; Appendix A.2): during latent backward search, a vanished segment or morpheme boundary is kept in a reconstruction only when an earlier law in the cascade behaves differently in its presence than in its absence. Conversely, a vanished segment that left *no* phonological trace in any earlier law (such as PIE `*h₁` in `*h₁es- > es-` 'be', where `*h₁` neither colours `*e` nor triggers compensatory lengthening) cannot be recovered by phonological inversion alone—a concrete computational manifestation of Garde's asymmetry.

### 2.3 Prosody, Non-Local Dependencies, and Morphological Opacity

Real sound changes do not operate solely on adjacent segments. Syllable-position weakening depends on language-specific phonotactics: in Cusco Quechua, where syllables conform to a `(C)V(C)` template with no complex medial onsets (Adelaar & Muysken, 2004; Mannheim, 1991), medial stops before liquids or glides (e.g., *chakra* 'field', *pukyu* 'spring') sit in coda position and lenite, whereas a default maximal-onset syllabifier assigns `/kr/` and `/kj/` to the following onset and fails to trigger lenition. Similarly, Tuscan open-syllable diphthongization—the historical source of the Italian *dittongo mobile* alternation—diphthongizes stressed low-mid vowels only in open syllables (Maiden, 1995), while dissimilations such as Kikuyu Dahl's Law (Davy & Nurse, 1982) or Sanskrit Grassmann's Law operate across intervening vowels or arbitrary spans of segments.

Finally, sound laws interact with morphology. Some processes apply selectively to lexical strata or word classes (conditioned via `only` and `unless` tags), while others are transparent to morpheme boundaries (`+`) by default unless explicitly marked `block_morpheme=True`. In Old Latin, intervocalic rhotacism (`*s > r / V _ V`) crossed older prefix boundaries (e.g., `*dis-emō > dirimō`), yet failed to apply in forms such as *dēsinō* 'cease', which Sihler (1995) and Weiss (2020) attribute to post-rhotacism compounding or analogical recomposition from simplex *sinō*. Within a purely formal phonological cascade, `block_morpheme=True` followed by boundary fusion (`+ > :null:`) provides an explicit operationalization of such morphological opacity.

### 2.4 Uncertainty, Stratification, and Empirical Naturalness

Strict Neogrammarian regularity is an indispensable baseline, but real historical corpora exhibit variation: lexical diffusion (Wang, 1969), literary versus colloquial strata such as Sinitic *wén/bái* doublets (Norman, 1988), sporadic metathesis and dissimilation, and genuinely uncertain proto-forms where competing reconstructions cannot yet be resolved (Fox, 1995). Rather than forcing analysts to collapse variable outcomes into a single deterministic guess, `alteruphono` models optional (`optional=True`), sporadic (`sporadic=True`), and probability-weighted (`prob=p`) laws as discrete branching processes returning normalized probability distributions (`FormDistribution`) together with their exact Shannon entropy:

$$H(X) = -\sum_{x} P(x) \log_2 P(x) \quad \text{(bits)}.$$

Zero bits indicates a uniquely determined form; 1.0 bit indicates two equiprobable alternatives (such as a binary merger or an unconditioned trace-licensed restoration); higher entropy quantifies multi-way ambiguity directly in information-theoretic units. Crucially, `alteruphono` also distinguishes *stochastic independence* (independent optional rules) from *correlated lexical strata* (which should be modelled via deterministic `only`/`unless` tags so that multiple laws belonging to one stratum co-occur rather than mixing freely).

### 2.5 What a Formal Engine Cannot Decide

Following the methodological stance of Tresoldi (2026a), `alteruphono` draws an explicit boundary between formal computation and historical inference. A sound-change engine can establish whether a cascade derives an attested reflex, enumerate every antecedent consistent with a set of laws, compute exact posterior entropy under a declared prior, establish which relative-chronological precedences are forced by or inconsistent with a cognate table, and flag telescoped or typologically unusual rules. It *cannot* by itself decide whether an irregular reflex reflects borrowing, analogy, or a missing sound law; choose between two equally derivable proto-forms without external comparative or philological evidence; or determine which of two phonologically equivalent morpheme-boundary placements corresponds to a language's actual affixation. Making this boundary visible prevents formal tools from disguising analytical assumptions as discoveries.

---

## 3. The `alteruphono` Library

### 3.1 Overview

Table 1 summarizes the operations supported by `alteruphono` 2.0.0 across its Python, C99, and WebAssembly interfaces (the R package scope is detailed in Section 3.2). A brief Python session illustrates how a cascade is defined, applied forward, inverted probabilistically, and diagnosed for rule naturalness:

```python
>>> from alteruphono import diagnose_rule
>>> from alteruphono.derivation import Cascade, Law
>>> cas = Cascade("ppn-hawaiian", [
...     Law("h > :null:", id="h-loss"),
...     Law("ʔ > :null:", id="glot-loss"),
...     Law("k > ʔ", id="k-glottal"),
...     Law("t > k", id="t-velar"),
...     Law("f|s > h", id="fs-debucc"),
...     Law("r > l", id="r-lateral"),
... ])
>>> " ".join(cas.derive("k u t u").output)
'ʔ u k u'
>>> post = cas.antecedents_prob("h a l a", limit=64)
>>> len(post), round(post.entropy, 3)
(4, 2.0)
>>> d = diagnose_rule("k > s / _ i")
>>> d["likely_telescoped"], d["suggested_intermediate"], round(d["naturalness_prob"], 3)
(True, 'k > tʃ > s', 0.21)
```

**Table 1.** Tasks supported by `alteruphono` 2.0.0, with corresponding Python (`alteruphono`, `alteruphono.derivation`, `alteruphono.chronology`, `alteruphono.induction`, `alteruphono.model`), C99 (`include/alteruphono.h`), and WebAssembly (`web/alteruphono_wasm.c`) entry points and the subsections that describe them.

| Task | Python API | C99 API | WebAssembly API | Section |
|---|---|---|---|---|
| Parse & validate a single rule | `parse_rule` | `ap_rule_parse` | `alteruphono_validate` | 3.3 |
| Inspect features & dissimilarity | `sound`, `segment_distance` | `ap_seg_labels`, `ap_segment_distance` | `alteruphono_features`, `alteruphono_distance` | 3.3 |
| Apply / invert a single rule | `forward`, `backward` | `ap_forward`, `ap_backward` | `alteruphono_forward`, `alteruphono_backward` | 3.4 |
| Derive a form through a cascade | `Cascade.derive` | `ap_cascade_derive`, `_tagged` | `alteruphono_derive`, `_tagged` | 3.4 |
| Reconstruct verified antecedents | `Cascade.antecedents` | `ap_cascade_antecedents`, `_tagged`, `_latent` | `alteruphono_antecedents`, `_latent` | 3.4 |
| Propagate probabilistic cascades | `Cascade.derive_prob`, `derive_dist` | `ap_cascade_derive_prob`, `_dist` | `alteruphono_derive_prob`, `_dist` | 3.5 |
| Posterior-scored antecedents | `Cascade.antecedents_prob` | `ap_cascade_antecedents_prob` | `alteruphono_antecedents_prob` | 3.5 |
| Check & audit cognate tables | `check`, `audit` | `ap_cascade_check`, `_tagged`, `ap_cascade_audit` | `alteruphono_check`, `_tagged`, `alteruphono_audit` | 3.6 |
| Infer relative chronology | `infer_chronology` | `ap_chronology_infer` | `alteruphono_infer_chronology` | 3.6 |
| Induce laws from residue | `induce_laws` | `ap_induce` | — *(C99 / Python)* | 3.6 |
| Diagnose naturalness & telescoping | `diagnose_rule`, `ChangeModel` | `ap_diagnose_rule`, `ap_model_load` | `alteruphono_diagnose_rule` *(prior)* | 3.7 |
| Build & feature provenance | `version_info` | `ap_build_info_get` | `alteruphono_build_info` | 3.2 |

### 3.2 Availability, Architecture, and Licences

`alteruphono` 2.0.0 is implemented as a standalone C99 library (`libalteruphono`) built against `merkmal` 1.0.0 (`cc-by` data profile), with zero external runtime dependencies beyond the standard C math library (`-lm`). All bindings call strictly through the single public header `include/alteruphono.h`:

- **Python** (`alteruphono`, CPython 3.12+ via the Stable ABI `abi3` C extension), exposing the full 2.0 feature set through declarative objects (`Cascade`, `Law`, `FormDistribution`), dataset-level functions (`check`, `audit`, `infer_chronology`, `induce_laws`), and diagnostic/model interfaces (`diagnose_rule`, `ChangeModel`).
- **WebAssembly** (`web/`), compiling the C99 adapter (`web/alteruphono_wasm.c`, 21 exported entry points) with Emscripten (`-sFILESYSTEM=0`) into an offline browser workbench (`web/index.html`) featuring an IPA and rule-notation keyboard, preloaded cross-family cascades, probabilistic entropy readouts, cascade auditing, relative chronology tables, and prior-only rule diagnostics.
- **Native C99 command-line interface** (`tools/alteruphono_cli.c`), providing validation, forward/backward application, cascade derivation, latent backward search, checking, rule diagnosis (with optional `--model <pack>`), and provenance inspection, alongside a lighter Python CLI (`alteruphono/cli.py`).
- **R** (`r/`), compiling a synchronized copy of the C99 core into 11 R-idiomatic functions (`alteruphono_version`, `alteruphono_build_info`, `validate_rule`, `grapheme_features`, `segment_distance`, `apply_forward`, `apply_backward`, `derive_cascade`, `cascade_antecedents`, `check_cascade`, `replay_window`) covering rule validation, feature/distance lookup, forward/backward application, deterministic and latent cascade derivation, checking, and window replay. Probabilistic cascades, auditing, chronology, induction, and diagnostics currently reside in the C99, Python, and (except induction and empirical packs) WebAssembly layers.

Source code is licensed under the MIT licence; bundled phonological feature tables inherited from `merkmal`'s `cc-by` profile (derived from CLTS 2.3.1; List et al., 2026) carry CC BY 4.0. Empirical change-rate model packs (`.pack`) derived from external diachronic catalogues are loaded at runtime rather than redistributed inside the MIT archive. Every build reports complete provenance via `version_info()` / `ap_build_info_get()`, including library version, ABI version, git commit hash, linked `merkmal` version, data profile, behavior version, and the 64-character SHA-256 semantic fingerprint of the underlying `merkmal` `descriptive` system.

### 3.3 Feature Projection, Rule Grammar, and Prosodic/Non-Local Contexts

Input sequences are space-separated IPA tokens normalized to Unicode NFD, matching `merkmal`'s parser. Word boundaries are written `#` (and pause boundaries `##`), and morpheme boundaries `+`. Each concrete segment is projected onto `merkmal`'s `descriptive` articulatory label set (List et al., 2026), which records flat phonetic descriptions derived from CLTS rather than a language-specific phonological tree. To prevent silent rule misfires when a transcription contains an unrecognized grapheme (which yields a featureless token that no feature bundle can match), `alteruphono` provides an opt-in diagnostic guard (`watch_featureless` / `ap_context_watch_featureless`) that records every featureless token tested against a feature pattern.

Rules follow familiar historical-phonological notation (`focus > replacement / left _ right`; `->` and `→` are accepted as aliases for `>`), extended with five expressivity features:

- **Natural classes and feature bundles:** 19 built-in cover classes defined in `resources/classes.tsv` (Appendix A.1)—including `V` (vowel), `C` (consonant), `N` (nasal consonant), `F` (fricative), `S` (stop), `L` (lateral), `R` (`consonant,-stop`), `H` (glottal), `E` (front vowel), `B` (back vowel), `K` (velar), `P` (bilabial), `Q` (uvular), `A` (affricate), `CV`, `SV`, `SVL`, `VN`, and `VL`—plus arbitrary positive/negative feature intersections (`C[-voiced]`, `V[+nasal]`), negation (`!atom`), and indexed back-references (`@1`, `@2`) with feature modifiers (`@1[+voiced,-voiceless]`, `@1[+rising]`).
- **Disjunctions, parallel sets, quantifiers, and simultaneous laws:** Alternation in focus/context (`f|s > h`), parallel ordered sets (`{b|d|g} > {p|t|k}`), Kleene/optional quantifiers (`C+`, `C*`, `V?`), deletion/insertion via `:null:`, and simultaneous multi-rule application (`;`) in which every sub-rule reads the original input stage rather than another sub-rule's output.
- **Non-local environments (`...`):** Arbitrary intervening segments between focus and trigger, as in Sanskrit Grassmann's Law (`C[+aspirated] > @1[-aspirated] / _ ... C[+aspirated]`), operating in both forward and backward modes.
- **Prosodic predicates with `max_onset`:** Syllable-position and stress predicates (`_.onset`, `_.nucleus`, `_.coda`, `_.open`, `_.closed`, `_.stressed`, `_.unstressed`, and chains such as `_.open.stressed`) evaluated by a sonority-based syllabifier whose maximum medial onset length is parameterized per cascade (`max_onset`, default `3`; set to `1` for languages without complex medial onsets such as Quechuan or Hausa).
- **Morphological tags and opaque boundaries:** Per-law lexical/morphological filters (`only`, `unless`) and `block_morpheme=True`, which turns the normally transparent `+` boundary into an opaque barrier blocking assimilation or lenition across affixes.

### 3.4 Forward Derivation, Backward Inversion, and Trace-Licensed Latents

Forward derivation (`Cascade.derive`) wraps a form in word boundaries `# ... #`, applies each active law in sequence, normalizes intermediate representations, and records every stage together with a Boolean `changed` flag. Single-rule inversion (`ap_backward`) inspects the rule's output pattern, matches candidate sites in the daughter sequence, inverts feature modifiers and back-references, restores explicit positive category constraints (such as register tones in Yin/Yang splits), and enumerates candidate pre-forms within a configurable safety cap (`max_backward_candidates`).

At the cascade level, `antecedents(reflex, limit=...)` (default `limit=1000` in Python; `64` in WASM/CLI/R) undoes laws from last to first, pruning any intermediate proposal that fails to map forward onto the current stage. When a cascade contains context-free single-segment deletions (e.g., `h₁|h₂|h₃ > :null:`, `ʔ|h > :null:`, or `+ > :null:`), enabling `allow_latents=True, max_latents=k` activates **counterfactual trace licensing** (formalized in Appendix A.2):

1. A syntactic pre-filter identifies context-free deleted symbols that are referenced or matchable by at least one earlier active law in the cascade (or `+` when an earlier law is boundary-sensitive).
2. During backward traversal through a deletion law $\ell_d$, eligible symbols may be inserted at interior slots (up to `max_latents` total insertions per candidate) and marked *pending*.
3. At each earlier law $\ell_e$ ($e < d$), a pending insertion at position $p$ is discharged (licensed) if and only if $\ell_e$ either produced it directly or behaves counterfactually differently when the inserted symbol is removed from the pre-form ($\ell_e(\mathrm{prop} \setminus \{q\}) \neq \mathrm{cur} \setminus \{p\}$)—capturing local triggers, non-local or multi-segment triggers (such as compensatory lengthening before `*h₁|h₂|h₃ C`), explicit juncture rules, and opaque `block_morpheme` barriers under one unified test.
4. Any candidate retaining an un-discharged pending insertion at stage 0 is discarded, and every surviving candidate is verified forward through the entire cascade against the target reflex.

### 3.5 Probabilistic Cascades and Uncertainty Quantification

Any law in a cascade may be marked `optional=True` (default application probability $p = 0.5$), `sporadic=True` (default $p = 0.15$), or assigned an explicit probability `prob=p` $\in (0, 1]$ (in the WebAssembly workbench via `[optional]`, `[sporadic]`, and `[prob=0.6]` directives). Three exact probabilistic operators run natively in C99:

- **`derive_prob(form, tags=..., max_states=256)`:** Propagates a single proto-form through the cascade, splitting probability mass $p$ (rule applied) and $1 - p$ (rule skipped) at every active probabilistic law whose focus changes the form, merging identical intermediate states, and returning a `FormDistribution` with each form's probability, log-probability, total retained mass, and Shannon entropy $H$ in bits.
- **`derive_dist(forms_and_priors, tags=..., max_states=256)`:** Propagates a weighted prior distribution over competing proto-forms through a deterministic or probabilistic cascade. Under a deterministic cascade $f$, the output distribution obeys the information-theoretic chain rule $H(f(X)) = H(X) - H(X \mid f(X))$: mergers strictly reduce entropy by the conditional ambiguity they introduce.
- **`antecedents_prob(reflex, tags=..., allow_latents=..., max_latents=..., limit=...)`:** Enumerates forward-verified antecedents $x_1, \dots, x_m$ (including trace-licensed latents when enabled), evaluates the exact forward cascade likelihood $L(x_i) = P(\text{reflex} \mid x_i, \mathcal{C})$ for each candidate, and returns the normalized Bayesian posterior under a neutral uniform prior over verified antecedents:

$$P(x_i \mid \text{reflex}, \mathcal{C}) = \frac{P(\text{reflex} \mid x_i, \mathcal{C})}{\sum_{j=1}^{m} P(\text{reflex} \mid x_j, \mathcal{C})},$$

together with exact posterior Shannon entropy $H(X \mid \text{reflex}, \mathcal{C})$ and the search `complete` flag. The uniform prior serves as a transparent computational baseline rather than a phonotactic proto-language prior (for example, weighting rare PIE `*a` equally with `*h₂e`); when `complete` is false, the reported entropy is a lower bound. Probabilistic laws are evaluated independently across stages; when a lexicon splits into coherent strata sharing multiple correlated changes (such as literary versus colloquial doublets), analysts should assign stratum tags (`only=("literary",)` / `unless=("learned",)`) rather than independent `optional` flags.

### 3.6 Auditing, Relative Chronology, and Law Induction

To test phonological hypotheses systematically against cognate datasets rather than isolated examples, `alteruphono` provides three dataset-level modules:

- **Checking and auditing (`check`, `audit`):** Given a proto-form and attested reflex, `check()` derives the predicted output and aligns it with the attested reflex via Needleman–Wunsch global alignment (Needleman & Wunsch, 1970) using `merkmal`'s segment dissimilarity as substitution cost and a gap penalty of `0.55` in Python, `ap_induce`, and WebAssembly (note that the native C99 CLI `alteruphono check` currently defaults to `gap = 1.0`). Every mismatching column is returned as structured `Residue` (derived segment, attested segment, and flanking context). Across a cognate table, `audit()` reports overall regularity counts, per-set residue counts, and how many forms each law actually modified—immediately flagging *idle laws* (`applied == 0`) that contribute nothing to the dataset.
- **Relative chronology inference (`infer_chronology`):** Given $n$ laws and a proto/attested cognate table, `ap_chronology_infer` searches over permutations of the laws—exhaustively over all $n!$ orders when $n \le 8$ (`max_exhaustive`), and via seeded multi-start local search beyond—to maximize the number of regularly derived cognates. Rather than reporting a single arbitrary optimal permutation, it extracts the **partial order**: a pairwise precedence $A < B$ is marked `established` only when *every* optimal ordering places $A$ before $B$, accompanied by its `margin` (number of regular cognates lost by the best ordering with $B$ before $A$), its supporting and opposing cognate IDs, and automatic classification of each pairwise interaction on the form entering the earlier law's slot as feeding, bleeding, counterfeeding, or counterbleeding (Kiparsky, 1968, 1971). Pairs whose order varies across optimal permutations are explicitly reported as `undetermined`.
- **Law induction from residue (`induce_laws`):** Given a partial cascade and a cognate table, `ap_induce` splits cognates into disjoint **training** and **held-out** sets, collects recurring residue correspondences above `min_support`, and proposes candidate substitutions, deletions, insertions, feature-merged class laws (`X[...] > @1[...]`), and multi-segment laws (fusions, fissions, metatheses). With `place=True`, each candidate is tested at every slot of the existing cascade, reporting both training and held-out gains/regressions and tied chronological positions. Mandatory held-out evaluation prevents over-conditioned rules from masquerading as general laws.

### 3.7 Rule Naturalness, Telescoping, and Empirical Updates

A formal sound-change applier will happily execute phonetically bizarre rules such as `v > p` or telescoped shortcuts such as `p > h` (Bach & Harms, 1972; Kümmel, 2007). To alert linguists when a proposed or induced rule is typologically implausible or likely compresses multiple historical stages, `diagnose_rule(rule, model=None)` combines four orthogonal signals into a heuristic naturalness score on $(0, 1)$:

1. **Feature-geometric distance and delta:** `merkmal`'s symmetric segment dissimilarity $d(a, b) \in [0, 1]$ and the symmetric difference $\Delta$ of articulatory feature labels.
2. **Typological directionality (`direction` $\in \{+1, 0, -1\}$):** Encodes well-established diachronic asymmetries (voicing of obstruents, lenition along the stop $\to$ affricate $\to$ fricative $\to$ approximant cline, debuccalization to glottal, degemination/shortening, palatalization, deaspiration, vowel centralization/nasalization as $+1$; their reversals as $-1$).
3. **Telescoping detection (`likely_telescoped`):** Flags direct jumps across intermediate articulatory stages—oral stop to glottal fricative (suggesting `p > f > h` or `k > x > h`), velar stop to coronal fricative (suggesting `k > tʃ > s`), voiceless stop directly to voiced fricative, voiceless oral stop direct deletion, or pairs combining `merkmal_distance >= 0.45` with `feature_delta >= 4`.
4. **Optional empirical shift (`ChangeModel`):** For concrete single-segment substitutions and deletions, supplying a compiled empirical change-rate pack (`ap_model`) queries its context-conditioned multinomial log-rate predictor $\eta(\text{target} \mid \text{source}, L, R)$ relative to retention ($\eta(\text{source}) = 0$)—mapping class contexts such as `V`, `C`, `N`, `F` to canonical exemplars so intervocalic and consonantal conditioning is preserved—and applies a tempered log-odds shift $+0.35\,\eta$ to the heuristic prior (Appendix A.3).

Both prior-only and empirically shifted calls report the resulting score $P(\text{natural}) \in (0, 1)$ alongside its binary Shannon entropy $H(P) = -P\log_2 P - (1-P)\log_2(1-P) \in [0, 1]$ bits. Note that $P(\text{natural})$ is a transparent heuristic score rather than a statistically calibrated probability evaluated on held-out reliability curves, and $H(P)$ measures **Bernoulli classification ambiguity** (distance from the $0.5$ decision boundary) rather than epistemic uncertainty derived from empirical sample size.

---

## 4. Case Studies and Evaluation

All deterministic cross-family validations and prior-only rule diagnostics in Sections 4.1–4.2 are reproduced directly by `bench/paper_eval.py` and verified by `tests/test_non_ie_showcases.py` on `alteruphono` 2.0.0 (`merkmal` 1.0.0, `cc-by` profile, semantic fingerprint `339fdc03eda2...`). The empirically shifted columns of Table 3 additionally require a locally compiled `cms` change-rate pack (not redistributed inside the MIT archive; Section 3.2), and the workstation timings of Table 4 vary by hardware and CPU load.

### 4.1 Cross-Family Typological Validation

To verify that `alteruphono`'s rule semantics, prosodic parameterization, non-local matching, trace-licensed inversion, and probabilistic calculus generalize across diverse phonological systems, Table 2 summarizes five validation studies spanning five language families. Across every backward, latent-backward, and probabilistic-backward test, **100% of returned candidates pass forward soundness verification**.

**Table 2.** Cross-family validation of `alteruphono` 2.0.0 (`bench/paper_eval.py`). Every backward and latent-backward query achieved 100% forward-verified soundness.

| Language Family | Mechanisms Exercised | Verified Outcome |
|---|---|---|
| **Oceanic** (Proto-Polynesian $\to$ Hawaiian, 7 laws; POLLEX) | Double counterfeeding drag chain (`*h > ∅ < f\|s > h` and `*ʔ > ∅ < k > ʔ < t > k`), exhaustive relative chronology, merger posterior entropy, held-out law induction | `10/10` exact; 4 precedences established across $7!=5{,}040$ orders (420 optimal); *hala* yields the 4 historically valid antecedents ($H = 2.000$ bits, `4/4` sound); induction recovers `t > k` (`2/2` train, `2/2` held-out) strictly after `glot-loss` and `k-glottal` |
| **Niger-Congo** (Kikuyu Dahl's Law, 1 law; IPA) | Trans-vocalic dissimilation (`k > ɣ / _ V C[-voiced]`), intervening voiced-consonant blocking | `5/5` exact (`k e t e > ɣ e t e` 'chair', `k o t ɛ m a > ɣ o t ɛ m a` 'to cut', `k u t a > ɣ u t a` 'fat/oil'; blocked in `k o ɾ o t a` 'to teach' and voiced control `k o ɣ o ɾ a` 'to buy'); backward on `ɣ o t ɛ m a` recovers `*kotɛma` ($H = 1.000$ bits, `2/2` sound) |
| **East/Southeast Asian** (Schematic tonogenesis & optional variation, 6 laws) | Chronological coda tonogenesis (`ʔ` $\to$ rising, `h` $\to$ falling, `ʔ\|h > :null:`) preceding register split (`V[+tone_55] > @1[+tone_21] / C[+voiced] _`) + devoicing, plus stylized `[optional][prob=0.6]` `p > f / _ j u` | Coda and register tonogenesis exact; trace-licensed backward recovers vanished `*ʔ` (`4/4` sound); register backward recovers voiced `*b a⁵⁵`; optional `p > f / _ j u` gives $P(\text{f j u})=0.60, P(\text{p j u})=0.40$ ($H = 0.971$ bits) |
| **Andean** (Cusco Quechua coda lenition, 3 laws) | Language-specific syllabification (`max_onset=1` vs. default `max_onset=3`) on `(C)V(C)` phonotactics | Under `max_onset=3`, `2/6` exact (`ʎaqta > ʎaχta`, `utqa > usqa` only; medial `kr/kj/pr/pj` parsed as onsets); under `max_onset=1`, `6/6` exact (`tʃaxra`, `puxju`, `raxra`, `uxja`, `ʎaχta`, `usqa`) with zero idle laws |
| **Indo-European** (PIE laryngeals, Old Latin rhotacism, Sanskrit Grassmann's Law, Tuscan diphthongization, 84-law Latin $\to$ Spanish) | Trace-licensed PIE laryngeals (`h₁\|h₂\|h₃ > :null:`), vanished `+` boundary (`block_morpheme=True`), unbounded `...` dissimilation, `_.open.stressed`, large-cascade throughput | PIE recovers `*h₂ek` from *ak* ($H = 1.000$ bits); Old Latin recovers `d eː + s i n oː` and `d eː s + i n oː` ($H = 1.000$ bits); Grassmann `3/3` exact and recovers `*bʰudʰa`; Tuscan `pˈɛde > pjˈɛde` vs. `fˈɛrro`/`pedˈone` unchanged (`6/6` sound overall); 100 84-law Spanish derivations run in tens of milliseconds |

Four linguistic observations from Table 2 merit highlighting:

1. **Counterfeeding drag chains and held-out induction (Oceanic).** On a 10-cognate Proto-Polynesian $\to$ Hawaiian dataset from POLLEX (Greenhill & Clark, 2011)—including `*hala > ala` 'path', `*ʔuha > ua` 'rain', `*fale > hale` 'house', `*sala > hala` 'wrong', `*roŋo > lono` 'hear', `*taŋata > kanaka` 'person', and `*kutu > ʔuku` 'louse'—including `*h > ∅` and `*ʔ > ∅` before `f|s > h` and `k > ʔ` is essential both historically and computationally. Exhaustive chronology over all $7! = 5{,}040$ orderings identifies 420 optimal permutations scoring `10/10`, establishing four precedences: `h-loss < fs-debucc` (margin 2, counterfeeding on `house`, `wrong`), `glot-loss < k-glottal` (margin 2, counterfeeding on `eat`, `louse`), `k-glottal < t-velar` (margin 4: `eye`, `person`, and `sacred` show direct counterfeeding, while `louse` `*kutu > ʔuku` combines both `*k` and `*t` so reversing either chain breaks it), and the transitive precedence `glot-loss < t-velar` (margin 2), while leaving all other 17 pairs `undetermined`. On Hawaiian *hala*, backward search yields the exact historically valid four-way merger (`*fala`, `*fara`, `*sala`, `*sara`; $H = 2.000$ bits), excluding `*hala`/`*hara` because `*h` was already lost. When `t > k` is withheld from the 6-law cascade and `induce_laws(..., held_out=["louse", "sacred", "hear"], place=True)` is run, `t > k` is recovered as the top candidate (`2/2` remaining training sets gained, `2/2` remaining held-out sets gained, zero regressions) and placed strictly in slots `(3, 4, 5, 6)` *after* `glot-loss` and `k-glottal`. By contrast, the narrower candidate `t > k / _ E`—where built-in class `E` denotes front vowels (including `/a/` in `merkmal`)—ties on training (`2/2`) because training happens to contain only `*ta`, yet fails on held-out `*kutu > ʔuku` (`1/2`), demonstrating why held-out validation is necessary during induction.
2. **Trans-vocalic vs. unbounded non-local dissimilation (Niger-Congo and Indo-European).** In Kikuyu (Gĩkũyũ, E51, a conservative 7-vowel Bantu language; Davy & Nurse, 1982), Dahl's Law voices `/k/` across a single vowel before a following voiceless consonant (`k > ɣ / _ V C[-voiced]`; transcribed in IPA where orthographic *ĩ* = `/e/`, *ũ* = `/o/`, *e* = `/ɛ/`, *o* = `/ɔ/`), deriving `k e t e > ɣ e t e` (*kĩ-tĩ > gĩ-tĩ* 'chair'), `k o t ɛ m a > ɣ o t ɛ m a` (*kũ-tema > gũ-tema* 'to cut'), and `k u t a > ɣ u t a` (`*-kútà` 'fat/oil') while blocking dissimilation across an intervening voiced consonant in `k o ɾ o t a` (*kũ-rũta* 'to teach'). Genuinely unbounded long-distance dissimilation (`...`) is demonstrated separately by Sanskrit Grassmann's Law (`C[+aspirated] > @1[-aspirated] / _ ... C[+aspirated]`), deriving `*bʰ u dʰ a > b u dʰ a` 'awake' and `*dʰ a dʰ aː t i > d a dʰ aː t i` 'places', leaving singly aspirated `bʰ a r a t i` unchanged, and recovering `*bʰ u dʰ a` in backward mode.
3. **Chronological tonogenesis, trace-licensed recovery, and formal boundaries (East/SE Asian and Indo-European).** In the schematic East/Southeast Asian cascade—synthesizing Austroasiatic coda tonogenesis (Haudricourt, 1954a) with Old-to-Middle Chinese tonogenesis and register split (Baxter & Sagart, 2014; Haudricourt, 1954b; Norman, 1988)—coda tonogenesis (`*ʔ` $\to$ rising, `*h` $\to$ falling, followed by coda deletion) precedes voicing-conditioned Yin/Yang register split and obstruent devoicing, alongside a stylized single-rule optional labiodentalization (`p > f / _ j u`, `optional=True, prob=0.6`) illustrating stochastic branching (as noted in Section 3.5, multi-rule *wén/bái* strata use `only`/`unless` tags). Trace-licensed inversion recovers vanished `*ʔ` from rising-tone `p ǎ` (`4/4` sound, also capturing voiced-onset antecedents `*b a ʔ` and `*b ǎ`), just as the progressive PIE laryngeal fragment (`e > a / h₂ _`, `e > o / h₃ _`, `V > @1[+long] / _ h₁|h₂|h₃ C`, `h₁|h₂|h₃ > :null:`; de Saussure, 1879; Fortson, 2010) recovers schematic `*h₂ e k` (representing PIE `*h₂eḱ-` 'sharp') from `a k` ($H = 1.000$ bits, `2/2` sound) while leaving trace-free `*h₁` unrecoverable from `*h₁es > es`. Similarly, inverting Classical Latin *dēsinō* (`d eː s i n oː`) under `block_morpheme` rhotacism + boundary fusion excludes monomorphemic `*d eː s i n oː` and returns `d eː + s i n oː` and `d eː s + i n oː` ($H = 1.000$ bits)—leaving morphological segmentation (`dē- + sinō`) and philological adjudication against post-rhotacism compounding or analogy (Sihler, 1995; Weiss, 2020) to the linguist.
4. **Phonotactic parameterization and prosodic context (Andean and Tuscan).** Cusco Quechua coda stop lenition—summarizing the historical chain `*p > ɸ > h/x` alongside `*k > x`, `*t > s`, and `*q > χ` in coda position (Adelaar & Muysken, 2004; Mannheim, 1991)—is tested on six attested forms: `*tʃakra` 'field', `*pukju` 'spring', `*rapra` 'wing', `*upja-` 'drink', `*ʎaqta` 'town', and `*utqa` 'fast'. Under default `max_onset=3`, only falling-sonority `ʎaqta > ʎaχta` and `utqa > usqa` lenite (`2/6`); setting `max_onset=1` aligns syllabification with Quechuan `(C)V(C)` structure and derives all six attested reflexes (`6/6`, zero idle laws). In Tuscan open-syllable diphthongization (`ˈɛ > j ˈɛ / _.open.stressed`, where stress marks are attached to vowel tokens; Maiden, 1995), open stressed `p ˈɛ d e` diphthongizes to `p j ˈɛ d e` (*piede*), while closed stressed `f ˈɛ r r o` (*ferro*) and unstressed `p e d ˈo n e` (*pedone*) remain unchanged.

### 4.2 Breaking Symmetry: Feature Distance, Telescoping, and Empirical Shifts

In Tresoldi (2026a), segment dissimilarity is shown to be symmetric and static, leaving directional change likelihood to diachronic models. Table 3 evaluates eight diagnostic rules in `alteruphono` 2.0.0, comparing `merkmal`'s symmetric `descriptive` dissimilarity, `alteruphono`'s prior-only `diagnose_rule`, and the empirically shifted scores obtained using a locally compiled multinomial log-rate `ChangeModel` pack fitted on 617 structured sound-change observations across 52 broad lineages from the author's ongoing Comparative Modelling of Sound Change (`cms`) catalogue (Tresoldi, 2026b).

**Table 3.** Rule naturalness, telescoping, and ambiguity diagnostics (`diagnose_rule`), comparing symmetric `merkmal` dissimilarity ($d$), feature-label delta ($\Delta$), prior-only heuristic scores and Bernoulli ambiguity $H(P)$, and empirically shifted scores updated with a 52-lineage `cms` `ChangeModel` pack (multinomial log-rate $\eta$ relative to segment retention $\eta = 0$).

| Rule | `merkmal` $d$ | $\Delta$ | Dir. | Telescoped (Suggested Path) | Prior Score | Prior $H$ (bits) | Empirical $\eta$ | Shifted Score | Shifted $H$ (bits) |
|---|---:|---:|---:|---|---:|---:|---:|---:|---:|
| `p > b / V _ V` | 0.143 | 2 | $+1$ | No | 0.859 | 0.587 | $-1.260$ | 0.797 | 0.728 |
| `b > p / V _ V` | 0.143 | 2 | $-1$ | No | 0.427 | 0.985 | $-1.543$ | 0.303 | 0.885 |
| `s > h / _ #` | 0.343 | 3 | $+1$ | No | 0.746 | 0.817 | $-1.243$ | 0.655 | 0.929 |
| `e > a` | 0.150 | 2 | $0$ | No | 0.608 | 0.966 | $-1.502$ | 0.478 | 0.999 |
| `k > tʃ / _ i` | 0.500 | 5 | $+1$ | Yes (high feature delta) | 0.231 | 0.781 | $-3.461$ | 0.082 | 0.410 |
| `k > s / _ i` | 0.552 | 5 | $+1$ | Yes (`k > tʃ > s`) | 0.210 | 0.741 | $-2.135$ | 0.112 | 0.505 |
| `p > h` | 0.500 | 4 | $+1$ | Yes (`p > f > h`) | 0.198 | 0.718 | $-0.378$ | 0.178 | 0.675 |
| `v > p` | 0.514 | 6 | $-1$ | Yes (high feature delta) | 0.017 | 0.127 | $-3.001$ | 0.006 | 0.054 |

Table 3 illustrates both the strengths and the diagnostic limits of heuristic and empirical scoring:

- **Symmetry breaking and debuccalization:** Intervocalic voicing (`p > b / V _ V`) and intervocalic devoicing (`b > p / V _ V`) share identical `merkmal` dissimilarity (`0.143`, $\Delta = 2$), yet separate cleanly under both the typological prior (`0.859` vs. `0.427`) and the empirical `cms` shift ($\eta = -1.260$ vs. $-1.543$, yielding `0.797` vs. `0.303`). Likewise, final debuccalization (`s > h / _ #`) has more than twice the feature distance of `b > p / V _ V` (`0.343` vs. `0.143`), yet scores far higher (`0.746` prior, `0.655` shifted).
- **Telescoping flags:** Both `p > h` and `k > s / _ i` are flagged as telescoped with concrete intermediate paths (`p > f > h`, `k > tʃ > s`). Notably, `k > tʃ / _ i` also triggers the high-delta telescoping flag (`0.500`, $\Delta = 5$) because `merkmal` encodes palatalization, affrication, and sibilancy across multiple labels—reflecting that velar palatalization often passes phonetically through a palatalized stop (`k > kʲ > tʃ`).
- **Transparent empirical anomalies:** Because `ap_model_eta` scores every change relative to segment retention ($\eta = 0$), all eight empirical $\eta$ values are negative and shift every score downward. Moreover, two anomalies directly expose properties of current historical catalogues: telescoped `p > h` attains the highest empirical $\eta$ (`-0.378`) because diachronic reference grammars frequently report macro-correspondences like `*p > h` without documenting intermediate fricative stages, whereas `k > tʃ / _ i` receives a low $\eta$ (`-3.461`, below `k > s / _ i` at `-2.135`) due to sparse coverage of specific palatalization targets in a 617-observation sample. Making both prior and empirical quantities explicit allows linguists to inspect—and question—the catalogue rather than accepting an opaque black-box score.
- **Ambiguity reporting:** Unconditioned vowel lowering (`e > a`) yields near-maximal Bernoulli ambiguity ($H = 0.966$ prior, $0.999$ shifted), flagging a borderline judgment, whereas unnatural obstruent fortition (`v > p`) yields very low score (`0.017` / `0.006`) and low ambiguity (`0.127` / `0.054` bits).

### 4.3 Engine Throughput and Verification

Because downstream computational tasks—such as exhaustive relative chronology over thousands of permutations, law induction with cascade placement, and phylogenetic reconstruction—invoke sound-change evaluation inside tight inner loops, the C99 core is engineered for low latency. Table 4 reports microbenchmarks measured across five repeated runs of `build/bench_engine` (GCC 14.2, `-O3`, Linux x86\_64; `ap_forward` over 20,000 word pairs of mean length 8.9 segments across 801 catalogue rules, `ap_backward` over 2,000 pairs, and `ap_rule_parse` / `ap_parse_sequence` over the 801 catalogue entries), alongside Python Stable ABI latency (5 runs $\times$ 5,000 calls) and full 84-law Latin $\to$ Spanish cascade derivations formalized from Penny (2002) (5 runs $\times$ 100 derivations).

**Table 4.** Throughput microbenchmarks of `alteruphono` 2.0.0 (`build/bench_engine` and `bench/paper_eval.py`, mean $\pm$ SD over 5 runs on Linux x86\_64, GCC 14.2 `-O3`).

| Operation | Benchmark Scope | Mean $\pm$ SD Latency |
|---|---|---:|
| C99 `ap_forward` | 801 rules $\times$ 20,000 word pairs (mean len. 8.9) | `0.210 ± 0.003 µs` |
| C99 `ap_backward` | 2,000 word pairs (forward-verified) | `1.028 ± 0.030 µs` |
| C99 `ap_rule_parse` | 801 catalogue rules | `1.947 ± 0.866 µs` |
| C99 `ap_parse_sequence` | 801 catalogue sequences | `1.510 ± 0.657 µs` |
| Python `forward()` (Stable ABI) | 5,000 calls (`p > b / V _ V`) | `1.972 ± 0.529 µs` |
| 84-law Latin $\to$ Spanish (Penny, 2002) | 100 full multi-law derivations | `24–38 ms` *(typical; CPU-load sensitive)* |

Cross-binding correctness is enforced continuously by automated verification: 14 C99 test suites (including native compilation and execution of all 21 WebAssembly adapter entry points) compile warning-free under strict C99 flags (`-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wstrict-prototypes -Wmissing-prototypes -Wcast-qual -Werror`) with both GCC and Clang as well as AddressSanitizer and UndefinedBehaviorSanitizer; golden fixture tables verify agreement across C, CLI, Python, and R bindings; and the 712-test Python suite includes an automated harness executing all 34 code blocks of the seven-chapter linguist handbook (`docs/handbook/`), asserting both printed outputs and zero unexpected featureless-grapheme misfires.

---

## 5. Conclusions

`alteruphono` 2.0.0 turns historical sound-change hypotheses into explicit, reversible, uncertainty-aware, and portable computational objects. By building on `merkmal` for versioned phonological feature representation while keeping diachronic directionality, prosodic structure, morphological opacity, relative chronology, and empirical change rates in a dedicated C99 engine, the library bridges traditional comparative-method scholarship and quantitative computational workflows. Through its C, Python, native CLI, offline WebAssembly, and core R interfaces, linguists can inspect step-by-step derivations, establish whether relative chronologies are forced by or inconsistent with a cognate table, quantify merger and latent-segment ambiguity in bits of entropy, validate induced laws on held-out cognates, and audit rule naturalness against empirical cross-linguistic catalogues—without hiding analytical assumptions inside opaque scripts.

Within a broader computational historical-linguistics architecture (Tresoldi, 2026b), `merkmal` supplies the synchronic feature geometry and `alteruphono` supplies the forward, backward, and probabilistic phonological change engine. Future work builds directly on this foundation in two directions: expanding cross-linguistic sound-change catalogues (`cms`) to refine context-sensitive change-rate models and address reporting biases such as telescoping, and embedding `alteruphono`'s fast C99 operators inside tree-aware phylogenetic reconstruction systems capable of jointly inferring proto-forms, sound laws, and relative chronologies across entire language families.

---

## Back Matter

**Supplementary Materials:** A seven-chapter linguist-oriented handbook with 34 automatically verified executable examples covering regularity, prosody, relative chronology, mergers, optional/sporadic strata, morphology and vanished segments, and naturalness/induction is distributed in the repository (`docs/handbook/`).

**Author Contributions:** Conceptualization, methodology, software, validation, formal analysis, writing—original draft preparation, and writing—review and editing: T.T. The author has read and agreed to the published version of the manuscript.

**Funding:** In earlier phases of this computational historical linguistics programme, foundational work was supported by the project *Computer-Assisted Language Comparison* (CALC; PI: Johann-Mattis List), European Research Council (ERC Starting Grant 715618), and by *Cultural Evolution of Texts* (PI: Michael Dunn), Riksbankens Jubileumsfond (grant MXM19-1087:1).

**Data Availability Statement:** The `alteruphono` 2.0.0 source code, C99 library, Python and R bindings, CLI, WebAssembly workbench, seven-chapter handbook, and reproducible evaluation script (`bench/paper_eval.py`) are openly available at https://github.com/tresoldi/alteruphono under the MIT licence (with bundled `merkmal`/CLTS feature tables under CC BY 4.0); a Zenodo archival snapshot will be minted upon final release. POLLEX Proto-Polynesian forms follow Greenhill & Clark (2011).

**Use of AI Tools and Verification:** During the preparation of this software release and manuscript, the author used AI coding assistants (Claude Code, Anthropic; Antigravity, Google) to assist with C99 implementation, binding tests, handbook drafting, and manuscript revision. All generated code was verified by strict C99 compiler checks (GCC and Clang with `-Werror`, AddressSanitizer, UndefinedBehaviorSanitizer), 14 C test suites, 712 Python tests, golden cross-binding fixtures, and automated execution of all handbook examples; deterministic evaluation metrics and prior diagnostic numbers were generated directly by `bench/paper_eval.py`. The author reviewed, tested, and edited all code and text and takes full responsibility for the content of this publication.

**Acknowledgments:** The author thanks colleagues at the Department of Linguistics and Philology, Uppsala University, and collaborators in the CLTS and CALC communities for discussions on phonological transcription, sound-change formalism, and computational reconstruction.

**Conflicts of Interest:** The author is one of the authors of `merkmal` and CLTS (`pyclts`), on which `alteruphono`'s feature layer depends. The author declares no other conflicts of interest.

---

## Appendix A. Rule Grammar, Trace Licensing, and Diagnostic Model

### A.1 Rule Grammar, Built-In Classes, and Cascade Directives

Each sound law in `alteruphono` adheres to the following grammar implemented in `src/parser.c` (whitespace separates items within sequences, while `"_"` and `syll_pred*` are concatenated without intervening whitespace, e.g., `_.open.stressed`):

```ebnf
law            ::= rule ( ";" rule )*
rule           ::= focus arrow replacement ( "/" context )?
arrow          ::= ">" | "->" | "→"
context        ::= left? "_" syll_pred* right?
syll_pred      ::= ".onset" | ".nucleus" | ".coda"
                 | ".open" | ".closed" | ".stressed" | ".unstressed"
focus          ::= ":null:" | item+
replacement    ::= ":null:" | repl_item+
item           ::= "!"? atom quantifier?
atom           ::= sound_atom | choice | parallel_set | backref | "#" | "##" | "+"
repl_item      ::= repl_atom quantifier?
repl_atom      ::= sound_atom | parallel_set | backref | "#" | "+"
sound_atom     ::= ( grapheme | class_sym ) feature_bundle? | feature_bundle
feature_bundle ::= "[" feat_spec ( "," feat_spec )* "]"
choice         ::= sound_atom ( "|" sound_atom )+
parallel_set   ::= "{" seq ( "|" seq )+ "}"
backref        ::= "@" digits feature_bundle?
left, right    ::= ( item | "..." )*
quantifier     ::= "+" | "*" | "?"
```

Note that `choice` (`a|b`) and negation (`!`) are permitted in focus and context positions and rejected in replacements (`AP_ERR_PARSE`), whereas `parallel_set` (`{a|b}`) aligns ordered alternatives between focus and replacement.

Built-in sound classes (`resources/classes.tsv` / `src/generated/compat1x.c`) resolve over `merkmal`'s `descriptive` labels: `A` (`affricate`), `B` (`vowel,back`), `C` (`consonant`), `CV` (`consonant,voiced`), `E` (`vowel,front`), `F` (`fricative`), `H` (`glottal`), `K` (`velar`), `L` (`lateral`), `N` (`consonant,nasal`), `P` (`bilabial`), `Q` (`uvular`), `R` (`consonant,-stop`), `S` (`stop`), `SV` (`stop,voiced`), `SVL` (`stop,voiceless`), `V` (`vowel`), `VN` (`vowel,nasalized`), and `VL` (`vowel,long`).

In the WebAssembly text format (`web/alteruphono_wasm.c`), cascades additionally accept `@max_onset N` (or `[max-onset=N]`) and combinable per-law prefixes `[id=NAME]`, `[block-morpheme]`, `[optional]`, `[sporadic]`, `[prob=p]`, `[only=t1,t2]`, `[unless=t1,t2]`, and `[except=t1,t2]` (disambiguated from phonological feature bundles such as `[voiceless]` by directive-keyword matching).

### A.2 Counterfactual Trace-Licensing Algorithm

Let $\mathcal{C} = (\ell_1, \dots, \ell_m)$ be a cascade. In `src/derivation.c` (`ap_cascade_antecedents_latent`), latent recovery proceeds in two stages during backward traversal from stage $m$ down to stage $0$:

1. **Syntactic pre-filter and pending insertion:** At any law $\ell_d$ containing a single-segment context-free deletion $z > \text{:null:}$, the engine checks whether at least one earlier active law $\ell_e$ ($e < d$) syntactically references or could match $z$ (or is `+`-sensitive when $z = \text{`+'}$). If so, up to the remaining budget of `max_latents` insertions, $z$ is inserted into interior slots of the current form $w$ and tagged *pending* (`pend[pos] = 1`).
2. **Unified counterfactual discharge at earlier laws:** When inverting an earlier law $\ell_e$ ($e < d$) from current form `cur` to a backward proposal `prop`, each pending slot $p$ in `cur` is aligned to its corresponding position $q$ in `prop`. The pending tag is discharged (licensed) if and only if either (a) $\ell_e$ directly produced position $p$ (`q == -1`), or (b) removing the inserted symbol changes $\ell_e$'s forward output:

$$\ell_e(\mathrm{prop} \setminus \{q\}) \neq \mathrm{cur} \setminus \{p\}.$$

Candidates that reach stage $0$ with any un-discharged pending mark are discarded (so an inert insertion such as `*h₂ a k` before `e > a / h₂ _` is rejected because removing `h₂` leaves `a k` unchanged). Every surviving candidate is then verified forward through the entire cascade $\mathcal{C}$ against the target reflex.

### A.3 Heuristic Naturalness Score, Empirical Shift, and Bernoulli Ambiguity

For a concrete single-segment substitution $a > b$ with `merkmal` dissimilarity $d \in [0, 1]$ (omitting the $-2.40\,d$ term when `merkmal` marks $a$ and $b$ incomparable), feature-label symmetric difference $\Delta$, directionality $\mathrm{dir} \in \{-1, 0, +1\}$, context indicator $c \in \{0, 1\}$, and telescoping indicator $t \in \{0, 1\}$, `ap_diagnose_rule` (`src/diagnose.c`) computes the prior logit:

$$\ell_0 = 0.80 - 2.40\,d - 0.25\,\max(0, \Delta - 2) + \begin{cases} +0.90 & \text{if } \mathrm{dir} = +1 \\ -1.20 & \text{if } \mathrm{dir} = -1 \\ 0 & \text{if } \mathrm{dir} = 0 \end{cases} + 0.45\,c - 1.40\,t.$$

Separate base logits apply to concrete deletions ($\ell_0 = -0.35 + 0.40\,c$ for voiceless oral stops; $1.05 + 0.35\,c$ for all other concrete deletions), insertions ($\ell_0 = -0.20 + 0.65\,c$), and uninstantiated class rules ($\ell_0 = 0.55 + 0.45\,c$). When an empirical `ap_model` is supplied for a concrete substitution or concrete deletion, its context-conditioned multinomial log-rate predictor $\eta(b \mid a, L, R)$ relative to retention ($\eta(a) = 0$) shifts the logit conservatively as $\ell = \ell_0 + 0.35\,\eta$. Finally,

$$P(\text{natural}) = \frac{1}{1 + e^{-\ell}}, \qquad H(P) = -P\log_2 P - (1 - P)\log_2(1 - P) \in [0, 1]\;\text{bits}.$$

---

## References

- Adelaar, W. F. H., & Muysken, P. C. (2004). *The languages of the Andes*. Cambridge University Press. https://doi.org/10.1017/CBO9780511486852
- Anderson, C., Tresoldi, T., Chacon, T. C., Fehn, A.-M., Walworth, M., Forkel, R., & List, J.-M. (2018). A cross-linguistic database of phonetic transcription systems. *Yearbook of the Poznań Linguistic Meeting*, 4(1), 21–53. https://doi.org/10.2478/yplm-2018-0002
- Bach, E., & Harms, R. T. (1972). How do languages get crazy rules? In R. P. Stockwell & R. K. S. Macaulay (Eds.), *Linguistic change and generative theory* (pp. 1–21). Indiana University Press.
- Baxter, W. H., & Sagart, L. (2014). *Old Chinese: A new reconstruction*. Oxford University Press. https://doi.org/10.1093/acprof:oso/9780199945375.001.0001
- Blevins, J. (2004). *Evolutionary phonology: The emergence of sound patterns*. Cambridge University Press. https://doi.org/10.1017/CBO9780511486357
- Campbell, L. (2013). *Historical linguistics: An introduction* (3rd ed.). Edinburgh University Press.
- Chomsky, N., & Halle, M. (1968). *The sound pattern of English*. Harper & Row.
- Clements, G. N., & Hume, E. V. (1995). The internal organization of speech sounds. In J. A. Goldsmith (Ed.), *The handbook of phonological theory* (pp. 245–306). Blackwell.
- Crowley, T., & Bowern, C. (2010). *An introduction to historical linguistics* (4th ed.). Oxford University Press.
- Davy, J. I. M., & Nurse, D. (1982). Synchronic versions of Dahl's Law: The multiple applications of a phonological dissimilation rule. *Journal of African Languages and Linguistics*, 4(2), 157–195. https://doi.org/10.1515/jall.1982.4.2.157
- Fortson, B. W., IV. (2010). *Indo-European language and culture: An introduction* (2nd ed.). Wiley-Blackwell.
- Fox, A. (1995). *Linguistic reconstruction: An introduction to theory and method*. Oxford University Press. https://doi.org/10.1093/oso/9780198700005.001.0001
- Garde, P. (1961). Réflexions sur les différences phonétiques entre les langues slaves. *Word*, 17(1), 34–62. https://doi.org/10.1080/00437956.1961.11659746
- Greenhill, S. J., & Clark, R. (2011). POLLEX-Online: The Polynesian Lexicon Project Online. *Oceanic Linguistics*, 50(2), 551–559. https://doi.org/10.1353/ol.2011.0014
- Hartman, S. L. (1981). A universal alphabet for experiments in comparative phonology. *Computers and the Humanities*, 15(2), 75–82. https://doi.org/10.1007/BF02404201
- Hartman, S. L. (2003). *Phono (Version 4.0): Software for modeling regular historical sound change*. Southern Illinois University Carbondale. https://langnhist.weebly.com/phonoTOC.html
- Haudricourt, A.-G. (1954a). De l'origine des tons en vietnamien. *Journal Asiatique*, 242, 69–82.
- Haudricourt, A.-G. (1954b). Comment reconstruire le chinois archaïque. *Word*, 10(2–3), 351–364. https://doi.org/10.1080/00437956.1954.11659532
- Hock, H. H. (1991). *Principles of historical linguistics* (2nd ed.). Mouton de Gruyter.
- Hoenigswald, H. M. (1960). *Language change and linguistic reconstruction*. University of Chicago Press.
- Hulden, M. (2009). Foma: A finite-state compiler and library. In *Proceedings of the Demonstrations Session at EACL 2009* (pp. 29–32). Association for Computational Linguistics. https://aclanthology.org/E09-2008/
- Kaplan, R. M., & Kay, M. (1994). Regular models of phonological rule systems. *Computational Linguistics*, 20(3), 331–378. https://aclanthology.org/J94-3001/
- Kiparsky, P. (1968). Linguistic universals and linguistic change. In E. Bach & R. T. Harms (Eds.), *Universals in linguistic theory* (pp. 170–202). Holt, Rinehart and Winston.
- Kiparsky, P. (1971). Historical linguistics. In W. O. Dingwall (Ed.), *A survey of linguistic science* (pp. 576–649). University of Maryland Linguistics Program.
- Kümmel, M. J. (2007). *Konsonantenwandel: Bausteine zu einer Typologie des Lautwandels und ihre Konsequenzen für die vergleichende Rekonstruktion*. Reichert.
- Labov, W. (1994). *Principles of linguistic change, Volume 1: Internal factors*. Blackwell.
- List, J.-M. (2014). *Sequence comparison in historical linguistics*. Düsseldorf University Press.
- List, J.-M. (2019). Automatic inference of sound correspondence patterns across multiple languages. *Computational Linguistics*, 45(1), 137–161. https://doi.org/10.1162/coli_a_00344
- List, J.-M., Anderson, C., Tresoldi, T., Rzymski, C., & Forkel, R. (2026). *CLTS: Cross-Linguistic Transcription Systems (Version 2.3.1)*. Zenodo. https://doi.org/10.5281/zenodo.23693169
- List, J.-M., & Forkel, R. (2026). *LingPy: A Python library for historical linguistics (Version 2.6.14)* [Computer software]. https://lingpy.org
- Maiden, M. (1995). *A linguistic history of Italian*. Longman.
- Mannheim, B. (1991). *The language of the Inka since the European invasion*. University of Texas Press.
- Martinet, A. (1955). *Économie des changements phonétiques: Traité de phonologie diachronique*. Francke.
- Meloni, C., Ravfogel, S., & Goldberg, Y. (2021). Ab Antiquo: Neural proto-language reconstruction. In *Proceedings of the 2021 Conference of the North American Chapter of the Association for Computational Linguistics: Human Language Technologies* (pp. 4460–4473). Association for Computational Linguistics. https://doi.org/10.18653/v1/2021.naacl-main.353
- Needleman, S. B., & Wunsch, C. D. (1970). A general method applicable to the search for similarities in the amino acid sequence of two proteins. *Journal of Molecular Biology*, 48(3), 443–453. https://doi.org/10.1016/0022-2836(70)90057-4
- Norman, J. (1988). *Chinese*. Cambridge University Press.
- Ohala, J. J. (1993). The phonetics of sound change. In C. Jones (Ed.), *Historical linguistics: Problems and perspectives* (pp. 237–278). Longman.
- Penny, R. (2002). *A history of the Spanish language* (2nd ed.). Cambridge University Press. https://doi.org/10.1017/CBO9780511992827
- Ringe, D., & Eska, J. F. (2013). *Historical linguistics: Toward a twenty-first century reintegration*. Cambridge University Press. https://doi.org/10.1017/CBO9780511980183
- Saussure, F. de. (1879). *Mémoire sur le système primitif des voyelles dans les langues indo-européennes*. B. G. Teubner.
- Shannon, C. E. (1948). A mathematical theory of communication. *Bell System Technical Journal*, 27(3), 379–423. https://doi.org/10.1002/j.1538-7305.1948.tb01338.x
- Sihler, A. L. (1995). *New comparative grammar of Greek and Latin*. Oxford University Press. https://doi.org/10.1093/oso/9780195083453.001.0001
- Tresoldi, T. (2026a). `merkmal`: A library for segment similarity and phonological feature systems. Manuscript in preparation (software Version 1.0.0). https://github.com/tresoldi/merkmal
- Tresoldi, T. (2026b). From first principles to the browser: New instruments for computational historical linguistics. Presentation at the workshop *Typology in Historical Phonology*, Uppsala, 24–26 August 2026. https://histphontyp.github.io/
- Wang, W. S.-Y. (1969). Competing changes as a cause of residue. *Language*, 45(1), 9–25. https://doi.org/10.2307/411748
- Weiss, M. (2020). *Outline of the historical and comparative grammar of Latin* (2nd ed.). Beech Stave Press.
