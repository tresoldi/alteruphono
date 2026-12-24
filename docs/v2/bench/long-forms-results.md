# Long forms (probatio items 1 and 7): results

The fix, the runs, the measures and the expectations were committed alone
before the fix was written (`long-forms-prereg.md`, commit d8989aa), after
the diagnosis (`long-forms-diagnosis.md`, d35d528). The fix came next
(809eae0, version 2 opt-in); this file reports the first and only scoring of
the declared runs, and applies the pre-registered rule for the default.
Data: IE-CoR (Heggarty et al. 2023, CC BY 4.0), the six Romance daughters,
Latin read only by the scorer; F2's scorer and lattice unchanged; Collatinus
read locally, as in F2's numbers. Nothing was run on probatio's families
except the one descriptive example (P), on reflexes.

**Caveat, as declared.** The bench is not a pristine held-out test: F2's
Latin gold was read while E0 was developed, and the blind runs' scores were
read before this fix was designed.

## The answer

Counting gains and losses instead of weighing them (method version 2)
removes the excess length and improves NED in every run; nowhere is it
worse. Against Proto-Romance, on the 116 scored sets:

| run | NED v1 | NED v2 | D(v2 − v1) [95%] | length − gold v1 | length − gold v2 |
|---|---|---|---|---|---|
| E0 (expert tree, expert units) | 0.262 | **0.238** | −0.024 [−0.044, −0.006] | +0.46 | **−0.01** [−0.16, +0.15] |
| B1 (UPGMA, no units) | 0.337 | 0.332 | −0.005 [−0.028, +0.018] | +0.43 | −0.16 [−0.34, +0.03] |
| B3 (star, no units) | 0.274 | **0.260** | −0.014 [−0.030, +0.001] | +0.28 | **+0.04** [−0.13, +0.23] |
| B4 (star, inferred units) | 0.296 | 0.290 | −0.006 [−0.025, +0.010] | +0.07 | −0.25 [−0.41, −0.08] |

Majority: 0.369, length − gold +0.89. Version 2's gain over majority on E0
is 0.131 [0.102, 0.162] (version 1: 0.107). The expert configuration and the
blind star both end with forms of the right length on average; the mean
absolute length error falls from 0.65 to 0.46 (E0) and 0.59 to 0.51 (B3).
UPGMA stays the worst tree (B1v2 − B3v2 = +0.072 [+0.040, +0.104]): the fix
shortens its forms (most of all) but does not repair an alignment along a
wrong tree.

The alternative (ties to the gap) shortens further and is worse than
version 2 in three runs of four: direction as a tie-break is worth
0.04 to 0.10 NED on the stars and UPGMA.

**Default.** The pre-registered rule (§2): version 2 becomes the default if
none of D(v2 − v1) for E0, B1, B3, B4 is positive with an interval excluding
zero, and the bench case comes out as declared. Both hold (no run is worse;
the bench case is 25 of 25). **Version 2 is the default from this commit**
(`ChangeCosts.presence = "counted"`); version 1 stays available, byte for
byte, with `version=1` or `presence="weighted"`.

## Every run

Paired bootstrap 95% intervals, 10,000 resamples, seed 20261224, one draw
shared by all twelve runs. "Columns" is the same criterion column by column
(no pooling). Tree-driven: the tree note's count, by language.

| run | NED vs PR | − majority | length − gold PR | mean abs length error | − gold Latin | NED vs Latin | exact PR | columns NED | columns length − gold | warnings | tree-driven |
|---|---|---|---|---|---|---|---|---|---|---|---|
| E0-v1 | 0.262 | −0.107 [−0.132, −0.082] | +0.46 [+0.25, +0.68] | 0.65 | +0.22 | 0.534 | 30 | 0.257 | +0.47 | 1 | 55 (ita 35, ron 20) |
| E0-v2 | 0.238 | −0.131 [−0.162, −0.102] | −0.01 [−0.16, +0.15] | 0.46 | −0.33 | 0.525 | 36 | 0.230 | +0.02 | 1 | 11 (ita 10, ron 1) |
| E0-A | 0.253 | −0.116 [−0.150, −0.084] | −0.29 [−0.46, −0.13] | 0.57 | −0.66 | 0.521 | 28 | 0.256 | −0.31 | 0 | 0 |
| B1-v1 | 0.337 | −0.032 [−0.057, −0.009] | +0.43 [+0.22, +0.66] | 0.74 | +0.18 | 0.562 | 13 | 0.342 | +0.43 | 1 | 26 (fra 6, por 2, ron 18) |
| B1-v2 | 0.332 | −0.038 [−0.070, −0.005] | −0.16 [−0.34, +0.03] | 0.71 | −0.50 | 0.550 | 14 | 0.334 | −0.11 | 1 | 12 (fra 7, por 2, ron 3) |
| B1-A | 0.437 | +0.067 [+0.024, +0.109] | −1.51 [−1.73, −1.29] | 1.58 | −2.02 | 0.627 | 4 | 0.433 | −1.44 | 0 | 0 |
| B3-v1 | 0.274 | −0.096 [−0.124, −0.069] | +0.28 [+0.09, +0.48] | 0.59 | +0.03 | 0.535 | 25 | 0.276 | +0.33 | 0 | 0 |
| B3-v2 | 0.260 | −0.109 [−0.139, −0.081] | +0.04 [−0.13, +0.23] | 0.51 | −0.28 | 0.528 | 27 | 0.257 | +0.04 | 0 | 0 |
| B3-A | 0.300 | −0.070 [−0.103, −0.038] | −0.47 [−0.67, −0.28] | 0.75 | −0.90 | 0.527 | 18 | 0.295 | −0.46 | 0 | 0 |
| B4-v1 | 0.296 | −0.074 [−0.108, −0.041] | +0.07 [−0.12, +0.27] | 0.59 | −0.28 | 0.553 | 25 | 0.294 | +0.10 | 0 | 0 |
| B4-v2 | 0.290 | −0.080 [−0.114, −0.047] | −0.25 [−0.41, −0.08] | 0.61 | −0.62 | 0.548 | 24 | 0.286 | −0.24 | 0 | 0 |
| B4-A | 0.334 | −0.035 [−0.073, +0.002] | −0.66 [−0.86, −0.47] | 0.89 | −1.15 | 0.555 | 18 | 0.326 | −0.63 | 0 | 0 |

