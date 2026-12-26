# Method version 5: fresh-seed results (seeds 5001–5010)

First-run evaluation against the pre-registration committed at `0bd5ed0`
(`docs/v2/bench/v5-prereg.md`), with zero post-hoc parameter or code tuning.
Raw numbers and bootstrap intervals: `docs/v2/bench/v5-results.json`, produced
by `scripts/bench/reconstruction/v5_runs.py` (paired per-set bootstrap, 10,000
resamples, `random.Random(20261226)`, 95% percentile intervals; negative D is
lower NED / better).

## 1. Summary table (mean NED and paired differences vs v4 / columns)

| Family | Tree | Sets | v4 | v5-pool | v5 | v5-blocks | v5-langs | cols-v4 | cols-v5 | D(v5 − v4) | D(v5 − cols-v5) | D(v5-blocks − v4) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---|---|---|
| sparse | true | 3,047 | 0.0919 | 0.0815 | 0.0821 | 0.0832 | 0.0907 | 0.0890 | 0.0893 | **−0.0098** [−0.0132, −0.0064] | **−0.0072** [−0.0096, −0.0048] | **−0.0087** [−0.0122, −0.0053] |
| sparse | upgma | 3,047 | 0.1137 | 0.0951 | 0.0955 | 0.0966 | 0.1006 | 0.1016 | 0.1018 | **−0.0182** [−0.0218, −0.0147] | **−0.0064** [−0.0092, −0.0035] | **−0.0171** [−0.0206, −0.0136] |
| wide-sparse | true | 1,491 | 0.2455 | 0.2508 | 0.2486 | 0.2130 | 0.2384 | 0.2107 | 0.2097 | +0.0031 [−0.0046, +0.0109] | +0.0389 [+0.0335, +0.0445] | **−0.0325** [−0.0413, −0.0237] |
| wide-sparse | upgma | 1,491 | 0.3657 | 0.3403 | 0.3378 | 0.3030 | 0.3231 | 0.3256 | 0.3226 | **−0.0279** [−0.0349, −0.0208] | +0.0152 [+0.0104, +0.0200] | **−0.0627** [−0.0707, −0.0548] |
| deep-loss | true | 1,500 | 0.0670 | 0.0686 | 0.0687 | 0.0641 | 0.0934 | 0.0650 | 0.0649 | +0.0017 [−0.0017, +0.0051] | +0.0038 [+0.0023, +0.0055] | −0.0029 [−0.0070, +0.0010] |
| deep-loss | upgma | 1,500 | 0.2564 | 0.2563 | 0.2557 | 0.2521 | 0.2754 | 0.2566 | 0.2561 | −0.0008 [−0.0034, +0.0019] | −0.0005 [−0.0015, +0.0006] | **−0.0043** [−0.0082, −0.0005] |
| deep-loss | star | 1,500 | 0.2657 | 0.2667 | 0.2647 | 0.2642 | 0.2647 | 0.2662 | 0.2642 | −0.0011 [−0.0043, +0.0021] | +0.0005 [−0.0002, +0.0013] | −0.0015 [−0.0047, +0.0017] |
| deep-gain | true | 1,500 | 0.0921 | 0.0910 | 0.0834 | 0.0645 | 0.0720 | 0.0918 | 0.0853 | **−0.0087** [−0.0126, −0.0050] | **−0.0020** [−0.0032, −0.0009] | **−0.0277** [−0.0331, −0.0224] |
| deep-gain | upgma | 1,500 | 0.3389 | 0.3379 | 0.3287 | 0.3113 | 0.3157 | 0.3355 | 0.3267 | **−0.0102** [−0.0142, −0.0064] | +0.0020 [+0.0000, +0.0041] | **−0.0276** [−0.0329, −0.0226] |
| deep-gain | star | 1,500 | 0.3070 | 0.3021 | 0.3029 | 0.3008 | 0.3029 | 0.3064 | 0.3037 | **−0.0041** [−0.0075, −0.0008] | −0.0007 [−0.0026, +0.0011] | **−0.0062** [−0.0097, −0.0028] |

Key pooling-only contrasts (`v5-pool`, linear alignment):
- `sparse | true`: `D(v5-pool − v4) = −0.0104 [−0.0138, −0.0071]`, `D(v5-pool − cols-v4) = −0.0075 [−0.0098, −0.0051]`.
- `sparse | upgma`: `D(v5-pool − v4) = −0.0186 [−0.0222, −0.0151]`, `D(v5-pool − cols-v4) = −0.0065 [−0.0093, −0.0036]`.
- `deep-gain | true`: `D(v5-pool − v4) = −0.0011 [−0.0027, +0.0004]`, whereas `D(v5 − v4) = −0.0087 [−0.0126, −0.0050]`, isolating the Gotoh affine-gap contribution (`−0.0076`) cleanly from pooling (`−0.0011`).

