---
title: "*alteruphono*: A Library for Executable, Reversible, and Probabilistic Sound-Change Modelling"
shorttitle: "*alteruphono*"
articletype: "Article"
author: "Tiago Tresoldi"
affiliation: "Department of Linguistics and Philology, Uppsala University, Sweden"
correspondence: "Department of Linguistics and Philology, Uppsala University, Box 527, 751 20 Uppsala, Sweden; tiago.tresoldi@lingfil.uu.se"
keywords: "historical linguistics; sound change; comparative method; phonological reconstruction; relative chronology; probabilistic modelling; computational phonology; WebAssembly"
abstract: |
  In historical linguistics, sound laws are usually stated in prose or quasi-formal rewrite notation and checked by hand on selected cognates. As a consequence, the feature inventory, syllable structure, chronological commitments, and merger ambiguities on which a derivation depends are seldom audited systematically, while ad hoc string-replacement scripts and compiled finite-state automata obscure intermediate provenance, feature structure, and constrained inversion. This work presents *alteruphono* (version 2.0.0), an open-source library for formalizing, executing, inverting, auditing, and probabilistically propagating sound-change cascades. Built as a portable C99 core over the *merkmal* feature layer, with C, Python, command-line, browser-based WebAssembly, and core R interfaces, the library handles feature bundles, natural classes, simultaneous shifts, non-local dependencies, language-parameterized syllable and stress contexts, morphological tags, and opaque morpheme boundaries. Every backward query guarantees forward-verified soundness and quantifies merger or deletion ambiguity in bits of Shannon entropy, including counterfactual trace-licensed recovery of vanished segments and boundaries. Dataset-level modules support auditing, partial-order relative chronology, held-out law induction, and directional rule diagnostics optionally shifted by empirical change-rate models. Case studies across five language families examine both what formal execution resolves and where its epistemological limits lie.
---

# Introduction

Historical linguistics rests on the comparative method, in which systematic correspondences between related languages are explained as the cumulative outcome of ordered, phonologically conditioned sound changes [@osthoff1878; @paul1880; @campbell2013; @crowley2010; @hock1991; @ringe2013]. In everyday comparative practice, however, sound laws remain prose statements or shorthand rules combining the Neogrammarian change arrow with the context-slash notation popularized by @chomsky1968 ($A > B \,/\, L \_ R$). They are typically verified by hand against selected diagnostic forms and ordered through pairwise feeding, bleeding, counterfeeding, and counterbleeding arguments [@kiparsky1968; @kiparsky1971]. When a historical phonology runs to dozens of interacting laws, as in the evolution of Latin into Spanish [@penny2002], manual derivation conceals several kinds of hidden commitment. A rule may silently depend on an unstated syllabification, a feature definition, or a transcription convention; a small fragment of rules may leave an expected chronological precedence formally undetermined until an omitted conditioning step is stated; and the residue left by a cascade is rarely counted against a fixed lexical sample rather than a curated set of regular examples.

Computational experimentation with sound change began almost as soon as computers reached linguistics departments. Early work explored both correspondence tabulation and ordered rule execution: @smith1969 wrote one of the earliest simulations applying ordered phonological rules to historical inputs, @frantz1970 developed a PL/1 program to extract and count regular sound correspondences from aligned cognates, and @hewson1974 used computer projections from Proto-Algonquian sound laws to assemble a comparative proto-dictionary from daughter reflexes. In Romance historical phonology, dedicated simulators such as those of @burtonhunter1976 for French and *Iberochange* [@eastlack1977] for Ibero-Romance demonstrated that dozens of ordered rules could be tested mechanically on Latin etyma. Among these pioneers, Steven Lee Hartman [@hartman1981; @hartman2003] identified a lesson that remains central today: character-level rewriting cannot express phonological generality cleanly, so *Phono* coupled its rule engine to an explicit universal distinctive-feature alphabet rather than raw letters, although it remained a forward-only interactive simulator tied to its own encoding. A complementary milestone arrived with the *Reconstruction Engine* of @lowe1994, which formalized bidirectional correspondence-table projection and reconstruction for Tibeto-Burman while tracking analytical ambiguity, and more recently @marr2023 showed through large-scale computerized forward reconstruction of French that running comprehensive rule cascades across thousands of Latin etyma systematically uncovers gaps and chronological tensions left implicit in prose handbooks.

