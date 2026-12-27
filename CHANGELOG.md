# Changelog

All notable changes to AlteruPhono will be documented in this file.

## [2.0.0] - 2026-12-27

### Publication-ready linguistic calculus: non-local `...`, syllable predicates, diagnostics, probabilistic cascades & cross-family showcases
- **Non-local `...` contexts, syllable openness/stress predicates & tonogenesis backward recovery:**
  added variable-span non-local wildcard `...` (`!(#|+)*`) in forward and
  verified backward (Grassmann's Law, Dahl's Law, liquid dissimilation,
  long-distance vowel harmony; respects `AP_LAW_BLOCK_MORPHEME` `+` boundaries),
  bitmask syllable predicates (`_.open`, `_.closed`, `_.stressed`,
  `_.unstressed`, and dot-joined compounds such as `_.open.stressed`), and
  antecedent category restoration in `uncarry()` enabling clean backward
  recovery of Yin/Yang voicing register splits alongside trace-licensed coda
  tonogenesis (`tests/c/test_nonlocal_syllable_tone.c`,
  `tests/test_nonlocal_syllable_tone.py`).
- **Rule naturalness, telescoping & uncertainty diagnostics (`ap_diagnose_rule`):**
  implemented `src/diagnose.c` combining `merkmal` feature distance, label delta,
  typological directionality, phonetic telescoping detection with suggested
  intermediate stages (`p > f > h`, `k > tʃ > s`), calibrated `naturalness_prob`,
  binary Shannon uncertainty `H(P)`, and optional Bayesian logit updating from
  empirical `ap_model` (`cms`) packs; exposed in Python (`diagnose_rule`), CLI
  (`alteruphono diagnose`), and WASM (`alteruphono_diagnose_rule`).
- **Probabilistic, optional & sporadic rules with uncertain distributions:**
  added `AP_LAW_OPTIONAL`, `AP_LAW_SPORADIC`, `ap_cascade_set_law_prob`,
  `ap_form_dist`, `ap_cascade_derive_prob`, `ap_cascade_derive_dist` (uncertain
  polymorphic inputs), and `ap_cascade_antecedents_prob` (exact likelihood
  posterior scoring + Shannon entropy over verified and trace-licensed latent
  antecedents), exposed via `Law(optional=..., sporadic=..., prob=...)`,
  `FormDistribution`, `Cascade.derive_prob()`, `Cascade.derive_dist()`, and
  `Cascade.antecedents_prob()`.
- **Cross-family showcase suite & reproducible evaluation (`bench/paper_eval.py`,
  `docs/PAPER_EVAL.md`):** validated across Oceanic (Proto-Polynesian → Hawaiian
  chain shift + merger entropy), Niger-Congo (Proto-Bantu → Kikuyu Dahl's Law +
  spirantization), Sino-Tibetan (tonogenesis + register split + optional
  *wen/bai* doublets), and Indo-European (PIE laryngeals + Italian
  `_.open.stressed` + 84-law Latin → Spanish `v2`), with 100% forward-verified
  soundness and `--latex` table export.

### Engine completion & scope separation: morpheme-boundary blocking, trace-licensed latent backward, and extraction of `comparative/` to `historia`
- **Morpheme-boundary blocking (`AP_LAW_BLOCK_MORPHEME`):** added
  `ap_cascade_set_law_flags` / `ap_cascade_law_flags` in `include/alteruphono.h`
  and `src/derivation.c`, `Law(..., block_morpheme=True)` in Python, and
  `[block-morpheme]` rule directives in the C CLI, WASM, and R bindings. Laws
  with `AP_LAW_BLOCK_MORPHEME` treat `+` as an opaque boundary (blocking
  cross-morpheme sound changes and splitting syllabification domains in
  `src/match.c`).
- **Trace-licensed latent backward (`ap_cascade_antecedents_latent`):** added
  in `src/derivation.c`, exposed as `Cascade.antecedents(..., allow_latents=True,
  max_latents=2)` in Python, `alteruphono antecedents --latents N` in the C
  CLI, `alteruphono_antecedents_latent` in WASM, and `max_latents` in R.
  Restores vanished segments from context-free deletions (e.g. PIE laryngeals
  `h₁|h₂|h₃ > :null:` or fused boundaries `+ > :null:`) strictly where an
  earlier law counterfactually licenses each insertion, verified forward
  through the full cascade.
- **Real & simulated validation:** added `tests/c/test_latents_morphology.c`
  (PIE laryngeals, morphology-blocked voicing + fusion + chronology, opaque
  `+` syllabification, counterbleeding umlaut, and 120 simulated forms with
  100% forward soundness), `tests/test_latents_morphology.py` (150 simulated
  forms + CLI parity), WASM tests, and 18 cross-binding golden rows in
  `tests/golden/bindings.tsv`.
- **Scope separation (`alteruphono` = sound-change engine; `historia` =
  comparative method):** extracted `alteruphono/comparative/`, its unit tests,
  and `scripts/bench/reconstruction/` cleanly into the sibling C99-first
  `historia` repository (`../historia`), leaving `alteruphono` 2.0 focused
  exclusively on the sound-change calculus (forward, verified backward,
  trace-licensed latent backward, cascades, audit, relative chronology,
  residue law induction, and CMS replay).

### C99-first library architecture: C chronology/audit, C CLI, WASM, R package, and CMS bridge
- **C99 core (`include/alteruphono.h`, `src/chronology.c`, `src/induction.c`):**
  added `ap_reflex_table_get`, `ap_cascade_audit`, and `ap_chronology_infer`
  (exhaustive DFS + SplitMix64 local search + feeding/bleeding/counterfeeding/
  counterbleeding classification), exposed to Python via `python/_native.c`
  and verified against Python in `tests/c/test_chronology.c` and
  `tests/test_chronology_c_parity.py`.
- **User-facing C CLI (`tools/alteruphono_cli.c`):** builds the `alteruphono`
  executable (`--version`, `--json`, `forward`, `backward`, `validate`,
  `features`, `systems`, `derive`, `antecedents`, `check`, `apply-file`),
  retaining `alteruphono-cli` for existing parity tests.
- **WASM adapter & browser demo (`web/`):** 12 exported JSON entry points in
  `web/alteruphono_wasm.c` (including `alteruphono_replay_window` for CMS
  window replay), `web/build-wasm.sh`, `web/alteruphono.js`, and a minimal
  browser demo (`web/index.html`, `web/app.js`), verified natively by
  `tests/c/test_wasm_adapter.c`.
- **R package (`r/`, `tools/sync_r_sources.py`):** standalone C99-backed R
  package mirroring `merkmal`'s layout, with `tools/sync_r_sources.py` copying
  `alteruphono` + `merkmal` (`cc-by` profile) C sources into `r/src/` and
  generating `r/src/Makevars`.
- **Shared golden bindings (`tools/record_bindings.py`, `tests/golden/bindings.tsv`):**
  14 cross-binding golden rows verified across Python and the compiled C CLI.
- **CMS catalogue consumer/replay bridge (`alteruphono/cms_bridge.py`,
  `tests/test_cms_bridge.py`):** reads `cms-catalogue-v1` bundles and replays
  reviewed windows against `alteruphono` 2.0 + `merkmal` 1.0.0 without
  modifying `cms`'s pinned `runtime-lock.json`.

