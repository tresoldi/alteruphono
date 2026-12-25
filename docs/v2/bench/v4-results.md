# Method version 4: results

**This round was not pre-registered.** The maintainer waived
pre-registration on 2026-12-25. The five decisions that a pre-registration
would have fixed were taken by the maintainer before any scoring and are
recorded in the header of `gapfree-prereg.md`: R1 as the rule, with R2 and R3
scored beside it; a new method version 4 = version 2 + R1, versions 1 to 3 and
A1, A2 unchanged; the wide sparse synthetic family added, on fresh seeds; the
default rule (below); no combined tie rule. The expectations G0 to G6 of that
draft are reported as informal expectations. The first scoring is reported
as it came out, with nothing tuned after it. The one output seen before the
scoring is a smoke test of the scoring script on development seed 1 (a deep
loss family on its true tree, and the wide sparse family on both trees under
version 2, A1 and their R1 variants); seed 1 is not among the scored seeds.

Order of the work: the implementation, the wide sparse generator and the
scoring script (`872fed0`), then the runs (`scripts/bench/reconstruction/
v4_runs.py`, aggregates in `v4-results.json`), then the default rule, applied
mechanically, then the default change and this file.

Data: IE-CoR (Heggarty et al. 2023, CC BY 4.0), the six Romance daughters,
Latin read only by F2's scorer, Collatinus read locally; synthetic families
generated here (`deep_families.py`), on fresh seeds never generated before
this round: 3001 to 3010 for the deep families (both regimes), 4001 to 4010
for the wide sparse family; the reflexes of walworthpolynesian and yanglalo,
descriptive only, proto-language rows dropped as read (`seen-data.md`). No
other Lexibank dataset, no proto-form, nothing of blindrec's sealed data and
nothing of probatio's gold was read.

## The rule and the alternatives

In the pooled reconstruction a correspondence that joins a set group by the
*missing* relation does not vote, and under versions 1 to 3 it takes the
group's proto-segment, the gap included. So a correspondence with a segment
in every language it attests (*gap-free*) can be sent to the gap by a
decision about other, fuller sets (`empty-forms-diagnosis.md`).

* **R1** (`ChangeCosts.members = "gap-free"`): when a set group's
  proto-segment is the gap, each of its gap-free correspondences takes the
  proto-segment of its own attestations instead. Nothing else changes.
  **Version 4** is version 2 with R1 (`version=4`). R1 applies to any presence
  rule, so `v1R1`, `v3R1`, `A1R1`, `A2R1` below are the other rules with it.
* **R2** (`"own-presence"`): every member attached by the missing relation, or
  by a split that also differs from the group's head by a gap, decides
  presence from its own attestations, in both directions; the segment, when
  present, is the group's (its own if the group's is the gap). Presence
  counted.
* **R3** (`"at-formation"`): a correspondence joins a head by the missing
  relation only if its own decision on presence agrees with the head's
  (otherwise the next head that fits, or a group of its own). Presence
  counted.

## The answer

**Version 4 becomes the default.** The maintainer's rule: version 4 is the
default only if no Romance run (E0, B1, B3, B4, B5) is worse than version 2
with a 95% interval excluding zero, and if on the wide sparse family
D(v4 − v2) is negative with the interval excluding zero. Both hold:

* Romance: E0, B3 and B4 give the same output as version 2 on every scored
  set (2, 0 and 1 unscored sets change); B1 and B5 change 7 sets each, one of
  them scored (set 210, 0.6 to 0.8 under both), so D(v4 − v2) = +0.002
  [+0.000, +0.005] on both. The interval reaches zero and does not exclude
  it (the lower end is exactly 0: a resample without that set has no
  difference), so the harm is not measured.
* Wide sparse family: D(v4 − v2) = −0.022 [−0.027, −0.019] on the true tree,
  −0.003 [−0.005, −0.002] on the UPGMA tree.

`version=None` and `ChangeCosts()` now give version 4. A presence rule given
by name keeps its earlier meaning (`ChangeCosts(presence="counted")` is
version 2, `"counted-languages"` is A1), and `version=2` reproduces the former
default byte for byte (docs/v2/PARITY.md, N12).

