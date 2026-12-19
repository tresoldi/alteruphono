# The change model refitted on merkmal 1.0 (2026-12-19)

M3–M4b and the v16 packs were fitted with merkmal 0.9's `descriptive` features:
- 62 feature columns;
- d(p, b) = 0.125, d(i, j) = 0.326.

merkmal 1.0 has 281 columns and different distances (PARITY.md, "merkmal 1.0"). A pack fitted on 0.9 is refused by the 1.0 loader. So every step was rerun unchanged on merkmal 1.0, with the code as committed, the same inputs and the same seeds. This is a re-measurement, not a new experiment:
- no plan, gate, hyperparameter grid or split was changed;
- nothing was tuned on the results.

Vietic and Bora–Muinane had already been seen in M4, so every number on them is post hoc, as in M4b.

## Inputs

They were refetched on 2026-12-19, and every file matches its TRAINING_SPLIT.md §6 sha256:
- Lexibank at the pinned commits, with CRLF line endings as a git checkout gives them;
- kaikki's eight files, unchanged since 2026-11-13;
- Glottolog CLDF v5.2;
- Index Diachronica v10.2.

Index Diachronica was parsed as before, by blindrec's vendored copy, giving 5,646 rules.

## What merkmal 1.0 changed before any model ran: the alignments

The extraction aligns proto-form and reflex with merkmal's distance as the substitution cost. The ambiguity rule then drops pairs with two optimal alignments. With 1.0's distances, slightly more pairs are ambiguous:

| family | aligned (0.9 → 1.0) | ambiguous | opportunities |
|---|---|---|---|
| Austroasiatic (Vietic) | 371 → 370 | 3 → 4 | 1,080 → 1,073 |
| Bora–Muinane | 835 → 823 | 259 → 271 | 4,628 → 4,566 |
| fitting, all four families | | | 27,210 → 27,206 |

## M3 (catalogue only; no gate)

Log-loss, 0.9 → 1.0:

| model | Austroasiatic | Bora–Muinane |
|---|---|---|
| uniform | 2.689 → 2.680 | 2.293 → 2.279 |
| distance | 2.224 → 2.211 | 1.867 → 1.828 |
| catalogue | 2.628 → 2.619 | 2.204 → 2.186 |
| historia | 3.166 → 3.158 | 2.474 → 2.435 |

The ordering is unchanged: distance is the best of the four on both families.

## M4 gate: still **failed**, for the same reason

| | 0.9 (CALIBRATION_M4.md) | 1.0 |
|---|---|---|
| shrinkage σ, chosen by leaving one family out | 0.03 | 0.01 (0.03 is within 0.0001) |
| parameters | 438 | 1,752 (the feature columns widened) |
| β (distance) | 5.48 ± 0.10 | 5.97 ± 0.07 |
| λ (catalogue weight) | 0.265 ± 0.012 | 0.296 ± 0.012 |
| Vietic log-loss, fitted vs distance | 1.970 vs 2.178 | 1.994 vs 2.166 |
| Vietic paired difference, fitted − distance | −0.208 [−0.268, −0.153] | −0.172 [−0.230, −0.121] |
| Vietic ECE of P(change) | 0.166 | 0.193 |
| Bora–Muinane log-loss, fitted vs distance | 1.727 vs 1.843 | 1.718 vs 1.806 |
| Bora–Muinane paired difference, fitted − distance | −0.117 [−0.137, −0.095] | −0.087 [−0.108, −0.064] |
| Bora–Muinane ECE of P(change) | 0.095 | 0.075 |
| **condition 1** (beats every baseline) | pass, both | **pass, both** |
| **condition 2** (ECE < 0.05) | fail, both | **fail, both** |
| l/r asymmetry between vowels (reported) | +0.063 [−0.052, +0.179], covers 0 | **+0.127 [+0.051, +0.202], does not cover 0** |

On both families the fitted model's margin over distance narrowed under 1.0. This is expected, because 1.0's distance baseline itself got better (M3).

One reported sanity check changed: the l/r asymmetry. With 0.9 the model found no left/right direction between vowels, matching Index Diachronica (14 against 15). With 1.0 it finds a small one. That is not a gate condition, but it is the kind of artefact §6's design was meant to avoid. It has not been investigated. The likely place to look is the cluster and `Manner` columns that 1.0 added, which the source-feature terms now see.

## M4b (shape-only gate and rate modelling)

| question | Turkic (fresh, primary) | Vietic (post hoc) | Bora–Muinane (post hoc) |
|---|---|---|---|
| **Q1**, shape part: F1 − distance | 0.9: −0.272 [−0.471, −0.047] pass<br>1.0: **−0.248 [−0.439, −0.043] pass** | 0.9: −0.188 [−0.343, −0.051] pass<br>1.0: **−0.123 [−0.260, +0.005] fail** | 0.9: −0.172 [−0.225, −0.122] pass<br>1.0: **−0.134 [−0.194, −0.082] pass** |
| **Q2**, F2-adapted: ECE; log-loss − distance-adapted | 0.9: 0.038; −0.052 [−0.099, −0.014] pass<br>1.0: **0.036; −0.042 [−0.087, −0.006] pass** | 0.9: 0.138 fail<br>1.0: **0.137 fail** | 0.9: 0.088 fail<br>1.0: **0.076 fail** |

The fitting settings:
- F1 σ = 0.01;
- F2 σ = (0.03, 0.03), as before;
- λ = 0.290 (F1) and 0.263 (F2).

**The primary verdicts stand:** both gates pass on Turkic, the fresh family. On the post hoc families, Q1 on Vietic now misses narrowly: the interval's upper end is +0.005. The shape advantage over distance shrinks everywhere, again because 1.0's distance baseline is stronger.

## The v16 packs

`scripts/model/build_packs.py` rebuilt both packs under the git-ignored `data/derived/`. They contain Index Diachronica rules and are never committed.

| pack (1.0) | λ | β | catalogue rules |
|---|---|---|---|
| `v16_sim.pack` | 0.278 | 5.50 | 4,209 |
| `v16_real.pack` | 0.267 | 5.65 | 3,777 |

The 0.9 packs' λ and β were not recorded when they were built, so they cannot be compared here.

**Scorer check** (`tests/parity/model_parity.py` on the refitted M4 model): C and the Python fitter agree to **1.1 × 10⁻¹⁴** over 182,039 candidate scores on 5,639 opportunities.

**Loader check:** a pack with 0.9's 62 columns is refused with "incompatible feature system".

The v16 stage-5 test is **not** rerun. Its held-out families were scored once, under PREREG, with the 0.9 packs. That result, a failure, stands as recorded.

## In short

On merkmal 1.0, every conclusion of M3–M4b holds:
- the model predicts the shape of change better than distance on the fresh family;
- its rate is not calibrated across families.

Two numbers moved against the model:
- Vietic's post hoc Q1 now misses by 0.005;
- the l/r sanity check no longer covers 0.

The margin over the distance baseline narrowed because merkmal 1.0's distances are themselves better predictors.
