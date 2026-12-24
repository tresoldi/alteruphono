# Method version 3: the rule, the runs and the expectations

Written and committed alone, after the diagnosis (`v3-diagnosis.md`, commit
98654da) and before any code of the fix exists or any run with it is scored.
The results go in `v3-results.md`, against this file, which is not edited
after its commit.

## 1. What was seen before this was written

* probatio's aggregates for version 2 on its five families (no gold of
  theirs was sought or read): UPGMA +0.065 behind majority-form, star +0.018,
  lengths +0.67 and +0.37 over gold (majority-form +0.11), the tree costing
  0.046, inferred trees of depth up to 13, pooling 0.005 worse than columns,
  version 2 ahead of majority-form on simulated families by 0.011.
* The diagnosis (`v3-diagnosis.md`): the classes of the columns version 2
  keeps on Romance (reflexes only), on the reflexes of walworthpolynesian and
  yanglalo, and on 20 synthetic families of the development seeds 1 to 10
  (both regimes) scored against our own gold, with versions 1 and 2, the
  column-wise majority and the modal form. Every Romance score of
  `romance-blind-results.md` and `long-forms-results.md`.
* Nothing has been run on the evaluation seeds named below, or on the
  pooling family of §6, and no rule of §2–§3 has been run on anything.

## 2. The primary rule: method version 3, tied blocks to the gap

**The rule.** As version 2: whether a column (for a set group: the group)
has a proto-segment is decided by counting gains and losses on the tree
given, p if the proto-language had a segment there, a if it had none; the
segment is reconstructed when p < a and not when a < p. **Only the tie
p = a changes:** it keeps the segment for a single column, as in version 2,
and goes to the gap for a column in a block.

A column of a group's alignment is **in a block** when the column next to it
(left or right) has material in exactly the same languages, and at least one
language with a form in the group has the gap there. (Material in all the
languages present is never in a block; neither is a column with no
material.)

For a set group, p and a are summed over its voting attestations weighted
by support, as in version 2. At a tie, each voting attestation (a column of
one group) counts once as single or as in a block, and the segment is kept
when the single attestations are at least as many as those in blocks.

When the segment is kept, which segment is chosen is unchanged (the weighted
parsimony among the attested segments, with the vote tie-break). Alignment,
environments, correspondences, set-group formation (through the proto-segments
it reads) and the candidates are as in version 2.

**Why, and why no parameter.** Version 2's tie rule is the direction rule of
`ChangeCosts`: direction "decides between equal numbers of changes", and a
loss is the natural change, so at a tie the segment is kept. That is a fact
about sound change, which removes segments one at a time. A run of adjacent
columns with the same languages having material is the trace that a
morphological change leaves (a suffix, a compound member, a reduplicant,
the second word of a phrase, gained or lost as a whole), to which the
direction of sound change does not speak; with no direction to break the
tie, nothing argues for the segment, and the gap is the reconstruction that
asserts nothing. The diagnosis found this to be the one property of a tied
column, readable without the gold, that separates gained from inherited
material at about even or better (tied blocks 49% to 60% gained, tied
single columns 11% to 29%), and found ties in blocks to be a large share of
the ties on the two seen Lexibank families (on UPGMA 320 of 595 and 659 of
1,326 tied columns; on the star 171 of 267 and 103 of 200). The block is
defined by adjacency and identity of the presence pattern: no count, share
or length is chosen. It reads nothing about morphology or cognacy.

**What it does, exactly.**

* Star: a column is kept iff n < 2m, or 2m = n and it is a single column.
* Binary root: material confined to one child of the root, against no
  further loss, is a tie: kept if single, dropped if in a block.
* Strict decisions (p < a or a < p) are unchanged, so the nested class of
  the diagnosis (material in several small clades near the root) is kept as
  before; it was almost always inherited on the true deep trees.
* It only ever drops columns that version 2 keeps: forms are never longer.

**Interface.** `ChangeCosts.presence` gains `"counted-blocks"` (version 3);
`METHOD_VERSIONS` gains `3: "counted-blocks"`; `version=3` selects it.
Versions 1 and 2 must reproduce every earlier output byte for byte. The
tree note counts a lone segment as tree-driven under version 3 with the
column's block status on both trees (a lone block is never kept by a tie).

## 3. The alternatives (scored beside, never the default)