### Method version 5 (now the default): recurrent-head pooling, Gotoh affine gaps, and tone awareness
**A new method version, and the new default after Romance F2 and `probatio` P5 part 4.**
Versions 1–4 and explicit pre-v5 `ChangeCosts(presence=...)` /
`ChangeCosts(members="gap-free")` calls remain byte-identical to `2d135cd`.
Pre-registration committed before code (`0bd5ed0`): `docs/v2/bench/v5-prereg.md`.
Results (fresh seeds 5001–5010, Romance F2, and `probatio` P5 part 4):
`docs/v2/bench/v5-results.md`.
- `ChangeCosts.pooling` (new): `"legacy"` (versions 1–4) or `"recurrent"`
  (version 5). Only correspondences with `support >= min_support` act as group
  heads; fitting heads rank by `(-support, -present, -shared_env)`; conflicting
  ambiguous attachments stay singletons rather than being forced onto an
  arbitrary head; `"split"` merges require disjoint environments; the gap
  proto-agreement guard runs whenever `gaps > 0` (even alongside a split);
  sparse `"gap"`/`"split"` attachments are marked non-voting (`gap-sparse`,
  `split-sparse`); complementary merge slack uses `voter_support(small)`.
- `ChangeCosts.align` (new): `"linear"` (versions 1–4) or `"affine"`
  (version 5). Adds Gotoh 3-matrix affine-gap profile alignment (`gap_open=-1.5`,
  `gap_extend=-0.5`) and tone awareness (`is_tone()`, tone column label `"T"`,
  tone skipped for segment neighbours and `VK` cluster checks, distinct
  tone-vs-non-tone substitution/alignment penalties).
- Why it became the default: on Romance F2 (`E0`, `B1`, `B3`, `B4`, `B5`),
  `v5` improves on `v4` in all 5/5 configurations (zero harm) and beats
  column-by-column in all 4 blind runs; on `probatio` P5 part 4, `v5` beats
  `v4` on unseen real families (`−0.009 [−0.018, −0.001]`), improves tonal
  Bizic and Lalo (`−0.003`), beats column-by-column on 3/5 real families
  (`−0.007` unseen two), and runs 4–5× faster; on fresh synthetic seeds
  5001–5010, recurrent-head pooling beats column-by-column on `sparse`
  (`−0.0075` true, `−0.0065` UPGMA) and `v5` improves `deep-gain` (`−0.0087`
  true, `−0.0102` UPGMA) and `wide-sparse | upgma` (`−0.0279`).
- Pre-registered comparator `v5-blocks` (`ChangeCosts(presence="counted-blocks",
  members="gap-free", pooling="recurrent", align="affine")`) stays opt-in:
  it beats `v4` by `−0.024` across all five `probatio` real families (`−0.035`
  unseen two, beating `majority-form` on both primary and tone-free NED on
  unseen Tukanoan + Bizic) and in all 10 synthetic cells, but still regresses
  on inferred-tree Romance (`B5` `+0.026 [+0.001, +0.051]`).
- Deprecated legacy `alteruphono.comparative.reconstruction` and
  `alteruphono.comparative.analysis` (`DeprecationWarning`; scheduled for
  removal in 3.0 in favour of `correspondence` and `blind`).

### Method version 4 of the correspondence-set reconstruction: gap-free members kept, now the default (probatio P5, part 3)
**A new method version, and the new default.** Versions 1, 2 and 3 and the
alternatives A1 and A2 reproduce every earlier output byte for byte
(docs/v2/PARITY.md, N12); `version=2` gives the former default exactly.
Plan and maintainer's decisions: docs/v2/bench/gapfree-prereg.md (not
pre-registered: the maintainer waived it; the decisions were fixed before any
scoring). Results: docs/v2/bench/v4-results.md.
- Version 4 (`version=4`; `ChangeCosts(presence="counted",
  members="gap-free")`; now `ChangeCosts()`) is version 2 with one change: a
  correspondence with a segment in every language it attests is never sent
  to the gap by its set group's decision. When the group's proto-segment is
  the gap, such a member takes the proto-segment of its own attestations.
  The groups, their proto-segments and voters, and every other member are
  unchanged. Under versions 1 to 3 a member attached by the *missing*
  relation, which does not vote, could lose material that every language of
  its own set has (probatio's `h e v a` / `ʔ e v a`: empty under A1, `h e`
  under version 2).
- `ChangeCosts.members` (new): `"group"` (versions 1 to 3, A1, A2),
  `"gap-free"` (R1, version 4; it applies to any presence rule), and two
  measured alternatives, not versions: `"own-presence"` (R2: a member
  attached by the missing relation, or by a split that also differs from the
  head by a gap, decides presence from its own attestations) and
  `"at-formation"` (R3: such a member joins a head only if their own
  decisions on presence agree). `SetGroup.own` and `SetGroup.proto_of()`
  give a member's own proto-segment; `CorrespondenceAnalysis.column_proto()`
  reads it.
- Defaults: `ChangeCosts()` is version 4. A `presence` given alone keeps
  members `"group"`, so `ChangeCosts(presence="counted")` is still version 2
  and `ChangeCosts(presence="counted-languages")` still A1: every presence
  rule named as before means what it meant. `reconstruct_by_columns` is
  unchanged by `members` (each column is its own group).
