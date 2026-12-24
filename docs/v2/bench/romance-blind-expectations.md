# Blind Romance score (probatio item 2): runs and expectations

Written and committed before any blind run was scored, alone in its commit
(see the git history: this file precedes the bench options and every scored
output). It declares the runs, what is scored, the intervals, and the
expectations with their reasons. The results go in
`romance-blind-results.md`, against this file, which is not edited after
the commit.

## What is being asked

The F2 bench (`scripts/bench/reconstruction/`, docs
`reconstruction-F2-expectations.md` and `reconstruction-F2-romance.md`)
reports the correspondence-set reconstruction at NED 0.262 against the
Proto-Romance lattice, where column-wise majority scores 0.369 (116 scored
sets, with Collatinus). It does so with two pieces of expert knowledge: the
tree `((spa, por, cat, fra), ita, ron)` and the glide-plus-vowel units
declared per language. probatio, with neither, found the method worse than
majority on five other families, with long forms, and an inferred UPGMA tree
worse than a star. The question is how much of 0.262 against 0.369 depends
on the two expert inputs. The blind helpers (`alteruphono.comparative.blind`)
and their rules were committed before this step
(`reconstruction-trees-units-design.md`, §1 to §3), and Tiago decided that the
unit criterion is scored exactly as committed (§6, decision 2).

## What is not blind, and what has been seen

* **Still expert in every run.** IE-CoR's expert cognate sets; the bench's
  stress marks, read from each daughter's spelling by its accent rules; the
  notation steps (kʷ as k w, the morpheme boundary dropped); the directional
  change costs and the method itself. "Blind" below means blind to the tree
  and the units only.
* **Seen already.** F2's Latin gold was read in the E0 development: the
  method was revised four times before F2 was scored, and E0's scores (and
  per-set errors) have been read since. The scorer and the Proto-Romance
  lattice are unchanged from F2. The blind runs are new configurations,
  nothing in them was tuned on Latin, and the helpers' rules were fixed
  without Latin; but the bench is not a pristine held-out test. The author of
  these expectations has read F2's results, including that the Italian
  word-final e (the infinitive -re) is kept by the expert tree and that the
  Romanian infinitive particle a is a source of errors.
* **Allowed knowledge.** The arithmetic and the descriptive observations of
  the design note (§2, §5): they come from the daughters, not from Latin.
  On the expert tree, with the bench's units, 55 lone segments are kept by
  the tree's shape (Italian 35, Romanian 20); on UPGMA-NED 25 (Romanian 18,
  French 5, Portuguese 2); on UPGMA-feature 25; on the star 0. UPGMA on mean
  NED gives `((((cat, (ita, spa)), por), ron), fra)`, a caterpillar with
  French at the root (s = 1) and Romanian next (s = 2). The inferred units
  (star alignment) are 6 of the 11 declared, with about 47 undeclared pairs,
  mostly a consonant and a vowel where most other languages lost one of the
  two (Italian -re).

## The runs