**A1, ties to the language count** (`presence="counted-languages"`): at a
tie, the segment is kept iff at least half the languages present have
material (2m ≥ n; for a set group, summed over the voting attestations
weighted by support). On a star identical to version 2 by construction. It
answers probatio's suggestion that the root tie is the lever, applied to every
tie, with the languages, not the tree, breaking it.

**A2, ties to the gap** (`presence="counted-gap"`, version 2's alternative
A, unchanged): probatio's "a tie does not keep". On Romance its outputs
must reproduce version 2's A runs byte for byte.

No rule counting a clade once whatever its depth is scored: the diagnosis
found the nested class almost always right on true deep trees and small on
inferred ones (§5 of the diagnosis).

## 4. The runs

**Romance.** E0, B1, B3, B4 as in `romance-blind-expectations.md`, and B5
(UPGMA on the feature distance), the two UPGMA runs being the probatio-like
trees from `infer_tree`; each under version 1, 2, 3, A1 and A2: 25 runs.
Measures, scorer, lattice, Collatinus and bootstrap exactly as in
`long-forms-prereg.md` §7 (10,000 resamples, `random.Random(20261224)`, one
draw shared by every run). D(x − y) and L(x − y): paired differences of mean
NED vs Proto-Romance and of length minus gold, `sets` method.

**Synthetic deep families, evaluation seeds 1001 to 1010**, both regimes of
`deep_families.py` as committed in 98654da (20 families), each on the true
tree, the UPGMA-NED tree inferred from its reflexes (`infer_tree`, as
probatio) and the star; under versions 1, 2, 3, A1, A2 and version 3 with
`boundaries=True` (§7); the `sets` method (and `columns` beside it); the
column-wise majority and the modal form as baselines. NED: normalised edit
distance to the gold (`form_distance`, "ned"); length minus gold. Paired
bootstrap: 10,000 resamples of the 1,500 sets of a regime,
`numpy.random.default_rng(20261224).integers(0, n, (10000, n))`, one draw per
regime shared by every version and tree; for the pooled test of the default
rule (both regimes, 3,000 sets) one draw from a fresh generator with the same
seed. Percentile 95% intervals.

**Seen reflexes, descriptive only** (no gold exists for them here): the
column decisions on walworthpolynesian and yanglalo, star and UPGMA-NED, as
in the diagnosis, under versions 2, 3, A1 and A2: kept columns per set and
mean length minus median reflex length. And the Polynesian example (set 48:
`n a m u` in 21 languages, `n a o + n a o`, `n a ʔ o + n a ʔ o`,
`n o + n o + p u r u t i a`, among others), `reconstruct_by_columns` on the
UPGMA tree and the star, under each rule and with boundaries.

**Bench cases** (§8) and the pooling family (§6).

## 5. Expectations, with reasons

Decision rule as before: a signed expectation holds when the point estimate
has the sign and the 95% interval excludes zero; a "no difference" one when
the interval includes zero. Failures are reported in full; nothing is tuned
after the first scoring; any correction is listed with both sets of numbers.

**R. Reproduction.** With versions 1 and 2, every output file of the 12
long-forms runs and the 9 blind runs is byte-identical to the base
(97c53dd), as is the default F2 bench; A2's Romance outputs are those of
version 2's A runs.

*Synthetic, version 3 against version 2 (eval seeds):*

* **S1. Shorter wherever there are tied blocks.** L(v3 − v2) < 0 in all six
  configurations (2 regimes × true, UPGMA, star). Reason: version 3 only
  drops; tied blocks were 101 to 696 columns per 1,500 sets on the trees,
  6 and 51 on the stars (the loss-regime star the least certain).
* **S2. Better on UPGMA in the gain regime.** D(v3 − v2) < 0. Reason: tied
  blocks there were 60% gained (416 of 696).
* **S3. No difference elsewhere.** D(v3 − v2) includes zero on the true tree
  (both regimes), UPGMA in the loss regime, and both stars. Reason: tied
  blocks were 49% to 55% gained (loss regime, true tree in the gain regime):
  as many right as wrong drops; on the stars too few (6 and 51).
* **S4. Better on UPGMA, both regimes pooled.** D(v3 − v2) < 0 over the
  3,000 sets. Reason: S2 with S3's loss-regime UPGMA near zero. Moderate
  confidence.
