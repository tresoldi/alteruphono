# Gap-free columns under the missing relation: the plan of version 4 (not pre-registered)

**Not committed as a pre-registration.** This file was drafted as one
(141f5d5) and was never committed as such. On 2026-12-25 the maintainer
decided its five open questions (§7) and waived pre-registration for this
round:

1. **R1**, with **R2** and **R3** scored beside it as alternatives (as A1 and
   A2 were for version 3);
2. **a new method version 4 = version 2 + R1**, not a bug fix: versions 1, 2
   and 3 and the alternatives A1 and A2 keep every output byte for byte; R2
   and R3 are opt-in alternatives, not versions;
3. **the wide sparse family** of §4 is added, with fresh seeds;
4. **the default bar**: version 4 becomes the default only if no Romance run
   (E0, B1, B3, B4, B5) is worse than version 2 with a 95% interval excluding
   zero, *and* version 4 is better than version 2 on the wide sparse family
   (D(v4 − v2) negative with the interval excluding zero). This replaces the
   default rule of §5;
5. **no combined tie rule** (§6's candidates are not pursued in this round).

These decisions were fixed before any scoring. The expectations G0 to G6
(§5) are kept as they were drafted, as informal expectations, so that the
results (`v4-results.md`) can say which held. The implementation names R1
`members="gap-free"` (the draft's `gapfree=True`), R2 `members="own-presence"`
and R3 `members="at-formation"` (`ChangeCosts.members`). The rest of this file
is the draft as it stood.

## 1. What was seen before this was written

* The diagnosis (`empty-forms-diagnosis.md`, commit 656849e) and its
  aggregates: on every bench, the counts of gap-free columns (material in
  every language with a form in the group) that the pooled reconstruction
  drops, under versions 1, 2, 3 and the alternatives A1 and A2; the empty
  outputs; the path (always the set group, never the column alone) and the
  relation (the missing relation, with one split on yanglalo's star).
* The description of where version 3 and A1 disagree
  (`v3_a1_disagreement.py`, `v3-a1-disagreement.json`; §6 below), which reads
  the gold of the synthetic evaluation seeds 1001 to 1010 and the per-set
  scores of the Romance runs.
* Counted on the sparse pooling families of `make_sparse_family`, seeds 2001
  to 2010 (already scored in `v3-results.md`), with the diagnosis's
  `measure()` on the true tree, while writing this file: 13,418 gap-free
  columns over 3,106 sets; dropped by the pooled sets: version 1 0,
  version 2 2, version 3 3, A1 10, A2 219 (178 sets); every one of the 234
  inherited (some language's segment there continues a proto-segment). No
  empty output.
* Every earlier score (`long-forms-results.md`, `v3-results.md`,
  `romance-blind-results.md`) and probatio's aggregates in its P5 replies.
  No probatio gold.

## 2. The rule

**Primary rule, R1: a gap-free correspondence is never sent to the gap by
its group's decision.** When a set group's proto-segment is the gap, each of
its correspondences that has a segment in every language it attests (no gap)
takes instead the proto-segment of its own attestations: the value
`assign_proto` gives for the correspondence as a group of its own, as
set-group formation already computes for its gap check. Under versions 2
and 3 and the alternatives that is always a segment (keeping costs no change
and losing costs at least one); under version 1 it is expected to be (a gap
costs a gain in every attesting language, against at most substitutions
among them), which G1 checks rather than assumes. Nothing else changes: the group's
proto-segment, its voters, the other members and every column of a group
whose proto-segment is a segment.

What it does, exactly: it only ever adds segments, only in columns that are
gap-free and dropped today; outputs of sets with no such column are
unchanged; no output with a gap-free column can be empty. It does nothing for
the diagnosis's second cause (a group with no gap-free column, emptied by a
rule that sends every tie to the gap); the guard of 0e3d24d stays for that.

**Alternatives, scored beside (open: whether to include them):**

* **R2, presence per member.** Every correspondence attached by the missing
  relation (or by a split that also differs from the head by a gap) decides
  presence from its own attestations, in both directions; when present, the
  segment is still the group's. This also drops material that its own set
  lacks in most languages but its head keeps (the converse case, not
  measured).
* **R3, at formation.** The gap check of set-group formation is extended to
  the missing relation: a correspondence joins a head by the missing relation
  only if its own decision on presence agrees with the head's; otherwise it
  goes to the next head that fits, or founds its own group. This changes the
  groups, so it can move other members' decisions too.

R1 is primary because it is the smallest change that removes the fault
reported (material that every attesting language has, dropped by a decision
about other forms), it is monotone, and its effect is checkable set by set.
It leaves untouched the other half of the missing relation's design, that a
missing member takes its group's *segment* (the star's `f e` for
`h e v a` / `ʔ e v a`): that is pooling doing what it is for.

## 3. Bug fix or new version (open)

R1 changes version 2's default outputs (on the seen Polynesian reflexes,
94 of 660 sets on the UPGMA tree, 72 on the star). Two ways to ship it:

* **A new method version** (proposed): version 4 = version 2 with R1;
  `version=1`, `2` and `3` keep reproducing every earlier output byte for
  byte, as each version has so far, and probatio's recorded entries stay
  reproducible. For scoring, R1 is a flag (`gapfree=True`) that applies to
  every presence rule, so that version 3 and the alternatives can be scored
  with it beside.
* **A bug fix applied to all versions**: versions 1 to 3 change in place.
  Simpler to explain (the dropped columns are a defect, not a modelling
  choice), but no version would reproduce its earlier outputs, and probatio's
  version-2 and version-3 entries would no longer match the library.

The default-change rule in §5 is written for the first; under the second it
would decide whether the fix is kept at all.

## 4. The runs, the measures and the intervals

Measures, scorer, lattice, Collatinus and bootstrap exactly as in
`v3-prereg.md` §4. D(x − y) and L(x − y): paired differences of mean NED
against the gold (Romance: against Proto-Romance) and of length minus gold,
`sets` method; percentile 95% intervals.

* **Romance**: E0, B1, B3, B4, B5 (`romance_blind.py`), each under version 2,
  version 2 + R1, version 3, version 3 + R1, A1 + R1 and A2 + R1 (and R2, R3
  if included); 10,000 resamples, `random.Random(20261224)`, one draw shared
  by every run.
* **Synthetic deep families, fresh seeds 3001 to 3010** (never generated),
  both regimes of `deep_families.py` as committed in 656849e, on the true
  tree, the UPGMA-NED tree and the star, under the same rules;
  `numpy.random.default_rng(20261224)` per regime, as in `v3-prereg.md`.
* **A wide sparse family** (open: whether to add it): the diagnosis shows
  that our generators almost never produce the fault under version 2
  (0 to 1 dropped gap-free columns per 1,500 deep sets, 2 per 3,106 sparse
  sets), because sets lacking most languages are rare there, while probatio's
  families have them (the Polynesian set lacks 28 of 30 languages). A test
  with power needs a family with many leaves, many missing words and gained
  material: `deep_families.py` would gain `make_wide_sparse_family(seed)`,
  the deep generator with the gain regime's rates and a leaf lacking a word
  with probability 0.7 (sets with two or more leaves kept), its parameters
  fixed in the commit that adds it, before any reconstruction is run on it;
  seeds 4001 to 4010, true and UPGMA trees.
* **Seen reflexes, descriptive only** (walworthpolynesian, yanglalo; no gold):
  per rule, the gap-free columns restored, the sets changed, and mean length
  minus the median reflex length; set 1255 under each rule.

## 5. Expectations, with reasons, and the default

Decision rule as in `v3-prereg.md`: a signed expectation holds when the point
estimate has the sign and the 95% interval excludes zero; a "no difference"
one when the interval includes zero. Failures are reported in full; nothing
is tuned after the first scoring.

* **G0. Reproduction.** Without R1, every output of every bench is
  byte-identical to those of the guard's commit, 0e3d24d (which are
  656849e's except the formerly empty ones).
* **G1. Only additions.** Under R1 every output is a supersequence of the
  same rule's output without it; outputs differ exactly in the sets that
  have a dropped gap-free column; the empty-output guard never fires for a
  group that has a gap-free column. A correctness check.
* **G2. Romance, version 2.** D(v2 + R1 − v2) includes zero in all five runs
  and L(v2 + R1 − v2) ≥ 0 (positive on B1 and B5). Reason: 0 to 9 dropped
  gap-free columns per 199 sets.
* **G3. Romance, A2.** D(A2 + R1 − A2) < 0 on B1 and B5. Reason: 69 and 73
  dropped gap-free columns (43 sets each); a column that every attesting
  daughter has is inherited unless all of them share one gain, which Romance
  daughters rarely do. Moderate confidence.
* **G4. Synthetic deep, every rule.** D(rule + R1 − rule) includes zero in all
  six configurations. Reason: at most one dropped gap-free column per 1,500
  sets on seeds 1001 to 1010.
* **G5. Wide sparse family** (if run). D(v2 + R1 − v2) < 0 and
  D(A1 + R1 − A1) < 0 on both trees. Reason: every dropped gap-free column
  on the sparse family (234 of 234) and on the deep families was inherited;
  low confidence on the size, since the rate at which this family produces
  the fault is not known before it is generated.
* **G6. Seen reflexes** (descriptive). Under version 2 + R1, 150 columns are
  restored in 94 Polynesian sets on UPGMA, 120 in 72 on the star. Set 1255
  gives four segments under every rule on both trees: on UPGMA `h e v a`
  under versions 1 to 3 (their `h` is the group's, kept), and under A1 and
  A2 a first segment `h` or `ʔ` by the weighted choice of its own
  attestations; on the star `f e v a` (the `f` is its group's segment, which
  R1 does not touch), and version 1's `f e k a` unchanged (no column of it
  is dropped today).

**The default** (written for the new-version option of §3). Version 4
(version 2 + R1) becomes the default if, and only if, all of:

1. G0 and G1 hold exactly, and the bench cases (`tied_blocks.py`,
   `minority_material.py`) come out as declared, and the minimal case of
   `tests/test_empty_forms.py` gives version 4 a four-segment short set;
2. on Romance, none of D(v4 − v2) for E0, B1, B3, B4, B5 is positive with an
   interval excluding zero;
3. on the synthetic families (deep, six configurations; and the wide sparse
   family if run), none of D(v4 − v2) is positive with an interval excluding
   zero.

The bar is no measured harm, not a measured gain (open: whether that is the
right bar). The reason offered for it: R1 removes an inconsistency inside the
method (a column decided against every language that attests it, by a
correspondence that did not vote), and the benches we may read have little
power to show a gain under version 2 (G2, G4). If the maintainer wants a
gain, condition 3 would instead require D(v4 − v2) < 0 on the wide sparse
family, which then must be run.

## 6. Where version 3 and A1 disagree (probatio's suggestion; a description)

probatio found A1 better on Polynesian, Lalo and Sonoran, version 3 better
on Tukanoan and Bizic, and suggested looking at where they disagree. This
section describes that on the data we may read; it fits nothing. Any combined
rule must be stated, with its expectations, before it is scored, on seeds and
families not used here.

The two rules differ only at a tie (as many changes with the segment as
without). Decided column by column they disagree on exactly two classes:

* **single minority tie**: a single column (no block) with material in fewer
  than half the languages present: version 3 keeps it, A1 drops it;
* **block half tie**: a column in a block with material in half or more:
  A1 keeps it, version 3 drops it.

(Both keep a single tie with half or more; both drop a block tie with fewer
than half.) On a star the first class cannot occur (a star tie is 2m = n).

**Synthetic deep families** (seeds 1001 to 1010; columns decided alone, with
the share whose material is inherited by the generator's origins; then the
pooled outputs that differ, by the class the set contains, and which rule's
output is nearer the gold):

| regime, tree | single minority ties: columns (inherited) | block half ties: columns (inherited) | sets differing | v3 nearer / A1 nearer | on single-minority sets | on block-half sets | summed NED, v3 − A1 |
|---|---|---|---|---|---|---|---|
| loss, true | 403 (92%) | 16 (63%) | 347 | 246 / 76 | 232 / 65 | 4 / 2 | −33.3 |
| loss, UPGMA | 729 (89%) | 82 (51%) | 602 | 431 / 114 | 388 / 92 | 12 / 3 | −69.3 |
| loss, star | 0 | 11 (18%) | 11 | 9 / 2 | | 5 / 0 | −1.2 |
| gain, true | 370 (76%) | 177 (49%) | 333 | 151 / 167 | 90 / 142 | 44 / 7 | +0.3 |
| gain, UPGMA | 648 (66%) | 304 (48%) | 555 | 189 / 319 | 102 / 268 | 54 / 12 | +16.0 |
| gain, star | 0 | 17 (18%) | 7 | 7 / 0 | | 7 / 0 | −0.9 |

**Romance** (IE-CoR, 199 sets, 116 scored against Proto-Romance; v3 nearer /
A1 nearer among the scored sets that differ):

| run | single minority ties | block half ties | sets differing | v3 / A1 nearer | single-minority sets | block-half sets | summed NED, v3 − A1 |
|---|---|---|---|---|---|---|---|
| E0 expert | 33 | 27 | 14 | 1 / 3 | 1 / 1 | 0 / 2 | +0.39 |
| B1 UPGMA | 35 | 70 | 60 | 9 / 24 | 2 / 9 | 0 / 9 | +2.09 |
| B3 star | 0 | 32 | 7 | 0 / 2 | | 0 / 2 | +0.18 |
| B4 star, units | 0 | 17 | 6 | 0 / 1 | | 0 / 1 | +0.13 |
| B5 feature tree | 41 | 72 | 69 | 6 / 30 | 4 / 11 | 1 / 13 | +4.46 |

**Seen reflexes** (descriptive: no gold; "nearer" is nearer the median
reflex length, which is not a reconstruction's target and says only which
output is closer in length to the forms):

| family, tree | single minority ties | block half ties | sets differing | v3 / A1 nearer in length | single-minority sets | block-half sets |
|---|---|---|---|---|---|---|
| Polynesian, UPGMA | 94 | 232 | 178 | 72 / 76 | 5 / 50 | 31 / 15 |
| Polynesian, star | 0 | 171 | 16 | 7 / 3 | | 7 / 3 |
| Lalo, UPGMA | 308 | 332 | 361 | 72 / 228 | 10 / 164 | 40 / 34 |
| Lalo, star | 0 | 103 | 29 | 23 / 2 | | 16 / 0 |

(Sets with both classes, or whose outputs differ through pooling alone, are
in the totals but not in the two class columns; `v3-a1-disagreement.json`
has them.)

**What the description shows.**

* On the synthetic families, block half ties are inherited about half the
  time on the trees and a fifth of the time on the stars, and version 3 (which
  drops them) is nearer the gold on most sets that contain only them, in
  every configuration. Single minority ties are mostly inherited (66% to 92%),
  yet which rule wins those sets follows the regime: version 3 (keeping them)
  in the loss regime, A1 (dropping them) in the gain regime.
* On Romance, A1 is nearer on both classes on every run (E0's
  single-minority sets apart, 1 / 1): the dropped tied
  blocks are inherited segments lost side by side (the diagnosis of
  `v3-results.md`), and the kept single minority ties are mostly wrong.
* On the seen reflexes, version 3's forms are longer than A1's on
  single-minority sets (by about 1.2 segments) and shorter on block-half sets
  (by about 0.7 to 2.1); in length, A1 is the nearer on the first, version 3
  more often on the second. Length is not accuracy.
* So the two rules do fail in different places, and the places differ by
  bench: on our generator, version 3's block rule is the better half of it;
  on Romance, neither of version 3's departures from A1 helps. No combination
  of the two halves is supported on every bench we can read.

**Candidate combined rules** (stated so that one could be pre-registered;
none is proposed here, and none was run):

* **C-or**: a tie keeps the segment unless the column is in a block *and* has
  material in fewer than half the languages (keeps both disagreement
  classes; between version 2 and either rule).
* **C-and**: a tie keeps the segment only if the column is single *and* has
  material in half or more (drops both classes; between A2 and either rule).

Which, if either, to pre-register is open. The counts above must not be used
to set a threshold or a share: the only quantities in these rules are the
block (adjacency, as defined in `v3-prereg.md`) and half the languages, both
already fixed.

## 7. Open decisions for the maintainer

1. R1 alone, or with R2 and R3 beside.
2. New method version (version 4, the default rule of §5) or a bug fix to
   every version.
3. Whether to add the wide sparse family (§4), and if so its parameters as
   proposed.
4. The bar for the default: no measured harm (§5 as written) or a measured
   gain on the wide sparse family.
5. Whether to pre-register a combined tie rule (§6), C-or, C-and or neither,
   as a separate entry.
6. When decided: revise this file, commit it alone, then implement.