The v1 rows are the blind runs of `romance-blind-results.md`, reproduced
exactly (R below). Pooling still adds nothing: sets − columns includes zero
in all twelve runs (from −0.005 to +0.008). Lone columns kept (of 158 on E0,
148 on B1, 159 on B3, 117 on B4): v1 132, 92, 63, 55; v2 45, 48, 39, 36.

## The expectations, scored

Rule as declared: a signed expectation holds when the point estimate has the
sign and the 95% interval excludes zero; a "no difference" expectation holds
when the interval includes zero. 36 tests from 17 expectations: **31 hold,
5 fail.**

| expectation | tests | outcome |
|---|---|---|
| R, version 1 reproduces everything | nine blind runs, default bench ± `--drop-particle` | holds (byte-identical; E0 sha256 9404511b...) |
| L1, version 2 shortens every run | E0, B1, B3, B4 | 4 hold (−0.47, −0.59, −0.23, −0.32 segments) |
| L2, E0 and B3 no longer clearly long | E0v2, B3v2 | 2 hold (−0.01 [−0.16, +0.15], +0.04 [−0.13, +0.23]) |
| L3, UPGMA and star alike in length under v2 | B1v2 − B3v2 | **fails** (−0.20 [−0.37, −0.03]) |
| N1, E0: no difference | E0v2 − E0v1 | **fails** (−0.024 [−0.044, −0.006]: better) |
| N2, B3: no difference | B3v2 − B3v1 | holds (−0.014 [−0.030, +0.001]) |
| N3, B4: no difference | B4v2 − B4v1 | holds (−0.006 [−0.025, +0.010]) |
| N4, B1: version 2 better | B1v2 − B1v1 | **fails** (−0.005 [−0.028, +0.018]) |
| N5, UPGMA still worse than star | B1v2 − B3v2 | holds (+0.072 [+0.040, +0.104]) |
| N6, version 2 beats majority | E0, B1, B3, B4 | 4 hold |
| A1, alternative shorter than v2 | E0, B1, B3, B4 | 4 hold |
| A2, alternative worse than v2 | E0, B1, B3, B4 | 3 hold; **E0 fails** (+0.015 [−0.002, +0.032]) |
| A3, alternative runs short | E0, B1, B3, B4 | 4 hold |
| T, tree note: 0 on stars, fewer than v1 on trees | E0 55 → 11, B1 26 → 12, B3 0, B4 0 | 4 hold |
| B, the bench case | 25 outputs, both versions and methods | holds (25 of 25) |
| item 7: no Romance change; the helper's choice | | holds |
| P, the probatio example | Polynesian set 48, UPGMA tree | **fails** (`n n a m u`, not `n a m u`) |

The failures in full:

1. **L3.** UPGMA under version 2 is shorter than the star, by 0.20 segments
   [0.03, 0.37], where no difference was expected. Version 2 drops more on
   UPGMA (net 106 columns against 65, as the column arithmetic said), and
   that more than cancels version 1's +0.16: the expectation's "roughly
   cancels" was wrong in size. UPGMA's forms now run short, if anything (−0.16
   [−0.34, +0.03]), and it is still the worst tree in NED.
