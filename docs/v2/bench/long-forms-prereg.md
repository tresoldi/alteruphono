# Long forms (probatio items 1 and 7): the fix, the runs and the expectations

Written and committed alone, after the diagnosis (`long-forms-diagnosis.md`,
commit d35d528) and before any code of the fix exists or any run with it is
scored. The results go in `long-forms-results.md`, against this file, which
is not edited after its commit.

## 1. What was seen before this was written

* The diagnosis (reflexes only). The cause of the long forms is the ratio of
  insertion to deletion (2.0, 2.5 and 1.2 against 0.8): on a star a segment in
  more than 2/7 of the daughters present is reconstructed, and a lone segment
  wherever two or three daughters attest the set; on a tree, material in a
  clade near the root, or alone in a leaf with at most two sister clades.
  Pooling plays almost no part.
* The blind Romance results (`romance-blind-results.md`), with their per-run
  scores against Proto-Romance; and from the F2 work, that Italian -re of
  the infinitive is kept by the expert tree and that the Romanian particle a
  is a source of errors.
* The column arithmetic of the rule below, applied to the unchanged Romance
  alignments (reflexes only; no reconstruction was written and nothing was
  scored). Counts over all 199 sets, columns kept by the column decided
  alone:

  | run | old rule | primary (§2) | alternative A (§3) |
  |---|---|---|---|
  | E0 | 1,176 | 1,093 (85 dropped, 2 added) | 964 |
  | B1 | 1,172 | 1,066 (110 dropped, 4 added) | 763 |
  | B3 | 1,146 | 1,081 (71 dropped, 6 added) | 946 |
  | B4 | 1,067 | 1,007 (66 dropped, 6 added) | 899 |

* Nothing was run on probatio's families with their gold, and nothing will
  be; the diagnosis read their reflexes only.

## 2. The primary fix: method version 2, presence counted

**The rule.** Whether a column (for a set group: the group) has a
proto-segment is decided by counting changes, not by weighing them: on the
tree given, the fewest gains and losses of a segment (each one change, the
languages without a form not counted) if the proto-language had a segment
there, against the fewest if it had none. The segment is reconstructed when
it needs no more changes than its absence; a tie goes to the segment. When
it is reconstructed, which segment is chosen exactly as before, among the
attested segments (never the gap), by the unchanged weighted parsimony
(Sankoff) with the directional `ChangeCosts` and the vote tie-break. For a
set group, the counts are summed over its voting attestations, weighted by
their environments, as the Sankoff totals already are.

**Why, from first principles, and why no parameter.** `ChangeCosts` states
its own rule: direction "decides between equal numbers of changes but does
not outweigh a second independent change". The substitution costs keep it
(1.25 / 0.75 = 1.67). Gain against loss does not (2.5 for a vowel, 3.1 for a
consonant): one gain outweighs two or three independent losses. Applying the
stated rule to gain and loss means: count the changes; let direction (loss
is the natural change) decide only between equal counts, hence the tie to
the segment. No value is chosen: the counts are integers, and the rule is
the cost model's own. In particular no threshold m of n is fixed; the share
follows from the tree.

**What it does, exactly.**

* Star tree, n languages present, m with material: kept iff 2m ≥ n.
  A lone segment is kept only where one other language is present.
* Tree: a lone segment in a leaf with s sister clades with evidence is kept
  iff s ≤ 1, for vowels, consonants and epenthetic vowels alike (the
  threshold K of the tree note becomes 1). In general, material is kept iff
  the losses it needs are no more than the gains its absence needs; for
  material confined to one child of the root, iff at most one other child of
  the root has evidence.
* `epenthesis` and the insertion costs keep a role only inside the choice of
  the segment (internal nodes), not in the decision of presence.
* Alignment, environments, correspondences and the candidate segments are
  unchanged; set-group formation changes only through the proto-segments it
  reads (the *gap* relation and the complementary merge compare them).

**Not read.** `+` is not read by the rule, nor anything else about morphology.
The diagnosis shows that a third to a half of the kept minority material is a
whole morpheme the others lack, and the rest lies inside morphemes that all
the languages share, so a morpheme reading would not be enough; the count
rule treats both without one. (A `+` in the data is a segmentation the source made, not a
cognacy judgement, so reading it would not breach the rule that cognacy is
never an input; it is simply not needed here, and is not done.)

**Interface.** `ChangeCosts` gains `presence`: `"weighted"` (version 1,
the method as it was) or `"counted"` (version 2); `reconstruct_by_correspondences`
and `reconstruct_by_columns` gain `version=` (1 or 2; None takes
`costs.presence` as given). Version 1 must reproduce every earlier output
byte for byte (§7, R). The bench gains `--presence`.