Alongside dedicated historical-linguistics tools, two wider computational traditions have shaped the field. In formal language theory, @johnson1972 proved that ordered *SPE*-style rewrite rules that do not re-apply to their own output define regular relations, a result realized practically in two-level morphology [@koskenniemi1983] and finite-state compilers such as the Xerox toolchain [@kaplan1994; @beesley2003] and *Foma* [@hulden2009]. The most ambitious deployment of this paradigm in historical linguistics is the *Proto-Indo-European Lexicon* (*PIE Lexicon*) initiated by Jouna Pyysalo [@pyysalo2017; @pyysalo2018], which compiles an Indo-European sound-law system [grounded in Pyysalo's *System PIE*; @pyysalo2013] into chronologically ordered *Foma* transducers in order to generate attested forms across roughly 120 archaic Indo-European languages from reconstructed proto-forms. In quantitative comparative linguistics, meanwhile, sequence-comparison platforms such as *LingPy* [@list2014; @list2026lingpy] focused on alignment, cognate detection, and correspondence-pattern inference and reconstruction [@list2019; @list2022recon], while probabilistic phylogenetic and neural models inferred proto-forms directly from multilingual wordlists [@bouchardcote2013; @meloni2021]. Each tradition has proved its worth within its own domain. Nonetheless, as Section 2.1 argues in detail, relying on character-string replacement, regular expressions, or compiled finite-state automata as the primary instrument for historical phonology runs into structural limits that cannot be repaired by writing longer scripts or larger transducers.

This work introduces *alteruphono* (version 2.0.0), designed as the diachronic companion to *merkmal* [@tresoldi2026merkmal]. Whereas *merkmal* models static, symmetric segment dissimilarity and symbolic feature algebra over versioned tables grounded in articulatory and feature-geometric traditions [@halle1962; @clements1995], *alteruphono* models contextual, directional, ordered phonological change over a single C99 core exposed through C, Python, command-line, browser-based WebAssembly, and core R interfaces. The library does not propose to automate the comparative method, nor to replace correspondence-set reasoning, morphological reconstruction, or philological judgment. Its purpose is narrower and more concrete: to turn sound-change hypotheses into executable, reversible objects whose assumptions, chronological commitments, and ambiguities can be tested directly against data and reported alongside linguistic arguments.

Section 2 sets out the principles behind the library; Section 3 describes it; Section 4 presents the case studies; Section 5, finally, draws the conclusions, while Appendix A specifies the formal grammar, trace-licensing algorithm, and diagnostic equations.

# Design principles

The design of *alteruphono* follows from treating sound laws as formal, falsifiable hypotheses whose phonological assumptions and evidential limits should remain open to inspection.

## Beyond string replacement, regular expressions, and finite-state automata

In practice, historical linguists who turn to computation often begin with ad hoc regular-expression pipelines or character-based sound-change appliers. For exploratory teaching examples such scripts can be convenient, yet as an analytical instrument for serious historical phonology they quickly reach a dead end. String replacement operates over opaque sequences of characters rather than phonological segments. In Unicode IPA, a single speech sound may be written with precomposed letters, combining diacritics, tie-bars, multigraph affricates, or Chao tone marks [@chao1930; @moran2018]; without a dedicated phonological parser, character patterns silently split complex segments or conflate distinct transcriptions. Natural classes must be maintained as manual character lists that drift out of sync whenever a wordlist introduces a new symbol, and modifying a single feature on an arbitrary matched segment (such as voicing a stop or assigning rising pitch while preserving vowel quality) forces exhaustive pair-by-pair enumeration. Language-specific syllabification and prosodic structure cannot be expressed cleanly in character regular expressions, and such pipelines remain strictly forward-only, offering no principled inversion, residue alignment, or chronological auditing.

Finite-state phonology overcomes raw character rewriting in an important formal respect: following @johnson1972 and @kaplan1994, a cascade of non-self-feeding *SPE* rules compiles into a composed finite-state transducer whose inverse relation $T^{-1}$ is algebraically well-defined [@beesley2003; @hulden2009]. The *PIE Lexicon* [@pyysalo2017; @pyysalo2018] demonstrates both the reach and the structural ceiling of this approach: compiling ordered *Foma* transducers enables fast forward consistency checking of a fixed reconstruction system across dozens of Indo-European branches, yet reducing a diachronic cascade to a compiled automaton breaks down on four structural requirements of the comparative method. The first problem is provenance: composing dozens of sound laws into a minimized transducer maps input strings to output strings efficiently, yet it erases step-by-step derivations, hides which laws fired or sat idle on a cognate table, and makes systematic relative-chronology inference impractical because alternative orderings require recompiling transducers rather than testing whether a precedence is forced by the data. A second, qualitative failure arises under context-free deletion: inverting a loss such as `*h₂ > ∅` or `*ʔ > ∅` in a regular relation yields an infinite regular language that inserts arbitrarily many vanished segments at every slot, because an unweighted automaton has no mechanism for counterfactual trace licensing (retaining a vanished symbol only where an earlier rule behaves differently in its presence; Section 2.2).

In terms of representation, finite-state compilers also operate over flat symbol alphabets rather than a versioned phonological feature algebra. As the *PIE Lexicon* illustrates, rules written over project-specific character encodings quickly become welded to one idiosyncratic phoneme inventory [@pyysalo2013] and ad hoc orthography, forcing every grammar to hand-code feature macros, diacritics, and language-specific syllabification from scratch. Finally, deterministic unweighted automata provide no native layer for propagating exact probabilities and Shannon entropy across mergers and optional changes, inducing held-out-validated laws from aligned residue, or diagnosing diachronic directionality and telescoping against empirical sound-change catalogues. As such, while finite-state transducers remain well suited to synchronic morphological analysis and forward consistency checking of a stipulated etymological database, they are structurally mismatched to the auditing, constrained inversion, and chronological inference that comparative historical phonology demands.

In *alteruphono*, every sound change is therefore declared as a structured `Law` object pairing a feature-backed rule with scholarly provenance (`id`, `source`, `locus`, `note`) inside an ordered `Cascade`. Sound laws are executed rather than merely asserted: a word is cited under a law only if that law actually modifies it, and a law that modifies no form in a dataset is reported as idle. Drag chains, such as Hawaiian `*k > ʔ` preceding `*t > k` (following the general chain-shift mechanics of @martinet1955 and @labov1994), are modelled as ordered counterfeeding steps, whereas genuinely simultaneous exchanges or co-occurring shifts (`A > B ; B > A`) are written with semicolon notation so that no temporary dummy segments are needed.

Equally basic is the separation between static feature geometry and diachronic change. As argued in @tresoldi2026merkmal, feature dissimilarity is context-free, static, and symmetric, whereas sound change is contextual, directional, and frequently shaped by articulatory reduction or perceptual reinterpretation [@ohala1993; @blevins2004; @garrett2013]. Debuccalization (`/s/ > /h/`) is cross-linguistically common despite crossing a substantial feature distance, while its reversal (`/h/ > /s/`) is rare. *alteruphono* therefore delegates transcription parsing, Unicode normalization, articulatory feature lookup, and alignment substitution costs to *merkmal* [built on *CLTS* 2.3.1; @anderson2018; @list2026clts], while encoding directionality, context, ordering, and empirical change rates in its own diachronic layer.

## Garde's asymmetry, reversibility, and trace licensing

A central principle of historical phonology is the asymmetry between mergers and splits [@garde1961; @hoenigswald1960; @labov1994]. A regular merger maps distinct proto-segments deterministically onto a single daughter reflex in the forward direction, but it destroys the information needed to recover the proto-segment uniquely from that daughter alone. Inverting a sound-change cascade is therefore inherently one-to-many, and any tool that prints a single inverted string conceals the ambiguity created by the laws themselves.

In order not to conceal this ambiguity, every backward operation in *alteruphono* (`antecedents`, latent `antecedents`, and `antecedents_prob`) enforces two invariants. The first is forward-verified soundness: every candidate antecedent $x$ returned for an attested reflex $y$ under a cascade $\mathcal{C}$ is guaranteed to derive $y$ (with strictly positive probability $P(y \mid x, \mathcal{C}) > 0$ in probabilistic cascades) when passed forward through $\mathcal{C}$. Spurious backward proposals that fail forward re-application, for example because an intermediate state would have triggered an intervening law, are discarded automatically. The second invariant is explicit completeness reporting: every backward query returns a Boolean `complete` flag indicating whether the search space was exhausted within the caller's candidate `limit` or truncated. When `complete` is false, returned candidates remain sound, but the set is explicitly marked as non-exhaustive and any reported posterior entropy is a lower bound on the untruncated ambiguity.

Context-free deletions, such as Proto-Indo-European laryngeal loss (`*h₂ > ∅`) or coda loss (`*ʔ > ∅`), pose a classic formal problem for backward search: left unconstrained, a deleted segment could be re-inserted arbitrarily many times at every position in a word. In historical phonology, however, a vanished conditioning segment is recoverable precisely when its loss produced a *secondary phonemic split* [@hoenigswald1960], phonemicizing an allophonic effect on a neighbouring segment before disappearing. *alteruphono* formalizes the inverse of secondary split through counterfactual trace licensing (Section 3.4; Appendix A.2). During latent backward search, a vanished segment or morpheme boundary is retained in a proposed antecedent only if an earlier law in the cascade behaves differently in its presence than in its absence. Conversely, a segment that vanished without leaving a phonological trace in any earlier law (such as Proto-Indo-European `*h₁` in `*h₁es- > es-` 'be'; Section 4.3) is refused by formal phonological inversion alone, expressing Garde's asymmetry directly.

Note that single-daughter inversion over an unconstrained segment space must be distinguished from two stronger modes of reconstruction. First, imposing a declared stage-0 proto-inventory eliminates logically derivable antecedents containing phonemes that did not yet exist in the proto-language (such as tonal vowels prior to tonogenesis; Section 4.3). Second, intersecting the antecedent sets of multiple daughters in the comparative method resolves mergers that remain permanently ambiguous in any single descendant (for example, intersecting Hawaiian *hala* with Samoan *sala* collapses a four-way merger to a single proto-form; Section 4.1). *alteruphono*'s backward operators compute the exact rule-internal pre-image of a single daughter cascade, supplying a transparent input to those broader comparative constraints.

## Prosody, locality, and the phonology–morphology interface

Sound changes rarely inspect only immediately adjacent segments. Coda weakening depends on language-specific syllable structure, so an unstated maximal-onset syllabifier [@clements1990] can cause a completely regular rule in a `(C)V(C)` language such as Cusco Quechua [@adelaar2004; @mannheim1991] to misfire or sit idle (Section 4.2). Likewise, open-syllable diphthongization in Tuscan [the historical source of the Italian *dittongo mobile* alternation; @maiden1995] requires joint access to syllable openness and lexical stress, while dissimilations such as Kikuyu Dahl's Law [@davy1982] and Sanskrit or Greek Grassmann's Law [@grassmann1863; @collinge1985] operate across an intervening vowel or across an unbounded span of segments.

Sound laws also meet morphology and lexical stratification in ways that require explicit notation. Some changes apply only to specific lexical strata or word classes (expressed via `only` and `unless` tags), while others cross morpheme boundaries (`+`) transparently unless explicitly blocked (`block_morpheme=True`). Whether sound laws can directly reference morpheme boundaries, or whether apparent boundary blocking instead reflects post-change compounding, analogical recomposition, or the morphologization of older phonological rules [@bermudezotero2015; @sihler1995; @weiss2020], has been debated since the Neogrammarians [@osthoff1878; @paul1880]. Operationalizing boundary opacity with `block_morpheme=True` and boundary fusion (`+ > :null:`) makes the formal consequence of morphological blocking testable without presupposing its historical cause (Section 4.3).

## Regularity as a baseline, variation, and entropy

Strict Neogrammarian regularity [@osthoff1878; @paul1880] is indispensable as a methodological baseline, not because real historical corpora lack exceptions, but because only an explicit, exceptionless rule set allows the analyst to measure and classify what remains unexplained. In documented histories, regular sound change coexists with lexical diffusion [@wang1969; @labov1981; @labov1994], literary versus colloquial doublets such as Sinitic *wén/bái* readings [@norman1988] or Romance learned borrowings, sporadic metathesis and dissimilation, and uncertain proto-forms where competing reconstructions cannot yet be resolved [@fox1995].

Rather than collapsing variable outcomes into a single deterministic guess, *alteruphono* models optional (`optional=True`), sporadic (`sporadic=True`), and probability-weighted (`prob=p`) laws as discrete branching processes returning normalized probability distributions (`FormDistribution`) together with their exact Shannon entropy [@shannon1948]:

$$H(X) = -\sum_{x} P(x) \log_2 P(x) \quad \text{(bits)}.$$

Zero bits indicates a uniquely determined form, 1.0 bit indicates two equiprobable alternatives (such as a binary merger or an unconditioned trace-licensed restoration), and higher values quantify multi-way ambiguity directly in information-theoretic units. At the same time, *alteruphono* separates stochastic independence from correlated lexical strata. Independent `optional` laws branch independently at each stage, whereas strata in which several changes co-occur systematically (such as learned versus inherited vocabulary in Spanish, or *wén/bái* readings in Sinitic) should be modelled deterministically through `only` and `unless` tags so that changes belonging to distinct strata do not recombine freely within a single word.

## Epistemological limits

Following the stance of @tresoldi2026merkmal, *alteruphono* draws a clear boundary between formal computation and historical inference. A sound-change engine can establish whether a cascade derives an attested reflex, enumerate every forward-verified antecedent consistent with a set of laws, compute exact posterior entropy under a declared prior, identify which chronological precedences are forced by or undetermined under a cognate table, and flag telescoped or typologically unusual rules.

Nonetheless, many core tasks of the comparative method lie outside a single-cascade rewrite engine. In particular, *alteruphono* cannot by itself assemble correspondence sets across multiple daughters, separate diachronic sound laws from synchronic morphophonological alternations [@bermudezotero2015], or distinguish whether an exception reflects borrowing [@haspelmath2009], analogical levelling [@paul1880; @fertig2013], or a missing law. In the same way, it cannot construct a sourced exceptions ledger, establish absolute chronology without dated attestations and loanword strata, resolve undetermined endpoint orderings using intermediate historical stages or phylogenetic subgrouping, or decide on morphological grounds where a vanished affix boundary belonged. In short, formal execution is meant to make historical arguments auditable, not to disguise analytical assumptions as automated discoveries.

# The *alteruphono* library

The library is designed to complement existing comparative and finite-state tools rather than replace them, adopting the same portable, dependency-free C99 core architecture as *merkmal* [@tresoldi2026merkmal; @tresoldi2026talk] so that the same sound-change semantics run identically across programming environments.

## Overview

Table 1 summarizes the tasks supported by *alteruphono* 2.0.0 across its Python, C99, and WebAssembly interfaces (the narrower scope of the R package is detailed in Section 3.2). A short Python session shows how a cascade is defined, applied forward, inverted probabilistically with exact entropy, and checked for rule naturalness and telescoping:

```python
>>> from alteruphono import diagnose_rule
>>> from alteruphono.derivation import Cascade, Law
>>> cas = Cascade("ppn-hawaiian", [
...     Law("h > :null:", id="h-loss"),
...     Law("ʔ > :null:", id="glot-loss"),
...     Law("k > ʔ", id="k-glottal"),
...     Law("t > k", id="t-velar"),
...     Law("ŋ > n", id="ng-merge"),
...     Law("f|s > h", id="fs-debucc"),
...     Law("r > l", id="r-lateral"),
... ])
>>> " ".join(cas.derive("k u t u").output)
'ʔ u k u'
>>> post = cas.antecedents_prob("h a l a", limit=64)
>>> sorted(" ".join(f) for f in post.probs), round(post.entropy, 3), post.complete
(['f a l a', 'f a r a', 's a l a', 's a r a'], 2.0, True)
>>> d = diagnose_rule("k > s / _ i")
>>> d["likely_telescoped"], d["suggested_intermediate"], round(d["naturalness_prob"], 3)
(True, 'k > tʃ > s', 0.21)
```

| Task | Python API | C99 API | WebAssembly API | Section |
| --- | --- | --- | --- | --- |
| Parse and validate a single rule | `parse_rule` | `ap_rule_parse` | `alteruphono_validate` | 3.3 |
| Inspect features and dissimilarity | `features.sound`, `derivation.segment_distance` | `ap_seg_labels`, `ap_segment_distance` | `alteruphono_features`, `alteruphono_distance` | 3.3 |
| Apply or invert a single rule | `forward`, `backward` | `ap_forward`, `ap_backward` | `alteruphono_forward`, `alteruphono_backward` | 3.4 |
| Derive a form through a cascade | `Cascade.derive` | `ap_cascade_derive`, `_tagged` | `alteruphono_derive`, `_tagged` | 3.4 |
| Reconstruct verified antecedents | `Cascade.antecedents` | `ap_cascade_antecedents`, `_tagged`, `_latent` | `alteruphono_antecedents`, `_latent` | 3.4 |
| Propagate probabilistic cascades | `Cascade.derive_prob`, `derive_dist` | `ap_cascade_derive_prob`, `_dist` | `alteruphono_derive_prob`, `_dist` | 3.5 |
| Score antecedents with posterior entropy | `Cascade.antecedents_prob` | `ap_cascade_antecedents_prob` | `alteruphono_antecedents_prob` | 3.5 |
| Check and audit cognate tables | `derivation.check`, `derivation.audit` | `ap_cascade_check`, `_tagged`, `ap_cascade_audit` | `alteruphono_check`, `_tagged`, `alteruphono_audit` | 3.6 |
| Infer partial-order chronology | `chronology.infer_chronology` | `ap_chronology_infer` | `alteruphono_infer_chronology` | 3.6 |
| Induce laws from residue | `induction.induce_laws` | `ap_induce` | — *(C99 / Python)* | 3.6 |
| Diagnose naturalness and telescoping | `diagnose_rule`, `model.ChangeModel` | `ap_diagnose_rule`, `ap_model_load` | `alteruphono_diagnose_rule` *(prior)* | 3.7 |
| Inspect build and feature provenance | `version_info` | `ap_build_info_get` | `alteruphono_build_info` | 3.2 |

: **Table 1.** Operations supported by *alteruphono* 2.0.0 across its Python, C99 (`include/alteruphono.h`), and WebAssembly (`web/alteruphono_wasm.c`) interfaces, with the subsections that describe them.

## Availability, architecture, and licences

*alteruphono* 2.0.0 is implemented as a standalone C99 library (`libalteruphono`) linked against *merkmal* 1.0.0 (`cc-by` data profile), with no runtime dependencies beyond the standard C mathematics library (`-lm`). All language bindings call through the single public header `include/alteruphono.h`.

The Python package (`alteruphono`, targeting CPython 3.12 and later) exposes the complete 2.0 interface, including `Cascade`, `Law`, and `FormDistribution` objects, dataset checking and auditing, relative chronology inference, held-out law induction, and rule diagnostics with optional empirical models. For browser-based teaching and exploratory work without local installation, a WebAssembly build (`web/alteruphono_wasm.c`, exporting 21 entry points) compiles into an offline browser workbench (`web/index.html`) equipped with an IPA and rule-notation keyboard, preloaded cross-family cascades, probabilistic entropy readouts, cascade auditing, relative chronology tables, and prior-only rule diagnostics.

Command-line workflows are served by a native C99 executable (`tools/alteruphono_cli.c`) supporting validation, forward and backward execution, cascade derivation, latent backward search, checking, rule diagnosis (including `--model <pack>`), and provenance inspection, alongside a lighter Python command-line tool (`alteruphono/cli.py`). An R package (`r/`) compiles a synchronized copy of the C99 core into 11 R functions covering rule validation, feature and distance lookup, single-rule and deterministic or latent cascade operations, checking, and window replay; probabilistic cascades, auditing, chronology inference, law induction, and diagnostics currently reside in the C99, Python, and (except induction and empirical packs) WebAssembly layers.

The source code is distributed under the MIT licence, while the bundled phonological feature tables inherited from *merkmal*'s `cc-by` profile [derived from *CLTS* 2.3.1; @list2026clts] carry CC BY 4.0. Empirical change-rate model packs (`.pack`) compiled from external diachronic catalogues are loaded at runtime rather than redistributed inside the MIT archive. Every build reports complete provenance through `version_info()` and `ap_build_info_get()`, returning the library version, ABI version, git commit hash, linked *merkmal* version, data profile, behaviour version, and the 64-character SHA-256 semantic fingerprint of the underlying `descriptive` system.

## Feature projection, rule grammar, and prosodic environments

Input forms are space-separated IPA sequences normalized to Unicode NFD, matching *merkmal*'s parser. Word boundaries are written `#` (and pause boundaries `##`), and morpheme boundaries `+`. Each concrete segment is projected onto *merkmal*'s `descriptive` articulatory label set [@list2026clts], which records flat phonetic descriptions rather than a language-specific phonological hierarchy [@mielke2008; @hayes2009]. Because an unrecognized grapheme yields a featureless token that no feature bundle can match, *alteruphono* provides an opt-in diagnostic guard (`watch_featureless` / `ap_context_watch_featureless`) that records every featureless token tested against a feature pattern, preventing silent rule misfires caused by transcription typos or non-standard symbols.

Rules follow familiar historical-phonological notation (`focus > replacement / left _ right`, accepting `->` and `→` as aliases for `>`). Beyond literal graphemes, the grammar provides 19 built-in sound classes defined in `resources/classes.tsv` (such as `V` for vowels, `C` for consonants, `S` for stops, `F` for fricatives, and `N` for nasals; the full list is given in Appendix A.1). Classes and graphemes combine with positive and negative feature bundles (`C[-voiced]`, `V[+nasal]`), negation (`!atom`), and indexed back-references (`@1`, `@2`) carrying feature modifiers (`@1[+voiced,-voiceless]`, `@1[+rising]`). Alternations in focus and context are written with `|` (`f|s > h`), aligned ordered sets with braces (`{b|d|g} > {p|t|k}`), quantifiers with `+`, `*`, and `?`, deletions and insertions with `:null:`, and simultaneous multi-rule shifts with `;`, in which every sub-rule reads the original stage rather than another sub-rule's output.

Three further extensions address non-local, prosodic, and morphological conditioning. Unbounded non-local dependencies are written with `...`, as in Sanskrit or Greek Grassmann's Law (`C[+aspirated] > @1[-aspirated] / _ ... C[+aspirated]`), and operate in both forward and backward modes. Prosodic predicates (`_.onset`, `_.nucleus`, `_.coda`, `_.open`, `_.closed`, `_.stressed`, `_.unstressed`, and chains such as `_.open.stressed`) are evaluated by a sonority-based syllabifier [@clements1990] whose maximum medial onset length is parameterized per cascade via `max_onset` (default `3`; set to `1` for languages without complex medial onsets such as Quechuan or Hausa). Finally, per-law morphological or lexical filters (`only`, `unless`) restrict a change to tagged forms, while `block_morpheme=True` turns the normally transparent `+` boundary into an opaque barrier blocking phonological triggers across affixes.

## Forward derivation, backward inversion, and trace-licensed latents

Forward derivation (`Cascade.derive`) wraps a form in word boundaries `# ... #`, applies each active law in order, normalizes intermediate representations, and records every stage together with a Boolean `changed` flag. Single-rule inversion (`ap_backward`) inspects the rule's output pattern, locates candidate sites in the daughter sequence, inverts feature modifiers and back-references, restores explicit positive category constraints (such as register tones in Yin/Yang splits), and enumerates candidate pre-forms within a configurable cap (`max_backward_candidates`).

At the cascade level, `antecedents(reflex, limit=...)` (default `limit=1000` in Python and `64` in WebAssembly, CLI, and R) steps through the cascade from last law to first, discarding any intermediate proposal that fails to map forward onto the current stage. When a cascade includes context-free single-segment deletions (such as `h₁|h₂|h₃ > :null:`, `ʔ|h > :null:`, or `+ > :null:`), setting `allow_latents=True` and `max_latents=k` enables counterfactual trace licensing (specified formally in Appendix A.2). A syntactic pre-filter first identifies deleted symbols that are referenced or matchable by at least one earlier active law in the cascade (or `+` when an earlier law is boundary-sensitive). During backward traversal through a deletion law $\ell_d$, eligible symbols may be inserted at interior slots up to `max_latents` total insertions per candidate and marked as pending. At each earlier law $\ell_e$ ($e < d$), a pending insertion at position $p$ is discharged if and only if $\ell_e$ either created it directly or yields a different forward output when the inserted symbol is removed from the pre-form. This single counterfactual test covers local triggers, multi-segment triggers such as compensatory lengthening before `*h₁|h₂|h₃ C`, explicit juncture rules, and opaque `block_morpheme` barriers. Any candidate reaching stage 0 with an un-discharged pending mark is rejected, and every surviving candidate is verified forward through the entire cascade against the target reflex.

## Probabilistic cascades and posterior distributions

Any law in a cascade may be declared `optional=True` (default application probability $p = 0.5$), `sporadic=True` (default $p = 0.15$), or assigned an explicit probability `prob=p` in $(0, 1]$ (in the WebAssembly workbench via `[optional]`, `[sporadic]`, and `[prob=0.6]` directives). Three exact probabilistic operators run natively in the C99 core. The first is `derive_prob(form, tags=..., max_states=256)`, which propagates a single proto-form through the cascade, splitting mass $p$ (law applied) and $1 - p$ (law skipped) at each active probabilistic law that modifies the form, merging identical intermediate states, and returning a `FormDistribution` with each outcome's probability, log-probability, total retained mass, and Shannon entropy in bits. The second is `derive_dist(forms_and_priors, tags=..., max_states=256)`, which propagates a weighted prior distribution over competing proto-forms; under a deterministic cascade $f$, the output obeys the information-theoretic chain rule $H(f(X)) = H(X) - H(X \mid f(X))$, so mergers strictly reduce entropy by the conditional ambiguity they introduce.

The third operator, finally, is `antecedents_prob(reflex, ...)`. It enumerates forward-verified antecedents $x_1, \dots, x_m$ (including trace-licensed latents when enabled), evaluates the exact forward likelihood $L(x_i) = P(\text{reflex} \mid x_i, \mathcal{C})$ for each candidate, and returns the normalized Bayesian posterior under a neutral uniform prior over verified antecedents:

$$P(x_i \mid \text{reflex}, \mathcal{C}) = \frac{P(\text{reflex} \mid x_i, \mathcal{C})}{\sum_{j=1}^{m} P(\text{reflex} \mid x_j, \mathcal{C})},$$

alongside exact posterior Shannon entropy $H(X \mid \text{reflex}, \mathcal{C})$ and the search `complete` flag (Section 2.2). It must be noted that the uniform prior is a transparent computational baseline rather than a phonotactic proto-language prior: in a Proto-Indo-European fragment, for example, it weights rare `*a` equally with `*h₂e`. Likewise, probabilistic laws are evaluated independently across stages; correlated lexical strata should be modelled with `only` and `unless` tags instead (Section 2.4).

## Auditing, relative chronology, and held-out law induction

Three dataset-level modules test phonological hypotheses against whole cognate tables rather than isolated examples. Checking and auditing are handled by `check()` and `audit()`. Given a proto-form and an attested reflex, `check()` derives the predicted output and aligns it with the attested form via Needleman–Wunsch global alignment [@needleman1970], using *merkmal*'s segment dissimilarity as substitution cost in the tradition of feature-based phonetic alignment [@kondrak2000; @list2014] (with a default gap penalty of `0.55` in Python, `ap_induce`, and WebAssembly). Each mismatching column is returned as structured `Residue` recording the derived segment, the attested segment, and its flanking context. Across a dataset, `audit()` reports the overall regular rate (`regular_rate()`), per-law application sets (`law_work`), and idle laws (`idle_laws()`) that fail to modify any form.

Relative chronology is inferred with `infer_chronology()`, which searches over orderings of $n$ laws to maximize the number of regularly derived cognates, evaluating all $n!$ permutations exhaustively when $n \le 8$ (`max_exhaustive`) and using seeded multi-start local search beyond that threshold. Instead of returning a single arbitrary optimal order, the function extracts the partial order supported by the data: a pairwise precedence $A < B$ is reported as `established` only if every optimal ordering places $A$ before $B$, together with its `margin` (how many regular cognates are lost by the best ordering with $B$ before $A$), its supporting and opposing cognate identifiers, and automatic Kiparskian classification of each pairwise interaction [feeding, bleeding, counterfeeding, or counterbleeding; @kiparsky1968; @kiparsky1971] on the form entering the earlier law's slot. Pairs whose relative order varies across optimal permutations are reported explicitly as `undetermined`.

Finally, `induce_laws()` proposes candidate laws from derivation residue. It partitions a cognate table into disjoint training and held-out sets, collects recurring residue correspondences meeting `min_support`, and generates candidate substitutions, deletions, insertions, feature-merged natural-class rules (`X[...] > @1[...]`), and multi-segment changes (fusions, fissions, and metatheses). With `place=True`, each candidate is tested at every slot of the existing cascade, reporting training and held-out gains, regressions, and tied chronological positions. Separating training from held-out cognates prevents over-conditioned rules that fit a small training slice from passing as general laws.

## Rule naturalness, telescoping, and empirical updates

A purely formal rewrite engine will execute phonetically implausible rules such as `v > p` or telescoped shortcuts such as `p > h` [@bach1972; @kummel2007; @garrett2013] without protest. To alert linguists when a proposed or induced rule is typologically unusual or likely compresses several historical stages, `diagnose_rule(rule, model=None)` combines three prior signals into a heuristic naturalness score on $(0, 1)$ (Appendix A.3): *merkmal*'s symmetric dissimilarity $d(a, b)$ and feature-label delta $\Delta$; typological directionality (`direction` in $\{+1, 0, -1\}$), encoding well-attested asymmetries such as obstruent voicing, lenition along the stop-to-approximant cline, debuccalization, degemination, palatalization, deaspiration, and vowel centralization or nasalization as $+1$ and their reversals as $-1$; and telescoping detection (`likely_telescoped`), which flags direct leaps across intermediate articulatory stages (oral stop to glottal fricative, velar stop to coronal fricative, voiceless stop to voiced fricative, direct deletion of a voiceless oral stop, or pairs with `merkmal_distance >= 0.45` and `feature_delta >= 4`).

When an optional compiled `ChangeModel` pack (`ap_model`) is supplied for a concrete single-segment substitution or deletion, `diagnose_rule` also queries a context-conditioned multinomial log-rate predictor $\eta(\text{target} \mid \text{source}, L, R)$ relative to segment retention ($\eta(\text{source}) = 0$), mapping class contexts such as `V`, `C`, `N`, and `F` to canonical exemplars, and applies a conservative log-odds shift $+0.35\,\eta$ to the prior logit. Both prior-only and empirically shifted calls report the resulting score $P(\text{natural})$ alongside its binary Shannon entropy $H(P) = -P\log_2 P - (1 - P)\log_2(1 - P)$. Note that $P(\text{natural})$ is a stipulated heuristic score rather than a probability calibrated against held-out reliability curves, and that $H(P)$ here measures only proximity to the $0.5$ decision threshold (Bernoulli classification ambiguity) rather than epistemic uncertainty from empirical sample size; as Section 4.4 illustrates, inspecting the separate diagnostic fields is often more informative than reading the composite scalar alone.

# Case studies

The five cross-family validation suites in Table 2 and the prior-only diagnostics in Table 3 are reproduced by `bench/paper_eval.py` and regression-tested in `tests/test_non_ie_showcases.py` on *alteruphono* 2.0.0 (*merkmal* 1.0.0, `cc-by` profile, semantic fingerprint `339fdc03eda2...`); the additional Greek/Sanskrit chronology test and PIE `*h₁` refusal check in Sections 4.2 and 4.3 are self-contained in the code listings below. The empirically shifted columns of Table 3 also require a locally compiled `cms` change-rate pack (Section 3.2), and the timings of Table 4 depend on hardware and CPU load. Across every backward, latent-backward, and probabilistic-backward query, 100% of returned antecedents pass forward soundness verification.

| Language family | Mechanisms exercised | Verified outcome |
| --- | --- | --- |
| Oceanic (Proto-Polynesian $\to$ Hawaiian, 7 laws; *POLLEX*) | Counterfeeding losses, Hawaiian drag chain, exhaustive chronology, merger entropy, held-out induction | 10/10 exact; 4 precedences established across $7! = 5{,}040$ orders (420 optimal); *hala* yields 4 antecedents ($H = 2.000$ bits, 4/4 sound); induction recovers `t > k` (2/2 train, 2/2 held-out) |
| Niger-Congo (Kikuyu Dahl's Law, 1 law; IPA) | Schematic trans-vocalic dissimilation (`k > ɣ / _ V C[-voiced]`), voiced-consonant blocking | 5/5 exact; backward on `ɣotɛma` recovers `*kotɛma` ($H = 1.000$ bit, 2/2 sound) |
| Andean (Cusco Quechua coda lenition, 3 laws) | Language-specific syllabification (`max_onset=1` vs. default `3`) on `(C)V(C)` structure | 2/6 exact with `pk-coda` idle under `max_onset=3`; 6/6 exact with zero idle laws under `max_onset=1` |
| Indo-European (PIE, Old Latin, Sanskrit, Greek, Tuscan) | Trace-licensed laryngeals and `+` boundaries, unbounded `...` dissimilation, `_.open.stressed` | PIE recovers `*h₂ek` ($H = 1.000$ bit) and refuses `*h₁`; Old Latin recovers two `+` placements ($H = 1.000$ bit); Grassmann 3/3 exact; Tuscan exact |
| East/Southeast Asian (schematic tonogenesis and optional variation, 6 laws) | Coda tonogenesis, Yin/Yang register split and devoicing, stylized `[optional][prob=0.6]` `p > f / _ j u` | Coda and register tonogenesis exact; latent backward recovers `*ʔ` (4/4 sound, $H = 2.000$ bits) and `*b a⁵⁵` ($H = 1.585$ bits); optional rule gives $H = 0.971$ bits |

: **Table 2.** Cross-family validation of *alteruphono* 2.0.0 (`bench/paper_eval.py`, supplemented by the Greek/Sanskrit chronology test in Section 4.2 and the PIE `*h₁` check in Section 4.3). Every backward and latent-backward query achieved 100% forward-verified soundness.

## Counterfeeding chains, underdetermined chronologies, and held-out induction

Polynesian historical phonology provides a clear test of counterfeeding orderings, merger ambiguity, and law induction. On a ten-cognate Proto-Polynesian to Hawaiian sample drawn from *POLLEX* [@greenhill2011], covering `*hala > ala` 'path', `*ʔuha > ua` 'rain', `*fale > hale` 'house', `*sala > hala` 'wrong', `*roŋo > lono` 'hear', `*taŋata > kanaka` 'person', `*mata > maka` 'eye', `*tapu > kapu` 'sacred', `*kai > ʔai` 'eat', and `*kutu > ʔuku` 'louse', the seven-law cascade of Section 3.1 derives all ten reflexes without exception. Historically, the early losses (`*h > ∅` in Proto-Nuclear-Polynesian and `*ʔ > ∅` in Central Eastern Polynesian) preceded the Hawaiian innovations (`*f, *s > h` and the Hawaiian drag chain `*k > ʔ` before `*t > k`) by centuries or millennia [@marck2000]. In a flat Proto-Polynesian to Hawaiian cascade, both losses stand in a formal counterfeeding relation to the later shifts: omitting them would either delete newly created `/h/` and `/ʔ/` or cause backward search on Hawaiian *hala* 'wrong' to admit unhistorical `*hala` and `*hara`.

Exhaustive chronology inference over all $7! = 5{,}040$ permutations finds 420 optimal orderings (Table 2) and establishes exactly four precedences: `h-loss < fs-debucc` (margin 2, counterfeeding on *house* and *wrong*), `glot-loss < k-glottal` (margin 2, counterfeeding on *eat* and *louse*), `k-glottal < t-velar` (margin 4: *eye*, *person*, and *sacred* show direct counterfeeding, while *louse* `*kutu > ʔuku` combines both `*k` and `*t`), and the transitive precedence `glot-loss < t-velar` (margin 2). All remaining 17 law pairs are reported as `undetermined`, showing how little of a complete chronological sequence a single-daughter cognate table decides without comparative subgrouping.

In the inverse direction, Hawaiian *hala* (`h a l a`) yields the four historically valid antecedents `*fala`, `*fara`, `*sala`, and `*sara` ($H = 2.000$ bits, `complete=True`), excluding `*hala` and `*hara`. Passing a uniform prior over those four forms forward via `derive_dist` collapses them onto `h a l a` with `0.0` bits of output entropy, illustrating the chain rule $H(f(X)) = H(X) - H(X \mid f(X))$: the two bits lost in the merger equal the posterior entropy of single-daughter inversion. In multi-daughter comparison, intersecting that set with a conservative sister such as Samoan *sala* collapses the 2.000-bit pre-image immediately to `*sala` (`0.0` bits).

Withholding `t > k` from the cascade and running `induce_laws` with a disjoint held-out partition (`["louse", "sacred", "hear"]`) demonstrates why out-of-sample evaluation is necessary during induction:

```python
>>> from alteruphono.derivation import Cascade, Law
>>> from alteruphono.chronology import infer_chronology
>>> from alteruphono.induction import induce_laws
>>> laws = [
...     Law("h > :null:", id="h-loss"), Law("ʔ > :null:", id="glot-loss"),
...     Law("k > ʔ", id="k-glottal"), Law("t > k", id="t-velar"),
...     Law("ŋ > n", id="ng-merge"), Law("f|s > h", id="fs-debucc"),
...     Law("r > l", id="r-lateral"),
... ]
>>> protos = {"path": "h a l a", "rain": "ʔ u h a", "eat": "k a i",
...           "person": "t a ŋ a t a", "house": "f a l e", "wrong": "s a l a",
...           "hear": "r o ŋ o", "eye": "m a t a", "sacred": "t a p u",
...           "louse": "k u t u"}
>>> reflexes = {"path": "a l a", "rain": "u a", "eat": "ʔ a i",
...             "person": "k a n a k a", "house": "h a l e", "wrong": "h a l a",
...             "hear": "l o n o", "eye": "m a k a", "sacred": "k a p u",
...             "louse": "ʔ u k u"}
>>> chron = infer_chronology(Cascade("ppn", laws), protos, reflexes)
>>> [(p.earlier, p.later, p.margin) for p in chron.precedences if p.status == "established"]
[('h-loss', 'fs-debucc', 2), ('glot-loss', 'k-glottal', 2), ('glot-loss', 't-velar', 2), ('k-glottal', 't-velar', 4)]
>>> cas6 = Cascade("ppn-6", [l for l in laws if l.id != "t-velar"])
>>> ind = induce_laws(cas6, protos, reflexes, held_out=["louse", "sacred", "hear"], place=True)
>>> [(c.law.rule, len(c.train.gained), len(c.held_out.gained), c.placement.tied) for c in ind.candidates[:3]]
[('t > k', 2, 2, (3, 4, 5, 6)), ('t > k / _ V', 2, 2, (3, 4, 5, 6)), ('t > k / _ E', 2, 1, (3, 4, 5, 6))]
```

The general law `t > k` gains both remaining training cognates (*eye*, *person*) and both remaining held-out cognates (*louse*, *sacred*), with zero regressions, and is placed strictly in slots 3 to 6 after `glot-loss` and `k-glottal`. By contrast, the narrower candidate `t > k / _ E` ties on training because the training items happen to contain only `*ta`, yet fails on held-out `*kutu > ʔuku`. Note that `E` matches `/a/` here because *CLTS* and *merkmal* follow the IPA chart in coding cardinal `[a]` as `open front`, even though `/a/` functions as a low central vowel in a five-vowel Polynesian system; this is a concrete reminder that phonetic-alphabet feature definitions can diverge from language-specific phonological classes [@mielke2008; @tresoldi2026merkmal] and must be checked whenever built-in classes such as `E` are used in front-vowel conditioning.

## Phonotactic domains, prosody, and locality

*Language-specific syllabification in Cusco Quechua.* In Cusco Quechua, coda stops lenite systematically, with the cascade below compressing `*p > ɸ > h/x` alongside `*k > x`, `*t > s`, and `*q > χ` [@adelaar2004; @mannheim1991]. Because Quechuan syllables conform to a `(C)V(C)` template with no complex medial onsets, medial stops before liquids or glides sit in coda position. Auditing these three coda laws against six attested forms (`*tʃakra` 'field', `*pukju` 'spring', `*rapra` 'wing', `*upja-` 'drink', `*ʎaqta` 'town', and `*utqa` 'fast') under the default maximal-onset syllabifier (`max_onset=3`) yields only 2/6 regular derivations (`ʎaqta > ʎaχta` and `utqa > usqa`, where the two voiceless stops form a sonority plateau of non-rising sonority) and flags `pk-coda` as idle because medial `/kr/`, `/kj/`, `/pr/`, and `/pj/` are parsed as onsets. Setting `max_onset=1` aligns syllabification with Quechuan phonotactics, raising regularity to 6/6 with zero idle laws:

```python
>>> from alteruphono.derivation import Cascade, Law, audit
>>> q_laws = [Law("p|k > x / _.coda", id="pk-coda"),
...           Law("t > s / _.coda", id="t-coda"),
...           Law("q > χ / _.coda", id="q-coda")]
>>> q_protos = {"field": "tʃ a k r a", "spring": "p u k j u", "wing": "r a p r a",
...             "drink": "u p j a", "town": "ʎ a q t a", "fast": "u t q a"}
>>> q_reflex = {k: {"cusco": v} for k, v in {
...     "field": "tʃ a x r a", "spring": "p u x j u", "wing": "r a x r a",
...     "drink": "u x j a", "town": "ʎ a χ t a", "fast": "u s q a"}.items()}
>>> for mo in (3, 1):
...     cs = {"cusco": Cascade(f"cusco-{mo}", q_laws, max_onset=mo)}
...     a = audit(q_protos, cs, q_reflex)
...     print(mo, round(a.regular_rate(), 3), a.idle_laws(cs)["cusco"])
3 0.333 ['pk-coda']
1 1.0 []
```

*Open-syllable stress conditioning in Tuscan.* As noted in Section 2.3, Tuscan open-syllable diphthongization [@maiden1995] affects stressed low-mid vowels only in open syllables. Writing stress on the vowel token and applying `ˈɛ > j ˈɛ / _.open.stressed` maps pre-diphthongization `*p ˈɛ d e` to `p j ˈɛ d e` (*piede*), while leaving closed stressed `*f ˈɛ r r o` (*ferro*) and unstressed `*p e d ˈo n e` (*pedone*) unchanged. Two formal subtleties merit explicit note. First, because the stress mark `ˈ` is written literally in the focus `ˈɛ`, `.stressed` is redundant on that focus (a class-based focus without `ˈ` is needed if the analyst wishes `.stressed` alone to do the filtering). Second, writing the geminate as two tokens (`r r`) closes the preceding syllable under the syllabifier, whereas encoding a geminate as a single long token (`rː`) would parse it as an onset and falsely trigger diphthongization.

*Local versus unbounded dissimilation and chronological sufficiency.* Non-local rules differ sharply in their locality domain. In Kikuyu [Gĩkũyũ, E51, a conservative seven-vowel Bantu language; @davy1982], Dahl's Law voices `/k/` across a single vowel before a following voiceless stop or affricate. In the schematic single-rule benchmark of Table 2 (`k > ɣ / _ V C[-voiced]`, which compresses historical dissimilation `*k > *g` with post-vocalic lenition `*g > ɣ` and uses `C[-voiced]` as an approximation, even though Kikuyu `/h/` `< *p` does not trigger Dahl's Law), the law derives `k e t e > ɣ e t e` (*gĩtĩ* 'chair', with orthographic *ĩ* = `/e/`), `k o t ɛ m a > ɣ o t ɛ m a` (*gũtema* 'to cut', *ũ* = `/o/`, *e* = `/ɛ/`), and the stem `k u t a > ɣ u t a` (attested in *maguta* 'fat/oil'), while leaving voiced-consonant controls such as `k o ɣ o ɾ a` (*kũgũra* 'to buy') unchanged; backward inversion on `ɣ o t ɛ m a` recovers `*kotɛma` alongside unchanged `ɣotɛma` (Table 2).

Genuinely unbounded dissimilation (`...`) is required by Grassmann's Law in Sanskrit and Ancient Greek [@grassmann1863; @collinge1985; @sihler1995]. In Sanskrit, `C[+aspirated] > @1[-aspirated] / _ ... C[+aspirated]` derives `*bʰ u dʰ a > b u dʰ a` 'wise, awake' and `*dʰ a dʰ aː t i > d a dʰ aː t i` 'places', leaves singly aspirated `bʰ a r a t i` untouched, and recovers `*bʰ u dʰ a` on inversion. Running `infer_chronology` on two classical Grassmann paradigms also shows how formal execution separates complete ordering arguments from under-specified fragments:

```python
>>> from alteruphono.derivation import Cascade, Law
>>> from alteruphono.chronology import infer_chronology
>>> grk = Cascade("greek", [
...     Law("{bʰ|dʰ|gʰ} > {pʰ|tʰ|kʰ}", id="devoice"),
...     Law("{pʰ|tʰ|kʰ} > {p|t|k} / _ s", id="deasp-s"),
...     Law("C[+aspirated] > @1[-aspirated] / _ ... C[+aspirated]", id="grassmann"),
... ])
>>> gc = infer_chronology(grk, {"nom": "dʰ r i gʰ s", "gen": "dʰ r i gʰ o s"},
...                       {"nom": "tʰ r i k s", "gen": "t r i kʰ o s"})
>>> [(p.earlier, p.later, p.status, p.margin) for p in gc.precedences]
[('devoice', 'deasp-s', 'established', 1), ('devoice', 'grassmann', 'established', 2), ('deasp-s', 'grassmann', 'established', 1)]
>>> skt = Cascade("sanskrit", [
...     Law("dʰ t > d dʰ", id="bartholomae"),
...     Law("C[+aspirated] > @1[-aspirated] / _ ... C[+aspirated]", id="grassmann"),
... ])
>>> sc = infer_chronology(skt, {"buddha": "bʰ u dʰ t a"}, {"buddha": "b u d dʰ a"})
>>> [(p.earlier, p.later, p.status, p.margin) for p in sc.precedences]
[('bartholomae', 'grassmann', 'undetermined', 0)]
```

In Greek, the nominative–genitive pair *thríx* / *trikhós* 'hair' (`*dʰrigʰ-s`, `*dʰrigʰ-ós`) forces all three precedences: devoicing feeds deaspiration before `/s/`, deaspiration before `/s/` bleeds Grassmann's Law in the nominative so that the initial aspirate survives (reversing them produces unattested `*tríx`), and devoicing precedes Grassmann's Law with margin 2 because reversing them deaspirates `*dʰ` to voiced `*d`, yielding unattested `*drikʰós` (the classical proof that Greek and Sanskrit Grassmann's Laws are independent innovations). In Sanskrit, by contrast, executing the two-law fragment on the participle *buddha-* 'awakened' (Proto-Indo-Iranian `*bʰudʰ-tá-`, from PIE `*bʰudʰ-tó-`) returns `undetermined`: under an unrestricted Grassmann rule, both orders yield `b u d dʰ a` (either `bʰudʰta > bʰuddʰa > buddʰa` or `bʰudʰta > budʰta > buddʰa`). Formal execution makes visible what the classical Sanskrit ordering argument actually depends on [@schindler1976]: establishing `bartholomae < grassmann` requires making explicit either pre-obstruent deaspiration alongside a form such as *bhutsú* (`< *bʰudʰ-sú`, mirroring Greek `deasp-s`), or an onset restriction on Grassmann's Law, together with comparative evidence from Iranian (where Avestan shows Bartholomae's Law without Grassmann's Law).

## Vanished segments, opaque boundaries, and Garde's asymmetry

In a progressive Proto-Indo-European laryngeal fragment [@saussure1879; @kurylowicz1927; @fortson2010] comprising `e > a / h₂ _`, `e > o / h₃ _`, compensatory lengthening `V > @1[+long] / _ h₁|h₂|h₃ C`, and laryngeal loss `h₁|h₂|h₃ > :null:`, inverting `a k` with `allow_latents=True, max_latents=1` recovers schematic `*h₂ e k` (representing PIE `*h₂eḱ-` 'sharp') alongside inherited `*a k` ($H = 1.000$ bit). Inverting `e s` (from `*h₁es-` 'be'), by contrast, returns only `e s` ($H = 0.000$ bits): although `h₁` is syntactically active in the cascade through `comp-len`, removing `h₁` from `*h₁ e s` leaves every earlier law's output unchanged, so counterfactual trace licensing refuses to invent an unconstrained laryngeal. Indo-Europeanists do recover `*h₁` in `*h₁es-`, of course, through paradigmatic and comparative evidence outside single-daughter phonological inversion (such as Greek prothetic vowels in zero-grade Mycenaean *e-e-si* and Homeric *éasi*, Vedic augment lengthening *ā́sa* `< *e-h₁es-`, and PIE root-structure constraints).

The same counterfactual test governs vanished morpheme boundaries. In Old Latin, intervocalic rhotacism (`s > r / V _ V`, compressing intermediate `*z`) with `block_morpheme=True` followed by boundary fusion (`+ > :null:`) excludes monomorphemic `*d eː s i n oː` when inverting Classical Latin *dēsinō* 'cease' and returns both `d eː + s i n oː` and `d eː s + i n oː` ($H = 1.000$ bit):

```python
>>> from alteruphono.derivation import Cascade, Law
>>> pie = Cascade("pie", [
...     Law("e > a / h₂ _", id="col2"), Law("e > o / h₃ _", id="col3"),
...     Law("V > @1[+long] / _ h₁|h₂|h₃ C", id="comp-len"),
...     Law("h₁|h₂|h₃ > :null:", id="loss"),
... ])
>>> for ref in ("a k", "e s"):
...     p = pie.antecedents_prob(ref, allow_latents=True, max_latents=1, limit=32)
...     print(ref, sorted(" ".join(f) for f in p.probs), round(p.entropy, 3))
a k ['a k', 'h₂ e k'] 1.0
e s ['e s'] 0.0
>>> lat = Cascade("old-latin", [
...     Law("s > r / V _ V", id="rhotacism", block_morpheme=True),
...     Law("+ > :null:", id="fuse"),
... ])
>>> pl = lat.antecedents_prob("d eː s i n oː", allow_latents=True, max_latents=1, limit=32)
>>> sorted(" ".join(f) for f in pl.probs), round(pl.entropy, 3)
(['d eː + s i n oː', 'd eː s + i n oː'], 1.0)
```

Note that phonological inversion can prove that *some* boundary must interrupt the `V s V` sequence if rhotacism was active, yet it cannot know that Latin segmented the verb as `dē- + sinō` rather than `dēs + inō`, nor can it adjudicate between boundary blocking, post-rhotacism compounding, and analogical recomposition from simplex *sinō* [@sihler1995; @weiss2020].

A third test comes from a schematic six-law East/Southeast Asian cascade drawing on Austroasiatic coda tonogenesis [@haudricourt1954a; @matisoff1973] and Old-to-Middle Chinese tonogenesis and register split [@haudricourt1954b; @norman1988; @baxter2014] (where coda `*-h` itself continues earlier `*-s`). In this benchmark, coda tonogenesis (`V > @1[+rising] / _ ʔ`, `V > @1[+falling] / _ h`, followed by `ʔ|h > :null:`) and voicing-conditioned Yin/Yang register split (`V[+tone_55] > @1[+tone_21] / C[+voiced] _`) with obstruent devoicing (`{b|d|g} > {p|t|k}`) are encoded in separate tonal feature namespaces [`+rising`/`+falling` versus Chao `+tone_55`/`+tone_21`; @chao1930] so that both mechanisms are exercised independently rather than feeding one another as in full historical tonogenesis. Trace-licensed backward search on rising-tone `p ǎ` recovers vanished `*ʔ` across voiceless and voiced onsets (`['b a ʔ', 'b ǎ', 'p a ʔ', 'p ǎ']`), while register inversion on `p a²¹` returns `['b a²¹', 'b a⁵⁵', 'p a²¹']` (Table 2). The latter result also illustrates the role of proto-inventory constraints (Section 2.2): because stage-0 search is unconstrained over IPA, it admits pre-split `*b a²¹` and `*p a²¹`, whereas imposing an unsplit stage-0 inventory collapses `1.585` bits directly to `0.0` bits (`*b a⁵⁵`). Appending a stylized optional labiodentalization (`p > f / _ j u`, `optional=True, prob=0.6`) illustrates single-rule branching ($P(\text{f j u}) = 0.60$, $P(\text{p j u}) = 0.40$; Table 2), whereas correlated multi-rule *wén/bái* strata require deterministic `only`/`unless` tags (Section 2.4).

## Diachronic directionality, telescoping, and catalogue biases

In @tresoldi2026merkmal, segment dissimilarity is symmetric and static, leaving directional change likelihood to diachronic models. Table 3 evaluates eight diagnostic rules in *alteruphono* 2.0.0, comparing *merkmal*'s symmetric `descriptive` dissimilarity ($d$) and feature-label delta ($\Delta$), *alteruphono*'s prior-only `diagnose_rule`, and empirically shifted scores updated with a locally compiled multinomial log-rate `ChangeModel` pack fitted on 617 structured sound-change observations across 52 broad lineages from the author's ongoing Comparative Modelling of Sound Change (`cms`) catalogue [@tresoldi2026talk].

| Rule | *merkmal* $d$ | $\Delta$ | Dir. | Telescoped (suggested path) | Prior score | Prior $H$ (bits) | Empirical $\eta$ | Shifted score | Shifted $H$ (bits) |
| --- | ---: | ---: | ---: | --- | ---: | ---: | ---: | ---: | ---: |
| `p > b / V _ V` | 0.143 | 2 | $+1$ | No | 0.859 | 0.587 | $-1.260$ | 0.797 | 0.728 |
| `b > p / V _ V` | 0.143 | 2 | $-1$ | No | 0.427 | 0.985 | $-1.543$ | 0.303 | 0.885 |
| `s > h / _ #` | 0.343 | 3 | $+1$ | No | 0.746 | 0.817 | $-1.243$ | 0.655 | 0.929 |
| `e > a` | 0.150 | 2 | $0$ | No | 0.608 | 0.966 | $-1.502$ | 0.478 | 0.999 |
| `k > tʃ / _ i` | 0.500 | 5 | $+1$ | Yes (high feature delta) | 0.231 | 0.781 | $-3.461$ | 0.082 | 0.410 |
| `k > s / _ i` | 0.552 | 5 | $+1$ | Yes (`k > tʃ > s`) | 0.210 | 0.741 | $-2.135$ | 0.112 | 0.505 |
| `p > h` | 0.500 | 4 | $+1$ | Yes (`p > f > h`) | 0.198 | 0.718 | $-0.378$ | 0.178 | 0.675 |
| `v > p` | 0.514 | 6 | $-1$ | Yes (high feature delta) | 0.017 | 0.127 | $-3.001$ | 0.006 | 0.054 |

: **Table 3.** Rule naturalness, telescoping, and Bernoulli ambiguity diagnostics (`diagnose_rule`), comparing symmetric *merkmal* dissimilarity ($d$), feature-label delta ($\Delta$), prior-only heuristic scores, and empirically shifted scores updated with a 52-lineage `cms` `ChangeModel` pack (multinomial log-rate $\eta$ relative to segment retention $\eta = 0$).

In terms of prior diagnostics, Table 3 illustrates both useful symmetry breaking and an important modelling limitation. Intervocalic voicing (`p > b / V _ V`) and intervocalic devoicing (`b > p / V _ V`) share identical *merkmal* dissimilarity yet separate cleanly under both the typological prior and the empirical shift. Likewise, final debuccalization (`s > h / _ #`) spans more than twice the feature distance of `b > p / V _ V` yet scores much higher, and telescoping detection flags `p > h` and `k > s / _ i` with explicit intermediate paths while marking unconditioned vowel lowering (`e > a`) as borderline and obstruent fortition (`v > p`) as implausible. At the same time, Table 3 exposes a clear ranking inversion: typologically common velar palatalization (`k > tʃ / _ i`) scores below intervocalic devoicing (`b > p / V _ V`) under both prior and shifted scores. The mechanism is structural: *merkmal*'s `descriptive` labels encode palatalization, affrication, and sibilancy across five tags (reflecting intermediate `k > kʲ > tʃ`), so the composite logit penalizes `k > tʃ` three times for the same multi-label step (through $d$, $\Delta$, and the telescoping term), conflating multi-stage phonetic compression with diachronic implausibility.

The empirical column reveals two further diagnostics of the underlying catalogue and model specification. Because `ap_model_eta` scores every change against segment retention ($\eta = 0$) rather than centering against a baseline change rate, all eight $\eta$ values are negative and shift every score downward, even for textbook intervocalic voicing (`p > b / V _ V`). Within that negative range, telescoped `p > h` attains the least negative empirical log-rate (`-0.378`), not because labial stops jump directly to glottal fricatives in a single phonetic step, but because historical grammars routinely report macro-correspondences such as `*p > h` without documenting intermediate fricative stages. Conversely, `k > tʃ / _ i` receives a lower empirical rate (`-3.461`) than `k > s / _ i` (`-2.135`) owing to sparse coverage of specific palatalization targets in a 617-observation sample. Keeping the prior fields (`direction`, `likely_telescoped`, $d$, $\Delta$) and empirical $\eta$ separate allows the linguist to inspect both the heuristic's compromises and the reporting biases of the diachronic catalogue rather than trusting a single composite score.

## Throughput and verification

Because dataset-level operations such as exhaustive relative chronology over $n!$ permutations, candidate placement during law induction, and future phylogenetic inference invoke sound-change evaluation inside tight inner loops, low per-call latency is a practical requirement. Table 4 reports microbenchmarks from `build/bench_engine` and `bench/paper_eval.py` (GCC 14.2 `-O3`, Linux x86\_64, averaged over five runs), including an 84-law Latin-to-Spanish cascade formalized from @penny2002 as a large-cascade throughput stress-test. Note that whereas Sections 4.1 to 4.3 use small, curated diagnostic datasets to verify individual phonological mechanisms, auditing regularity and assembling a sourced exceptions ledger on realistic Romance corpora belongs to downstream comparative work (Section 2.5).

| Operation | Benchmark scope | Latency (mean $\pm$ SD) |
| --- | --- | ---: |
| C99 `ap_forward` | 801 rules $\times$ 20,000 word pairs (mean length 8.9) | 0.210 $\pm$ 0.003 µs |
| C99 `ap_backward` | 2,000 word pairs (forward-verified) | 1.028 $\pm$ 0.030 µs |
| C99 `ap_rule_parse` | 801 catalogue rules | 1.947 $\pm$ 0.866 µs |
| C99 `ap_parse_sequence` | 801 catalogue sequences | 1.510 $\pm$ 0.657 µs |
| Python `forward()` (Stable ABI) | 5,000 calls (`p > b / V _ V`) | 1.972 $\pm$ 0.529 µs |
| 84-law Latin $\to$ Spanish [@penny2002] | 100 full multi-law derivations | 24–38 ms *(typical range)* |

: **Table 4.** Throughput microbenchmarks of *alteruphono* 2.0.0 (`build/bench_engine` and `bench/paper_eval.py`, five runs on Linux x86\_64, GCC 14.2 `-O3`; the 84-law Latin-to-Spanish row reports the typical range across runs).

Cross-binding agreement is verified automatically across the C99 core, CLI, Python, R, and WebAssembly layers: 14 C99 test suites (including native tests of all 21 WebAssembly entry points) build warning-free under strict C99 compiler checks and memory sanitizers with GCC and Clang, golden fixture tables check cross-binding parity, and the Python test suite includes an automated harness executing all 33 code blocks of the seven-chapter linguist handbook (`docs/handbook/`) while asserting zero unexpected featureless-grapheme misfires.

# Conclusions

*alteruphono* 2.0.0 turns historical sound-change hypotheses into executable, reversible, and probabilistic formal objects over a versioned phonological feature layer. By separating static segment representation in *merkmal* from contextual, directional, ordered change in a portable C99 core, the library allows historical linguists to test derivations, audit idle laws, distinguish forced chronological precedences from undetermined ones, quantify merger and latent-segment ambiguity in bits of entropy, validate induced laws on held-out cognates, and inspect typological and empirical diagnostics across C, Python, CLI, browser-based WebAssembly, and core R environments.

The purpose of this work is neither to propose a universal formalism for phonological change nor to automate the comparative method, both of which remain outside the reach of any rewrite engine. As the case studies in Section 4 show, formal execution is most informative where it brings hidden assumptions and evidential limits into view: where a maximal-onset default leaves a Quechuan law idle, where *CLTS*'s phonetic coding of `[a]` affects a front-vowel class, where Sanskrit *buddha-* alone leaves an ordering undetermined until pre-obstruent deaspiration or onset conditioning is stated, where trace-free Proto-Indo-European `*h₁` resists single-daughter inversion, where phonological blocking in Latin *dēsinō* leaves morphological segmentation unresolved, or where an empirical catalogue reflects the telescoping habits of reference grammars. Within a broader computational historical-linguistics architecture [@tresoldi2026talk], future work proceeds in two directions: expanding cross-linguistic diachronic catalogues to calibrate context-sensitive change-rate models while accounting for reporting bias, and embedding *alteruphono*'s operators inside tree-aware comparative systems that reason jointly over correspondence sets, exceptions ledgers, proto-forms, sound laws, and relative chronologies across entire language families.

# Back matter {.unnumbered}

**Supplementary Materials:** A seven-chapter linguist-oriented handbook with 33 automatically verified executable examples covering regularity, prosody, relative chronology, mergers, optional and stratified change, morphology and vanished segments, and naturalness and induction is distributed in the repository (`docs/handbook/`).

**Author Contributions:** T.T. is the sole author and is responsible for conceptualization, methodology, software, validation, formal analysis, data curation, writing—original draft preparation, and writing—review and editing. The author has read and agreed to the published version of the manuscript.

**Funding:** In earlier phases of this computational historical linguistics programme, foundational work was supported by the project Computer-Assisted Language Comparison (CALC; PI: Johann-Mattis List), European Research Council (ERC Starting Grant 715618), and by Cultural Evolution of Texts (PI: Michael Dunn), Riksbankens Jubileumsfond (grant MXM19-1087:1).

**Data Availability Statement:** The *alteruphono* 2.0.0 source code, C99 library, Python and R bindings, CLI, WebAssembly workbench, seven-chapter handbook, and reproducible evaluation script (`bench/paper_eval.py`) are openly available at https://github.com/tresoldi/alteruphono under the MIT licence (with bundled *merkmal* and *CLTS* feature tables under CC BY 4.0); a Zenodo archival snapshot will be minted upon final release. *POLLEX* Proto-Polynesian forms follow @greenhill2011.

**Use of AI tools and verification:** During the preparation of this software release and manuscript, the author used AI coding assistants (Claude Code, Anthropic; Antigravity, Google) to assist with C99 implementation, binding tests, handbook drafting, and manuscript revision. All generated code was checked by the C99 and Python test suites, strict compiler and sanitizer builds, golden cross-binding fixtures, and automated execution of every handbook and manuscript code example, while deterministic evaluation metrics and prior diagnostic numbers were generated directly by `bench/paper_eval.py`. The author reviewed, tested, and edited all code and text and takes full responsibility for the content of this publication.

**Acknowledgments:** The author thanks colleagues at the Department of Linguistics and Philology, Uppsala University, and collaborators in the *CLTS* and CALC communities for discussions on phonological transcription, sound-change formalism, and computational reconstruction.

**Conflicts of Interest:** The author is the author of *merkmal* and one of the authors of *CLTS* (*pyclts*), on which *alteruphono*'s feature layer depends. The author declares no other conflicts of interest.

# Appendix A. Rule grammar, trace licensing, and diagnostic model {.unnumbered}

## A.1 Rule grammar, built-in classes, and cascade directives

Each sound law in *alteruphono* adheres to the following grammar implemented in `src/parser.c` (whitespace separates items within sequences, while `"_"` and `syll_pred*` are concatenated without intervening whitespace, e.g., `_.open.stressed`):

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

Choice (`a|b`) and negation (`!`) are permitted in focus and context positions and rejected in replacements (`AP_ERR_PARSE`), whereas `parallel_set` (`{a|b}`) aligns ordered alternatives between focus and replacement.

Built-in sound classes (`resources/classes.tsv` / `src/generated/compat1x.c`) resolve over *merkmal*'s `descriptive` labels: `A` (`affricate`), `B` (`vowel,back`), `C` (`consonant`), `CV` (`consonant,voiced`), `E` (`vowel,front`), `F` (`fricative`), `H` (`glottal`), `K` (`velar`), `L` (`lateral`), `N` (`consonant,nasal`), `P` (`bilabial`), `Q` (`uvular`), `R` (`consonant,-stop`), `S` (`stop`), `SV` (`stop,voiced`), `SVL` (`stop,voiceless`), `V` (`vowel`), `VN` (`vowel,nasalized`), and `VL` (`vowel,long`).

In the WebAssembly text format (`web/alteruphono_wasm.c`), cascades also accept `@max_onset N` (or `[max-onset=N]`) and combinable per-law prefixes `[id=NAME]`, `[block-morpheme]`, `[optional]`, `[sporadic]`, `[prob=p]`, `[only=t1,t2]`, `[unless=t1,t2]`, and `[except=t1,t2]`, disambiguated from phonological feature bundles such as `[voiceless]` by directive-keyword matching. Note also that while Python, `ap_induce`, and WebAssembly align residue with a Needleman–Wunsch gap penalty of `0.55`, the native C99 command-line `check` subcommand defaults to `1.0`.

## A.2 Counterfactual trace-licensing algorithm

Let $\mathcal{C} = (\ell_1, \dots, \ell_m)$ be a cascade. In `src/derivation.c` (`ap_cascade_antecedents_latent`), latent recovery proceeds in two stages during backward traversal from stage $m$ down to stage $0$.

In the first stage (syntactic pre-filter and pending insertion), at any law $\ell_d$ containing a single-segment context-free deletion $z > \text{:null:}$, the engine checks whether at least one earlier active law $\ell_e$ ($e < d$) syntactically references or could match $z$ (or is `+`-sensitive when $z = \text{`+'}$). If so, up to the remaining budget of `max_latents` insertions, $z$ is inserted into interior slots of the current form $w$ and tagged pending (`pend[pos] = 1`).

In the second stage (unified counterfactual discharge), when inverting an earlier law $\ell_e$ ($e < d$) from current form `cur` to a backward proposal `prop`, each pending slot $p$ in `cur` is aligned to its corresponding position $q$ in `prop`. The pending tag is discharged (licensed) if and only if either $\ell_e$ directly produced position $p$ (`q == -1`) or removing the inserted symbol changes $\ell_e$'s forward output:

$$\ell_e(\mathrm{prop} \setminus \{q\}) \neq \mathrm{cur} \setminus \{p\}.$$

Candidates reaching stage $0$ with any un-discharged pending mark are discarded, so an inert insertion such as `*h₂ a k` before `e > a / h₂ _` is rejected because removing `h₂` leaves `a k` unchanged. Every surviving candidate is then verified forward through the entire cascade $\mathcal{C}$ against the target reflex.

## A.3 Heuristic naturalness score, empirical shift, and Bernoulli ambiguity

For a concrete single-segment substitution $a > b$ with *merkmal* dissimilarity $d \in [0, 1]$ (omitting the $-2.40\,d$ term when *merkmal* marks $a$ and $b$ incomparable), feature-label symmetric difference $\Delta$, directionality $\mathrm{dir} \in \{-1, 0, +1\}$, context indicator $c \in \{0, 1\}$, and telescoping indicator $t \in \{0, 1\}$, `ap_diagnose_rule` (`src/diagnose.c`) computes the prior logit:

$$\ell_0 = 0.80 - 2.40\,d - 0.25\,\max(0, \Delta - 2) + \begin{cases} +0.90 & \text{if } \mathrm{dir} = +1 \\ -1.20 & \text{if } \mathrm{dir} = -1 \\ 0 & \text{if } \mathrm{dir} = 0 \end{cases} + 0.45\,c - 1.40\,t.$$

Separate base logits apply to concrete deletions ($\ell_0 = -0.35 + 0.40\,c$ for voiceless oral stops; $1.05 + 0.35\,c$ for all other concrete deletions), insertions ($\ell_0 = -0.20 + 0.65\,c$), and uninstantiated class rules ($\ell_0 = 0.55 + 0.45\,c$). When an empirical `ap_model` is supplied for a concrete substitution or deletion, its context-conditioned multinomial log-rate predictor $\eta(b \mid a, L, R)$ relative to retention ($\eta(a) = 0$) shifts the logit conservatively as $\ell = \ell_0 + 0.35\,\eta$. Finally,

$$P(\text{natural}) = \frac{1}{1 + e^{-\ell}}, \qquad H(P) = -P\log_2 P - (1 - P)\log_2(1 - P) \in [0, 1]\;\text{bits}.$$

# References {.unnumbered}

::: {#refs}
:::