- Why it became the default (the maintainer's rule, applied mechanically):
  no Romance run is measurably worse than version 2 (E0, B3, B4 identical on
  the scored sets; B1 and B5 +0.002, intervals [0.000, +0.005], one set),
  and on the new wide sparse synthetic family version 4 is measurably better
  (true tree −0.022 [−0.027, −0.019], UPGMA −0.003 [−0.005, −0.002]). On
  the synthetic deep families version 4 equals version 2 (no gap-free column
  is dropped there). On the seen Polynesian reflexes it restores 150 gap-free
  columns in 94 of 660 sets on the UPGMA tree.
- R2 and R3 are better than version 4 on the wide sparse family, but R3 is
  measurably worse than version 2 on Romance B1 (+0.016 [+0.005, +0.029]);
  both stay opt-in.
- Bench: `make_wide_sparse_family` in `deep_families.py` (the gain regime, a
  leaf lacking a word with probability 0.7); `romance_blind.py --members`;
  `v4_runs.py`.

### Empty proto-forms are refused, not returned (probatio P5, part 3)
**A guard, with no change to any non-empty output.** probatio found two empty
proto-forms: a two-language Polynesian set (`ʔ e v a` / `h e v a`) under the
alternative A1 on its UPGMA tree, and one simulated set under version 3.
Diagnosis: docs/v2/bench/empty-forms-diagnosis.md.
- `reconstruct_by_correspondences` no longer returns a proto-form with no
  segment. By default it raises `EmptyProtoFormError` (a `ValueError`, in
  `alteruphono.comparative`) with a note naming the group, as the other
  per-group errors do; with `on_error="record"` the group is recorded in
  `errors` ("the presence rule ... removed every column") and has no
  proto-form. Its columns were pooled and voted as before, so every other
  group's output is unchanged. `reconstruct_by_columns` raises the same error
  where its output would be empty.
- The cause, not fixed here: a correspondence attached to a set group by the
  *missing* relation takes the group's decision without voting, so a column
  with material in every language of its own set can be sent to the gap by a
  head that is a column of other, longer forms. This happens in every version,
  the default included (on the Polynesian reflexes, version 2 drops 150 such
  columns in 94 of 660 sets on the UPGMA tree); only when it takes every
  column is the output empty. A second, rarer cause: a group with no column
  in which every language has a segment, under a rule that sends every tie to
  the gap (A2). Changing which columns are dropped would change version 2's
  default output: a draft pre-registration for the maintainer is in
  docs/v2/bench/gapfree-prereg.md.
- Checked (docs/v2/PARITY.md, N11): under versions 1, 2, 3, A1 and A2, every
  output that had a segment is identical on the F2 Romance bench, the
  synthetic deep families and the seen Polynesian and Lalo reflexes; only the
  formerly empty outputs change. None of version 1, 2 or 3 was empty on these
  benches.
- Bench: `empty_forms_diagnosis.py`, `empty_forms_guard_check.py`,
  `v3_a1_disagreement.py`.

### Method version 3 of the correspondence-set reconstruction: tied blocks to the gap (probatio P5, part 2)
**A new method version, opt-in: the default stays version 2, and no default
result changes.** Versions 1 and 2 reproduce every earlier output byte for
byte (docs/v2/PARITY.md, N10). Diagnosis, pre-registration (committed alone
before the code existed) and results: docs/v2/bench/v3-diagnosis.md,
v3-prereg.md, v3-results.md.
- Version 3 (`version=3`, `ChangeCosts(presence="counted-blocks")`) changes
  only version 2's tie between keeping and dropping a proto-segment. A tie in
  a single column still keeps it; a column in a *block* (an adjacent column
  with material in exactly the same languages, some language present having
  the gap) is read as a morpheme gained or lost whole, and its tie goes to the
  gap. A set group's tie is decided by its attestations, single against in a
  block. `block_columns()` in `alteruphono.comparative.correspondence`.
- `boundaries=True` (version 3 only; an error otherwise) on
  `reconstruct_by_correspondences` and `reconstruct_by_columns`: `+` in the
  forms is read as a morpheme boundary of that language's form, removed before
  alignment, and a block is material that is a whole morpheme in every
  language having it. No morpheme of one language is compared with another's.
- The two pre-registered alternatives, scored beside and never defaults:
  `presence="counted-languages"` (a tie keeps the segment iff at least half
  the languages present have it) and `"counted-gap"` (every tie to the gap,
  as before).
- Scored: on synthetic deep families version 3 is better than version 2 in
  five of six configurations and worse in none (UPGMA, both regimes, −0.011
  [−0.014, −0.009]), and shorter in all six; on the seen Polynesian and Lalo
  reflexes it brings UPGMA forms close to the median reflex length. On the F2
  Romance bench it is measurably worse on the inferred binary trees (UPGMA
  0.332 → 0.360, feature tree 0.309 → 0.337): French and Portuguese lose
  adjacent inherited segments together, which adjacency reads as a block. By
  the pre-registered rule version 2 stays the default. 64 of 88 expectations
  hold; the 24 failures are reported in full.
- Pooling (sets against columns) was worse than columns even on a family built
  for it; the guide now says pooling is kept for its set groups and reports,
  not for accuracy.
- The tree note's threshold under version 3 is 1, as under version 2.
- Bench: `v3_diagnosis.py`, `deep_families.py` (synthetic caterpillar
  families with gained morphemes, and a sparse pooling family),
  `tied_blocks.py` with `tied-blocks.json` (hand-built tied blocks, every
  rule's declared outputs), `v3_runs.py` (the declared runs and verdicts).

### Method version 2 of the correspondence-set reconstruction: presence counted (probatio items 1 and 7)
**A new method version, and the new default: reconstruction results change.**
Version 1 stays available and reproduces every earlier output byte for byte, on
every group with a language of the tree
(docs/v2/PARITY.md, N9). Diagnosis, pre-registration (committed alone before
the fix existed) and results: docs/v2/bench/long-forms-diagnosis.md,
long-forms-prereg.md, long-forms-results.md.
- Version 2: whether a column (or a set group) has a proto-segment is decided
  by counting gains and losses on the tree, each one change, a tie keeping the
  segment; the segment is then chosen as before (directional weighted
  parsimony among the attested segments, then the vote). Version 1 weighed the
  gap as one more Sankoff candidate, a gain costing 2.5 to 3.1 losses, so
  material in a minority of the daughters (on a star, over 2/7 of those
  present; on a tree, in a clade near the root) was reconstructed and forms ran
  long. `ChangeCosts.presence` (`"counted"`, the default; `"weighted"`, version
  1; `"counted-gap"`, ties to the gap, the alternative scored beside it) and
  `version=1|2` on `reconstruct_by_correspondences` and
  `reconstruct_by_columns`; `presence_changes()`, `versioned()`. Under version
  2 the tree note's threshold K is 1 for every segment.
- Scored on the F2 Romance bench (116 sets, against Proto-Romance): expert
  configuration 0.262 → 0.238 (−0.024 [−0.044, −0.006]), length − gold +0.46
  → −0.01; blind star 0.274 → 0.260, +0.28 → +0.04; UPGMA 0.337 → 0.332;
  star with inferred units 0.296 → 0.290. Worse nowhere, so, by the
  pre-registered rule, version 2 became the default. 31 of 36 expectations
  hold; the five failures are reported in full.
- The F2 bench run without options now gives version 2 (sets 0.238, 36
  exact); `romance_blind.py --presence weighted` gives F2's numbers, and
  `blind_runs.py` passes it, so item 2's runs are unchanged.
- Fix, in both versions: a group with forms but none in a language of the
  tree is an error (raised, or recorded with `on_error="record"`); it used to
  take the first set group's proto-segment and count in its support.
- `select_forms(groups, method="medoid"|"first")`: one form per language where
  a group gives several (the medoid by normalised edit distance), with the
  choices returned; the reconstruction refuses a list of forms with a
  `TypeError` that names it. Weight splitting was considered and rejected
  (results doc, item 7).
- Bench: `long_forms_diagnosis.py` (reflexes only), `minority_material.py`
  with `minority-material.json` (hand-built minority material, both versions'
  declared outputs), `long_forms_runs.py` (the twelve declared runs).

### Blind runs on the F2 Romance bench (probatio item 2)
Bench options only; the default bench results are unchanged (output files and
printed statistics byte-identical, with and without `--drop-particle` and
Collatinus). Expectations committed before any blind run was scored:
docs/v2/bench/romance-blind-expectations.md; results:
docs/v2/bench/romance-blind-results.md.
- `romance_blind.py reconstruct --tree expert|upgma|feature|star --units
  expert|infer|none [--run-info]`: the expert tree or one inferred with
  `infer_tree`, and the declared units, none, or those `infer_units` finds with
  its committed defaults; `--run-info` writes the tree, the units and the tree
  note to `run.json`.
- `score.py --per-set`: per-set distances and lengths in `per_set.jsonl`.
- `blind_runs.py`: the nine declared runs, paired bootstrap intervals (10,000
  resamples, seed 20261224) and the verdicts, as an aggregate report in the
  git-ignored output directory.
- Finding: the star tree without units keeps 89% [70%, 112%] of E0's gain over
  majority, the star with inferred units (the primary blind run) 69% [42%, 95%];
  the expert tree adds nothing measurable, the expert units 0.014 NED; UPGMA
  with inferred units is no better than majority. No reconstruction default
  changed.

### Blind trees and inferred units for the correspondence-set reconstruction
New options for a caller without an expert tree or expert units; no change to
default results (docs/v2/PARITY.md, N8). Design stated before any run:
docs/v2/bench/reconstruction-trees-units-design.md.
- `infer_tree(form_groups, method="upgma", distance="ned")`: a rooted tree in the
  format the reconstruction functions take, from the mean normalised edit
  distance of the languages' forms over the groups they share (`plain_form()`
  tokenisation), or a merkmal feature-weighted edit distance (`"feature"`);
  `method="star"` returns the flat tree. A convenience, not phylogenetic
  inference; missing pairs, singleton languages and ties are handled by stated
  rules (docs/guide.md 7.6). Also `form_distance()`, `language_distances()`.
- `CorrespondenceAnalysis.tree_note` (`TreeNote`) and `TreeShapeWarning`: what
  the tree's shape did to segments found in one language only. With s sister
  clades on a leaf's root path, a lone vowel is reconstructed when 0.8 s < 2.0
  (s ≤ 2) under the default costs; the note counts the lone columns, those kept,
  and those kept by the tree's arithmetic where a star tree's would drop them;
  the warning is issued when that count is above zero (never on a star tree).
  The reconstruction is unchanged. On the F2 Romance bench's expert tree it
  fires (55 such segments, Italian 35, Romanian 20); the bench's output files
  and printed statistics are unchanged.
- `infer_units(form_groups, min_count=3, min_share=2/3)`, `unit_candidates()`,
  `apply_units()`, and `units=` (a mapping or `"infer"`) on
  `reconstruct_by_correspondences`, recorded in `CorrespondenceAnalysis.units`:
  adjacent pairs that recur in at least 3 groups and line up against a single
  segment in at least 2/3 of them; thresholds fixed in advance, not fitted.
  Units are inferred only when asked.

### Engineering for probatio: pip install, version_info, plain output, per-group errors
These are engineering changes with no change to results: no engine output, no
induction result and no reconstruction changes (docs/v2/PARITY.md, N7).
- `pip install .` and `pip install -e .` work, from a fresh checkout beside
  merkmal or with `AP_MERKMAL_SOURCE_DIR`. setuptools refused the absolute paths
  setup.py gave merkmal's C sources; setup.py now mirrors merkmal's `include/` and
  `src/` into `build/merkmal-sources/` (changed files only, times kept; files
  merkmal no longer has are removed) and compiles them by relative path.
  `python setup.py build_ext --inplace` works as before.
  `scripts/check_pip_install.sh` installs a fresh clone of HEAD four ways in
  throwaway venvs and runs the Python tests against each install;
  A CI workflow to run it on Python 3.12 and 3.13 is written but not committed: this session cannot push workflow files, so it awaits the maintainer.
- `alteruphono.version_info()`: alteruphono's version and ABI, the commit the
  extension was built from (recorded by setup.py in a generated header the
  extension depends on; `-dirty` for uncommitted changes to tracked files; None
  outside a git checkout), merkmal's version and data profile (`cc-by`), and the
  behavior version and SHA-256 of merkmal's semantic fingerprint of the
  `descriptive` system. C: `ap_build_info_get()`; a CMake build records a commit
  only with `-DAP_GIT_COMMIT=...`.
- `plain=True` on `reconstruct_by_correspondences` and `reconstruct_by_columns`:
  proto-forms as one segment per item (no `ˈ`, units split at `·`, no empty
  items; `plain_form()`, and `CorrespondenceAnalysis.plain_forms()` for a default
  analysis). The stress column and the unit structure are lost from them, as
  documented (docs/guide.md 7.6). The default output is unchanged.
- `CorrespondenceAnalysis.errors`: with `on_error="record"`, a group of forms
  that cannot be read, aligned or labelled is recorded (group id to the failure)
  and the other groups are reconstructed without it. The default stays
  `"raise"`, now with a note naming the group: a dropped group changes the
  pooled sets of the others, so the caller opts in.

### N6: six tone faults found by the Sinitic cascades (docs/guide.md 2.5)
- Syllabic consonants bear tone and stress: `ŋ̍⁵⁵` has `tone_55`, `H`, `tone`, so
  `[syllabic,tone_55]`, `C[tone_55]` and `[nasal,tone_55]` match it, a modifier
  changes its tone as on a vowel, and the N5 fusion carry reaches it (`V ŋ > ŋ̍` on
  `t ɔ⁵⁵ ŋ` gives `t ŋ̍⁵⁵`, where it gave `t ŋ̍`). `V` is still vowels only.
- One-digit tones: `tone_N` is Chao's short tone of checked syllables, valid in a
  match and in a modifier (`V[tone_5]` was a parse error, `@1[tone_5]` was silently
  ignored). A written `a⁵` is `tone_5`, no longer `tone_55`, and is written back in
  digits; one Chao letter (`a˥`) is still the level tone 55. Any other `tone_…` name
  that is not a canonical contour (`tone_444`, `tone_6`) is a parse error in a
  modifier too, where it was accepted as an unknown label.
- A sound with a bracket, `i[tone_213]`, is that sound so modified: matched by its
  features in any spelling (`i²¹³`, `i˨˩˧`, not `iː²¹³`), written as a modifier writes
  it (`e[tone_213]` gives `e˨˩˧`, `a[-tone]` gives `a`). It was a parse error. Its
  features must be known and the sound must have features (`Hq[+long]` is refused).
- An equal-length rewrite keeps stress and tone, position by position, as a fusion
  does: `V[close,front] > a` on `t i²¹³` gives `t a²¹³` and `V > e` on `á` gives `é`,
  where they dropped the tone. A sound matched as a literal (a grapheme, `x[...]`)
  states its marks and passes nothing, here and in fusion: `{á|é} > {a|e}` removes the
  tone, and `ˈa ɯ > e` now gives `e` (N5: `ˈe`). A fusion that writes a toned and an
  untoned vowel passes nothing, as the guide stated (`V V n > ý e`).
- An added tone is written by one rule on vowels and syllabic consonants (the sound's
  own style if it has a tone; Chao letters for a number and a diacritic for a name if
  not; digits for a short tone): `[syllabic] > @1[tone_24]` on `ŋ̍` gives `ŋ̍˨˦`, where
  it gave `ŋ̌̍`. Why it follows the sound and not the rest of the form is documented.
- Parity: the base and N6 engines agree on every case of the parity streams
  (catalogue 1,602, regression 5, blindrec G1 50,000, random 200,000); a prosodic
  stream of 50,000 cases differs in 18,564, every one classified by cause; induction
  on 3,000 random tables and the Latin > Spanish reports are identical
  (docs/v2/PARITY.md, N6).

### N5: three silent failures found by a Sinitic cascade (docs/guide.md 2.5)
- Fusion keeps stress and tone. When a focus of two or more segments is rewritten as
  fewer, the stress and tone of the focus vowels that no back-reference continues pass
  to the one vowel the rule writes without its own (the fusion of `j V` into `y` on
  `k j u˥` gives `k y˥`, where it gave `k y`). The stress is the strongest; the tone is the nucleus's (the
  stressed toned vowel, else the most open, else the first), in its style. Nothing
  passes when the rule writes no vowel or several; a rewrite of the same length is
  applied as written, as in 1.x. Length is not passed on. C and Python share the
  engine; backward does not undo the carry, and `engine.gradient` below strength 1
  (1.x's Python matcher) does not do it.
- The spellings `tʂ`, `tʂʰ`, `dʐ` (and `t͡ʂ`, `tʂʷ`, ...) have the features of `ʈʂ`,
  `ʈʂʰ`, `ɖʐ`, so `[voiceless]` matches them; before, they had none and every feature
  pattern silently failed on them. Mixed voicing (`tʐ`) or place (`kʂ`) is not read as
  an affricate.
- `watch_featureless()` (C: `ap_context_watch_featureless`,
  `ap_context_featureless_tested`): an opt-in record of the featureless sounds a
  feature pattern was tested against, with one `FeaturelessWarning` per grapheme.
  Matching is the same watched or not.
- A simultaneous law takes quantified rules (`C*`, `C+`, `V?`), which it refused: at
  each position the first rule that matches rewrites, a quantified focus as long as it
  matched there (`ap_forward_group`, `Law`, `Cascade`).
- `ap_context_clone` no longer shares the base context's segment-distance cache (the
  residue alignment's): a check on the clone after one on the base read and freed
  memory the base still owned (found by ASan with a new test in test_derivation).
- Parity: the base and N5 engines agree on every case of the parity streams
  (catalogue 1,602, regression 5, blindrec G1 50,000, random 200,000), and induction
  gives identical results on 3,000 random tables (docs/v2/PARITY.md, N5).

### Reconstruction by correspondence sets (alteruphono.comparative.correspondence)
- `reconstruct_by_correspondences(form_groups, tree, costs)`: the comparative method's
  steps on groups of forms the caller supplies. Each group is aligned along the stated
  tree (`align_forms`, profile against profile; units such as `j·e` align on their
  nucleus); every column gives a `Correspondence` with its environments and attesting
  groups; correspondences form `SetGroup`s by four relations (a missing language, which
  does not vote; a gap that changes nothing else; a known conditioned split;
  complementary distribution of recurrent, similar groups with a shared source); each
  group gets one proto-segment by weighted parsimony with the directional
  `ChangeCosts`. Returns a `CorrespondenceAnalysis` (alignments, environments,
  correspondences, groups, splits, minimal contrasts, proto-forms): a proposal, not a
  confidence. `reconstruct_by_columns` applies the same criteria column by column.
  Pure Python.
- `multi_align` breaks ties in its consensus by sorted order and rounds the feature
  distance, so its output no longer depends on hash order.
- F2 bench (`scripts/bench/reconstruction/`): blind Proto-Romance from IE-CoR's six
  Romance daughters, Latin read only by the scorer, against expectations committed
  before scoring (`docs/v2/bench/reconstruction-F2-expectations.md`). NED to
  Proto-Romance: baseline majority 0.369, same criteria column by column 0.257,
  correspondence sets 0.262; exact 11, 31, 30 of 116
  (`docs/v2/bench/reconstruction-F2-romance.md`).

### Morphology in the Latin check (scripts/bench/induction)
- `latin_spanish.py --collatinus PATH`: the Latin form Spanish continues (Penny's etyma,
  the -ir class, third-declension oblique stems from Collatinus), in
  `latin_morphology.py`. 57 of 108 pairs derive (from 47); report
  `docs/v2/bench/induction-I0c-morph.md`. Without the option the I0c output is unchanged.

### Induction records and rivals (docs/v2/INDUCTION-PLAN.md §7)
- `Candidate.rivals` (C: `ap_induction_candidate_rival_count`, `ap_induction_candidate_rival`):
  candidates of another kind that derive in full one of the same training sets, at their
  placements when placed. Symmetric; it ranks nothing.
- `record_induction` with any non-default option writes schema 1.1.0: the payload's
  `options`, and per candidate `kind`, `members`, `rivals` and `placement` (with the
  re-ordering, `end_rule` and `alt_rule`). With the defaults the record is 1.0.0 and
  unchanged. `validate` rejects rivals of the same kind. `INDUCTION_EXTENDED_VERSION`.

### Placing induced laws in the chronology (docs/v2/INDUCTION-PLAN.md, I4)
- `induce_laws(..., place=True)` and `ap_induce_options.place`: every candidate is tried
  before each law of the cascade, and candidates are ranked by their best placed score.
  `Candidate.placement` (`ap_induction_candidate_placement`) gives the best position (the
  latest of those tying), every tying position, the scores there, and the feeding,
  bleeding and counter-relations with the laws on either side.
- `reorder=k` (`reorder_top`), `max_reorder` (8): for the first k candidates, the laws in
  the candidate's interaction closure are permuted exhaustively with it, the others
  keeping their slots; `Placement.reordering` gives the best order and whether it beats
  the placement. A proposal; the cascade is never changed.
- Benchmark (`docs/v2/bench/induction-I4.md`): full@3 255 to 311 of 346 (dev), 251 to
  309 of 347 (eval), none lost; misordered cascades (`run.py --swap`): re-ordering
  repairs 7 and 12 that placement cannot. Latin > Spanish (`--place`), derived pairs:
  10 of 19 laws, from 7.
- Environments at every stage: with `place`, the environments of substitutions,
  deletions and insertions are also read at each earlier stage of the derivation (the
  residue aligned back), so `k > tʃ / _ e` before `e > i` is proposed as it applied; a
  candidate is kept if it removes residue at its best position. Placed full@3 311 to
  313 (dev), 309 to 312 (eval) (`docs/v2/bench/induction-I4env.md`).
- The focus at every stage: with `place`, a residue segment that was another segment at
  an earlier stage also gives a pattern on that segment (`lː > ʎ` before a
  degemination); such patterns merge only among themselves. Fixes the grouping of the
  stage environments by stage. Placed full@3 313 to 318 (dev), 312 to 315 (eval)
  (`docs/v2/bench/induction-I4focus.md`).
- The output at every stage: with `place`, a candidate's output segments are tried as the
  segments the later laws turn into them. A variant that scores better is taken
  (`Placement.end_rule` keeps the end reading); one that scores as well, and is unique,
  is reported as `Placement.alt_rule` with `alt_tied` (C: `ap_induce_placement.alt_rule`,
  `alt_tied`, `ap_induction_candidate_alt_tied_position`). exact@3 +1 on each split,
  none lost (`docs/v2/bench/induction-I4out.md`).
- Defaults unchanged (2000 random tables identical).

### Multi-segment targets in law induction (docs/v2/INDUCTION-PLAN.md, I3)
- The `"multi-segment"` kind (`AP_INDUCE_MULTI`): adjacent residue of one form is read
  as one change, a run, proposed beside its one-segment parts: two to two, fusion
  `a i > e`, fission `o > w a`, and metathesis `a r > @2 @1`. A run's sides drop the
  alignment's gaps, so one change aligned two ways is one pattern; a metathesis the
  alignment writes as an insertion and a deletion is read back as the swap.
- With `"merged"` also asked for, metatheses of segments of the same kinds are grouped
  over each position's bundle (`C V > @2 @1 / _ #`).
- Benchmark (`docs/v2/bench/induction-I3.md`): multi-segment knock-outs go from 4–10% to
  55–74% fully recovered at 3 (fusion 0% to 58–86%, metathesis 0% to 50–67%); false
  proposals rise (120 vs 101 on dev). Latin > Spanish, derived pairs: 7 of 19 laws,
  from 6; diphthongisation now restores half its sets. `run.py` records the share of
  a knock-out's residue sets its best run is seen in.
- Defaults unchanged (2000 random tables identical).

### Feature bundles and merged laws in law induction (docs/v2/INDUCTION-PLAN.md, I2)
- `induce_laws(..., environments=...)` and `ap_induce_options.environments`
  (`AP_INDUCE_ENV_CLASSES`, the default, and `AP_INDUCE_ENV_BUNDLES`): with bundles, a
  slot is also offered the features all observed neighbours share (`C[+nasal]`), and
  each one-feature relaxation; features that change nothing in the universe are
  dropped, and `V[-stress]` is offered where the forms carry stress. Generality is the
  number of universe graphemes a bundle admits.
- The `"merged"` kind (`AP_INDUCE_MERGED`) groups correspondences into one law over the
  members' minimal bundle, proposed beside them: the same feature change
  (`@1[+voiced]`), deletions of a class, or substitutions with one target. A group is
  kept only if its law alone maps every member. `Candidate.members` (C:
  `ap_induction_candidate_member`) gives each member's training and held-out gains;
  `ap_induction_candidate_kind` gives a candidate's kind.
- The defaults reproduce C3 and I1 (2000 random tables identical; the I1 benchmark arm
  identical). `latin_spanish.py --environments`; `run.py` counts merged candidates
  whose held-out gain comes from one member or none.
- Benchmark (`docs/v2/bench/induction-I2.md`): merged knock-outs go from 0% to 55–56%
  fully recovered at 3; bundles alone cost a few insertion recoveries and much exact
  recovery, since bundle relaxations tie with the literal statement. Latin > Spanish,
  derived pairs: 6 of 19 laws, from 4.
- Set-law fallback: correspondences sharing a core change but differing in other
  features (Grimm's p:f, t:θ, k:x) get the core change's modifier if it maps every
  member, else a set law over the members, `{k|p|t} > {x|f|θ}`. No set law is added
  where one modifier states the whole group.
- Fixed: a member with no held-out sets passed a null array to `bsearch` (found by
  `fuzz_induce`).

### Insertions in law induction (docs/v2/INDUCTION-PLAN.md, I1)
- `induce_laws(..., kinds=...)` and `ap_induce_options.kinds` (`AP_INDUCE_SUBSTITUTION`,
  `AP_INDUCE_DELETION`, `AP_INDUCE_INSERTION`) choose the kinds of law proposed. The
  default, substitutions and deletions, reproduces C3 (2000 random tables identical to
  the reference). With insertions, a segment attested where nothing was derived gives
  `:null: > y / L _ R`, with at least one slot conditioned. `Candidate.kind` and
  `Induction.best(kind)` keep the kinds side by side. A caller's `ap_induce_options`
  from before `kinds` existed keeps the default.
- Benchmark: `scripts/bench/induction/templates.py` (six templates instantiated on each
  family's words, plus the catalogue's 70 multi-segment rules), mixed into the families
  with `run.py --mix`; `compare.py` compares two runs. `latin_spanish.py --kinds`.
- Finding: one-segment slots cannot state intrusive r (conditioned on the next word's
  vowel, `_ # V`); `tests/test_induction_insertions.py` keeps it as a strict xfail.
- Correction: the first I1 benchmark ran on a stale Python extension (built before
  insertions needed only one conditioned slot). Re-run on the committed code, insertion
  recovery is 74–83% (not 65–67%), and fission 61–65% (not 17%/4%). The test suite now
  fails when the extension is older than its C sources.

### Zero-or-more quantifier (N4)
- `C*` matches zero or more segments, greedily (forward and backward, C and Python).
  Before, `C*` parsed as a grapheme named "C*" and matched nothing. No rule in the
  catalogue or blindrec's stream uses it. Tests `tests/test_notation_n4.py`.

### Latin > Spanish benchmark (docs/v2/INDUCTION-PLAN.md, I0c)
- `scripts/bench/induction/latin_spanish.py`: Penny's laws as a 47-law cascade over
  IE-CoR's 108 Latin–Spanish cognate pairs: regular rate, testable laws, and C3's
  knock-outs. Report `docs/v2/bench/induction-I0c.md`.

### Law induction in C (docs/v2/INDUCTION-PLAN.md, I0a)
- `ap_induce` (`src/induction.c`) runs C3's search: `ap_reflex_table_*`,
  `ap_class_pack_*`, `ap_induce_options`, and accessors for the sets, candidates,
  scores, uninduced correspondences and occurrences. `induce_laws` is now a thin wrapper.
  On the same split, its results are identical to the Python it replaced
  (`tests/induction_reference.py`, `tests/test_induction_parity.py`). New fuzzer
  `fuzz_induce`.
- The residue alignment caches merkmal's segment distances per pair of segments, so
  `check`, audits and induction are several times faster; no result changes.

### Stress, tone and morphology (docs/ROADMAP.md, N3; guide §2.5)
- Stress and tone are features of the vowel, read from its marks (`src/prosody.c`):
  `ˈa`/`ˌa` give `stress`/`secondary_stress`; IPA tone diacritics, Chao letters and
  superscript digits give the contour `tone_NN`/`tone_NNN`, with `tone`, `H`, `M`, `L`,
  `rising`, `falling` and 1.x's tone names derived from it. Classes take them
  (`V[-stress]`, `V[H]`, `V[tone_51]`, `V[-tone]`); back-references set and remove them
  and keep them across other changes; a tone is written in the form's own style.
- Tag-conditioned laws: `Law(only=..., unless=...)`, `Cascade.derive/antecedents(...,
  tags=...)`, `check(..., tags=...)`; in C `ap_cascade_set_law_tags`,
  `ap_cascade_law_tags`, `ap_cascade_derive_tagged`, `ap_cascade_antecedents_tagged`,
  `ap_cascade_check_tagged`.
- `+` is a morpheme boundary in a cascade: a law sees it only if its rule writes it, and
  the boundary is put back after the law by alignment.
- The grapheme fallback also sets aside superscript tone digits (`a³¹`).
- Parity: blindrec's rule stream is unchanged; the random stream's new differences all
  involve the prosodic labels (docs/v2/PARITY.md, "N3").

### Interchange records (docs/ROADMAP.md, milestone C5; docs/INTERCHANGE.md)
- `alteruphono.interchange`: `record_cascade`, `record_audit`, `record_chronology`,
  `record_induction` and `record_comparison` run the computation and return a versioned
  record: kind, role, payload, inputs, compute record, watermarks, and a SHA-256
  `bundle_id` over canonical JSON. Also `cascade_from_record` and `validate`.
- Constitutional constraints built in:
  - reflex tables are `q` tableaux with hypothesised grouping (`set_ref`, never
    `cognate_set_id`);
  - induced laws are `q`;
  - classes are carried with their extension and the class-pack digest;
  - chronology precedences are `beats_reverse`, with the rivals not tested listed;
  - there is no `claim_record`, and `not_for_claim` is always set (plus `unpinned_code`
    when the commit cannot be pinned).

### Rival hypotheses (docs/ROADMAP.md, milestone C4)
- `alteruphono.hypotheses`:
  - `Hypothesis`: a name, proto-forms, cascades and a source;
  - `compare_hypotheses`: runs every hypothesis's audit on the same reflex table;
  - `Comparison`: reflexes grouped by the exact subset of hypotheses that explain them
    (`groups`, `only`, `shared`, `neither`), regular whole sets (`sets_explained`),
    reflexes not reached (no proto-form or no cascade; kept apart from irregular), and
    per-law `needs`, found by removing one law at a time (`needed_laws`,
    `unneeded_laws`). There is no verdict.

### Law induction (docs/ROADMAP.md, milestone C3)
- `alteruphono.induction.induce_laws`: candidate conditioned laws for one daughter's
  residue. The training/held-out split is seeded, or given as set ids. Candidates come
  from training residue only (`min_support` sets). Each environment slot is unconditioned,
  `#`, an observed neighbour, the choice of observed neighbours, or a class from
  `resources/classes.tsv`. Each candidate is appended to the cascade, ranked on training
  (net residue removed, then fewer created, then generality), and scored once on the
  held-out sets.
- `Candidate` records the law, the correspondence, the supporting sets, the training and
  held-out `Score` (sets gained and broken, residue removed and created), and `tied`: the
  number of environments that training cannot distinguish. An optional `model` reports
  `direction` (log P of x > y and of the reverse) and never enters the ranking.
- Insertions are listed in `uninduced`, not proposed.

### Chronology (docs/ROADMAP.md, milestone C2)
- `alteruphono.chronology.infer_chronology`: relative chronology inferred from a cognate
  table. Orders are scored by regular reflexes, exhaustively up to `max_exhaustive` laws
  (default 8; 40,320 orders over 64 sets take about 1.4 s), otherwise by seeded local search
  over pairwise swaps (`exhaustive` is then false).
- `Chronology`: best and given scores, the number of optimal orders, per-pair `Precedence`
  records (`established` or `undetermined`, margin, deciding and contrary sets, feeding /
  bleeding / counterfeeding / counterbleeding per deciding set, agreement with the given
  order), `established()`, `contradicted()`, `summary()`.

### Derivations (docs/ROADMAP.md, milestone C1)
- `alteruphono.derivation`, which makes a reconstruction executable:
  - `Law`: a rule with `id`, `source`, `locus` and `note`;
  - `Cascade`: ordered laws, where the order is the relative chronology;
  - `Cascade.derive`: a step-by-step trace;
  - `Cascade.antecedents`: backward through a whole cascade, with every candidate verified
    forward, since single-rule `backward` over-generates;
  - `check`: the residue against an attested reflex, aligned with merkmal's distance;
  - `audit`: the regularity test over a cognate table, with regular rates, the work each
    law did, idle laws and residue patterns;
  - `reconstruct`: the proto-forms that derive every daughter's reflex, or, on conflict,
    the daughters each candidate fails.

  Cascades round-trip through JSON with their provenance.
- C API: `ap_segment_distance`, merkmal's segment dissimilarity in the context's system
  (additive; ABI unchanged). Python: `_native.segment_distance`.
- **The derivation layer is in C** (`src/derivation.c`; all additions, ABI unchanged):
  - `ap_cascade_*`: laws with provenance;
  - `ap_cascade_derive` and `ap_derivation_*`: stage-by-stage traces;
  - `ap_cascade_antecedents`: verified backward search, with a per-stage limit and a
    completeness flag;
  - `ap_cascade_check` and `ap_check_*`: residue as `ap_residue` records, with
    `AP_SEG_GAP` for a gap.

  `alteruphono.derivation` now wraps it. The pure-Python version is kept as the test
  oracle (`tests/derivation_reference.py`), and the two agree exactly on 400 random
  cascades from the catalogue. The C layer has a unit test and a new fuzz target,
  `fuzz_derivation`.
- `Cascade.antecedents` now refuses `limit < 1`. `check` now reads the attested form the
  way it reads every other form: as text, re-parsed.

### merkmal 1.0
- Builds against merkmal 1.0.0 and requires it (CMake and the C headers refuse an older
  merkmal). `mk_system_segment_distance_with_weights` is gone; the change model calls
  `mk_system_segment_distance` with default score options. The Python model code passes
  `system=` by keyword, as merkmal 1.0's Python API requires.
- The `alteruphono-1` projection gains four rules, because merkmal 1.0 changed conventions,
  not facts: `with-friction` is read as 1.x's `with-frication`; a vowel carries no voicing
  label; a consonant carries no vowel height, centrality or roundedness (merkmal 1.0 gives
  glides their vowel's qualities); a devoiced or revoiced segment carries its base letter's
  voicing. Without them 2,166 of 1.x's 7,356 graphemes would change labels; with them, 96
  (old merkmal: 14).
- **Behaviour change to note:** the 96 are facts on which merkmal 1.0 corrects 1.x, kept
  under decision D1 (merkmal's values win): `ç` is not a sibilant (44 graphemes), a lateral
  click `ǁ` is alveolar (44), `ts̪ʰ` is a sibilant, `k̬` and `ʈʂː` are voiceless, plus the
  5 of M1. On blindrec's 50,000-application stream the output graphemes are identical; 3
  outputs carry `ç` without `sibilant`. Details in docs/v2/PARITY.md, "merkmal 1.0".
- Parity: 0 engine disagreements with the oracle on 251,607 cases (catalogue, regression,
  blindrec's stream, 200,000 random).
- **Change-model packs** built with an earlier merkmal are refused at load (merkmal 1.0's
  feature vectors have 281 columns, not 62), and segment distances moved (d(p, b)
  0.125 -> 0.143, d(i, j) 0.326 -> 0.169).
- **The change model is refitted on merkmal 1.0** (docs/v2/CALIBRATION_MERKMAL1.md): same
  code, inputs (re-verified by sha256) and seeds. M3-M4b's conclusions hold: M4 still fails
  on the ECE of P(change), and M4b's two gates still pass on Turkic, the fresh family. Two
  results moved against the model: Vietic's post hoc Q1 now misses (upper bound +0.005), and
  the l/r asymmetry check no longer covers 0. The v16 packs are rebuilt locally (never
  committed). The C scorer matches the Python fitter to 1.1e-14.
- `tests/c/test_context.c` now expects IPA ɡ to resolve, as the fix below intended (the C
  test had been left at the earlier behaviour).

### Fixed: grapheme_features now normalises alternate codepoints, as sound() does
- `ap_grapheme_features` (and so `IPAFeatureSystem.grapheme_to_features`) looked graphemes up
  literally in the 1.x universe, so IPA ɡ (U+0261), and with it ɡʱ and ɡʲ, returned no features
  although `sound()` resolved them (`api_make_sound` already retried through
  `api_normalize_lookup`). A miss is now retried the same way. Graphemes that resolve as written
  are unchanged.
- The lookup normalisation also maps ɫ (U+026B, dark l) to lˠ, merkmal's own source convention
  for it. Wiktionary's IPA writes ɫ for Classical Latin and Old Irish.
- **Behaviour change to note:** the retry is the full lookup normalisation (NFD, then the
  character equivalences), so precomposed letters that the literal lookup missed now resolve
  too. Measured on nine Lexibank and NorthEuraLex word lists, 20 of 561 segment types gain
  features: nasal vowels (ã, ẽ, õ, ũ, ĩ, ỹ and their long forms), breve vowels (ă, ĕ, ĭ, ŏ, ŭ),
  ç and cç, ṳ, and IPA ɡ. Code that relied on these returning None (for example a fallback that
  strips the diacritic) will see different results. blind-reconstruction pins the earlier
  behaviour for its frozen methods for that reason.
- Found by blind-reconstruction (feature-less ɡ silently degraded alignment scores on
  Indo-European word lists); test in tests/test_features.py.

### 2.0: the change-model scorer in C
- `ap_model_load`, `ap_model_eta`, `ap_model_logprob` (src/model.c), a
  text pack format (alteruphono/model/pack.py exports it), Python access via
  `alteruphono.model.pack.ChangeModel`. Agrees with the Python fitter to
  3.6e-15 on 184,101 candidate scores; about 100x faster. Tested
  (tests/c/test_model.c), fuzzed (fuzz_model_load), ASan/UBSan clean.

### 2.0, M3 and M4: the change model
- M3 (docs/v2/CALIBRATION_M3.md): the catalogue alone gives no usable rate,
  and as the shape of change it loses to phonetic distance.
- M4 (docs/v2/CALIBRATION_M4.md): the fitted model (distance base, learned
  catalogue weight lambda = 0.265 +/- 0.012, directional displacement,
  assimilation, environment) beats every baseline on held-out log-loss, but
  **fails the pre-registered calibration gate** (ECE of P(change) 0.166 and
  0.095, threshold 0.05). M4 stops: no stage-5 test, no held-out seeds spent.
- TRAINING_SPLIT.md committed before any fit; four deviations logged.
- M4b (docs/v2/CALIBRATION_M4b.md, plan committed first): the model's shape
  of change beats phonetic distance on the fresh family (Turkic) and on both
  post hoc families; its rate passes on Turkic after per-branch adaptation
  but fails on both post hoc families. Use: relative rates only (blindrec
  variant R), not the model's P(change).
- The stage-5 test (blindrec PREREG, method v16: v8's rates shared by the
  model's relative rates; frozen at blindrec c4348cc9; C scorer ap_model_*)
  **fails on held-out families, scored once**: v16 - v8 mean NED +0.0041
  [-0.0020, +0.0108] on 25 full lists and +0.0037 [-0.0020, +0.0093] on 99
  short lists; a distance-only pack does no better. The development gain
  (-0.0019 full) did not carry over. The model's shape advantage over
  distance (M4b) stands, but it does not become a reconstruction gain in
  stage 5. Real tracks were not run (no data in this environment).

### 2.0, M2: Python bindings, and blindrec on 2.0
- `alteruphono._native` (abi3, Python >= 3.12) compiles the C core and
  merkmal (cc-by data profile only); the 1.x Python API runs on it unchanged.
- Removed (decision 2): 1.x's feature tables (`sounds.tsv` names,
  `features.tsv`), the `tresoldi` and `distinctive` systems, `load_sounds`,
  `load_features`. Kept: 1.x's label vocabulary, the grapheme inventory
  (`graphemes_1x.txt`), the class pack, the 1.x geometry distance (D3).
- Upstream tests: 211 of 233 unchanged and passing; 18 removed and 4 edited,
  each for a removed module (docs/v2/PARITY.md).
- blindrec with 2.0 in place of its vendored 1.x: byte-identical outputs on
  five simulated tracks (simulators v4 and v5) and through the v3 pipeline
  and v8 stage 5 on three of them; the v4 simulator runs about twice as fast.
- Python-API speed: forward about 25x faster than 1.x; backward about 12x and
  uncached parsing about 1x, short of the 20x target.
- My mistake: I first dropped the development class `XXX` from the class
  pack, a needless break caught by an upstream test; it is back.

### 2.0, M1: the C engine at parity
- C99 core (`include/alteruphono.h`, `src/`): parser, matcher, `forward`,
  `backward` and 1.x's syllabifier, on merkmal (`alteruphono-1` projection,
  DESIGN 4.1). Segments are interned per context; class tests are bitset
  operations. No global mutable state.
- Requires merkmal master at 1a8a90c or later (`mk_system_inventory`,
  `mk_unicode_normalize`; merged from merkmal's `claude/alteruphono-support`).
- Parity (docs/v2/PARITY.md): 0 disagreements with the Python reference on
  251,607 cases, including blindrec's 50,000-application gate stream and all
  801 catalogue test pairs. Feature changes from merkmal are confined to 11
  listed graphemes.
- Fixed relative to 1.x (D2): quantified rules apply simultaneously (Q1, Q2);
  `backward` keeps every alternative and a choice in the output is refused
  (from `3fdb52b`); `backward` refuses products over 100,000 candidates
  instead of building them.
- Tests (`tests/c/`), libFuzzer targets (`fuzz/`), `scripts/check.sh`
  (gcc/clang -Werror, ASan, UBSan, fuzzing), parity harness (`tests/parity/`),
  benchmarks (`bench/`).
- My mistake, caught by the parity harness: the first projection dropped
  `labial` everywhere, removing the place of bilabial clicks (`ʘ`).

### 2.0 design (M0, approved 2026-11-13 with the defaults of section 11)
- `docs/v2/DESIGN.md`: design of alteruphono 2.0 (C99 core on merkmal, Python
  bindings keeping the 1.x API, and a learned directional change model), with
  design notes for merkmal, regulae, yvyra, blindrec and historia in
  `docs/v2/notes/`. Nothing is implemented yet.
- Found while reading 1.x (not yet fixed; see DESIGN §2): quantified rules
  ignore or duplicate material (`p > b / V _ V?` changes nothing;
  `C? p > @1 b / V _` duplicates segments); the `ipa` system marks `ʈʂː` as
  voiced.

### Fixed
- Rule contexts are no longer consumed during matching: `forward()` and the
  probabilistic path of `apply_gradient()` now apply rules simultaneously
  (SPE-style), matching both contexts against the input. Previously
  `p > b / V _ V` turned `a p a p a` into `a b a p a`, and `t > :null: / t _`
  turned `a t t t a` into `a t t a`. `Rule` gains `left_len`/`right_len`
  (defaults 0, so hand-built rules are unaffected).

## [1.0.0rc1] - 2025-02-13

### Changed
- Rewrote all documentation: comprehensive guide (`docs/guide.md`) and slim
  API reference (`docs/api_reference.md`)
- Removed 3 broken docs files (`feature_systems.md`, `historical_linguistics.md`,
  `sound_change_tutorial.md`)
- Updated `README.md`: fixed stats, added sankoff method, added doc links,
  removed references to deleted `lenition_rule`/`fortition_rule`
- Rewrote `CHANGELOG.md` to cover pre-1.0 and 1.0 release-candidate releases

## [1.0.0rc0] - 2025-02-12

### Changed
- KISS/DRY/YAGNI cleanup: deduplicated feature system code into
  `features/common.py` (shared `add_features()`, `partial_match()`,
  `feature_distance()`, `sound_distance()`)
- Extracted shared modifier handling into `modifiers.py`
  (`apply_modifiers()`, `invert_modifiers()`)
- Made prosody `DEFAULT_SONORITY` configurable via
  `SyllableConstraints.sonority_scale`
- Simplified comparative module (`_find_root()` helper, removed dead code)

### Removed
- ~200 LOC of dead code and duplicated methods across feature systems
- Unused `grapheme_names` alias from `resources.py`
- Removed `lenition_rule` and `fortition_rule` helpers from engine

## [1.0.0b2] - 2025-02-11

### Added
- Complete feature geometry tree (Clements & Hume 1995) with Pharyngeal,
  Glottal, and TongueRoot nodes; breathy/creaky under Laryngeal
- Parser extensions: negation tokens (`!V`, `!p|b`), syllable conditions
  (`_.onset`, `_.nucleus`, `_.coda`), quantifiers (`C+`, `V?`)
- Rule ordering analysis: `analyze_interactions()`, `recommend_ordering()`,
  `Interaction` enum (feeding, bleeding, counterfeeding, counterbleeding)

### Fixed
- Feature alias resolution (`plosive` → `stop`) made public as
  `resolve_alias()` in `ipa.py`
- NegationToken parsed before `|` split in `_parse_atom()`
- Numerous phonological rule application bugs

## [1.0.0b1] - 2025-02-10

### Added
- Complete rewrite of AlteruPhono as a zero-dependency Python 3.12+ library
- All types as frozen dataclasses; sequences as tuples
- Union types (`type Token = ...`) with `isinstance()` dispatch
- Three pluggable feature systems: IPA categorical, Tresoldi, Distinctive
- `FeatureSystem` protocol for custom system registration
- 7,356-sound inventory from `sounds.tsv`
- Comparative module: `ComparativeAnalysis`, Needleman-Wunsch alignment
  (affine gaps, V-C penalty), `multi_align()`, NJ + UPGMA phylogeny,
  `reconstruct_proto()` (majority, conservative, parsimony, sankoff)
- Prosody module: `syllabify()` with Sonority Sequencing Principle
- Sound change engine: `SoundChangeEngine`, `CategoricalRule`, `GradientRule`,
  `RuleSet`, `apply_with_trajectory()`
- CLI with 6 subcommands (`forward`, `backward`, `features`, `systems`,
  `validate`, `apply-file`) and `--json` output
- 100% pass rate on 801 TSV sound change rules
- 227 tests across 17 test files

## [0.8.0] and earlier

Legacy versions with external `maniphono` dependency and `setup.py`-based
packaging. The 1.0.0b1 rewrite replaced the entire codebase.