**Default.** Version 2 becomes the default (the default of
`ChangeCosts.presence`) if, and only if, on Romance none of the four paired
differences D(v2 − v1) of §7 (E0, B1, B3, B4) is positive with an interval
excluding zero (version 2 is nowhere measurably worse), and the bench case
(§6) comes out as declared. Otherwise version 1 stays the default and
version 2 is opt-in. The decision is made on the first run's numbers. The
alternative of §3 never becomes the default.

## 3. The alternative (scored beside, not a candidate default)

**A: presence counted, ties to the gap** (`presence="counted-gap"`): the same
count, with a tie going to the gap: direction plays no part. Star: kept iff
n < 2m. It is scored to measure what the direction tie-break is worth.

No cost change (a smaller insertion cost) is scored: any ratio between 1 and
2 would satisfy "does not outweigh a second change" for one gain but not for
several, so it would need a value chosen; the count is the limit with no
value.

## 4. The empty-group bug (all versions)

A group whose languages are all outside the tree has no evidence for any
proto-segment, but its all-missing correspondence fits every head under the
*missing* relation (it needs no shared segment), so it took the first head's
proto-segment (`{"zz": ["p"]}` gave `a`), and its attestations counted in
that head's support (which can decide `min_support`, hence merges).

**Decision.** Such a group is a caller error (a language misnamed or left out
of the tree), so it fails like any unreadable group: with `on_error="raise"`
a `ValueError` naming the group and its languages; with `on_error="record"`
an entry in `errors`, no alignment and no proto-form, and nothing pooled.
`reconstruct_by_columns` raises the same `ValueError`. A group with no
non-empty form at all stays skipped, as before (nothing to reconstruct).
This applies in both versions: it changes no output for a group with a
language of the tree (F2 has none of the other kind), so version 1 still
reproduces every earlier result where one exists.

## 5. Item 7: several forms per language in a set

**Decision: a selection helper, not weight splitting.**
`select_forms(form_groups, method="medoid")` returns the groups with one form
per language and the choices made. For a language with several forms,
`"medoid"` takes the form with the least mean normalised edit distance
(plain forms) to the forms of the other languages in the group (all their
forms); ties and groups with no other language take the first form given.
`"first"` takes the first. Languages with one form are untouched.
`reconstruct_by_correspondences` and `reconstruct_by_columns` raise (or, with
`on_error="record"`, record) a `TypeError` naming `select_forms` when a form
is a list of forms.

**Reasons.**

* The method's unit is the correspondence: one value per language at a
  column. A language with two forms has two values at some columns, so it
  cannot be in a correspondence without redefining correspondences, set
  membership and `min_support` (fractional attestations): a new method, for a
  case that is rare (117 language-set pairs in Polynesian, none in Lalo or in
  the Romance bench).
* Weight splitting still aligns every variant, so a variant's extra material
  makes gap columns: the very failure of item 1.
* A selection keeps one vote per language by construction, changes nothing
  downstream, and reports what it chose.

**Expectations.** No Romance result changes (the bench has no language with
several forms in a set, and does not call the helper). On the bench case of
§6 the helper picks the declared form.

## 6. The bench case

`scripts/bench/reconstruction/minority-material.json`, run by
`minority_material.py` and by the tests: hand-built groups (no data source),
one tree each, with the declared outputs of both versions. Version 2 must
give the short forms, version 1 the declared long ones (so the case
discriminates).

1. Tree `((A, B), C, D)`, D with a compound member: `p a t a` in A, B, C;
   `p a t a m u l i` in D. Version 2: `p a t a`. Version 1:
   `p a t a m u l i` (D has s = 2: 1.6 against 2.0 and 2.5).
2. Same tree, a suffix in the clade (A, B): `k e l u s i` in A and B,
   `k e l u` in C and D. Version 2: `k e l u` (two losses against one gain).
   Version 1: `k e l u s i` (1.6 against 2.0 and 2.5).
3. Same tree, a final vowel lost in D only: `m a n u` in A, B, C, `m a n` in
   D. Both versions: `m a n u` (the control: majority material stays).
4. Star of six, a suffix in two daughters: `t i r o` in A to D,
   `t i r o n a` in E and F. Version 2: `t i r o`. Version 1: `t i r o n a`
   (four losses 3.2 against two gains 4.0 and 5.0).
5. Item 7, star of three: A has `s u l a` and `s u l a k i t e` (in that
   order), B and C `s u l a`. `select_forms` keeps A's `s u l a` (mean
   distance 0 against 0.5). With A's second form chosen instead, the lone
   material is in a leaf with two sister clades: version 1 gives
   `s u l a k i t e` (1.6 against 2.0 and 2.5), version 2 `s u l a` (two
   losses against one gain). Declared: the helper's choice, and both
   versions' outputs on the second form.

