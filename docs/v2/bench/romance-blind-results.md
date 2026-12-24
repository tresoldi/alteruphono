# Blind Romance score (probatio item 2): results

The runs, measures, intervals and expectations were committed alone before
any blind run was scored (`romance-blind-expectations.md`, commit 154b42f);
the bench options came next (2401b04); this file reports the first and only
scoring of the declared runs. Data: IE-CoR (Heggarty et al. 2023, CC BY 4.0),
the six Romance daughters, Latin read only by the scorer; F2's scorer and
Proto-Romance lattice unchanged; Collatinus read locally, as in F2's numbers.

**Caveat, as declared.** The bench is not a pristine held-out test. F2's
Latin gold was read while E0 (the expert configuration) was developed, and
E0's per-set errors have been read since. The blind runs are new
configurations with rules fixed without Latin, but the author knew the
bench. "Blind" means blind to the tree and the units only: the expert
cognate sets, the stress marks from the spellings, the notation steps and
the directional costs are still in every run.

## The answer: how much of 0.262 against 0.369 depends on expert knowledge

* **The expert tree contributes nothing measurable.** With the expert units
  kept, the star tree scores 0.256 against E0's 0.262 (paired difference
  −0.006 [−0.028, +0.015]); without units, star 0.274 against expert tree
  0.276 (−0.002 [−0.024, +0.018]). The star keeps all of F2's gain over
  majority (share 1.06 [0.87, 1.29]).
* **The expert units contribute a little.** Removing them on the expert
  tree costs 0.014 NED [+0.001, +0.027], about 13% of the 0.107 gain over
  majority (share kept 0.87 [0.75, 0.99]).
* **The inferred units cost more than they give.** In place of no units
  they add 0.022 on the star (B4 − B3, [−0.001, +0.045]), 0.021 on the
  expert tree (X3 − X1) and 0.046 on UPGMA (B2 − B1, [+0.022, +0.069]);
  in place of the expert units, 0.034 (X3 − E0, [+0.011, +0.058]).
* **Inferred UPGMA trees are what hurts.** UPGMA on edit distance (B1)
  keeps 0.30 of the gain [0.09, 0.50]; with inferred units (B2) none
  (−0.12 [−0.42, 0.12]: no better than majority).

So, fully blind, with the configuration named in advance as primary (B4:
star tree, inferred units), the method scores **0.296 against majority's
0.369, a difference of −0.074 [−0.108, −0.041]: 69% [42%, 95%] of the expert
gain survives**. The star without units (B3) scores 0.274, −0.096
[−0.124, −0.069], 89% [70%, 112%] of the gain, and cannot be told from E0
(+0.011 [−0.012, +0.033]). Of the 0.107 by which E0 beats majority, roughly
0.014 depends on the expert units and none on the expert tree; with a star
tree and the units left out, a blind caller loses no more than about 0.03
at the interval's upper end. What turns the method worse than majority is
the combination probatio used, an inferred UPGMA tree, not the absence of
expert input as such.

## Every run