What the gain is and is not. Version 4 changes outputs only where a gap-free
column was dropped: on families where sets lacking most languages are rare it
changes nothing (the synthetic deep families: no difference at all), on
Romance almost nothing, and on families with many languages and sparse sets
it restores material (the wide sparse family; 150 columns in 94 of 660
Polynesian sets). Its forms are longer than version 2's where it acts
(L(v4 − v2) +0.16 on the wide family's true tree), and NED falls, so on that
family what it restores is more often in the gold than not; whether each
restored column continues a proto-segment was not counted in this round.

## Romance (116 scored sets, against Proto-Romance)

NED of the set method, and paired differences (10,000 resamples,
`random.Random(20261224)`, one draw shared by every run; D: NED, L: length
minus gold). Sets changed: all sets / scored sets.

| run | v2 | v4 | R2 | R3 | D(v4 − v2) | D(R2 − v2) | D(R3 − v2) | changed v4 / R2 / R3 |
|---|---|---|---|---|---|---|---|---|
| E0 expert | 0.238 | 0.238 | 0.237 | 0.239 | 0 (identical on scored sets) | −0.001 [−0.007, +0.005] | +0.001 [−0.006, +0.008] | 2/0, 37/6, 42/8 |
| B1 UPGMA | 0.332 | 0.333 | 0.339 | 0.348 | +0.002 [+0.000, +0.005] | +0.007 [−0.003, +0.018] | **+0.016 [+0.005, +0.029]** | 7/1, 43/12, 54/18 |
| B3 star | 0.260 | 0.260 | 0.260 | 0.262 | 0 (identical output) | +0.001 [−0.005, +0.006] | +0.002 [−0.004, +0.009] | 0/0, 27/7, 33/9 |
| B4 star, units | 0.290 | 0.290 | 0.288 | 0.288 | 0 (identical on scored sets) | −0.001 [−0.004, +0.000] | −0.001 [−0.004, +0.000] | 1/0, 15/1, 15/1 |
| B5 feature tree | 0.309 | 0.311 | 0.309 | 0.312 | +0.002 [+0.000, +0.005] | −0.000 [−0.009, +0.008] | +0.002 [−0.008, +0.013] | 7/1, 37/9, 46/14 |

L(v4 − v2): E0, B3, B4 0; B1 +0.01 [+0.00, +0.03]; B5 +0.02 [+0.00, +0.05].
Exact matches are unchanged by version 4 (36, 14, 27, 24, 22). The gap-free
columns version 2 drops (in-process count, as in the diagnosis): E0 2, B1 7,
B3 0, B4 1, B5 9 (in 7 sets); version 4 drops none, and changes exactly the
sets that had one.

R1 with the other rules (D(rule + R1 − rule)):

| run | v1R1 − v1 | v3R1 − v3 | A1R1 − A1 | A2R1 − A2 |
|---|---|---|---|---|
| E0 | 0 | 0 | 0 | +0.002 [+0.000, +0.005] |
| B1 | 0 | −0.004 [−0.011, +0.002] | +0.002 [+0.000, +0.005] | **−0.013 [−0.029, −0.001]** |
| B3 | 0 | 0 | 0 | +0.002 [+0.000, +0.005] |
| B4 | 0 | 0 | 0 | +0.000 [−0.004, +0.005] |
| B5 | 0 | −0.004 [−0.011, +0.002] | +0.002 [+0.000, +0.005] | **−0.013 [−0.029, −0.001]** |

R2 and R3 change many more sets than R1 (they also drop material that a
missing member's own languages lack, and R3 regroups), and R3 is measurably
worse than version 2 on B1. Version 4 against version 3 and A1: on B1
−0.027 [−0.042, −0.012] and −0.009 [−0.026, +0.007]; on B5 −0.026
[−0.042, −0.010] and +0.013 [−0.001, +0.028].

## Synthetic deep families (fresh seeds 3001 to 3010; 1,500 sets per regime)

On these families no version-1, 2 or A1 output drops a gap-free column on any
tree (version 3 drops 8 on the gain regime's true tree, A2 up to 9 per
configuration, none on the stars), so **version 4 is identical to version 2 in all six
configurations** (D = 0 exactly), as are v1R1 and A1R1 to their rules. NED of
version 2 = version 4: loss 0.092 (true), 0.268 (UPGMA), 0.304 (star); gain
0.111, 0.329, 0.280. The alternatives:

| regime, tree | D(R2 − v2) | D(R3 − v2) | sets changed by R2 / R3 |
|---|---|---|---|
| loss, true | −0.001 [−0.001, +0.000] | −0.001 [−0.001, +0.000] | 10 / 10 |
| loss, UPGMA | +0.001 [−0.000, +0.002] | +0.001 [−0.000, +0.002] | 10 / 10 |
| loss, star | −0.000 [−0.001, +0.001] | −0.000 [−0.001, +0.001] | 17 / 17 |
| gain, true | −0.001 [−0.003, −0.000] | −0.001 [−0.003, −0.000] | 30 / 30 |
| gain, UPGMA | +0.000 [−0.000, +0.001] | +0.000 [−0.000, +0.001] | 10 / 10 |
| gain, star | −0.001 [−0.002, +0.000] | −0.001 [−0.002, +0.000] | 21 / 21 |

With the other rules: D(v3R1 − v3) = −0.001 [−0.002, −0.000] and
D(A2R1 − A2) = −0.001 [−0.002, −0.000] on the gain regime's true tree (7
sets each); every other configuration 0 or within ±0.001 with an interval
including zero.

## The wide sparse family (fresh seeds 4001 to 4010; 1,491 sets)

`make_wide_sparse_family`: the deep generator (15 to 30 leaves, a backbone
of 10 to 13 nodes, 150 words) with the gain regime's rates and a leaf lacking
a word with probability 0.7, fixed in `872fed0` before any scoring. NED (length
minus gold), with the gap-free columns each rule drops:

| rule | true tree | dropped | UPGMA tree | dropped |
|---|---|---|---|---|
| v1 | 0.337 (+1.55) | 117 | 0.423 (+2.20) | 4 |
| v1R1 | 0.326 (+1.62) | 0 | 0.422 (+2.21) | 0 |
| v2 | 0.289 (+0.75) | 245 | 0.380 (+1.32) | 37 |
| **v4** | **0.267 (+0.91)** | 0 | **0.376 (+1.35)** | 0 |
| R2 | 0.245 (+0.85) | 0 | 0.361 (+1.20) | 0 |
| R3 | 0.245 (+0.85) | 0 | 0.361 (+1.20) | 0 |
| v3 | 0.284 (+0.34) | 372 | 0.370 (+0.77) | 173 |
| v3R1 | 0.248 (+0.59) | 0 | 0.353 (+0.88) | 0 |
| A1 | 0.279 (+0.43) | 253 | 0.370 (+0.82) | 70 |
| A1R1 | 0.256 (+0.60) | 0 | 0.364 (+0.87) | 0 |
| A2 | 0.308 (−0.29) | 626 | 0.385 (−0.01) | 320 |
| A2R1 | 0.246 (+0.13) | 0 | 0.355 (+0.21) | 0 |

Paired differences (`numpy.random.default_rng(20261224)` per tree):

| test | true tree | UPGMA tree |
|---|---|---|
| D(v4 − v2) | **−0.022 [−0.027, −0.019]** | **−0.003 [−0.005, −0.002]** |
| L(v4 − v2) | +0.16 [+0.14, +0.19] | +0.02 [+0.02, +0.03] |
| D(R2 − v2) | −0.044 [−0.050, −0.038] | −0.019 [−0.023, −0.016] |
| D(R3 − v2) | −0.044 [−0.050, −0.038] | −0.019 [−0.023, −0.015] |
| D(v1R1 − v1) | −0.011 [−0.013, −0.008] | −0.000 [−0.001, +0.000] |
| D(v3R1 − v3) | −0.036 [−0.041, −0.031] | −0.017 [−0.020, −0.014] |
| D(A1R1 − A1) | −0.023 [−0.027, −0.019] | −0.007 [−0.009, −0.004] |
| D(A2R1 − A2) | −0.062 [−0.068, −0.055] | −0.030 [−0.035, −0.026] |

Here R1 helps every rule, most the rules that send more to the gap; R2 and
R3 help twice as much as R1 under version 2 (they also drop the gained
material that a sparse set's own languages lack), on both trees. The UPGMA
tree hides most of the fault: an inferred tree drops 37 gap-free columns
under version 2 where the true tree drops 245. The column-wise majority and
the modal form were not computed on this family.

## Seen reflexes (descriptive; no gold)

Gap-free columns dropped, sets changed against the rule without R1, empty
outputs, and mean length minus the median reflex length:

| family, tree | rule | dropped gap-free (sets) | restored by R1 | sets changed | empty | length − median reflex |
|---|---|---|---|---|---|---|
| Polynesian (660 sets), UPGMA | v1 | 9 (6) |  |  | 0 | +1.05 |
|  | v1R1 | 0 (0) | 9 | 6 | 0 | +1.07 |
|  | v2 | 150 (94) |  |  | 0 | +0.11 |
|  | **v4** | 0 (0) | 150 | 94 | 0 | +0.34 |
|  | R2 | 0 (0) |  | 193 | 0 | +0.54 |
|  | R3 | 0 (0) |  | 199 | 0 | +0.54 |
|  | v3 | 153 (96) |  |  | 0 | -0.07 |
|  | v3R1 | 0 (0) | 153 | 96 | 0 | +0.16 |
|  | A1 | 202 (111) |  |  | 1 | -0.21 |
|  | A1R1 | 0 (0) | 202 | 111 | 0 | +0.10 |
|  | A2 | 242 (139) |  |  | 3 | -0.59 |
|  | A2R1 | 0 (0) | 242 | 139 | 0 | -0.22 |
| Polynesian (660 sets), star | v1 | 19 (14) |  |  | 0 | +0.55 |
|  | v1R1 | 0 (0) | 19 | 14 | 0 | +0.58 |
|  | v2 | 120 (72) |  |  | 0 | -0.05 |
|  | **v4** | 0 (0) | 120 | 72 | 0 | +0.13 |
|  | R2 | 0 (0) |  | 158 | 0 | +0.30 |
|  | R3 | 0 (0) |  | 158 | 0 | +0.30 |
|  | v3 | 120 (72) |  |  | 0 | -0.09 |
|  | v3R1 | 0 (0) | 120 | 72 | 0 | +0.09 |
|  | A1 | 120 (72) |  |  | 0 | -0.05 |
|  | A1R1 | 0 (0) | 120 | 72 | 0 | +0.13 |
|  | A2 | 131 (81) |  |  | 0 | -0.19 |
|  | A2R1 | 0 (0) | 131 | 81 | 0 | +0.01 |
| Lalo (1084 sets), UPGMA | v1 | 5 (5) |  |  | 0 | +1.74 |
|  | v1R1 | 0 (0) | 5 | 5 | 0 | +1.75 |
|  | v2 | 1 (1) |  |  | 0 | +0.88 |
|  | **v4** | 0 (0) | 1 | 1 | 0 | +0.88 |
|  | R2 | 0 (0) |  | 64 | 0 | +0.99 |
|  | R3 | 0 (0) |  | 79 | 0 | +0.99 |
|  | v3 | 10 (9) |  |  | 0 | +0.36 |
|  | v3R1 | 0 (0) | 10 | 9 | 0 | +0.37 |
|  | A1 | 5 (5) |  |  | 0 | +0.35 |
|  | A1R1 | 0 (0) | 5 | 5 | 0 | +0.36 |
|  | A2 | 16 (13) |  |  | 1 | -0.22 |
|  | A2R1 | 0 (0) | 16 | 13 | 1 | -0.20 |
| Lalo (1084 sets), star | v1 | 6 (6) |  |  | 0 | +0.92 |
|  | v1R1 | 0 (0) | 6 | 6 | 0 | +0.92 |
|  | v2 | 6 (6) |  |  | 0 | +0.35 |
|  | **v4** | 0 (0) | 6 | 6 | 0 | +0.36 |
|  | R2 | 0 (0) |  | 48 | 0 | +0.41 |
|  | R3 | 1 (1) |  | 54 | 0 | +0.41 |
|  | v3 | 6 (6) |  |  | 0 | +0.31 |
|  | v3R1 | 0 (0) | 6 | 6 | 0 | +0.31 |
|  | A1 | 6 (6) |  |  | 0 | +0.35 |
|  | A1R1 | 0 (0) | 6 | 6 | 0 | +0.36 |
|  | A2 | 6 (6) |  |  | 0 | +0.24 |
|  | A2R1 | 0 (0) | 6 | 6 | 0 | +0.24 |

"Sets changed" is against the same presence rule without R1 (for R2 and
R3, against version 2). R1 restores every gap-free column its rule dropped,
and changes exactly the sets that had one. On the Polynesian reflexes
(30 languages, many sets in a few) that is 94 sets on the UPGMA tree and 72
on the star under version 2, and every empty output under A1 and A2 on
UPGMA is gone; on Lalo (19 languages) only 1 to 16 columns. Version 4's
forms are 0.23 segments longer than version 2's on Polynesian UPGMA and 0.18
on the star (in mean length minus the median reflex), and about the same on
Lalo. Lengths say nothing about accuracy. R2 and R3 change more sets than
R1 (158 to 199 on Polynesian), and R3, which regroups, drops one gap-free
column on Lalo's star that version 2 keeps. The empty A2 output left on
Lalo's UPGMA tree has no gap-free column (the diagnosis's second cause).

**The reported set** (walworthpolynesian 1255, `h e v a` / `ʔ e v a`):

| rule | UPGMA | star |
|---|---|---|
| v1 / v1R1 | `h e v a` / `h e v a` | `f e k a` / `f e k a` |
| v2 / **v4** | `h e` / **`h e v a`** | `f e` / **`f e v a`** |
| v3 / v3R1 | `h e` / `h e v a` | `f e` / `f e v a` |
| A1 / A1R1 | empty / `ʔ e v a` | `f e` / `f e v a` |
| A2 / A2R1 | empty / `ʔ e v a` | `f e` / `f e v a` |
| R2, R3 | `h e v a` | `f e v a` |

R1 restores the two lost columns everywhere. On the star the first segment
stays `f`, a segment neither language has: it is the group's, which R1 does
not touch (pooling doing what it does), and the column alone gives `ʔ e v a`.

## The expectations G0 to G6, scored (informal)

As drafted in `gapfree-prereg.md` §5, with its decision rule (a signed
expectation holds when the estimate has the sign and the 95% interval
excludes zero; a "no difference" one when the interval includes zero). They
were written before any output of R1 existed but were not committed as a
pre-registration. **141 of 145 checks hold.**

* **G0, reproduction: holds.** Without R1 every output is byte-identical to
  the base's: the 345 analyses of `empty_forms_guard_check.py` (0
  differences), the 25 Romance runs under the five presence rules (every
  output file, and stderr up to the checkout's path), F2 with Collatinus,
  the long-forms and blind runs, and the bench cases (64 of 64, 25 of 25);
  checked again after the default change (docs/v2/PARITY.md, N12).
* **G1, only additions: holds in all 85 checks** (each rule with R1, on each
  Romance run, each synthetic configuration and each seen family and tree):
  outputs differ exactly in the sets with a dropped gap-free column, each new
  output is a supersequence of the old, and no output with a gap-free column
  is empty under R1. Under version 1 too, a gap-free correspondence's own
  proto-segment was never the gap.
* **G2, Romance, version 2: 8 of 10 hold.** D(v4 − v2) includes zero in all
  five runs; L(v4 − v2) ≥ 0 everywhere (0 on E0, B3, B4). L > 0 on B1 and B5
  fails as written: +0.01 [+0.00, +0.03] and +0.02 [+0.00, +0.05], positive
  but resting on one scored set, so the interval reaches zero.
* **G3, Romance, A2: holds.** D(A2R1 − A2) = −0.013 [−0.029, −0.001] on B1 and
  on B5.
* **G4, synthetic deep, every rule: 28 of 30 hold.** The two failures are
  improvements: D(v3R1 − v3) = −0.001 [−0.002, −0.000] and D(A2R1 − A2) =
  −0.001 [−0.002, −0.000] on the gain regime's true tree (7 sets each). Version
  4 is identical to version 2 on all six configurations.
* **G5, wide sparse family: holds.** D(v4 − v2) and D(A1R1 − A1) negative
  with the interval excluding zero on both trees (−0.022, −0.003; −0.023,
  −0.007). The draft's low confidence was about the size: the fault turned
  out to be common on the true tree (245 dropped gap-free columns in 181 of
  1,491 sets under version 2) and rare on the inferred one (37 in 31).
* **G6, seen reflexes: holds (12 of 12).** Version 4 restores 150 columns in
  94 Polynesian sets on the UPGMA tree and 120 in 72 on the star, and set
  1255 comes out as declared under every rule (the table above).

**What the failures say.** None of them touches the default rule. G2's
length failures and G4's improvements are both the same fact seen from two
sides: R1 acts on so few sets on these benches that single sets decide the
intervals. The benches in which R1 matters are those with many languages and
sets attested in a few of them: the wide sparse family and the Polynesian
reflexes (one of probatio's development families), not Romance or the deep
families as generated.

## Reproducing

```
PYTHONPATH=.:scripts/bench/induction:scripts/bench/reconstruction python3 \
  scripts/bench/reconstruction/v4_runs.py romance --collatinus lemmes.la
PYTHONPATH=... python3 scripts/bench/reconstruction/v4_runs.py jobs \
  --lexibank LEXIBANK --jobs 4
PYTHONPATH=... python3 scripts/bench/reconstruction/v4_runs.py report \
  --lexibank LEXIBANK --base-romance BASE
```

`BASE` holds `romance_blind.py reconstruct --run-info` outputs of the base
commit for E0, B1, B3, B4, B5 under the five presence rules
(`<run>-<presence>/`), for the byte-identity check. The jobs are resumable
(work files under `bench/reconstruction/out/v4/work/`, local only). They take
about four hours on four cores; the Lalo UPGMA jobs are the slowest. Every
rule is named explicitly, so the runs do not depend on the library's default
(the last three Lalo star jobs ran after the default change).