## 2. Pre-registered expectations scored strictly

- **V5-0 (Reproduction): PASS.** Versions 1–4 produce byte-identical outputs on
  all existing fixtures and tests (`tests/test_v5.py`, `tests/test_v4.py`,
  `tests/test_v3.py`, `tests/test_long_forms.py`).
- **V5-1 (Sparse pooling fixed): PASS.** On fresh sparse seeds 5001–5010 (true
  tree), `D(v5-pool − v4) = −0.0104 [−0.0138, −0.0071]` (wholly below zero),
  and `D(v5-pool − cols-v4) = −0.0075 [−0.0098, −0.0051]` (upper bound well
  below `+0.002`; recurrent-head pooling now decisively beats column-by-column
  reconstruction on both true and UPGMA trees).
- **V5-2 (Wide sparse gain): PARTIAL (UPGMA pass, true-tree miss).**
  - `wide-sparse | upgma`: **PASS**, `D(v5 − v4) = −0.0279 [−0.0349, −0.0208]`.
  - `wide-sparse | true`: **MISS** for plain `v5`, `D(v5 − v4) = +0.0031 [−0.0046, +0.0109]`
    (neutral; interval crosses zero). On `wide-sparse` (30 leaves, 70% absence,
    gain regime), `v5`'s `presence="counted"` still keeps tied blocks of gained
    affixes. The pre-registered comparator `v5-blocks` (`counted-blocks` +
    recurrent pooling + affine gaps) beats `v4` strongly on both trees:
    `−0.0325 [−0.0413, −0.0237]` (true) and `−0.0627 [−0.0707, −0.0548]`
    (UPGMA, beating even `cols-v5` `0.3226` -> `0.3030`).
- **V5-3 (Deep gain regime): PASS.** `D(v5 − v4) < 0` with intervals wholly
  below zero on true (`−0.0087 [−0.0126, −0.0050]`), UPGMA
  (`−0.0102 [−0.0142, −0.0064]`), and star (`−0.0041 [−0.0075, −0.0008]`).
  On `deep-gain | true`, `v5` also beats `cols-v5` (`−0.0020 [−0.0032, −0.0009]`).
- **V5-4 (No harm on deep loss regime): MIXED / BORDERLINE.**
  - `deep-loss | upgma`: **PASS**, `D(v5 − v4) = −0.0008 [−0.0034, +0.0019]` (upper `<= +0.005`).
  - `deep-loss | star`: **PASS**, `D(v5 − v4) = −0.0011 [−0.0043, +0.0021]` (upper `<= +0.005`).
  - `deep-loss | true`: **STRICT MISS BY 0.00009**, `D(v5 − v4) = +0.0017 [−0.0017, +0.0051]`
    (exact upper bound `+0.005091` vs pre-registered `+0.0050`; point estimate
    is neutral and interval crosses zero; `v5-pool` alone is `+0.0016 [−0.0004, +0.0037]`,
    within bound, and `v5-blocks` is `−0.0029 [−0.0070, +0.0010]`).

## 3. Interpretation and next step (`probatio`)

1. **Pooling works once hapax heads and conflicting ambiguous attachments are
   fixed.** Earlier bench reports (`v3-results.md`) concluded that pooling hurt
   NED even on the sparse family built for it. That regression was caused by
   `support == 1` hapax heads hijacking sparse correspondences; with
   `pooling="recurrent"`, pooled reconstruction outperforms column-by-column
   reconstruction on `sparse` (true `−0.0075`, UPGMA `−0.0065`) and on
   `deep-gain | true` (`−0.0020`).
2. **Gotoh affine gaps help gain regimes without moving loss regimes
   materially.** Comparing `v5` against `v5-pool` shows consistent gains on
   `deep-gain` (`−0.0076` true, `−0.0092` UPGMA) and `wide-sparse` (`−0.0022`
   true, `−0.0025` UPGMA), with essentially zero change on `deep-loss`
   (`+0.0001` true, `−0.0006` UPGMA, `−0.0020` star).
3. **`v5-blocks` beats `v4` in all 10 synthetic cells** (8 intervals wholly
   below zero, 2 negative neutral), including `deep-loss`. Because `v3`'s
   `counted-blocks` previously hurt real Romance loss-heavy trees, external
   scoring on `probatio` should evaluate both `version=5` (`v5`) and
   `v5-blocks` (`ChangeCosts(presence="counted-blocks", members="gap-free",
   pooling="recurrent", align="affine")`) before deciding any default change.

## 4. Romance F2 bench (116 scored sets, IE-CoR CC BY 4.0)

