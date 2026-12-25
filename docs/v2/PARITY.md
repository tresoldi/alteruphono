# Parity of alteruphono 2.0 with 1.x

This file records what the parity checks found, as they were run. Method: [`tests/parity/README.md`](../../tests/parity/README.md). Design: [DESIGN.md §8](DESIGN.md).

## M1: the C engine (2026-11-13)

**Reference.** Python 1.x at tag `v1.0.0rc1-simultaneous` (`b466d90`), with `3fdb52b` applied (D2). merkmal is branch `claude/alteruphono-support` (`af81477`), system `descriptive`. The harness seed is 20261113, and 7 for the sanity rerun.

### Engine: the C port of the engine against the Python reference

The Python reference here runs with merkmal's features and the fixed quantifier semantics: `--features merkmal --quantifiers fixed`.

| stream | cases | forward | backward | disagreements |
|---|---|---|---|---|
| catalogue: every `sound_changes.tsv` rule, TEST_ANTE forward and TEST_POST backward | 1,602 | 801 | 801 | **0** |
| regression: simultaneous application (tresoldi/alteruphono#1, blindrec's test) | 5 | 5 | 0 | **0** |
| blindrec: gate G1's rule stream (2,000 rules × 25 words, seed 800) | 50,000 | 50,000 | 0 | **0** |
| random: grammar over the whole notation, on catalogue words | 200,000 | 160,000 | 40,000 | **0** |

In the random stream, 3,057 cases are errors on both sides: unparseable rules, set mismatches, out-of-range back-references, and the backward cap. They count as agreements. They are not hidden: the C side's error count is in the report.

The C catalogue test (`tests/c/test_catalogue.c`) also checks all 801 test pairs directly: **801 of 801**.

### Features: what moving to merkmal changes (D1)

These are the differences between 1.x's own feature table and merkmal's labels, projected onto 1.x's vocabulary with the rules of DESIGN §4.1.

**By grapheme.** Over the 7,356 graphemes of 1.x's `sounds.tsv`:
- merkmal resolves 7,353 of them;
- for **7,342**, the projected labels equal 1.x's;
- the other 11 differ:

| grapheme(s) | 1.x | merkmal (projected) | reason |
|---|---|---|---|
| `ê̞ː ê̞ˑ ô̞ ô̞ː ô̞ˑ ø̞̂ ø̞̂ˑ ɤ̞̟̃` (8) | `mid` | `close-mid`, `lowered` | different description of lowered close-mid vowels |
| `ʈʂː` | `voiced` | `voiceless` | a 1.x data error |
| `ǃǃ` | `click consonant retroflex voiceless` | `consonant` only | merkmal reads the doubled grapheme as a two-click cluster; its per-click labels (`n1-…`, `n2-…`) are outside 1.x's vocabulary |
| `ⁿgǃ` | `nasal-click` | `click` | different click description |
| `k` + U+F268, `k` + U+F268 + `ʼ`, `oz̻` | (1.x labels) | not resolved | a private-use code point; a cluster; 1.x's behaviour for an unknown grapheme applies (no features) |

**By case.**
- catalogue: **0** differences;
- blindrec stream: **0** differences;
- random stream: 789 of 200,000.
  - 785 change only the features carried by some output element.
  - 4 change graphemes, because `ʈʂː` no longer matches the class `CV` (voiced consonant).

  Every one of the 789 involves `ʈʂː` or `ǃǃ`, which the random grammar draws on purpose.

**A mistake of mine, caught by this comparison.** The first projection rule dropped merkmal's `labial` everywhere. That also removed the only place label of the 42 bilabial clicks (`ʘ`, `gʘ`, `ŋʘ`, …), for which 1.x uses `labial` as the place. It showed up as feature-only differences on `ʘ`. The rule now drops `labial` only when a finer place label is present (DESIGN §4.1).

### Quantifiers: what fixing Q1/Q2 changes (D2)

There are 3,066 differences in the random stream, every one on a rule with a top-level `+` or `?`. None of the 801 catalogue rules, and none in blindrec's stream, has a quantifier. The fixed semantics are implemented twice, independently (C, and `oracle.py`), and the two agree on every case.

### Not covered in M1

The upstream Python tests and blindrec's outputs need the bindings; both are in M2 below.

### A weakness of 1.x, reproduced rather than fixed

`backward` undoes `@1[+voiced]` by applying `-voiced`, which removes voicing without adding voicelessness. The "undone" `d` keeps its grapheme and is deduplicated away. So `S > @1[+voiced] / V _ V` does not reconstruct `*t` from `d`; with `@1[-voiced,+voiceless]` written out, it does. 2.0 reproduces this, because a fix would change results (`tests/c/test_backward.c`). Should it be fixed? That is a question for Tiago.

## Speed, C level (M1)

Machine: this session's container. Both engines run on the same stream: 801 catalogue rules, and 200,000 C / 20,000 Python seeded pairs of (rule, catalogue word), mean 8.9 segments. Caches are warm on both sides. Scripts: `bench/bench_engine.c` and `bench/bench_python.py`. Three C runs and two Python runs:

| operation | Python 1.x (µs) | C (µs) | ratio | target (DESIGN §9) |
|---|---|---|---|---|
| forward | 25.0–27.0 | 0.14–0.19 | about 130–190× | ≥ 100×: **met** |
| backward | 31–37 | 0.98–1.3 | about 25–35× | ≥ 20×: met |
| parse a sequence | 12–19 | 0.9–1.3 | about 10–20× | (none) |
| parse a rule | 12–18 | 1.3–1.8 | about 8–13× | ≥ 20×: **not met** |

DESIGN §9's parse target was set against a cold-cache figure (68.9 µs) that I measured carelessly. Against the cold figure, the C parser is about 40× faster; against warm 1.x, which is the fair comparison, it is about 10×. Rule parsing is not on any hot path in blindrec. The Python-API numbers come in M2.

## M2: the Python bindings, and blindrec (2026-11-13)

### Upstream tests

The 233 tests of 1.x (`b466d90`) were run on 2.0 unchanged (`--continue-on-collection-errors`): **191 passed**, and 42 failed or could not be collected. Every one of the 42 tested something 2.0 removes or changes on purpose. After the edits listed below, the suite has 218 tests, all passing.

| tests | count | what happened | why |
|---|---|---|---|
| `test_features.py`: `TestTresoldiFeatureSystem` (4), `TestDistinctiveFeatureSystem` (4), `TestRegistry::test_get_tresoldi`, `::test_get_distinctive` | 10 | removed | 1.x's own feature systems are gone (decision 2) |
| `test_properties.py::TestScalarRoundtrip` | 1 | removed | the same (`distinctive`) |
| `test_resources.py`: `TestLoadSounds` (4), `TestLoadFeatures` (3) | 7 | removed; replaced by `TestLoadGraphemes` (3) | 1.x's feature tables are gone; the grapheme inventory remains |
| `test_features.py::TestRegistry::test_list_systems`, `::test_set_default` | 2 | edited: `['ipa']` only | the same |
| `test_regression.py::TestToneParsing::test_toned_sounds_have_tone_features` | 1 | edited: counts toned graphemes through merkmal's labels instead of 1.x's `sounds.tsv` names (still > 50) | the same |
| `test_integration.py::TestEndToEnd::test_import_api` | 1 | edited: version `2.0.0.dev0` | version |
| the 30 tests of `test_features.py` | (30) | the file could not be imported (it imported the removed modules); its other 18 tests pass unchanged once the imports are gone | the same |

`test_regression.py::TestAllTSVClasses::test_all_classes_loaded` failed at first, because I had dropped 1.x's development class `XXX` from the class pack. That was a gratuitous break, and `XXX` is back.

The other 211 upstream tests pass unchanged. They include the simultaneous-application tests, the parser's error messages, `backward`, the engine and ordering tests, the comparative module and the CLI.

### Feature values through the Python API

`get_system().grapheme_to_features` differs from 1.x for exactly **14 of the 7,356 graphemes** in 1.x's inventory. These are the 11 of the M1 table, plus the 3 that merkmal does not resolve (`k`+U+F268, `k`+U+F268+`ʼ`, `oz̻`), which 1.x described and 2.0 treats as unknown. blindrec's `phon.distance` (stage-5 costs) can change only for pairs that involve one of these 14.

### blindrec

**Method.** Two scratch copies of blindrec's code (`prototypes` branch `claude/tender-mccarthy-mve03r`, `ee986949`) were run side by side:
- **A** with its vendored 1.x;
- **B** with this branch's package in `vendor/alteruphono`.

blindrec's code was not changed. The sealing guard was on throughout, and nothing under `data/sealed/` was read or compared.

**Checks run, and results:**

| check | A (1.x) | B (2.0) | identical |
|---|---|---|---|
| blindrec's test suite | 25 passed, 1 skipped | 25 passed, 1 skipped | same result |
| gate G1, `scripts/check_soundengine.py 2000 800` | 50,000/50,000 agree, 6,217 changed | 50,000/50,000 agree, 6,217 changed | same result |
| simulator v4: `synth4 140 140s 141s` (uses alteruphono's `forward`) | | | **byte-identical** `data/work` |
| simulator v5: `synth5 800 800s` (uses alteruphono's features in `changegen`) | | | **byte-identical** `data/work` |
| v3 pipeline on `synth-140s`, `synth-800s`, `synth-140`: relatedness, cognates, phylo, yvyra, network, recon, morph, loans | | | **byte-identical** `data/work_v3`, except yvyra's run files (below) |
| v8 stage 5 (recon, loans) on the same three tracks, as `scripts/run_v8.sh` | | | **byte-identical** `data/work_v8` |

**yvyra's run files.** In all 57 of them, the only differences are a run ID header (`[ID: …]`). In the logs there are also three more lines: an unused clock-derived start-value seed (the analysis seed is set to 1), the MCMC stamp, and CPU time. None of these comes from alteruphono. The posterior samples, trees and consensus trees are otherwise identical.

**Not run.**
- The LexStat/SCA baselines stage needs lingpy, which is not installed here. It does not use alteruphono, and v8 does not read its outputs.
- The real tracks (Romance, Germanic, Tukanoan, Tier B) need data that are not in this environment. On them, results can differ only through the 14 graphemes listed above, and only if a track's inventory contains one of them.

**Speed in blindrec** (wall clock, one machine, sequential):

| stage | A (1.x) | B (2.0) |
|---|---|---|
| simulator v4, `synth4 140s` | 21.7 s | 11.1 s |
| simulator v4, `synth4 140 141s` | 217.8 s | 113.2 s |
| simulator v5, `synth5 800s 800` | 101.4 s | 109.2 s |
| v3 pipeline (sum of 3 tracks) | 1,073 s | 1,058 s |
| v8 stage 5 (sum of 3 tracks) | 44 s | 40 s |

As DESIGN §9 predicted, faster rule application roughly halves the v4 simulator's time. It leaves the v5 simulator (its own engine) and stage 5 (`expm` and EM) essentially unchanged; the 1–10% differences in those rows are within run-to-run noise. Any speed-up of stage 5 would have to come from the change model, not from this port.

## Speed through the Python API (M2)

`bench/bench_python.py` runs the same stream as M1, with 20,000 pairs, warm. Two runs of each:

| operation | 1.x (µs) | 2.0 (µs) | ratio | target |
|---|---|---|---|---|
| `forward` | 25.0–27.0 | 0.97–1.0 | about 25× | ≥ 20×: **met** |
| `backward` | 31–37 | 2.6–2.7 | about 12–14× | ≥ 20×: **not met** |
| `parse_rule`, uncached | 12–18 | 16–22 | about 1× (no faster) | ≥ 20×: **not met** |
| `parse_rule`, repeated text (cached by source) | 12–18 | 0.14–0.18 | (a cache hit) | |
| `parse_sequence` | 12–19 | 2.1–3.8 | about 5× | (none) |

The uncached Python parse is no faster than 1.x. The C parse takes 1.5 µs; the rest goes on decoding the token tree from JSON and building 1.x's dataclasses. Repeated rule texts are served from a bounded cache keyed on the exact source string, which is safe because a `Rule` is immutable.

## The change-model scorer (C) against the Python fitter (2026-11-13)

**What was compared.** `tests/parity/model_parity.py` exports M4's fitted parameters with each held-out family's catalogue. It then scores every opportunity in C (`ap_model_logprob`) and with the Python reference (`fit.py`'s design matrix).

**Agreement.** The largest difference of log-probabilities is **3.6 × 10⁻¹⁵**, over 184,101 candidate scores on 5,708 opportunities.

**Speed**, through the Python API on this machine, with about 37 candidates per opportunity:

| scorer | per opportunity | ratio |
|---|---|---|
| Python reference | 1.2–1.6 ms | |
| C, warm caches | 11–14 µs | about 100× |
| C, cold caches | 100–200 µs | every catalogue rule runs once per new environment |

DESIGN §9's targets were ≥ 20× (met) and ≤ 0.2 µs per opportunity in C. The second is **not met**: it comes to about 0.3–0.4 µs per *candidate*, including the Python crossing.

## merkmal 1.0 (2026-12-19)

merkmal 1.0.0 (`4afaf59`) arrived 288 commits after the merkmal that M1 used (`af81477`, from 0.9). Its C API was consolidated, and its `descriptive` system was rebuilt from CLTS. This section records what that changes for alteruphono, measured with this harness. The setup was:
- oracle: 1.x at `b466d90`, with `3fdb52b` applied;
- merkmal 1.0's Python package for the oracle;
- run seed 20261113;
- blindrec's stream regenerated from Index Diachronica: 50,000 cases.

### The API

The only call that alteruphono used and that is gone is `mk_system_segment_distance_with_weights`. The change model now calls `mk_system_segment_distance`, which takes score options; NULL gives the defaults. merkmal's Python functions take `system=` as a keyword only.

Every Python call in `alteruphono/model/` and in the oracle passed it positionally, so every one would have raised. In the oracle the error would have been silent: its `except` turns an error into "merkmal does not know this grapheme". The build now refuses a merkmal older than 1.0.0.

### Features: four conventions changed, and the projection restores them

Over the 7,356 graphemes of 1.x's `sounds.tsv`, the unchanged projection of M1 gives labels different from 1.x for **2,166** graphemes with merkmal 1.0; with merkmal 0.9 it was 14. Almost all of the change is convention, not fact.

Each of the following conventions holds without exception in 1.x's own table, so the projection applies it. The rules are in `src/context.c` (`convention_rules`) and, written independently, in `tests/parity/oracle.py` (`one_x_conventions`).

| merkmal 1.0 | graphemes | 1.x convention, now applied by the projection |
|---|--:|---|
| vowels are `voiced` | 1,501 | a vowel carries no voicing label |
| glides take their vowel's height, backness and rounding (`w`: close, back, rounded) | 194 | a consonant carries no height, centrality or roundedness |
| `b̥` has `devoiced` and no voicing; `t̬` has `revoiced` and no voicing | 349 | a devoiced or revoiced segment carries its base letter's voicing: merkmal's voicing for the grapheme without U+0325, U+030A and U+032C. This reproduces 1.x on 393 of 394 graphemes; the exception, `k̬`, is a 1.x inconsistency (it is voiced in 1.x, while `p̬` is voiceless) |
| `with-friction` | 11 | 1.x's (and merkmal 0.9's) spelling `with-frication` |

The lowered mid vowels (`ê̞ː`, `ô̞` and 6 more) were among M1's 11 differences. merkmal 1.0 now describes them as 1.x does (`mid`), so they no longer differ.

### Features: what still differs (96 graphemes, all kept under D1)

| grapheme(s) | 1.x | merkmal 1.0 (projected) | count |
|---|---|---|--:|
| `ç` and its variants | `sibilant` | not a sibilant | 44 |
| `ǁ` and the other lateral clicks | no place | `alveolar` | 44 |
| `ts̪ʰ` | not a sibilant | `sibilant` | 1 |
| `k̬` | `voiced` | `voiceless` (its base letter's voicing) | 1 |
| `ʈʂː`, `ǃǃ`, `ⁿgǃ`, and three unresolved graphemes | as in M1 | as in M1 | 6 |

### Parity on merkmal 1.0

| stream | cases | engine: C vs oracle(merkmal) | features: oracle(merkmal) vs oracle(1x) |
|---|--:|--:|---|
| catalogue | 1,602 | **0** | 19, all feature-only: `ç` without `sibilant`, and `ɫ` resolved |
| regression | 5 | **0** | 0 |
| blindrec (gate G1) | 50,000 | **0** | 3, all feature-only: an output `ç` without `sibilant`; **output graphemes identical in all 50,000** |
| random | 200,000 | **0** | 3,126 (M1: 789). 18 change graphemes (M1: 4): 12 through `ɫ`, 3 through `ʈʂː`, 2 through `ç`, and 1 more |

The `ç` cases that change graphemes are corrections. For example, `C → # @0[+voiceless,-voiced]` on `ʝ`:
- with 1.x's table it stays `ʝ`, because 1.x's `ç` is a sibilant and so is not the voiceless partner of `ʝ`;
- with merkmal 1.0 it gives `ç`.

**`ɫ` is not a merkmal change.** alteruphono `6e3497e` (PR #2) made the lookup normalisation map `ɫ` to `lˠ`, but did not update the oracle. With merkmal 0.9 or 1.0 alike, that left the C engine and the oracle disagreeing on every case with `ɫ`: 2 catalogue cases and 3 of the first 2,000 random cases. The oracle now applies the same equivalence when it runs on merkmal features, and the engine comparison is 0 everywhere.

`tests/c/test_context.c` also still expected the pre-`6e3497e` behaviour for IPA `ɡ`, so it had failed on `master` since that commit; that commit only ran the Python tests. It now expects `ɡ` to resolve as `g`.

### The change model

merkmal 1.0's `descriptive` feature vectors have **281 columns**; 0.9's had 62. The new columns include `Manner=…` and the parts of clusters (`c1:`…`c3:`). The pack loader checks a pack's columns against merkmal's, so a pack fitted with 0.9 is **refused** with a clear error, not mis-read.

Segment distances moved too:

| pair | 0.9 | 1.0 |
|---|--:|--:|
| d(p, b) | 0.125 | 0.143 |
| d(k, x) | 0.238 | 0.270 |
| d(i, j) | 0.326 | 0.169 |
| d(u, w) | 0.387 | 0.227 |

M3–M4b's fitted parameters therefore belong to merkmal 0.9; to be used with 1.0, the model must be refitted. The fitting data are not in this environment, so that refit is not done here.

blindrec's v16 packs and results stay reproducible with the vendored copy built against merkmal 0.9 (`af81477`/`1a8a90c`).

### Checks

- C tests (6 suites) pass under gcc and clang with `-Werror`, ASan and UBSan; new checks in `test_context.c` cover the four rules and two of the D1 cases.
- The four fuzzers ran 15 s each with no failure.
- The Python suite passes: 219 tests.

## N1: notation added for the casebook (2026-12-21)

Each N1 extension (ROADMAP N1, guide §2.5) gives a meaning to a form that 1.x refused, or accepted and never matched. The harness's random grammar reaches two of them, so this run is not 0. Every difference is listed below with its cause. Same oracle and flags as above (`b466d90` + `3fdb52b`, `--features merkmal --quantifiers fixed`), merkmal 1.0, seed 20261113.

| stream | cases | engine disagreements | of which different graphemes |
|---|---|---|---|
| catalogue | 1,602 | **0** | 0 |
| regression | 5 | **0** | 0 |
| random | 200,000 | 769 | 15 |

**Feature-only differences (754).** The forms are the same; only the features reported on an output segment differ. They are all on `ê̞` and `x̃ʷ`, two of the grammar's deliberately odd graphemes, which merkmal does not know. 1.x gives them no features. The fallback gives `ê̞` the features of `e̞` (the circumflex set aside as an accent) and `x̃ʷ` those of `xʷ`.

**Different graphemes (15).** Every case was inspected.

- **Fallback features: 8.** Because `x̃ʷ` is now a consonant, `R`, `K` or a right context matches it: `R+ > p`, `{VN|K|} > …`, `{K|ã|ʒ} > …`, `… / _ V R`. Because `ê̞` is now a vowel, the syllabification changes for four rules with `_.onset`, `_.nucleus` or `_.coda`.
- **Back-references in the match: 4.** These are `!S !# @1 > V`, `V !# @1 > :null:`, `!R i|C|ɔ @1 > …` and `E {L|ê̞} @1 > …`. In each, `@1` now matches the same sound as the first token, where 1.x matched nothing.
- **The left-context set fix: 3.** These predate N1, and the master build gives the same three. alteruphono `32d0232` (merged in `5264d1d`) corrected a choice set in the left context shifting the output's set index, in the fixed matcher (2 cases) and the quantified one (1). The oracle still has the 1.x behaviour. PARITY did not record this before.

A first run had a sixteenth case: `S @0 > :null: / !SV _` deleted `k e` in `b e ŋ j e k e y`. Once the left context shifted it, `@0` pointed at the left-context token. That was a bug of the extension, not a meaning anyone writes. A back-reference in the match now refers only to an earlier token of the focus, so `@0` never matches, as in 1.x. The case agrees again.

The other N1 forms are not in the random grammar, which never writes `:null:` as an input, `[...]` after a class, `_.coda` without `_`, `;`, a set of sequences, or an internal `#` in a cascade. Every rule that 1.x ran is unchanged by them. Their tests are in `tests/test_notation_v2.py` (42) and `tests/c/test_parser.c`.

### Checks

- The C tests (7 suites) pass with `-Werror`, under gcc and under clang with ASan and UBSan.
- The five fuzzers ran 60 s each with no failure, seeded with N1 notation. A first 30 s run found a heap overflow in the grapheme fallback: a malformed UTF-8 byte (the decoder's sentinel `0xFFFFFFFF`) was re-encoded as a 4-byte sequence. Fixed: malformed text gets no fallback and keeps no features, as in 1.x. The input is kept as `fuzz/corpus/n1_malformed_utf8`.
- The Python suite passes: 318 tests (276 before, plus 42 for N1).
- histling's casebook checker passes on the extended engine: 121 cases, all 191 executed examples giving their stated outputs, 0 errors.

## N2: the pause and the longest onset (2026-12-21)

N2 (ROADMAP N2, guide §2.5) adds `##`, the longest onset as a cascade setting, and antecedents for forms with interior boundaries. With their defaults none of these touches a rule 1.x ran:
- `##` was an unknown grapheme in 1.x and matched nothing.
- The onset limit defaults to 1.x's 3.
- Backward is unchanged for an input with no boundary inside it.

The harness was run again with the same oracle, flags and seed, on the first 50,000 random cases:

| stream | cases | engine disagreements | of which different graphemes |
|---|---|---|---|
| catalogue | 1,602 | **0** | 0 |
| regression | 5 | **0** | 0 |
| random | 50,000 | 201 | 2 |

Both grapheme differences are N1 causes listed above:
- `_.onset > :null:` on `# ê̞ ts h a ts #` is the fallback making `ê̞` a vowel;
- `!S !# @1 > V` is a back-reference in the match.

The 199 others are the feature-only differences on `ê̞` and `x̃ʷ`. N2 adds no difference.

### Checks

- The C tests (7 suites) pass under gcc with `-Werror`, and under clang with ASan and UBSan. test_derivation covers the onset limit and its argument checks.
- The five fuzzers ran 45 s each with no failure, seeded with `##` rules (`fuzz/corpus/n2_rule_seed`, `derivation_seed_n2`).
- The Python suite passes: 334 tests (318 before, plus 16 for N2).

## N3: stress, tone and morphological conditioning (2026-12-22)

N3 (ROADMAP N3, guide §2.5) reads stress and tone from the written marks of a vowel, adds tag-conditioned laws, and makes the cascade see through the morpheme boundary `+`. Unlike N1 and N2, N3 changes some outputs of rules 1.x ran:
- a vowel written with a stress or tone mark now carries prosodic labels (`stress`, `tone_44`, `H`, `tone`, and 1.x's tone name where the contour is one of 1.x's five), so its features differ from 1.x's;
- a modifier that changes such a vowel keeps the marks, and a tone added with a modifier is written: `@1[+with_high_tone]` on `a` gives `á`, where 1.x, finding no grapheme for it in its universe, kept `a` (but gave `ú` for `u`, which its universe has).

Tags and the boundary change nothing for a cascade without tags or `+`.

The harness was run again with the same oracle, flags and seed:

| stream | cases | engine disagreements | of which different graphemes |
|---|---|---|---|
| catalogue | 1,602 | **0** | 0 |
| regression | 5 | **0** | 0 |
| blindrec: gate G1's rule stream (2,000 rules × 25 words, seed 800) | 50,000 | **0** | 0 |
| random | 50,000 | 413 | 14 |

To separate N3's differences from the older ones, the N2 engine (branch at `40c1067`) and the N3 engine were run against each other on the same streams:
- blindrec's stream: no difference at all, graphemes or features. Its rules and words write no stress or tone, so blindrec's outputs are unchanged;
- random stream: 315 cases differ, every one with prosodic labels on the N3 side. 303 differ in features only (a vowel such as `é` or `â` now carries its tone), and 12 in graphemes, all `@k[+with_high_tone]` on a vowel that 1.x and N2 left unmarked (`a` > `á`, `ã` > `á̃`, `iː` > `íː`).

The two remaining grapheme differences against 1.x are the N1 causes listed above. `ê̞` (the fallback) now also carries its circumflex as a falling tone.

### Checks

- The C tests (7 suites) pass under gcc with `-Werror`, and under clang with ASan and UBSan. test_derivation covers tags (set, read back, cleared, argument checks), derivation, antecedents and check with tags, the boundary, stress and tone.
- The five fuzzers ran 45 s each with no failure. `fuzz_derivation` now conditions a law on a tag and derives with it when the first byte is odd; seeds `fuzz/corpus/n3_*`.
- The Python suite passes: 361 tests (334 before, plus 27 for N3 in `tests/test_notation_n3.py`).
- histling's casebook: 0 errors, 425 examples, 193 executed and 1 contrast (a tagged form derived with other tags).

## N5: fusion prosody, retroflex affricate spellings, quantified simultaneous laws (2026-12-23)

N5 (guide §2.5) fixes three silent failures that histling's Sinitic cascade met: a fusion dropped the tone of the vowels it removed; `tʂ`, `tʂʰ`, `dʐ` had no features; a simultaneous law refused quantified rules. It also adds an opt-in record of featureless sounds tested by a feature pattern, which changes no output.

The N5 engine was run against the engine it was built on (`5c74d47`) through the CLI, on the harness's streams (random seed 20261113):

| stream | cases | differences |
|---|---|---|
| catalogue | 1,602 | **0** |
| regression | 5 | **0** |
| blindrec: gate G1's rule stream | 50,000 | **0** |
| random | 200,000 | **0** |

None of these streams has a rule that N5 changes: the random grammar writes no `tʂ`-type spelling and no `;`, and no case fuses a vowel that has stress or tone into a vowel the rule writes as a literal. The N5 outputs are pinned by their own tests instead (below). C3 induction on 3,000 random tables (seed 7) gives results identical to the base engine's, and the C engine still agrees with the Python reference induction on 10,000 tables (seeds 7 and 20261113).

### Checks

- The C tests (8 suites) pass under gcc and clang with `-Werror` (gcc Release builds with `-Werror` stop, before and after N5, on `-Wmaybe-uninitialized` warnings in `src/induction.c`; N5 does not touch that file), and under gcc with ASan and UBSan. test_forward covers fusion (16 cases) and quantified rules in groups (4); test_context covers the six spellings, two pairs that are not affricates, and the watch (clones are not watched).
- The five fuzzers ran 15 s each with no failure.
- The Python suite passes: 614 tests (the refusal test of quantified simultaneous laws now checks that they apply; 40 new in `tests/test_notation_n5.py`).
- histling's casebook gives the same report as on the base engine: 0 errors, 425 examples, 193 executed and 1 contrast. histling's Sinitic cascade (`tools/sinitic_cascade.py --check`) reproduces unchanged: it states its fusions with back-references and its affricates as `ʈʂ`, the workarounds these fixes make unnecessary.


## N6: tone on syllabic consonants, one-digit tones, sounds with brackets, aligned carry (2026-12-24)

N6 (guide §2.5) fixes six tone faults that histling's Sinitic cascades (Xiamen, Fuzhou) met. Outputs change, by design, for these inputs only:

| fault | fix | outputs change for |
|---|---|---|
| 1. `V ŋ > ŋ̍` on `ɔ⁵⁵ ŋ` gave `ŋ̍` | syllabic consonants are tone-bearers, so the N5 fusion carry reaches them (`ŋ̍⁵⁵`) | fusions whose one written tone-bearer is a syllabic consonant, from a focus with a toned or stressed vowel |
| 2. `@1[tone_5]` ignored, `V[tone_5]` refused | `tone_N` is Chao's short tone everywhere; `a⁵` is read as `tone_5`, not `tone_55`; it is always written in digits; any other `tone_…` name that is no canonical contour (`tone_444`, `tone_6`) is refused in a modifier as in a match | forms written with a single superscript digit (`a⁵`: features `tone_5` for `tone_55`; `V[tone_55]` no longer matches it; a rewrite keeps `⁵` where it wrote `⁵⁵`); rules writing `tone_N` (refused or ignored before); modifiers with a malformed `tone_` name (accepted before, now parse errors) |
| 3. no tone pattern matched `ŋ̍⁵⁵` | a syllabic consonant carries the tone and stress features its marks write | forms with toned or stressed syllabic consonants (`ŋ̍⁵⁵`, `m̩³¹`, `ˈn̩`, `ŋ̌̍`): features, and any rule whose pattern now matches them |
| 4. `i[tone_213]` did not parse | a sound with a bracket is that sound so modified; matched by its features in any spelling, written as a modifier writes it | rules that were parse errors |
| 5. `V[…] > a` dropped the tone | an equal-length rewrite carries stress and tone position by position, as a fusion does; a sound matched as a literal (a grapheme or `x[...]`) states its marks and carries nothing, here and in fusion | a vowel or syllabic consonant matched by a pattern (class, bundle, negation, syllable position) with stress or tone, rewritten as a literal tone-bearer without its own (`V > e` on `á` gives `é`, was `e`); fusions whose removed toned vowel was matched as a literal (`ˈa ɯ > e` gives `e`, was `ˈe`); fusions writing a toned and an untoned vowel (`V V n > ý e` passes nothing, as the guide stated; it passed the tone to `e`) |
| 6. an added tone written `a˨˦` or `ŋ̌̍` by segment type | vowels and syllabic consonants follow one rule (the sound's own style if toned; Chao letters for a number, a diacritic for a name if not; digits for a short tone); documented why it follows the sound, not the form | `[syllabic] > @1[tone_24]` on `ŋ̍` writes `ŋ̍˨˦` (was `ŋ̌̍`) |

The N6 engine was run against the engine it was built on (`4140ad4`) through the CLI, on the harness's streams (random seed 20261113):

| stream | cases | differences |
|---|---|---|
| catalogue | 1,602 | **0** |
| regression | 5 | **0** |
| blindrec: gate G1's rule stream | 50,000 | **0** |
| random | 200,000 | **0** |

None of these streams writes a syllabic consonant with a tone or stress mark, a one-digit superscript, a `tone_` name or a sound with a bracket; and none rewrites a toned vowel matched by a class as a literal vowel (the random stream's `é`, `â`, `ê̞` never meet such a rule). So a second stream was drawn for N6: the same grammar with fifteen prosodic sounds (`á`, `ˈa`, `a⁵⁵`, `a⁵`, `e³¹`, `i²¹³`, `o˥˩`, `ŋ̍`, `ŋ̍⁵⁵`, `m̩³¹`, `n̩`, `ˈn̩`, `u⁴`, ...) added to the segments, six prosodic modifiers and four prosodic patterns (`[syllabic]`, `V[tone]`, `V[tone_5]`, `[syllabic,tone_55]`) added to the classes, and one prosodic sound put in every word (50,000 cases, seed 6). 18,564 differ, every one classified:

| kind | cases | cause |
|---|---|---|
| features only | 14,572 | a toned or stressed syllabic consonant or a one-digit tone, in the form or written by the rule, now carries `tone_…`/`stress` (3) or `tone_5` for `tone_55` (2) |
| base refused, N6 accepts | 3,835 | `tone_N` or a sound with a bracket in the rule (2, 4) |
| graphemes, tone and stress marks only | 118 | a syllabic consonant or one-digit tone involved: carry onto `ŋ̍` (1), `⁵` kept for `⁵⁵` (2), letters for a diacritic (6) |
| graphemes, tone and stress marks only | 23 | the aligned carry (5), each a pattern-matched toned vowel rewritten as a literal vowel (`V+ → œ` on `i²¹³` gives `œ²¹³`; `!t' → ɛ` on `e³¹` gives `ɛ³¹`) |
| graphemes, segments differ | 15 | a pattern now matching a toned syllabic consonant (`[syllabic,tone_55] -> x` on `ŋ̍⁵⁵`) (3), or backward on `u⁴` no longer proposing `u⁴⁴` (2) |
| N6 refuses | 1 | `[syllabic,tone_55]` now matches `ŋ̍⁵⁵` at a set position that the output set lacks: the set-mismatch error of 1.x (3) |

No difference is unexplained. Induction on 3,000 random tables (the generator of `tests/test_induction_parity.py`, seed 20261222) gives results identical to the base engine's; its inventory has no prosody. Latin > Spanish (`scripts/bench/induction/latin_spanish.py --no-knockouts`, cascades v1 and v2) gives byte-identical reports on both engines.

### Checks

- The C tests (8 suites) pass under gcc (Debug) and clang (Release) with `-Werror`, and under gcc with ASan and UBSan (gcc Release with `-Werror` still stops on the `-Wmaybe-uninitialized` warnings in `src/induction.c`, before and after N6). test_forward has 14 new cases, and the three N5 equal-length cases now carry (their N5 outputs noted beside them); test_parser has 9 new cases, and `x[+long]` now parses (x is a sound).
- The five fuzzers ran 15 s each with no failure; seeds `fuzz/corpus/n6_*`.
- The Python suite passes: 686 tests and 1 xfail (614 before; three N5 cases and two refusal tests updated, as above; one N5 case added; 71 new in `tests/test_notation_n6.py`).
- histling (its working tree, against this build): `casebook_check` 0 errors, 425 examples, 193 executed and 1 contrast, as before; `sinitic_cascade`, `sinitic_laws`, `sinitic_t4`, `sinitic_xiamen --no-induce` and `sinitic_fuzhou --no-induce` all reproduce (`--check`). Their tone codes for one-digit tones (Xiamen ⁵ as tone_44, Fuzhou 陽入 4 as 55) still work; they are no longer needed.

## N7: engineering for probatio, with no change to results (2026-12-24)

probatio, the blinded benchmark, asked for four engineering changes to `alteruphono.comparative.correspondence` and the build: `pip install` (it failed: setuptools refuses the absolute paths setup.py gave merkmal's sources; setup.py now mirrors them into `build/merkmal-sources/`), `alteruphono.version_info()` (C: `ap_build_info_get()`), `plain=True` on the correspondence-set reconstruction, and per-group errors (`on_error="record"`, `CorrespondenceAnalysis.errors`). None may change a result. The base is master `875b482`; the C changes are additions only (`ap_build_info_get`, the `build_info` binding), and the defaults of the Python changes keep the old code paths.

| check | base | N7 | result |
|---|---|---|---|
| engine, through the CLI (`run_parity.py`'s streams; random seed 20261113): catalogue 1,602, regression 5, blindrec G1 50,000, random 200,000 | `875b482` | `97477d0` (the last C change) | **0** differences in every stream |
| F2 blind Proto-Romance, `romance_blind.py reconstruct` then `score.py`, with and without `--drop-particle` | | | the 12 output files (`reconstruction.jsonl`, `sets.jsonl`, `splits.json`, `stats.json`, `scored.jsonl`, `scores.json`, twice) and the printed statistics **byte-identical** |
| Latin to Spanish, `latin_spanish.py --no-knockouts`, cascades v1 and v2 | | | reports and logs **byte-identical** |
| induction on 3,000 random tables (the generator of `tests/test_induction_parity.py`, seed 20261222) | | | **identical** |

The new options were also run on the F2 data (199 cognate sets): with `on_error="record"` the analysis (alignments, environments, set groups with members, proto-segments and costs, proto-forms) equals the default's and `errors` is empty; with `plain=True` the proto-forms equal `plain_form()` of the default ones (184 of 199 differ from the default, by the stress mark only: no F2 proto-segment is a unit), and alignments and set groups are unchanged; `reconstruct_by_columns(..., plain=True)` equals `plain_form()` of its default on every set.

**pip.** At the base, `pip install .` in a fresh venv, from a fresh clone beside a merkmal checkout, fails ("setup script specifies an absolute path"). `scripts/check_pip_install.sh` (new) clones HEAD and installs it four ways in throwaway venvs: `pip install .` beside merkmal, `pip install .` with only `AP_MERKMAL_SOURCE_DIR`, `pip install -e .`, and `python setup.py build_ext --inplace`; for each it checks where `alteruphono` is imported from and that `version_info()` reports the clone's commit and the `cc-by` profile, then runs the Python suite from outside the tree. On `d2c019c`, Python 3.13, it passed with build isolation (pip fetched setuptools 77 or later and wheel) and with `--no-build-isolation` (the venvs given setuptools 77 or later and wheel first): 701 tests and 1 xfail in each of the four installs, both times. Objects stay under `build/`. A CI workflow running the script on Python 3.12 and 3.13 was written but is not committed (the session could not push workflow files); it awaits the maintainer.

### Checks

- The C tests (8 suites) pass under gcc (Debug) and clang (Release) with `-Werror`, and under gcc with ASan and UBSan; the five fuzzers ran 15 s each with no failure. `scripts/check.sh` as committed (gcc Release, `-Werror`) still stops on the `-Wmaybe-uninitialized` warnings in `src/induction.c`, as before N7 (N6). test_context checks `ap_build_info_get`.
- The Python suite passes: 701 tests and 1 xfail (686 before; 5 new in `tests/test_version_info.py`, 10 new in `tests/test_correspondence.py`, among them deliberately bad groups).

## N8: blind trees and inferred units, with no change to default results (2026-12-24)

Two opt-in helpers for a caller without an expert tree or expert units (probatio's items 6 and 8): `infer_tree` (UPGMA on mean normalised or feature-weighted edit distance, or the star tree) and `infer_units` with `apply_units` and `units=` on `reconstruct_by_correspondences`. Every reconstruction also carries a diagnostic, `CorrespondenceAnalysis.tree_note`, and issues a `TreeShapeWarning` when the tree's shape kept segments found in one language only that a star tree would drop. The design, with the warning's arithmetic and the unit thresholds (k = 3, s = 2/3), was committed before any run (`c5b7e7a`, docs/v2/bench/reconstruction-trees-units-design.md). The change is Python only; the base is `ff0a769`, the change `f4ba6ab`.

| check | base | N8 | result |
|---|---|---|---|
| engine, through the CLI (`run_parity.py`'s streams; random seed 20261113): catalogue 1,602, regression 5, blindrec G1 50,000, random 200,000 | `ff0a769` | `f4ba6ab` | **0** differences in every stream (no C change) |
| F2 blind Proto-Romance, `romance_blind.py reconstruct` then `score.py`, with and without `--drop-particle` | | | the 12 output files and the printed statistics **byte-identical**; stderr gains one `TreeShapeWarning` per run (below) |

On the F2 data (199 sets): `units={}` gives the default analysis (alignments, set groups with members, proto-segments and costs, proto-forms) and records `units == {}`, where the default records None; `units="infer"` equals reconstructing `apply_units()` of `infer_units()`'s output. No reconstruction was scored with an inferred tree or inferred units: that is the next step, with its expectations committed first.

**The warning on the expert tree.** The bench's tree `((spa, por, cat, fra), ita, ron)` gives Italian and Romanian two sister clades each, so their lone vowels are reconstructed (0.8 × 2 = 1.6 < 2.0): the note counts 55 kept lone segments that a star tree's column arithmetic would drop (Italian 35, Romanian 20; 46 with `--drop-particle`). The output is unchanged; only the warning is new.

### Checks

- The C tests (8 suites) pass (gcc, Debug); the C code is unchanged.
- The Python suite passes: 728 tests and 1 xfail (701 before; 27 new in `tests/test_blind.py`, among them the executed lone-segment arithmetic: a lone vowel kept at s ≤ 2 and inserted at s = 3, a lone consonant kept at s = 3 and inserted at s = 4, the star never warning, and the note leaving the proto-forms equal to `reconstruct_by_columns`).

## N9: method version 2 of the correspondence-set reconstruction (2026-12-24)

probatio's item 1 (long forms) and item 7 (several forms per language). **A new method version, and the new default**: whether a column or a set group has a proto-segment is decided by counting gains and losses (`ChangeCosts.presence = "counted"`); version 1 (`"weighted"`, `version=1`) is the method as before. The change is Python only (`alteruphono/comparative/`); the base is `c9ef458`. Diagnosis `d35d528`, pre-registration `d8989aa` (alone, before any code), version 2 opt-in `809eae0`, scoring and the default change `7f25e1f` (docs/v2/bench/long-forms-results.md), the commit probatio should test.

| check | base | N9 | result |
|---|---|---|---|
| engine, through the CLI (`run_parity.py`'s streams; random seed 20261113): catalogue 1,602, regression 5, blindrec G1 50,000, random 200,000 | `c9ef458` | `7f25e1f` | **0** differences in every stream (no C change) |
| F2 blind Proto-Romance with version 1 selected (`romance_blind.py reconstruct --presence weighted`, then `score.py`, Collatinus), with and without `--drop-particle` | | | the 12 output files and the printed statistics **byte-identical**; stderr differs only in the script path and line number of the `TreeShapeWarning` |
| the nine blind runs of item 2 (`blind_runs.py`, which now passes `--presence weighted`) | | | every output file, `summary.json`, `report.md` and the printed report **byte-identical** |
| the four item-1 runs E0, B1, B3, B4 under version 1 (`long_forms_runs.py`) | | | output files byte-identical to the same runs at the base |

**Under the new default** the F2 bench changes (that is the point): sets 0.262 → 0.238 against Proto-Romance, 30 → 36 exact (with `--drop-particle` 0.255 → 0.241, 33 → 36); reconstruction sha256 ba4f3b44... (version 1: 9404511b..., as F2 reports).

**One fix in both versions.** A group with forms but none in a language of the tree now raises (or is recorded with `on_error="record"`); it took the first set group's proto-segment. No F2 group is of that kind, so no version-1 output there changes.

### Checks

- The C tests (8 suites) pass (gcc, Debug); the C code is unchanged.
- The Python suite passes: 778 tests and 1 xfail (728 before; 50 new in `tests/test_long_forms.py`: the star rule 2m ≥ n for every m < n ≤ 6 under version 2 and n < 2m under the alternative, version 1's weighted rule unchanged, the lone vowel on five trees, the segment chosen as version 1 wherever version 2 keeps the column, the tree note's threshold and warning, the bench case's 25 declared outputs, the out-of-tree group raised and recorded in both versions, `select_forms`, and the refusal of a list of forms). The version-1 arithmetic tests of `tests/test_blind.py` are pinned to `presence="weighted"`.
- `minority_material.py`: 25 of 25 outputs as declared.

## N10: method version 3 of the correspondence-set reconstruction, opt-in (2026-12-24)

probatio's reply on method version 2 (P5, part 2). **A new method version, opt-in; the default is unchanged**: version 3 (`ChangeCosts.presence = "counted-blocks"`, `version=3`) sends a tie in a block of columns to the gap, and `boundaries=True` reads `+` as a morpheme boundary for it. The pre-registered rule kept version 2 as the default (docs/v2/bench/v3-results.md). The change is Python only (`alteruphono/comparative/`); the base is `97c53dd`. Diagnosis `98654da`, pre-registration `9cd02ae` (alone, before any code), version 3 opt-in `9f73da8`, results and these notes in the commit that adds this section.

| check | base | N10 | result |
|---|---|---|---|
| engine, through the CLI (`run_parity.py`'s streams; random seed 20261113): catalogue 1,602, regression 5, blindrec G1 50,000, random 200,000 | `97c53dd` | `9f73da8` | **0** differences in every stream; the two Release CLI binaries are byte-identical (no C change) |
| F2 blind Proto-Romance under the default (version 2), with version 1 selected (`--presence weighted`), and with `--drop-particle`, then `score.py` with Collatinus | | | every output file and the printed statistics **byte-identical** |
| the twelve long-forms runs (`long_forms_runs.py`: E0, B1, B3, B4 under versions 1 and 2 and the alternative) | | | every output file and the report **byte-identical** |
| the nine blind runs of item 2 (`blind_runs.py`) | | | every output file, `summary.json`, `report.md` and the printed report **byte-identical** |
| `v3_runs.py`'s runs of versions 1 and 2 and of `counted-gap` on E0, B1, B3, B4 | | | `reconstruction.jsonl` byte-identical to the long-forms runs' v1, v2 and A |

### Checks

- The C tests (8 suites) pass (gcc, Debug); the C code is unchanged.
- The Python suite passes: 794 tests and 1 xfail (778 before; new in `tests/test_v3.py`: the method versions, `block_columns` with and without boundaries, the bench case's 64 declared outputs, version 3 only dropping segments version 2 keeps, A1 = version 2 on a star, `boundaries` without `+` giving version 2's ties, the pooled tie by attestations, the tree note, `boundaries` errors outside version 3).
- `tied_blocks.py`: 64 of 64 outputs as declared; `minority_material.py`: 25 of 25 (and under version 3, as declared).

## N11: empty proto-forms refused, with no change to any other output (2026-12-25)

probatio's reply on version 3 (P5, part 3): an empty proto-form under the alternative A1 on its UPGMA tree, for a two-language Polynesian set. **A guard, not a method change**: `reconstruct_by_correspondences` no longer returns a proto-form with no segment (it raises `EmptyProtoFormError`, a `ValueError`, with a note naming the group, or with `on_error="record"` records it in `errors` and gives no proto-form), and `reconstruct_by_columns` raises the same error. **Only formerly empty outputs change**; every output that had a segment is identical under every version and alternative. The cause (a correspondence attached by the missing relation takes its set group's decision without voting) is diagnosed in docs/v2/bench/empty-forms-diagnosis.md and not fixed: fixing it would change version 2's default outputs (draft pre-registration: docs/v2/bench/gapfree-prereg.md). The change is Python only (`alteruphono/comparative/`); the base is `af4b2d4`, diagnosis `656849e`.

| check | base | N11 | result |
|---|---|---|---|
| `empty_forms_guard_check.py`: every output of the diagnosis's 345 analyses, recorded at the base, against the same analyses with the guard (`on_error="record"`; and `reconstruct_by_columns` per group): Romance E0, B1, B3, B4, B5; synthetic deep families, seeds 1001 to 1010, both regimes, true, UPGMA and star trees; walworthpolynesian and yanglalo reflexes, star and UPGMA; each under versions 1, 2, 3, A1 and A2 | `af4b2d4` | guard | 67,415 pooled outputs: 67,404 identical, the 11 formerly empty ones now recorded errors, no other error; 67,415 column outputs: 67,406 identical, the 9 formerly empty ones now raise; **0 differences** |
| F2 blind Proto-Romance, `romance_blind.py reconstruct --run-info` for E0, B1, B3, B4, B5 under each of the five presence rules (25 runs) | | | every output file (`reconstruction.jsonl`, `sets.jsonl`, `stats.json`, `splits.json`, `run.json`) and stderr **byte-identical**; no Romance output was empty |
| `tied_blocks.py`, `minority_material.py` | | | 64 of 64 and 25 of 25 as declared |

The formerly empty outputs: under A1, walworthpolynesian set 1255 on the UPGMA tree (probatio's case); under A2, three Polynesian and one Lalo set on UPGMA and six synthetic sets (true and UPGMA trees). No output of versions 1, 2 or 3 was empty on these benches, so no version-1, 2 or 3 result recorded on them changes.

### Checks

- The C tests (8 suites) pass; the C code is unchanged.
- The Python suite passes: 825 tests and 1 xfail (794 before; 31 new in `tests/test_empty_forms.py`: probatio's reflexes in a minimal family of our own, empty under the counted rules on a star and under the tie rules at a binary root, kept by version 1 (star) and version 2 (root tie), kept whole by the columns alone; the missing relation as the cause; the default raising with the group named; the record mode; plain output; non-empty outputs unchanged; the columns path's guard).

## N12: method version 4 of the correspondence-set reconstruction, the new default (2026-12-25)

probatio's reply on version 3 (P5, part 3) and the empty-forms diagnosis. **A new method version, made the default by the maintainer's rule**: version 4 (`version=4`, `ChangeCosts(presence="counted", members="gap-free")`, now `ChangeCosts()`) is version 2 except that a correspondence with a segment in every language it attests is never sent to the gap by its set group's decision (docs/v2/bench/v4-results.md). The alternatives R2 (`members="own-presence"`) and R3 (`members="at-formation"`) are opt-in. A presence rule given by name keeps members `"group"`, so `ChangeCosts(presence="counted")` and `version=2` are version 2. Not pre-registered (waived by the maintainer; decisions fixed before scoring, in docs/v2/bench/gapfree-prereg.md). The change is Python only (`alteruphono/comparative/`); the base is `141f5d5`, version 4 opt-in `872fed0`, the default change in the commit that adds this section.

| check | base | N12 | result |
|---|---|---|---|
| engine | `141f5d5` | N12 | no C change (`git diff` of `src/`, `include/`, `CMakeLists.txt`, `python/`, `setup.py` empty); the two Release CLI binaries are byte-identical, so every `run_parity.py` stream is unchanged (the 1.x oracle checkout was not set up again here, so the streams themselves were not re-run) |
| `empty_forms_guard_check.py`, every output of the diagnosis's 345 analyses (Romance E0, B1, B3, B4, B5; synthetic deep seeds 1001 to 1010, both regimes, three trees; walworthpolynesian and yanglalo, star and UPGMA; each under versions 1, 2, 3, A1 and A2), against the work files recorded at `af4b2d4` | | `872fed0` (opt-in) | 67,415 pooled outputs: 67,404 identical, the 11 formerly empty ones recorded errors as in N11; 67,415 column outputs: 67,406 identical, 9 raise as in N11; **0 differences** |
| the same, after the default change | | N12 | the same 345 analyses, each presence rule named as before: the same counts, **0 differences** (every per-job result file identical to the `872fed0` run's) |
| F2 blind Proto-Romance, `romance_blind.py reconstruct --run-info` for E0, B1, B3, B4, B5 under each of the five presence rules (25 runs) | | `872fed0` and N12 | every output file (`reconstruction.jsonl`, `sets.jsonl`, `stats.json`, `splits.json`, `run.json`) and stderr (up to the checkout's path) **byte-identical** |
| F2, `romance_blind.py reconstruct` and `score.py` with Collatinus: the default, `--presence weighted`, `--drop-particle` | | `872fed0` | every output file and the printed statistics **byte-identical** |
| the same after the default change | | N12 | `--presence weighted` byte-identical; the base's default and `--drop-particle` runs reproduced byte for byte by `--presence counted` (and `--drop-particle --presence counted`); the new default's output is version 4's E0 run (2 of 199 sets change, none scored; the printed set-method scores are unchanged) |
| the twelve long-forms runs (`long_forms_runs.py`), the nine blind runs (`blind_runs.py`) | | `872fed0` and N12 | every output file, `summary.json`, `report.md` and the printed reports **byte-identical** |
| `tied_blocks.py`, `minority_material.py` | | `872fed0` and N12 | 64 of 64 and 25 of 25 as declared |

### Checks

- The C tests (8 suites) pass; the C code is unchanged.
- The Python suite passes: 897 tests and 1 xfail (825 before; 72 new, in `tests/test_v4.py`: the version mapping and the defaults, version 4 on probatio's reflexes in the minimal family of `test_empty_forms.py` on a star and at a binary root, every presence rule with R1, R2 and R3 keeping it, the group untouched, the columns path unchanged, R2 and R3 on a converse case, and R1 only adding segments, exactly where a gap-free column was dropped, on random sparse families under every presence rule).
- On every bench scored (Romance, the synthetic deep and wide sparse families, the seen reflexes), R1 changes exactly the sets with a dropped gap-free column, each new output a supersequence of the old, and no output with a gap-free column is empty under R1 (G1 in docs/v2/bench/v4-results.md).