All runs read the same 199 usable sets of the six daughters (no Latin), with
the bench's stress marks and notation, and without `--drop-particle` (F2's
first numbers are the reference). Each run writes the same three
reconstructions as F2: `majority` (column-wise majority, which reads neither
tree nor units and is therefore identical in every run), `columns` (the same
criteria column by column, on the run's tree and units) and `sets` (the
correspondence-set method, on the run's tree and units). The method under
test is `sets`; `columns` is reported beside it as in F2.

| run | tree | units |
|---|---|---|
| E0 | expert `((spa, por, cat, fra), ita, ron)` | expert (the bench's declared units) |
| B1 | UPGMA, mean NED (`infer_tree(method="upgma", distance="ned")`) | none |
| B2 | UPGMA, mean NED | inferred (`infer_units`, defaults, aligned along the run's tree) |
| B3 | star (`infer_tree(method="star")`) | none |
| B4 | star | inferred |
| B5 | UPGMA, feature distance (`distance="feature"`, system `ipa`) | none |
| X1 | expert | none |
| X2 | star | expert |
| X3 | expert | inferred |

E0 is the existing bench and must reproduce F2's scores. B1 to B5 are the
blind runs; **B4 is the primary blind run** (no tree knowledge, units from the
data), named here so that the headline is not chosen after the scores. X1 to
X3 separate the two expert inputs: X1 removes the units and keeps the tree,
X2 removes the tree and keeps the units, X3 replaces expert units by inferred
ones on the expert tree.

Trees are inferred from the plain forms of the 199 sets (`plain_form()`:
stress marks removed, units split). "No units" means the bench's tokenisation
with stress but without its unit step. "Inferred" means `infer_units` with
its committed defaults (k = 3, s = 2/3) on the stress-marked forms without
units, aligned along the run's tree, applied with `apply_units` to the forms
that both `columns` and `sets` read.

Planned interface: `romance_blind.py reconstruct --tree expert|upgma|feature|star
--units expert|infer|none` (defaults `expert`, `expert`: byte-identical to the
present bench), each run to its own `--out` directory under
`bench/reconstruction/out/`; the scorer, unchanged by default, gains an option
to write per-set figures; a comparison script computes the intervals.

## What is scored

On F2's scored sets (the 116 with a Latin form in the same IE-CoR cognate
set), with F2's scorer and lattice, with Collatinus as in F2's reported
numbers:

1. **NED against Proto-Romance** (the closer of the two lattices, as F2), and
   against Latin as cited, with exact counts: the mean over sets, as F2.
2. **Difference from majority-form**: per set, NED vs PR of the method minus
   that of `majority`, averaged (negative: the method is better).
3. **Length minus gold**, in segments, per set, averaged:
   * against Proto-Romance (primary): the reconstruction's length minus the
     length of the reference form the scorer chose (citation or continued
     form), plus the lattice positions the optimal alignment realises as an
     accepted loss (E6, E7, E11, E12, E13, E5's glide). This equals the
     alignment's insertions minus its unaccepted losses: positive when the
     form runs long;
   * against Latin as cited: the reconstruction's length minus the citation
     form's length.
   Reconstructions are counted in segments after units are split (the
   scorer's `recon_segments`).
4. **TreeShapeWarning** per run: whether it was issued, and the note's
   `tree_driven` count by language, with `lone_columns` and `lone_kept`.
5. **Units** per run: the inferred units by language, compared with the
   bench's declared units (declared and inferred; declared and missed;
   inferred and undeclared), and among the undeclared, how many are a
   consonant next to a vowel (the shared-loss confusion of the design note,
   §5), classified mechanically (`ChangeCosts.is_vowel`; j, w, ɥ, e̯, o̯ count
   as glides, not consonants).

**Intervals.** Paired bootstrap over the 116 scored sets: 10,000 resamples
with replacement, Python `random.Random(20261224)`, one draw of resample
indices shared by every quantity and every run (so all comparisons are
paired), percentile 95% intervals (2.5th and 97.5th). Intervals are given for
each run's NED vs PR, its difference from majority, its length minus gold,
and every between-run difference named in the expectations.

**Decision rule.** An expectation that a difference has a sign **holds** when
the point estimate has that sign and the 95% interval excludes zero; otherwise
it **fails** (reported as "right direction, interval includes zero" or
"opposite direction"). An expectation of no difference holds when the
interval includes zero. An expectation is **untestable** only if its run
cannot be made. Failures are reported in full.

## Expectations

D below is a paired difference of mean NED vs PR of `sets` (positive: the
first run is worse), L a difference of mean length minus gold vs PR.

**X-tree-1. Blind runs are worse than E0.** D(B1 − E0), D(B2 − E0),
D(B3 − E0), D(B4 − E0) and D(B5 − E0) are positive. Reason: E0's tree groups the Western
languages into one vote, so three branches vote where a star gives Western
Romance four of six votes, and its units are the diphthong reflexes F2
credits for part of the gain. Against this, the star drops Romanian-only
segments that E0 keeps (some wrong, the particle a). Moderate confidence.

**X-tree-2. The star beats UPGMA.** D(B1 − B3), D(B2 − B4) and
D(B5 − B3) are positive. Reason: probatio's finding, and the arithmetic: UPGMA's
caterpillar puts French (s = 1) and Romanian (s = 2) at or below the
threshold K = 2, so their lone segments are kept, and French and Romanian
are the two most divergent daughters; the star keeps no lone vowel by the
tree's shape.

**X-len-1. Forms run longer under UPGMA than under the star.** L(B1 − B3),
L(B2 − B4) and L(B5 − B3) are positive. Reason: §2's arithmetic; the tree-driven
count is zero on the star by construction and was 25 on UPGMA with the
bench's units.

**X-len-2. The expert tree lengthens forms too.** L(E0 − X2) is positive (same units,
expert tree against star). Reason: E0 keeps 55 lone segments by the tree's
shape (Italian 35, Romanian 20) that the star drops. Whether that helps or
hurts NED is not predicted: the Italian ones include the word-final e of
infinitives, which Proto-Romance has, and the Romanian ones the particle.

**X-len-3. Every non-star run runs long.** Mean length minus gold vs PR is positive
for E0, X1, X3, B1, B2, B5 (interval excluding zero). Reason: F2 counted 68
insertions against 15 losses on E0, and probatio's forms ran long. No
prediction is made for the star runs' sign (a guess: near zero).

**X-unit-1. Inferred units do not help.** D(B2 − B1), D(B4 − B3) and D(X3 − X1)
are not negative: each holds unless the inferred-units run is better with
an interval excluding zero. Reason: 6 of 11 declared units are found, and the
~47 undeclared pairs (Italian -re among them) join a consonant to a vowel
where the others lost one, which removes a column the reconstruction would
otherwise decide. (This is the weaker, "not better" form; the stronger form
follows.)

**X-unit-2. Inferred units are worse than expert units.** D(X3 − E0) is positive.
Reason: as X-unit-1.

**X-unit-3. Expert units help.** D(X1 − E0) is positive. Reason: F2 credits the
treatment of diphthongs as reflexes for part of its gain over majority.

**X-maj. Blind runs still beat majority (a guess).** For B1 to B5, the
difference from majority is negative, with an interval excluding zero. This is a
guess, not a derivation: probatio's families were deeper and its forms ran
long, while Romance is shallow, and in F2 most of the gain came from the
alignment, the directional costs and the vote, which a star tree keeps. The
guess for B1 and B5 (UPGMA) is less confident than for B3 and B4 (star).

**X-pool. Pooling still adds nothing.** For every run, D(sets − columns)
has an interval including zero. Reason: F2 found 810 of 936 correspondences
occurring once; neither the tree nor the units changes the number of sets.

**X-warn. The warning fires on every non-star run and never on a star run.**
`tree_driven` is positive for E0 (expected exactly 55, as §5 reports it), X1, X3, B1,
B2, B5; zero for B3, B4, X2 (by construction).

## The headline measure, fixed here

The share of F2's gain that survives without expert input:
(NED_majority − NED_B4) / (NED_majority − NED_E0), with its bootstrap
interval; the same for B3 beside it. The share lost to each expert input is
read from X1 (units) and X2 (tree) against E0. These are reported whatever
the expectations' outcomes.