Mean over the 116 scored sets; brackets are paired bootstrap 95% intervals
(10,000 resamples, seed 20261224). "− majority" is the method's NED vs PR
minus majority's (0.369 in every run: majority reads neither tree nor
units). "Length − gold" is in segments against the Proto-Romance reference
(the reconstruction's insertions minus its unaccepted losses), and against
Latin as cited. Warnings: `TreeShapeWarning`s issued; tree-driven: the tree
note's count, by language.

| run | tree | units | NED vs PR | − majority | length − gold PR | − gold Latin | NED vs Latin | exact PR | warnings | tree-driven |
|---|---|---|---|---|---|---|---|---|---|---|
| E0 | expert | expert | 0.262 | −0.107 [−0.132, −0.082] | +0.46 [+0.25, +0.68] | +0.22 | 0.534 | 30 | 1 | 55 (ita 35, ron 20) |
| B1 | UPGMA-NED | none | 0.337 | −0.032 [−0.057, −0.009] | +0.43 [+0.22, +0.66] | +0.18 | 0.562 | 13 | 1 | 26 (fra 6, por 2, ron 18) |
| B2 | UPGMA-NED | inferred | 0.382 | +0.013 [−0.014, +0.040] | +0.17 [−0.04, +0.40] | −0.11 | 0.594 | 9 | 1 | 36 (cat 1, fra 10, por 5, ron 20) |
| B3 | star | none | 0.274 | −0.096 [−0.124, −0.069] | +0.28 [+0.09, +0.48] | +0.03 | 0.535 | 25 | 0 | 0 |
| B4 | star | inferred | 0.296 | −0.074 [−0.108, −0.041] | +0.07 [−0.12, +0.27] | −0.28 | 0.553 | 25 | 0 | 0 |
| B5 | UPGMA-feature | none | 0.301 | −0.068 [−0.095, −0.042] | +0.45 [+0.24, +0.67] | +0.21 | 0.545 | 20 | 1 | 23 (cat 3, fra 6, ita 7, por 1, ron 6) |
| X1 | expert | none | 0.276 | −0.093 [−0.119, −0.068] | +0.56 [+0.35, +0.78] | +0.33 | 0.535 | 25 | 1 | 58 (ita 36, ron 22) |
| X2 | star | expert | 0.256 | −0.113 [−0.142, −0.085] | +0.21 [+0.02, +0.41] | −0.05 | 0.521 | 31 | 0 | 0 |
| X3 | expert | inferred | 0.297 | −0.073 [−0.105, −0.041] | +0.26 [+0.04, +0.49] | −0.02 | 0.565 | 24 | 1 | 38 (ita 19, ron 19) |

The columns method, the same criteria decided column by column:

| run | NED vs PR | − majority | length − gold PR | sets − columns |
|---|---|---|---|---|
| E0 | 0.257 | −0.113 [−0.138, −0.088] | +0.47 [+0.28, +0.70] | +0.006 [−0.003, +0.015] |
| B1 | 0.342 | −0.027 [−0.054, −0.002] | +0.43 [+0.22, +0.66] | −0.005 [−0.023, +0.012] |
| B2 | 0.355 | −0.014 [−0.043, +0.014] | +0.22 [+0.02, +0.44] | +0.027 [+0.012, +0.045] |
| B3 | 0.276 | −0.093 [−0.122, −0.066] | +0.33 [+0.14, +0.54] | −0.002 [−0.009, +0.004] |
| B4 | 0.294 | −0.075 [−0.108, −0.043] | +0.10 [−0.09, +0.30] | +0.001 [−0.007, +0.011] |
| B5 | 0.314 | −0.055 [−0.084, −0.027] | +0.45 [+0.24, +0.67] | −0.013 [−0.026, −0.002] |
| X1 | 0.273 | −0.097 [−0.123, −0.071] | +0.59 [+0.39, +0.82] | +0.003 [−0.006, +0.012] |
| X2 | 0.259 | −0.111 [−0.139, −0.083] | +0.23 [+0.04, +0.44] | −0.002 [−0.012, +0.007] |
| X3 | 0.290 | −0.079 [−0.112, −0.047] | +0.27 [+0.04, +0.50] | +0.006 [−0.001, +0.014] |

Majority-form: NED vs PR 0.369, 11 exact, length − gold PR +0.89
[+0.65, +1.14]: the baseline runs longest of all.

E0 reproduces F2 exactly (0.262 / 0.257 / 0.369; reconstruction sha256
9404511b..., the hash F2 reports), and its output files are byte-identical
to the bench's default run.

**Trees inferred.** UPGMA-NED `((((cat, (ita, spa)), por), ron), fra)`;
UPGMA-feature `(((cat, ron), (ita, (por, spa))), fra)`, as in the design
note §5. Sister clades per leaf (s): UPGMA-NED fra 1, ron 2, por 3, cat 4,
ita and spa 5; UPGMA-feature fra 1, cat, ita, ron 3, por, spa 4; the expert
tree ita and ron 2, the Western four 5; star 5 for all.

## The expectations, scored

Rule as declared: a signed expectation holds when the point estimate has
the sign and the 95% interval excludes zero. 46 tests from 11 expectations:
40 hold, 6 fail.

| expectation | tests | outcome |
|---|---|---|
| X-tree-1, blind runs worse than E0 | B1, B2, B3, B4, B5 | 4 hold; **B3 fails** |
| X-tree-2, star beats UPGMA | B1−B3, B2−B4, B5−B3 | 3 hold |
| X-len-1, longer under UPGMA than star | B1−B3, B2−B4, B5−B3 | 2 hold; **B2−B4 fails** |
| X-len-2, the expert tree lengthens forms | E0−X2 | holds (+0.25 [+0.13, +0.38]) |
| X-len-3, every non-star run runs long | E0, X1, X3, B1, B2, B5 | 5 hold; **B2 fails** |
| X-unit-1, inferred units do not help | B2−B1, B4−B3, X3−X1 | 3 hold |
| X-unit-2, inferred worse than expert units | X3−E0 | holds (+0.034 [+0.011, +0.058]) |
| X-unit-3, expert units help | X1−E0 | holds (+0.014 [+0.001, +0.027]) |
| X-maj (a guess), blind runs beat majority | B1 to B5 | 4 hold; **B2 fails** |
| X-pool, sets and columns do not differ | 9 runs | 7 hold; **B2 and B5 fail** |
| X-warn, warning on every non-star run, never on a star; E0 exactly 55 | 9 runs | 9 hold |

The failures in full:

1. **X-tree-1, B3.** D(B3 − E0) = +0.011 [−0.012, +0.033]: right
   direction, interval includes zero. The star tree without units cannot be
   told from the expert configuration. The reason given (the Western clade
   voting as one branch) does not show: with expert units the star is, if
   anything, better than the expert tree (X2 − E0 = −0.006, not an
   expectation).
2. **X-len-1, B2 against B4.** L(B2 − B4) = +0.10 [−0.01, +0.22]: right
   direction, interval includes zero. With inferred units, UPGMA's forms are
   longer than the star's by less than without (B1 − B3: +0.16), because
   the units shorten UPGMA's forms more.
3. **X-len-3, B2.** Length − gold +0.17 [−0.04, +0.40]: right direction,
   interval includes zero. The inferred units shorten the forms (by 0.26
   segments against B1), so B2 is no longer clearly long; it is the worst
   run all the same.
4. **X-maj, B2.** B2 − majority = +0.013 [−0.014, +0.040]: opposite
   direction. UPGMA with inferred units is no better than majority, the
   configuration closest to probatio's. The guess was wrong here, and right
   for the other four blind runs.
5. **X-pool, B2 and B5.** sets − columns = +0.027 [+0.012, +0.045] on B2
   (pooling hurts) and −0.013 [−0.026, −0.002] on B5 (pooling helps). Seven
   of nine runs show no difference, as in F2; on the two UPGMA runs that
   fail, the effects go in opposite directions, so there is no general
   pooling effect to report, only that on a deep inferred tree the pooled
   set groups move the forms by about 0.01 to 0.03 either way.

## Lengths (bearing on item 1)

* **The tree's shape lengthens forms, as the arithmetic says.** Against the
  same units, the expert tree is longer than the star by 0.25 segments
  [+0.13, +0.38] (E0 − X2) and UPGMA-NED by 0.16 [+0.03, +0.28] (B1 − B3);
  the tree notes count 55 and 26 tree-driven lone segments. On the expert
  tree the lengthening costs nothing measurable in NED (E0 − X2 = +0.006);
  UPGMA is worse than the star (B1 − B3 = +0.063), but whether through its
  lone segments (French at s = 1, Romanian at s = 2) or through aligning
  along a wrong tree is not separated here.
* **The star does not remove the excess.** The star runs are still long
  (B3 +0.28 [+0.09, +0.48], X2 +0.21 [+0.02, +0.41]). Their tree-driven
  count is zero, so this excess is not the tree's: of the lone columns, 63
  (B3) and 69 (X2) are still kept on the star, by pooling or by votes
  within the column. Of E0's +0.46, about half is the tree's shape and
  half is not.
* **Majority runs longest** (+0.89), so "the method's forms run long" is
  true against Proto-Romance but not relative to the baseline here.
* **Shorter is not better.** The inferred units shorten every run (B4
  +0.07, the closest to zero, B2 +0.17, X3 +0.26) and make each one worse
  in NED. The mean absolute length error is lowest for the star runs (X2
  0.55, B3 and B4 0.59; E0 0.65; UPGMA 0.72 to 0.75).
* Note on the measure: the Proto-Romance reference length depends on the
  alignment (accepted losses), so it varies slightly by run (mean 5.09 to
  5.20 segments); Latin as cited is 5.43 throughout.

## The inferred units, with the confusion reported beside the score

Scored exactly as committed (decision 2 of the design note). "C+V" is a
consonant next to a vowel (j, w, ɥ, e̯, o̯ count as glides), the pairs that
answer to "most languages lost one of two" rather than to one segment.

| run | alignment | declared found (of 11) | undeclared | of them C+V |
|---|---|---|---|---|
| B2 | UPGMA-NED | 5 | 47 | 31 |
| B4 | star | 6 | 47 | 30 |
| X3 | expert | 6 | 42 | 26 |

On the star (B4) the units are those of the design note §5: found Spanish
je, we, French jɛ, ɥi, Italian wɔ, Romanian o̯a; missed French je, wa,
Italian jɛ, Romanian e̯a, je. Italian re is among the C+V pairs in all
three runs. Along UPGMA, French jɛ is lost. A descriptive look (post hoc,
not an expectation): of the scored sets where B4 is worse than B3, 23 of 27
have a C+V unit applied in some daughter; of those where it is better, 9 of
16. That is consistent with the extras, rather than the missed declared
units, carrying the cost; it is not a test.

## What this implies for item 1 (a proposal only; nothing changed)

No reconstruction default was changed. Item 1 is later and will be
pre-registered on its own; these are suggestions for its design, from
numbers that are now seen:

1. **A star tree is the natural default for a caller without a tree.** On
   Romance it costs nothing against the expert tree and removes the
   tree-driven lengthening by construction. UPGMA should not be what a
   blind caller gets: it pushes the most divergent daughter to s = 1.
   Whether this holds on deeper families is item 1's question, not
   answered here (Romance is shallow).
2. **The remaining excess is not the tree's.** About half of E0's extra
   length survives a star. Item 1 should look at what keeps lone segments
   on a star (pooled set groups and column votes; 63 to 69 kept lone
   columns), and at the insertion/deletion cost ratio, which sets the
   threshold K for any tree, rather than at tree shape alone.
3. **Units off by default for blind callers**, until a revised criterion
   that separates "one segment answers to two" from shared loss is
   pre-registered separately (decision 2). The declared units are worth
   0.014 NED here; the committed criterion's extras cost more than that.
4. **Length is a diagnostic, not a target.** The units shorten forms and
   hurt; an item-1 fix should be scored on NED with length beside it.

## Not done, and limits

* One family, a shallow one, 116 scored sets; the intervals are wide
  (about ±0.03 on differences).
* No run with `--drop-particle` (F2's first numbers are the reference, as
  declared); the Romanian particle stays a source of Romanian lone
  segments.
* The share of the gain for B3 has an upper bound above 1: the star with no
  units may be as good as E0 or better.
* Nothing here tests probatio's five families; the claim that UPGMA is what
  made the method worse than majority there is a reading of the Romance
  runs, not a measurement on them.

## Reproducing

    PYTHONPATH=.:scripts/bench/induction python3 scripts/bench/reconstruction/blind_runs.py \
        --collatinus lemmes.la

This runs `romance_blind.py reconstruct --tree ... --units ... --run-info`
and `score.py --per-set` for each run into `bench/reconstruction/out/blind/`
(git-ignored), then writes `report.md` and `summary.json` there. The tables
above are copied from that report.
