# Blind trees and inferred units for the correspondence-set reconstruction: design

Written and committed before either helper was run on any Romance data, and
before any reconstruction was scored with them. Nothing here was tuned on
IE-CoR's Latin or on probatio's data (none of which this work had).

probatio, the blinded benchmark, ran `reconstruct_by_correspondences` on five
Lexibank families with no expert tree and no expert units. The F2 Romance bench
(`scripts/bench/reconstruction/`) has both. These two helpers let a caller with
neither produce them from the forms alone. Both are opt-in; with the defaults,
no reconstruction changes.

## 1. `infer_tree`: a convenience, not phylogenetic inference

`infer_tree(form_groups, method="upgma", distance="ned")` returns a rooted tree
of nested tuples, the format `reconstruct_by_correspondences` takes.

* **Tokenisation.** Every form is read as `plain_form()` gives it: stress marks
  removed, units split at `·`, gaps dropped. So the tree does not depend on how
  stress or units were declared.
* **Distance `"ned"`.** For two languages, the mean over the groups where both
  have a non-empty form of the normalised edit distance: Levenshtein distance
  (each insertion, deletion and substitution costs 1) divided by the longer
  form's length.
* **Distance `"feature"`.** The same, with a substitution costing the feature
  distance of the two segments in the feature system (merkmal's values through
  `get_system(system_name)`, `sound_distance`, in [0, 1]) instead of 1; a vowel
  against a consonant, or a segment without features against any other segment,
  costs 1. Insertions and deletions cost 1; the total is divided by the longer
  length.
* **Missing pairs.** Two languages that share fewer than `min_shared` groups
  (default 1) have no distance. In UPGMA the distance of two clusters is the mean
  of the defined distances between their languages; two clusters with none are
  never joined. When no joinable pair is left, the remaining clusters become
  children of the root (a multifurcation: there is no evidence to group them).
* **Singleton languages.** A language that shares no group with any other has no
  distance, so it ends as a direct child of the root. A language with no
  non-empty form is left out of the tree.
* **Ties.** Distances are rounded to 9 decimals; among equal distances, the
  pair whose clusters come first in the language order (each cluster by its first
  language; languages in sorted order unless `languages` is given) is joined.
  Children of a node are in language order. The result is deterministic.
* **Methods.** `"upgma"` (average linkage, binary where the distances allow) and
  `"star"` (every language a child of the root: `tuple(languages)`). probatio
  found the star better than UPGMA on mean NED (by 0.054 NED), so callers can ask
  for it by name.

## 2. Tree shape and lone segments: the warning

The mechanism behind probatio's long forms can be stated exactly. Take a column
where one language L has a segment X and every other language present has the
gap. Under weighted parsimony (Sankoff) with the default `ChangeCosts`:

* root state X: X is lost once at the top of each sister clade of L that has
  evidence, on L's path from the root. With s such clades the cost is
  s × deletion = 0.8 s;
* root state gap: X is gained once on L's branch, at the cost of an insertion:
  2.0 for a vowel (1.2 where it breaks a cluster, epenthesis), 2.5 for a
  consonant.

So X is reconstructed when 0.8 s < 2.0, that is s ≤ 2, for a vowel; s ≤ 3 for
a consonant; s ≤ 1 for an epenthetic vowel. In a star of n languages, s = n - 1:
from n ≥ 4 a lone vowel is inserted, never reconstructed. In a binary tree, s is
the depth of L, and a leaf near the root (in a caterpillar, the outgroup: s = 1)
has its lone segments reconstructed. The deeper a tree is relative to its number
of languages, the more of its leaves sit at s ≤ 2, and the longer the forms.

The bench's expert tree `((spa, por, cat, fra), ita, ron)` has s = 2 for
Italian and Romanian (one sister branch each and the Western clade) and s = 5 for
each Western language: a lone Italian or Romanian vowel is reconstructed, a lone
Spanish one is not.

**Decision (probatio's design question).** Reconstruction does not prefer
shallow trees: the tree is the caller's statement, and the defaults do not
change. It reports instead:

* `CorrespondenceAnalysis.tree_note` (a `TreeNote`), filled on every run: the
  number of languages, internal nodes and the maximum depth; per leaf, the
  number of sister clades on its root path (s); the threshold K, the largest s
  with s × deletion < insertion under the costs given (2 under the defaults);
  and, from the data, the lone columns (one language with a segment, the others
  present with the gap), how many of them were reconstructed, and how many of
  those are tree-driven: decided column by column (Sankoff, with the column's
  own costs and the vote tie-break of `reconstruct_by_columns`), the tree
  gives the segment and the star tree over the same languages gives the gap;
  by language.
* a `TreeShapeWarning` (a `UserWarning`) when that last count is above zero: the
  tree, not the data, put segments into the proto-forms that a star would have
  left out. The rule has no free threshold: zero tree-driven lone segments is
  the only value at which the tree's shape cannot have lengthened a form. It
  never fires on a star tree. Filter it with `warnings.filterwarnings("ignore",
  category=TreeShapeWarning)`.

The tree-driven count is read column by column; the proto-segment itself comes
from the pooled set group, so a column can be kept for reasons of pooling as
well (that happens under a star too). The note counts what was kept, and among
those, the ones the tree's own column arithmetic keeps and a star's drops; on
a star tree the two agree, so the count is zero. (This paragraph and the
definition above were made exact before any run: the first wording, kept
segments that a star would drop, would have counted pooling under a star
tree too.)

## 3. `infer_units`: adjacent pairs that answer to one segment

`infer_units(form_groups, min_count=3, min_share=2/3)` returns, per language,
the set of adjacent segment pairs to be read as one unit (`("j", "e")`), the
format the new `units` argument of `reconstruct_by_correspondences` and
`apply_units()` take; `units="infer"` infers them with the defaults.

**Occurrence.** For each group, a language's form is read item by item with
stress marks removed (an item already a unit is not paired). Every adjacent pair
of items is an occurrence; a pair is counted once per group, by its first
occurrence in the form.

**Single.** The group's forms are aligned along the tree given (the star of the
languages in sorted order, if none), with no units. An occurrence is *single*
when, over the two columns the pair occupies, at least one other language has
material, and at least as many of those other languages have exactly one
segment there as have two. (Languages with nothing in both columns are not
counted: a loss says nothing about a unit.)

