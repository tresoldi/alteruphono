# Why the correspondence-set reconstructions run long (probatio item 1, step 1)

A diagnosis, with no fix. Nothing here was scored: on Romance, Latin is not
read; on the two Lexibank families, the proto-language is dropped as
`languages.csv` is read and its forms are skipped unread. The counts come
from `scripts/bench/reconstruction/long_forms_diagnosis.py` (base `c9ef458`,
the method as it is); the Lexibank clones (walworthpolynesian, yanglalo,
`github.com/lexibank/<name>`, CC BY) were read from a scratch directory and
are not committed.

## 1. The arithmetic: what Sankoff does with a gap column

Take one column of one group. m languages have material there, g have the
gap, n = m + g languages have a form in the group (a language without a form
is no evidence and is not counted). With the default `ChangeCosts`, a lost
segment costs `deletion` = 0.8 and a gained one `insertion` = 2.0 (a vowel),
`consonant_insertion` = 2.5, or `epenthesis` = 1.2 (a vowel next to a
cluster).

**On a star tree**, keeping the segment costs g × 0.8 (one loss per gap
language), dropping it m × insertion (one gain per language with material).
The segment is kept when g × 0.8 < m × insertion, that is when

| segment | kept when | share of the languages present that suffices |
|---|---|---|
| vowel | g < 2.5 m | more than 2/7 (0.29) |
| consonant | g < 3.125 m | more than 0.24 |
| epenthetic vowel | g < 1.5 m | more than 0.4 |

So under a star a segment found in 2 of 6 languages is always reconstructed
(4 × 0.8 = 3.2 < 2 × 2.0), and a lone segment is reconstructed whenever at most
2 other languages are present (vowel) or 3 (consonant). The star does not
remove lone segments: the threshold K of the design note (§2) counts sister
clades *with evidence*, and in a star that is n − 1, not the number of
languages in the tree. In a group attested in 2 or 3 daughters it is 1 or 2.

**On a tree**, a leaf with s sister clades (with evidence) on its root path
keeps its lone segment when s × 0.8 < insertion (s ≤ 2 for a vowel, s ≤ 3 for
a consonant); and material confined to one clade near the root is kept on the
same terms: the clade's material costs one gain on its branch, against one
loss per other root child.

**The ratio contradicts the costs' own principle.** `ChangeCosts` states that
the ratio of unnatural to natural is kept below two, "so that direction
decides between equal numbers of changes but does not outweigh a second
independent change". The substitution costs obey this (1.25 / 0.75 = 1.67).
The gain and loss of a segment do not: insertion / deletion is 2.5 (vowel),
3.1 (consonant) and 1.5 (epenthesis), so a single gain outweighs two and,
for consonants, three independent losses. That is what makes material in a
minority of the languages win.

**Pooling is not the cause.** Of the non-majority columns kept on Romance,
all but 1 (E0), 7 (B1), 7 (B3) and 7 (X2) are kept by the column's own
arithmetic, which the pooled set group then follows (§2). The "63 to 69 lone
columns kept by pooling or column votes" of the blind results are, almost all,
lone segments in groups with few daughters present (n = 2 or 3), kept by the
star's own arithmetic.

## 2. Romance (IE-CoR, six daughters, as the F2 bench tokenises them)

1,206 to 1,238 aligned columns over 199 sets (the count varies with the tree
and the units, which change the alignment). Kept: the correspondence-set
reconstruction's proto-segment is not the gap.

| run | majority kept | majority dropped | half kept | half dropped | minority kept | minority dropped |
|---|---|---|---|---|---|---|
| E0 (expert tree, expert units) | 934 | 5 | 99 | 7 | 134 | 27 |
| B1 (UPGMA-NED, no units) | 946 | 8 | 107 | 14 | 105 | 55 |
| B3 (star, no units) | 944 | 2 | 113 | 22 | 67 | 90 |
| X2 (star, expert units) | 938 | 2 | 109 | 18 | 68 | 69 |

Kept non-majority columns, by m and n, in the two runs that matter most
(all decided by the column arithmetic unless marked):

| m of n | E0 | B3 |
|---|---|---|
| 1 of 2 (half) | 45 | 35 |
| 1 of 3 | 23 | 14 + 3 pooled |
| 1 of 4 | 15 | 8 + 1 pooled |
| 1 of 5 | 13 + 1 pooled | 2 pooled |
| 1 of 6 | 35 | 0 |
| 2 of 4 (half) | 16 | 21 |
| 2 of 5 | 16 | 9 + 1 pooled |
| 2 of 6 | 31 | 29 |
| 3 of 6 (half) | 38 | 57 |