All five are run through `reconstruct_by_correspondences` (cases 1 to 3 as
one input, on their shared tree) and `reconstruct_by_columns`; both must
give the declared outputs.

## 7. The Romance runs and what is scored

Runs E0, B1, B3 and B4 as declared in `romance-blind-expectations.md` (tree,
units, the 199 sets, F2's scorer and lattice, Collatinus as in F2's numbers,
no `--drop-particle`), each under version 1, version 2 and alternative A:
twelve runs. Measures as there: NED against Proto-Romance (sets and
columns), the difference from majority, length minus gold against
Proto-Romance (and against Latin), exact matches, the tree note. Paired
bootstrap: 10,000 resamples, `random.Random(20261224)`, one draw shared by
all runs, percentile 95% intervals. Decision rule as there: a signed
expectation holds when the point estimate has the sign and the interval
excludes zero; a "no difference" expectation holds when the interval includes
zero.

D(x − y): paired difference of mean NED vs PR of the `sets` method; L(x − y):
of mean length minus gold vs PR. "v1", "v2", "A" name the versions.

**R (reproduction).** With version 1 selected, the nine blind runs' output
files and the default bench (`romance_blind.py reconstruct` and `score.py`,
with and without `--drop-particle`) are byte-identical to `c9ef458`; E0's
reconstruction hash is 9404511b...

**L1. Version 2 shortens every run.** L(v2 − v1) negative for E0, B1, B3, B4.
Reason: the column arithmetic drops 60 to 106 columns net per run (§1).

**L2. E0 and B3 are no longer clearly long.** Length − gold vs PR under v2
has an interval including zero, for E0 and for B3. Reason: v1's +0.46 and
+0.28 against the dropped columns, about 0.4 and 0.3 per set.

**L3. UPGMA and the star cannot be told apart in length under v2.**
L(B1v2 − B3v2) has an interval including zero. Reason: UPGMA drops more
(106 against 65 columns), which roughly cancels v1's +0.16; French at s = 1
keeps its lone segments (the tie).

**N1. E0: no difference.** D(E0v2 − E0v1) includes zero. Reason: the
tree-driven lone segments cost nothing measurable (E0 − X2 = +0.006);
the other dropped columns are a mixture of minority retentions (Italian -re,
a Spanish r) and other formations or innovations (the Romanian particle,
phrase material), in proportions not known.

**N2. B3: no difference.** D(B3v2 − B3v1) includes zero. Same reason.

**N3. B4: no difference.** D(B4v2 − B4v1) includes zero. Same reason.

**N4. B1: version 2 is better.** D(B1v2 − B1v1) negative. Reason: UPGMA
keeps Romanian lone segments at s = 2 (18 tree-driven), the particle among
them, and material in clades near the root; version 2 drops these. Moderate
confidence.

**N5. UPGMA is still worse than the star.** D(B1v2 − B3v2) positive. Reason:
the alignment along the wrong tree, which version 2 does not touch.

**N6. Version 2 still beats majority.** For E0, B1, B3, B4 under v2, the
difference from majority is negative.

**A1. The alternative is shorter than version 2.** L(A − v2) negative for
E0, B1, B3, B4. Reason: it also drops every half column (§1).

**A2. The alternative is worse than version 2.** D(A − v2) positive for E0,
B1, B3, B4. Reason: the half columns include material in three of six
daughters (final vowels kept by Italian, Romanian and one Western language)
and the lone segment of two-daughter sets, which nothing contradicts.

**A3. The alternative runs short.** Length − gold vs PR negative under A for
E0, B1, B3, B4.

**T. The tree note under version 2.** The tree-driven count is 0 for B3 and
B4 (stars), and smaller than under version 1 for E0 (55) and B1 (26).
Under version 2 a lone segment is tree-driven only in a leaf with exactly
one sister clade with evidence, in a group where the star has three or more
languages present: French on UPGMA (s = 1), and on either tree a leaf whose
other sister clades have no form in the group.

**P. The probatio example (descriptive, reflexes only, nothing scored).**
`reconstruct_by_columns` on Polynesian set 48 with the UPGMA-NED tree of the
reflexes: version 1 `n n a o m a u` (as in the diagnosis), version 2
`n a m u`. Nothing else is run on probatio's families.

**B. The bench case.** §6: all declared outputs, both versions, both methods.

Failures are reported in full; nothing is tuned after the first scoring; any
correction after it is listed, with both sets of numbers.