2. **N1.** On E0, version 2 is better than version 1 (−0.024), where no
   difference was expected. The reason given, that the tree-driven lone
   segments cost nothing, was read from E0 − X2 (+0.006), which compared
   trees, not the gap rule; and the gap rule also drops E0's non-lone
   minority material (material in one root branch, 2-of-5 and 2-of-6
   columns). Of the 116 scored sets, 45 change length; 27 are better and 16
   worse. The direction is the favourable one; the expectation was wrong.
3. **N4.** On UPGMA the improvement is small and its interval includes zero
   (−0.005 [−0.028, +0.018]): right direction. B1 changes most in length (64
   sets), with 34 better and 25 worse: the changes go both ways, and were
   not examined further (a post hoc reading would not be a test).
4. **A2, E0.** On the expert tree the alternative is worse than version 2 by
   0.015, interval [−0.002, +0.032]: right direction, interval includes zero.
   The tie rule matters less there than on the stars (+0.040, +0.045) and
   UPGMA (+0.105); why was not examined.
5. **P.** On Polynesian 'mosquito' (set 48), with the UPGMA-NED tree of the
   reflexes, `reconstruct_by_columns` gives `n n a o m a u` under version 1
   (as in the diagnosis) and **`n n a m u`** under version 2, not `n a m u`.
   The reduplicant and compound material (`o`, `ʔ`, `p`, `t`, the second
   `a`) is gone; one extra `n` stays. Read on the reflexes: the alignment
   puts the initial consonant of Luangiua and Kapingamarangi (and North
   Marquesan's first `n`) in a column apart from everyone else's `n`; the
   UPGMA root has two children, and the smaller one, ((Hawaiian, Luangiua),
   Kapingamarangi), has material there in both its languages present, so
   keeping the segment costs two changes and dropping it two: a tie, which
   keeps it. It is the tie rule at a binary
   root acting on an alignment artefact. On the star both versions give
   `n a m u`. Nothing else was run on this family.

## Corrections and order of work

* No correction was made after the first scoring. Before it, while the tests
  were written, the `TypeError` message for a list of forms was made to name
  the offending item's type (an existing test expected it); no output
  changed.
* After scoring, as the pre-registered rule then required: the default was
  changed to version 2, the version-1 arithmetic tests in `test_blind.py`
  were pinned to `presence="weighted"`, and `blind_runs.py` (item 2's
  declared runs) now passes `--presence weighted`, so it reproduces item 2's
  numbers under the new default. The F2 bench run without `--presence` now
  gives version 2: sets 0.238 vs Proto-Romance, 36 exact (0.241 and 36 with
  `--drop-particle`); `--presence weighted` gives F2's 0.262 (0.255).

## Item 7 and the empty group

* **Several forms per language: a selection helper**, `select_forms`
  (medoid by normalised edit distance, or the first), with the choices
  returned; a list of forms given to the reconstruction is refused with a
  `TypeError` naming the helper (or recorded, with `on_error="record"`).
  Weight splitting was rejected: the correspondence is one value per language
  at a column, so a split language could not be a member of a set group
  without redefining set membership and `min_support`; and a variant's extra
  material would still make gap columns. The Romance bench has no language
  with several forms in a set, so nothing there changes.
* **A group with no language of the tree** is now an error in both versions:
  raised, or recorded in `errors` with no alignment, no proto-form and
  nothing pooled. Before, it fitted the first set group under the *missing*
  relation and took its proto-segment (`{"zz": ["p"]}` gave `a`), and its
  attestations counted in that group's support.

## What probatio should test

**`7f25e1f`** on the branch `probatio-long` (the commit that added this
file; later commits on the branch that touch only documentation do not change
it). With no options, the reconstruction is version 2. The old behaviour is
`version=1` (or `ChangeCosts(presence="weighted")`), identical to `c9ef458`
on every group with a language of the tree. What to expect on probatio's
families is not measured here: version 2 targets the failure the diagnosis
found on two of them (material in a minority, and in clades near the root),
but the tie rule keeps material in a small clade beside a binary root (P),
and UPGMA's alignment errors remain.

## Not done, and limits

* One family, a shallow one, 116 scored sets; intervals about ±0.02 on
  differences.
* The tie rule (a loss against a gain keeps the segment) is untested on deep
  binary trees, where it decides most at the root.
* The `+` boundaries are not read; morphological material in a majority of
  the daughters is still reconstructed, as it should be on this rule.
* No run with `--drop-particle` was scored as an expectation (the default
  bench numbers above are reported only).

## Reproducing

    PYTHONPATH=.:scripts/bench/induction python3 scripts/bench/reconstruction/long_forms_runs.py \
        --collatinus lemmes.la
    PYTHONPATH=. python3 scripts/bench/reconstruction/minority_material.py
    PYTHONPATH=. python3 scripts/bench/reconstruction/long_forms_diagnosis.py --lexibank DIR

The first writes `bench/reconstruction/out/long-forms/` (git-ignored),
`report.md` and `summary.json` there; the tables above are copied from that
report.