* **S5. Against the baselines.** Version 3 is ahead of the modal form on
  the true tree in both regimes and on every tree in the loss regime, and
  still behind it on UPGMA and the star in the gain regime (as version 2:
  0.317 and 0.294 against 0.279 on development); signed, per configuration.
  Reason: version 3 removes a part of the gained material only (the star's
  excess is in majority columns).

*Synthetic, the alternatives against version 2:*

* **S6. A1 is worse on the trees.** D(A1 − v2) positive on the true tree and
  UPGMA, both regimes; identical on the stars (every reconstruction equal).
  Reason: it drops the minority ties, single ones included, which were 64%
  (gain regime) to 90% (loss, UPGMA) inherited.
* **S7. A2 is worse everywhere.** D(A2 − v2) positive in all six configurations.
  Reason: tied columns were 60% (gain, UPGMA) to 94% (loss, star)
  inherited.
* **S8. Version 3 beats both alternatives on UPGMA.** D(v3 − A1) < 0 and
  D(v3 − A2) < 0 on UPGMA in both regimes. Reason: S2–S3 against S6–S7.

*Romance, version 3 against version 2:*

* **RL. Shorter.** L(v3 − v2) < 0 in E0, B1, B3, B4, B5. Reason: tied blocks
  among the kept columns were 18 (E0), 63 (B1), 23 (B3), 14 (B4) over 199
  sets; B5 not counted.
* **RN. No difference in NED.** D(v3 − v2) includes zero in all five.
  Reason: few columns, of mixed kinds (the Romanian particle and reflexive,
  phrase material; also inherited infinitive endings and final syllables).
* **RM. Still ahead of majority.** v3 − majority < 0 in all five.
* **RA1.** On B3 and B4 (stars) A1's reconstructions equal version 2's; on
  E0, B1 and B5, D(A1 − v2) includes zero. Reason: 16 (E0) and 33 (B1)
  minority root ties, of mixed kinds.
* **RA2.** D(A2 − v2) positive in B1, B3, B4, B5 (as version 2's A on B1, B3, B4;
  B5 new); E0 not predicted (it was +0.015 [−0.002, +0.032]).
* **T. Tree note.** Under version 3 the tree-driven count is 0 on the stars
  and at most version 2's on E0, B1 and B5.

*Seen reflexes (descriptive checks, not scored as tests of method):*

* **P1.** Version 3's columns-alone decisions drop exactly the tied blocks:
  kept columns per set fall by 171/660 (Polynesian star), 320/660
  (Polynesian UPGMA), 103/1,084 (Lalo star) and 659/1,084 (Lalo UPGMA)
  against version 2. A correctness check of the code.
* **P2. The Polynesian example.** On UPGMA: version 3 `n n a m u`
  (unchanged: the extra `n` is a tied single column), A1 `n a m u` (it is
  3 of 26), A2 `a m u` (the second `n` is a tie too); with boundaries
  `n n a m u`. On the star `n a m u` under every rule. So version 3 does
  not fix probatio's example; stated in advance.

## 6. Pooling (probatio's suggestion c): a bench case where it should help

The diagnosis and every scored run so far show pooling (sets against
columns) doing nothing measurable on lexicon-sized data. Pooling should help
where a column attested in few daughters is ambiguous alone and the same
correspondence recurs in fuller sets: the *missing* relation then gives the
sparse column the proto-segment of the fuller one.

**The case.** `deep_families.py` gains `make_sparse_family(seed)`: six
leaves, the tree drawn as `_subtree` draws a side clade (a random binary
tree over L01 to L06), 400 words, the loss regime's rates of change and
loss, no gains of material, and a leaf lacking a word with probability 0.6
(so that most sets have two to three daughters); sets with at least two
leaves kept; seeds 2001 to 2010. Reconstructed on the true tree under
version 2 and version 3, `sets` against `columns`; NED to the gold, paired
bootstrap over the pooled sets of the ten families
(`default_rng(20261224)`).

* **PO1.** D(sets − columns) < 0 under version 3 and under version 2.

**Decision.** If PO1 holds, the docs state that pooling helps where many
sets have few daughters and their correspondences recur, and not on the
lexicon-sized families measured so far. If it fails, the docs state that
pooling has not been seen to help in any configuration, including the one
designed for it, and that it is kept for the set groups and the reports it
gives, not for accuracy.

## 7. `+` (probatio's suggestion d): an opt-in flag, `boundaries=True`