* **Expert tree.** The 35 kept lone segments in groups of six (1 of 6) are the
  tree-driven ones: Italian and Romanian sit at s = 2. The tree also keeps
  minority material confined to one root branch (9 of E0's 134 kept
  minority columns have m = 2 within one root branch, e.g. a segment in two
  Western languages).
* **Star.** No lone segment in a group of six survives (4.0 against 2.0), but 35
  lone segments in two-daughter groups (37 of the 199 sets have two
  daughters, 21 have three) and 17 in three-daughter groups do; and every
  2-of-6 and 2-of-5 column is kept. The star's 67 kept minority columns are
  this arithmetic, not the tree.
* **UPGMA.** Its caterpillar keeps French lone segments (s = 1) and Romanian
  ones (s = 2), and material in the clades near the root.
* **What the minority material is** (read on the reflexes; Latin not read):
  Italian -re and Romanian -e of infinitives against Western -r or nothing;
  a Spanish or Portuguese r where Catalan and French lost it; the Romanian
  particle a and reflexive se; Spanish and Portuguese prothetic e- before
  s + consonant (which the epenthesis cost already drops in most cases);
  material of multi-word expressions (the second word of a phrase in one or
  two daughters). Some of it is old (retained in a minority), some is
  innovation or a different formation; the reflexes alone do not say which,
  and the arithmetic keeps all of it once m/n passes 2/7.
* **`+` on Romance.** 53 of 1,029 daughter forms carry `+`: the Romanian
  infinitive particle and multi-word expressions. The bench drops `+`.

## 3. Two Lexibank families with partial cognacy (reflexes only)

Column decisions of `reconstruct_by_columns` (the column arithmetic alone,
no pooling), first form per language, `+` dropped from the forms and read
only to locate morphemes. A kept minority column is "in a minority morpheme"
when some language with material there has a whole morpheme in minority
columns (a compound member, an affix, a reduplicant that the others lack).

| | walworthpolynesian | yanglalo |
|---|---|---|
| sets with 2 or more languages | 660 | 1,084 |
| forms; with `+` | 6,412; 1,785 | 6,810; 3,964 |
| language-set pairs with several forms | 117 | 0 |
| **star:** minority columns kept / dropped | 291 / 616 | 719 / 1,232 |
| of the kept: m = 1, m = 2, m ≥ 3 | 82, 27, 182 | 51, 408, 260 |
| of the kept: in a minority morpheme | 129 (44%) | 256 (36%) |
| mean length − median reflex length | +0.74 | +1.01 |
| **UPGMA-NED:** minority columns kept / dropped | 590 / 320 | 1,576 / 395 |
| of the kept: m = 1, m = 2, m ≥ 3 | 187, 94, 309 | 658, 570, 348 |
| of the kept: in a minority morpheme | 293 (50%) | 565 (36%) |
| mean length − median reflex length | +1.19 | +1.79 |

* On the star, Polynesian (30 languages) keeps mostly material in 3 or more
  but fewer than half of the languages (182 columns): with g < 2.5 m, a
  vowel in 8 of a group of 26 is reconstructed. Lalo (7 languages) keeps mostly
  material in 2 of 6 or 7 (408): a vowel in 2 of 7 ties (5 × 0.8 = 2 × 2.0)
  and goes to the gap on the vote, but a consonant (2.5) is kept; Lalo's tone
  letters (`²¹`) are not vowels to `ChangeCosts`, so they cost as consonants.
* UPGMA doubles the kept minority columns (590 and 1,576): material in clades
  near the root, and in lone leaves at s ≤ 2.
* A third to a half of the kept minority material is a whole morpheme the
  others lack: the partial cognacy probatio describes. The rest is within
  morphemes shared by all.
* **The probatio example** (Polynesian 'mosquito', set 48: `n a m u` in 21
  languages, `n a o + n a o` in Raivavae and Tahitian, `n a ʔ o + n a ʔ o` in
  Rapanui, `n o + n o + p u r u t i a` in North Marquesan): the old method
  gives `n n a o m a u` on the UPGMA tree, which puts Raivavae and Tahitian in
  a clade next to the root, and `n a m u` on the star.

## 4. What follows (no fix yet)

* The long forms have one cause in all three data sets: a gain costs 2.5 to
  3.1 losses, so material in a minority (over about a quarter of the
  languages present, or in a clade near the root, or alone in a group of 2
  or 3) is reconstructed. Tree shape decides where the threshold falls, and
  the number of daughters present matters as much as the tree.
* Pooling and the vote tie-break play almost no part.
* `+` is not needed to see the failure, and a third to a half of it is not
  at a `+` boundary.
* A fix belongs at the decision of whether a column has a proto-segment,
  not in the tree, the alignment or the pooling.