**Criterion.** A pair becomes a unit of a language when (a) it occurs in at least
`min_count` = k = 3 groups, and (b) at least `min_share` = s = 2/3 of those
occurrences are single.

**Why these values, fixed in advance.**

* A unit is a tokenisation decision applied to every occurrence of the pair,
  including the ones that do not line up as one segment. It needs more support
  than a correspondence. The reconstruction's own threshold for a recurrent
  correspondence is `min_support` = 2; so at least two single occurrences are
  required, and the pair must recur beyond them.
* k = 3 is the smallest count that allows both: two single occurrences and room
  for a third.
* s = 2/3 is then the smallest share that, at k = 3, requires those two single
  occurrences (⌈2/3 × 3⌉ = 2), and so tolerates one exception in three. It is a
  clear majority, since one occurrence should not swing a decision that changes
  all the others. Above k = 3 it stays a two-to-one majority.
* The "at least as many one as two" rule per occurrence keeps a loss in one
  language out: where most languages have both segments (a cluster that one
  language simplified), the occurrence is not single.

**Application.** `apply_units()` joins a language's unit pairs with `·`, left
to right, each item joining at most one unit; a unit carries the stress mark
(`ˈj·e`) if either part had it. Unlike the bench's declared units, inference
looks neither at stress nor at a preceding velar. units are inferred only when
asked.

## 4. What will be looked at on Romance

On the six Romance daughters (data only; Latin is not read): the inferred units
against the bench's declared units (overlap, misses, extras), and the trees
inferred by UPGMA under both distances against the expert tree. Descriptive
only. No reconstruction will be scored against Latin here: that is the next
step, with its expectations committed first.

## 5. Observations on Romance (descriptive, after the helpers were committed)

Run on the 199 usable sets of the six daughters, as the bench tokenises them
(without its units for `infer_units`; Latin not read). Pairs are written
without spaces, with (single occurrences / occurrences).

**Units** (alignment along the star; along the expert tree the picture is the
same, with small count changes):

| language | declared and inferred | declared, missed | inferred, not declared |
|---|---|---|---|
| spa | je (16/22), we (7/7) | | bj, etʃ, ja, kw, lo, pj, so, ɡo, ɡɾ, ɾs |
| por | | | jt, ve, ɡu, ɨv, ʎu |
| cat | | | lə, wɾ, ɛw, ɡa |
| fra | jɛ (3/4), ɥi (3/4) | je (1/2: below k), wa (5/13) | av, te, vw |
| ita | wɔ (6/6) | jɛ (3/5) | be, dʒe, jo, kw, kːj, le, re (37/55), ttʃ, ut, ve, ɔkː, ɡo |
| ron | o̯a (8/10) | e̯a (2/6), je (5/8) | ad, al, am, bu, de̯, ed, pi, pj, pt, rɨ, tsə, uk, əd |

Six of the bench's eleven declared units are inferred; five are missed (French
je below k, with 2 occurrences; the other four below s). The extras are mostly a consonant and a vowel where
the other languages have lost one of the two (Italian -re of the infinitive,
kept where the others have -r or nothing; Spanish lo, ɡo), and the labiovelar
kw, which the bench excludes by its velar condition. The per-occurrence rule
("at least as many one as two") keeps out a loss in one language, as designed,
but not a loss shared by most of the other languages: the criterion cannot
tell "one segment answers to two" from "most languages lost one of two". This
is recorded, not repaired: changing the criterion now would be fitted to these
data.

**Trees.** UPGMA on mean NED: `((((cat, (ita, spa)), por), ron), fra)`, a
caterpillar with French as the outgroup (Spanish and Italian closest, 0.478).
UPGMA on the feature distance: `(((cat, ron), (ita, (por, spa))), fra)`.
Neither recovers the expert tree's Western clade or its three-way first split;
both put French, the most divergent in form, at the root (s = 1, so French lone
segments are kept). Tree notes, with the bench's units: expert tree 55
tree-driven lone segments (ita 35, ron 20); UPGMA NED 25 (ron 18, fra 5, por 2);
UPGMA feature 25 (ron 10, ita 7, fra 5, cat 2, por 1); star 0 by construction.

## 6. Decisions (2026-12-24, Tiago)

1. `TreeShapeWarning` stays on by default. It changes no output, and it
   flags a real effect even on the expert tree. Callers can silence it
   with Python's warnings filter.
2. The blind Romance score (item 2) uses the unit criterion exactly as
   committed in §4. Its confusion with shared loss (§5) is reported
   beside the score. Any revised criterion is pre-registered separately,
   after item 2, so that the first blind number is not fitted to data
   already seen.