**It can be done without treating `+` as a cognacy judgement.** `+` is a
segmentation that the source wrote into a form: it says where a language's
morphemes begin, not which morphemes of two languages are cognate, and the
rule below compares no morpheme of one language with any of another. So it
is pre-registered here, as an opt-in flag of version 3 (it changes only the
definition of a block, which only version 3 reads; with other versions it is
an error).

**The rule.** With `boundaries=True`, forms may contain `+` items. They are
removed before anything else (alignment and correspondences are those of
the forms without them), and a column is in a block when at least one
language with a form in the group has the gap there and every language with
material there has, at that column, a segment of a morpheme (delimited by
`+` or the form's edges) of a form of two or more morphemes, all of whose
segments lie in columns with material in exactly the same languages: the
whole morpheme is material that the others lack. Adjacency no longer
counts. A form with no `+` contributes no block, so on data without `+` the
flag gives version 2's ties. The tie rule is version 3's.

* **B1.** On the synthetic evaluation families (which write `+` at every
  gained boundary), D(v3 boundaries − v3) is not positive with an interval
  excluding zero in any of the six configurations; and it is negative on
  UPGMA in the gain regime (low confidence). Reason: the flag keeps tied
  runs of inherited segments that are not whole morphemes, and drops a
  morpheme reduced to one segment.
* Not run on Romance: the bench drops `+` as a declared notation step (53 of
  1,029 forms carry it), and changing that is not part of this step.

## 8. Bench cases

`scripts/bench/reconstruction/tied-blocks.json`, hand-built (no data
source), each case its own input and tree, run through
`reconstruct_by_correspondences` and `reconstruct_by_columns`; declared
outputs under version 2, version 3, A1 and A2 (and version 3 with
boundaries where marked):

| case | tree | forms | v2 | v3 | A1 | A2 |
|---|---|---|---|---|---|---|
| 1 suffix in a clade | ((A, B), (C, D)) | `k e l u s i` A, B; `k e l u` C, D | k e l u s i | k e l u | k e l u s i | k e l u |
| 2 single final vowel | ((A, B), (C, D)) | `m a n u` A, B; `m a n` C, D | m a n u | m a n u | m a n u | m a n |
| 3 star, half block | (A, B, C, D) | `t i r o n a` A, B; `t i r o` C, D | t i r o n a | t i r o | t i r o n a | t i r o |
| 4 outgroup suffix | (((((A, B), C), D), E), F) | `p e l o` A–E; `p e l o m i` F | p e l o m i | p e l o | p e l o | p e l o |
| 5 outgroup final vowel | (((((A, B), C), D), E), F) | `s a k u` A–E; `s a k u e` F | s a k u e | s a k u e | s a k u | s a k u |

With boundaries (version 3):

| case | tree | forms | v3 | v3 boundaries |
|---|---|---|---|---|
| 6 suffix marked | ((A, B), (C, D)) | `k e l u + s i` A, B; `k e l u` C, D | k e l u | k e l u |
| 7 one-segment morpheme | (A, B, C, D) | `t a + n` A, B; `t a` C, D | t a n | t a |
| 8 a run that is no morpheme | ((A, B), (C, D)) | `m a n t u` A, B; `m a u` C, D | m a u | m a n t u |

(Version 3 without boundaries reads case 6 and 7 with the `+` removed, as
the caller must remove it.) The version-2 bench case
(`minority-material.json`) must give its declared version-2 outputs under
version 3 too: none of its cases is a tie.

## 9. The default

**Version 3 becomes the default** (`ChangeCosts.presence = "counted-blocks"`)
if, and only if, all of:

1. on Romance, none of D(v3 − v2) for E0, B1, B3, B4, B5 is positive with an
   interval excluding zero;
2. on the synthetic evaluation families, D(v3 − v2) is negative with an
   interval excluding zero on UPGMA with both regimes pooled (S4), and no
   one of the six configurations has D(v3 − v2) positive with an interval
   excluding zero;
3. the bench cases of §8 come out as declared.

Otherwise version 2 stays the default and version 3 is opt-in
(`version=3`). The decision is made on the first run's numbers. The
alternatives and `boundaries` never become the default.

## 10. What probatio should be told in advance

Whatever the outcome, version 3 does not change the example probatio quoted
(P2), and on a star it changes only tied blocks of half the languages: the
star's excess in the diagnosis is material in most of the languages, which
no decision on presence can remove. probatio's own test of a version (a new
entry, and a held-out set for a claim against majority-form) is theirs to
plan; nothing here is tuned to their numbers.