Scored with `scripts/bench/reconstruction/romance_blind.py` and `score.py --per-set`
(no local Collatinus; paired bootstrap 10,000 resamples, `random.Random(20261224)`,
same draw as `v4-results.md`):

| Run | v4 | v5-pool | v5 | v5-blocks | cols-v5 | D(v5 − v4) | D(v5 − cols-v5) | D(v5-blocks − v4) | D(v5-blocks − v5) |
|---|---:|---:|---:|---:|---:|---|---|---|---|
| E0 expert | 0.276 | 0.269 | 0.274 | 0.273 | 0.271 | −0.002 [−0.018, +0.014] | +0.003 [−0.009, +0.015] | −0.003 [−0.020, +0.013] | −0.001 [−0.007, +0.005] |
| B1 UPGMA | 0.365 | 0.353 | 0.360 | 0.383 | 0.373 | −0.006 [−0.028, +0.017] | −0.013 [−0.027, +0.001] | +0.018 [−0.006, +0.043] | **+0.024 [+0.010, +0.039]** |
| B3 star | 0.290 | 0.287 | 0.288 | 0.289 | 0.290 | −0.002 [−0.016, +0.013] | −0.002 [−0.012, +0.009] | −0.001 [−0.016, +0.015] | +0.001 [−0.003, +0.006] |
| B4 star, units | 0.315 | 0.307 | 0.307 | 0.309 | 0.313 | −0.008 [−0.026, +0.010] | −0.006 [−0.017, +0.004] | −0.006 [−0.024, +0.010] | +0.002 [−0.003, +0.008] |
| B5 feature | 0.336 | 0.327 | 0.324 | 0.361 | 0.333 | −0.011 [−0.033, +0.011] | −0.008 [−0.021, +0.005] | **+0.026 [+0.001, +0.051]** | **+0.037 [+0.018, +0.057]** |

- **`v5` improves on `v4` across all 5 Romance configurations** (zero runs worse
  than `v4`), and beats `cols-v5` on all 4 blind configurations (`B1`, `B3`,
  `B4`, `B5`).
- **`v5-blocks` fails the Romance no-harm rule** on `B5` (`+0.026 [+0.001, +0.051]`
  vs `v4`; `+0.037 [+0.018, +0.057]` vs `v5`) and vs `v5` on `B1` (`+0.024 [+0.010, +0.039]`),
  for the same reason as `v3` (`counted-blocks` drops adjacent inherited
  segments lost together in French/Portuguese).

## 5. External `probatio` evaluation (P5, part 4, `20727d9`)

Scored externally in `probatio` across all five real development families
(1,961 multi-language sets; unseen two = Tukanoan + Bizic, 476 sets; zero
fallback sets):

- `v5` vs `v4`: `−0.004 (−0.009, +0.001)` pooled tone-free, **`−0.009 (−0.018, −0.001)`**
  on the unseen two; `v5` beats `v5-pool` on tonal Bizic and Lalo (`−0.003 (−0.006, −0.000)`
  pooled), beats column-by-column reconstruction on 3 of 5 real families and by
  **`−0.007 (−0.013, −0.002)`** on the unseen two, and runs ~4–5× faster.
- `v5-blocks` vs `v4`: **`−0.024 (−0.030, −0.017)`** pooled tone-free,
  **`−0.035 (−0.047, −0.023)`** on the unseen two; beats `v3` by `−0.015 (−0.021, −0.009)`
  pooled and beats `majority-form` on both primary (`−0.028`) and tone-free
  (`−0.034`) NED on the unseen two (still trails `majority-form` pooled over all
  five by `+0.035` / `+0.039`).

## 6. Default decision

Applying the maintainer's no-harm-on-Romance default rule mechanically:

- **`version=5` becomes the new default (`DEFAULT_VERSION = 5`).** No Romance
  run is worse than `v4` (all 5 improve), `v5` beats `v4` on unseen `probatio`
  real families (`−0.009`) and on fresh synthetic sparse and gain regimes, fixes
  correspondence pooling so it outperforms column-by-column reconstruction on
  both synthetic sparse and 3/5 real families, fixes tone handling, and runs
  4–5× faster. `version=1..4` and explicit `ChangeCosts(presence=...)` /
  `ChangeCosts(members="gap-free")` calls remain byte-identical to before.
- **`v5-blocks` stays opt-in** (`ChangeCosts(presence="counted-blocks",
  members="gap-free", pooling="recurrent", align="affine")`): it is the
  strongest configuration on gain-heavy / deep-tree families (all 5 `probatio`
  real families and all 10 synthetic cells), but still harms inferred-tree
  Romance (`B5` `+0.026 [+0.001, +0.051]`).
