# Method version 3: results

The diagnosis (`v3-diagnosis.md`, 98654da) came first, then the
pre-registration, committed alone before any code of version 3
(`v3-prereg.md`, 9cd02ae), then version 3 opt-in with the alternatives, the
`boundaries` flag, the bench cases and the scoring script (9f73da8). This file
reports the first and only scoring of the declared runs
(`scripts/bench/reconstruction/v3_runs.py`; aggregates in `v3-results.json`)
and applies the pre-registered rule for the default.

Data: IE-CoR (Heggarty et al. 2023, CC BY 4.0), the six Romance daughters,
Latin read only by F2's scorer, Collatinus read locally; synthetic families
generated here (`deep_families.py`, evaluation seeds 1001 to 1010 and the
pooling family's 2001 to 2010, none of them read before scoring); the
reflexes of walworthpolynesian and yanglalo, descriptive only, proto-language
rows dropped as read (recorded in `seen-data.md`). No probatio gold was read.

**Caveats, as declared.** The Romance bench is not a pristine held-out test:
F2's Latin gold was read while E0 was developed, and the earlier versions'
scores were read before this rule was designed. The synthetic generator is
ours, and its gain regime was built to show what a tie on gained material
does.

## The answer

**Version 3 does not become the default.** Its tie rule shortens forms on
deep trees and is better on the synthetic families, but on Romance it is
measurably worse than version 2 on the two inferred binary trees (B1, UPGMA:
+0.028 [+0.014, +0.043]; B5, feature tree: +0.027 [+0.012, +0.043]). The
pre-registered rule (§9, condition 1) then keeps version 2 as the default;
version 3 is available as `version=3` (`ChangeCosts(presence="counted-blocks")`).

What went wrong on Romance is plain in the sets it changes. On B1, 33 sets
change, 20 of them scored: 19 worse, 1 better. The dropped material is
inherited segments that two or more daughters lost side by side by regular
change: French (and Portuguese) reduce a whole syllable or a cluster at once,
so two adjacent columns are empty in exactly the same languages, which is
what the adjacency definition of a block takes for a morpheme gained or lost
whole. On a binary tree such columns often tie, and version 3 sends them to
the gap: *k a l d o* becomes *k d o* (French and Portuguese lack *a l*),
*l u n ɡ o* becomes *l n o*, *k ˈo lː u* becomes *k u*. The diagnosis's
synthetic families had blocks only from morphology (gains and whole-morpheme
losses), never from two segments lost together by sound change, so the
generator did not test this confusion; the prereg's reason for RN ("blocks
are rare on Romance and mostly morphology") was wrong for the inferred trees.

## Romance (116 scored sets, against Proto-Romance)

NED, length minus gold, and the differences to version 2 (paired bootstrap,
10,000 resamples, `random.Random(20261224)`). Majority: 0.369, length − gold
+0.89.

| run | NED v1 | NED v2 | NED v3 | D(v3 − v2) [95%] | length v2 | length v3 | L(v3 − v2) [95%] | exact v2/v3 |
|---|---|---|---|---|---|---|---|---|
| E0 expert tree, expert units | 0.262 | 0.238 | 0.240 | +0.002 [+0.000, +0.004] | −0.01 | −0.03 | −0.02 [−0.04, +0.00] | 36/36 |
| B1 UPGMA, no units | 0.337 | 0.332 | 0.360 | **+0.028 [+0.014, +0.043]** | −0.16 | −0.40 | −0.24 [−0.36, −0.14] | 14/10 |
| B3 star, no units | 0.274 | 0.260 | 0.261 | +0.002 [+0.000, +0.004] | +0.04 | +0.00 | −0.04 [−0.10, +0.00] | 27/27 |
| B4 star, inferred units | 0.296 | 0.290 | 0.291 | +0.001 [+0.000, +0.003] | −0.25 | −0.28 | −0.03 [−0.07, +0.00] | 24/24 |
| B5 feature tree, no units | 0.301 | 0.309 | 0.337 | **+0.027 [+0.012, +0.043]** | −0.07 | −0.36 | −0.29 [−0.41, −0.18] | 22/17 |

The alternatives beside (NED; length − gold):

| run | A1 (ties by languages) | D(A1 − v2) | A2 (ties to the gap) | D(A2 − v2) |
|---|---|---|---|---|
| E0 | 0.236 (−0.05) | −0.002 [−0.006, +0.001] | 0.253 (−0.29) | +0.015 [−0.002, +0.032] |
| B1 | 0.342 (−0.29) | +0.010 [−0.005, +0.027] | 0.437 (−1.51) | +0.105 [+0.069, +0.141] |
| B3 | 0.260 (+0.04) | identical output | 0.300 (−0.47) | +0.040 [+0.020, +0.060] |
| B4 | 0.290 (−0.25) | identical output | 0.334 (−0.66) | +0.045 [+0.027, +0.062] |
| B5 | 0.298 (−0.23) | −0.011 [−0.026, +0.003] | 0.427 (−1.54) | +0.118 [+0.082, +0.155] |

Sets against columns under version 3: E0 +0.007 [−0.002, +0.018], B1 −0.001,
B3 +0.004, B4 +0.003, B5 −0.006 (all intervals include zero). Tree-driven
lone columns (the tree note): E0 v2 11 → v3 10, B1 12 → 12, B5 11 → 9, stars
0. Mean absolute length error rises under version 3 on B1 (0.71 → 0.86) and
B5 (0.64 → 0.79): the forms are now too short.

## Synthetic deep families (evaluation seeds 1001 to 1010; 1,500 sets per regime)

NED (length − gold), sets. Paired bootstrap per regime,
`numpy.random.default_rng(20261224)`.

**Loss regime** (material lost; few gains). Majority 0.329 (+1.75); modal
form 0.319 (−0.61).

| tree | v1 | v2 | v3 | A1 | A2 | v3 boundaries |
|---|---|---|---|---|---|---|
| true | 0.127 (+0.52) | 0.089 (+0.15) | **0.087 (+0.09)** | 0.109 (−0.17) | 0.136 (−0.44) | 0.088 (+0.14) |
| UPGMA | 0.267 (+0.70) | 0.250 (+0.13) | **0.247 (+0.04)** | 0.293 (−0.40) | 0.336 (−0.97) | 0.248 (+0.11) |
| star | 0.262 (+0.14) | 0.298 (−0.41) | 0.297 (−0.41) | 0.298 (−0.41) | 0.304 (−0.49) | 0.298 (−0.41) |

**Gain regime** (suffixes, compounds, reduplication gained in clades).
Majority 0.504 (+4.64); modal form 0.280 (+0.35).

| tree | v1 | v2 | v3 | A1 | A2 | v3 boundaries |
|---|---|---|---|---|---|---|
| true | 0.229 (+1.57) | 0.127 (+0.60) | 0.111 (+0.38) | 0.111 (+0.24) | **0.108 (−0.23)** | 0.123 (+0.56) |
| UPGMA | 0.409 (+2.51) | 0.343 (+1.31) | 0.323 (+0.93) | **0.313 (+0.69)** | 0.325 (−0.02) | 0.337 (+1.23) |
| star | 0.345 (+1.48) | 0.311 (+0.70) | 0.310 (+0.69) | 0.311 (+0.70) | **0.307 (+0.61)** | 0.311 (+0.70) |

D(v3 − v2): loss true −0.002 [−0.004, −0.000], UPGMA −0.003 [−0.005,
−0.001], star −0.001 [−0.002, +0.000]; gain true −0.016 [−0.020, −0.013],
UPGMA −0.020 [−0.024, −0.016], star −0.001 [−0.001, −0.000]. Both regimes on
UPGMA: −0.011 [−0.014, −0.009]. Version 3 is better than version 2 in five of
six configurations and worse in none; better than version 1 everywhere except
the loss-regime star (+0.036), where version 1's long forms happen to suit
the generator.

Against the modal form, version 3 is ahead on the true trees (−0.232 loss,
−0.169 gain), on loss-regime UPGMA (−0.073) and star (−0.022), and behind on
the gain regime's UPGMA (+0.043) and star (+0.031), as expected. Tree-driven
lone columns: gain UPGMA v2 40 → v3 6, true trees 69 → 47 (loss) and 35 → 16
(gain).

## Seen reflexes (descriptive; no gold)

Columns kept per set, and mean length minus the median reflex length:

| family, tree | v2 | v3 | A1 | A2 |
|---|---|---|---|---|
| Polynesian, star | 4.90, +0.30 | 4.64, +0.04 | 4.90, +0.30 | 4.50, −0.11 |
| Polynesian, UPGMA (depth 13) | 5.14, +0.54 | 4.66, +0.06 | 4.87, +0.27 | 4.24, −0.36 |
| Lalo, star | 5.58, +0.41 | 5.49, +0.31 | 5.58, +0.41 | 5.40, +0.22 |
| Lalo, UPGMA | 6.17, +0.99 | 5.56, +0.38 | 5.58, +0.41 | 4.94, −0.23 |

Version 3 drops exactly the tied block columns the diagnosis counted (P1:
171, 320, 103, 659). On the deep UPGMA trees it brings the forms to about the
median reflex length; whether that is closer to the proto-forms is for
probatio's held-out families to say: these numbers say nothing about NED.

**The Polynesian example** (set 48, reflexes only): UPGMA v2 `n n a m u`, v3
`n n a m u`, A1 `n a m u`, A2 `a m u`, v3 with boundaries `n n a m u`; star
`n a m u` under every rule. Version 3 leaves it as it is, as declared: neither
*n* is in a block (the first is a single tied column at the root, the second a
majority column with a tie at the root), so the tie keeps it. Only A1, which
breaks ties by the number of languages, removes the doubled *n*, and A1 is
worse than version 2 on loss-regime trees.

## The expectations, scored

64 of 88 hold. The failures in full:

| id | test | estimate [95%] | verdict |
|---|---|---|---|
| S3 | D(v3 − v2), loss, true: no difference | −0.002 [−0.004, −0.000] | fails: better, interval excludes zero |
| S3 | D(v3 − v2), gain, true: no difference | −0.016 [−0.020, −0.013] | fails: better |
| S3 | D(v3 − v2), loss, UPGMA: no difference | −0.003 [−0.005, −0.001] | fails: better |
| S3 | D(v3 − v2), gain, star: no difference | −0.001 [−0.001, −0.000] | fails: better (by a hair) |
| S6 | D(A1 − v2) positive, gain, true | −0.016 [−0.021, −0.012] | fails: A1 better |
| S6 | D(A1 − v2) positive, gain, UPGMA | −0.030 [−0.036, −0.025] | fails: A1 better |
| S7 | D(A2 − v2) positive, gain, true | −0.019 [−0.026, −0.012] | fails: A2 better |
| S7 | D(A2 − v2) positive, gain, UPGMA | −0.018 [−0.026, −0.011] | fails: A2 better |
| S7 | D(A2 − v2) positive, gain, star | −0.004 [−0.006, −0.002] | fails: A2 better |
| S8 | D(v3 − A1) < 0, gain, UPGMA | +0.011 [+0.005, +0.016] | fails: A1 better than v3 |
| S8 | D(v3 − A2) < 0, gain, UPGMA | −0.001 [−0.008, +0.005] | fails: no difference |
| B1 | D(v3 boundaries − v3) not positive, gain, true | +0.012 [+0.009, +0.016] | fails: boundaries worse |
| B1 | same, gain, UPGMA | +0.013 [+0.010, +0.017] | fails |
| B1 | same, gain, star | +0.001 [+0.000, +0.001] | fails |
| B1 | D(v3 boundaries − v3) < 0, gain, UPGMA | +0.013 [+0.010, +0.017] | fails: opposite direction |
| PO1 | D(sets − columns) < 0, pooling family, v3 | +0.014 [+0.011, +0.018] | fails: pooling worse |
| PO1 | same, v2 | +0.016 [+0.013, +0.020] | fails: pooling worse |
| RL | L(v3 − v2) < 0, E0 | −0.02 [−0.04, +0.00] | fails: interval reaches zero |
| RL | L(v3 − v2) < 0, B3 | −0.04 [−0.10, +0.00] | fails: interval reaches zero |
| RL | L(v3 − v2) < 0, B4 | −0.03 [−0.07, +0.00] | fails: interval reaches zero |
| RN | D(v3 − v2) no difference, B1 | +0.028 [+0.014, +0.043] | fails: worse |
| RN | D(v3 − v2) no difference, B5 | +0.027 [+0.012, +0.043] | fails: worse |
| RM | v3 − majority < 0, B1 | −0.009 [−0.045, +0.026] | fails: interval includes zero |
| RM | v3 − majority < 0, B5 | −0.033 [−0.071, +0.003] | fails: interval includes zero |

What holds: S1 (v3 shorter than v2 in all six synthetic configurations), S2
and S4 (better on UPGMA), S5 (all six comparisons with the modal form), S6's
loss half and A1 = v2 on both stars, S7's loss half, S8's loss half, B1's
loss half, RL on B1 and B5, RN on E0, B3, B4, RM on E0, B3, B4, RA1 (A1 = v2
on B3 and B4, no difference on E0, B1, B5), RA2 (A2 worse on B1, B3, B4, B5),
T (tree-driven columns 0 on stars, not more than v2 elsewhere), R (v1, v2
and A2 reproduce the long-forms runs' v1, v2 and A byte for byte), P1 and P2
(all nine example outputs), and the bench cases.

**What the failures say.**

* *S3, S6, S7, S8 (gain regime).* The gain regime's ties were mostly gained
  material, and any rule that sends more ties to the gap is better there: A1
  and A2 beat version 2 on the gain regime's true and UPGMA trees, A1 beats
  version 3 on UPGMA. The expectation that only tied *blocks* carry the
  gained material was wrong: tied single columns in the gain regime are also
  often gained (the diagnosis put 11–29% of tied singles as gained, and on
  deep trees that was enough). On the loss regime the order is as expected:
  version 3 best, then version 2, A1, A2. So the two regimes disagree about ties, and Romance
  sides with the loss regime.
* *B1.* Reading `+` makes version 3 worse in the gain regime, not better.
  The morpheme definition is stricter than adjacency. A likely reason, not
  checked: a gained morpheme that later lost segments in some languages no
  longer has all its segments in same-pattern columns, so it is not a block,
  and its tie keeps it. The flag
  stays opt-in and untested on Romance (the bench drops `+`).
* *PO1.* Pooling is worse than deciding each column alone even on the family
  built for it (six languages, 3,106 sets, most with two or three
  daughters): +0.014 under v3, +0.016 under v2. The prereg's decision text
  applies: pooling has not been seen to help in any configuration, including
  the one designed for it; it is kept for the set groups and the reports it
  gives, not for accuracy (now in `docs/guide.md`).
* *RL.* On the stars and the expert tree version 3 changes too few sets for
  the length difference to clear zero (E0 4 sets, B3 7).
* *RN, RM.* Version 3 is worse on B1 and B5, the binary inferred trees, for
  the reason above (adjacent sound-change losses read as blocks); its lead
  over majority there is no longer clear.

## The default (§9)

1. Romance D(v3 − v2) positive excluding zero: **B1 and B5**. Condition fails.
2. Synthetic UPGMA pooled D(v3 − v2) −0.011 [−0.014, −0.009], and no
   configuration positive excluding zero. Condition holds.
3. Bench cases: `tied-blocks.json` 64 of 64 and `minority-material.json` 25
   of 25 as declared under version 3. Condition holds.

So **version 2 stays the default**; version 3 is opt-in. The alternatives and
`boundaries` were never candidates.

## Corrections and order of work

* The scoring job was stopped once by a time limit during its synthetic
  phase, after the 25 Romance runs had been written and before anything was
  scored or printed. It was restarted with `--skip-romance-runs`, reading the
  same Romance outputs. No number was seen before the restarted run's.
* Before scoring, the script was run once with `--smoke` (development seeds 1
  and 2 of both generators, no Romance) to check that it ran; its numbers are
  development figures and nothing was changed after it.
* Nothing was tuned after scoring; every number above is the first run's.

## What probatio should test

Version 2 stays the default, so probatio's earlier configuration is unchanged
by this step. If probatio wants to test version 3, it is `version=3` on
`reconstruct_by_correspondences` and `reconstruct_by_columns`, at the commit
named in the CHANGELOG. Our expectation for probatio's deep UPGMA trees is
shorter forms (Polynesian and Lalo come close to the median reflex length),
not a known NED gain: on Romance the same rule cost 0.028 on UPGMA.

## Limits

* The block test is adjacency, and Romance shows adjacency cannot tell a
  morpheme from two segments lost together by sound change. A test that
  could (`+` where a dataset marks it) made things worse on our synthetic
  families for the reason given under B1.
* The synthetic generator does not lose adjacent segments together by sound
  change; it should, before any further rule on blocks is scored with it.
* The two synthetic regimes disagree about ties; which one probatio's
  families resemble is not known from reflexes alone.

## Reproducing

```
PYTHONPATH=.:scripts/bench/induction:scripts/bench/reconstruction \
  python3 scripts/bench/reconstruction/v3_runs.py \
  --collatinus lemmes.la --lexibank DIR --jobs 4
```

About 1.5 hours on four cores. `DIR` holds the walworthpolynesian and yanglalo
clones (the seen register); without `--lexibank` the descriptive part and P1,
P2 are skipped.
