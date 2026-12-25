# Where the remaining excess length comes from (method version 3, step 1)

A diagnosis, with no fix. probatio scored method version 2 (`7f25e1f`) on
five Lexibank families and found it still behind majority-form, with forms
0.67 segments over gold on UPGMA trees and 0.37 on a star (majority-form
+0.11), the tree costing 0.046 NED, and inferred trees of depth up to 13.
Its suggestions: the root tie rule (a tie keeps the segment) or depth
multiplying one branch's evidence is the main lever; forms are long on a star
too; pooling has never helped; `+` could be read where a dataset marks it.

This file measures, on data we may read (`seen-data.md`), how much of the
kept material falls in each of the places probatio points to. The counts come
from `scripts/bench/reconstruction/v3_diagnosis.py` (base `97c53dd`, version 2
as it is); aggregates are in `v3-diagnosis.json`. On Romance, Latin is not
read; on walworthpolynesian and yanglalo (reflexes only, clones in a scratch
directory, not committed) the proto-languages are dropped as `languages.csv`
is read; the synthetic families are our own, with our own gold. Nothing of
probatio's gold was sought or read.

## 1. The classes

Every aligned column that version 2 keeps (its proto-segment is not the gap)
is put in one class by n (languages with a form in the group), m (those with
material at the column) and the version-2 counts on the column alone, p
(changes if the root has a segment) and a (if it has none):

| class | definition |
|---|---|
| majority | n < 2m, p < a |
| majority, tie | n < 2m, p = a: in a binary tree, material on one side of the root and not on the other, decided by the tie rule |
| half, tie / strict | 2m = n; on a star every kept half column is a tie (a *star tie*) |
| minority, root tie | 2m < n, p = a: material most languages lack, kept by the tie rule (decided at the root) |
| minority, nested | 2m < n, p < a: the tree's nesting makes keeping cheaper although most languages lack it (each small clade near the root counts once, as does the large clade that lacks it): depth multiplying evidence |
| minority, pooling | 2m < n, the column alone drops it, its pooled set group keeps it |

A column is *in a block* when it lies in a run of two or more adjacent
columns of the same group with the same languages having material (at least
one present language with the gap): what a morpheme gained or lost as a
whole leaves; a loss of single segments, scattered over the form, rarely
does. The block count is given in brackets below.

## 2. Synthetic families on deep trees, with our own gold

`deep_families.py`: 10 development seeds (1–10; the evaluation seeds are
kept for the pre-registered scoring), each a caterpillar backbone of 10 to
13 internal nodes with clades of 1 to 3 leaves hanging off it, 15 to 30
leaves (mean maximum depth 12.5), 150 words, regular substitutions, sporadic
losses, and minority material gained in a clade with `+` at its boundary
(suffixes, compound members, reduplicated syllables), with each segment's
origin recorded. Two regimes share each seed's tree and lexicon: **loss**
(sporadic losses about eight times as frequent as gains of material) and
**gain** (losses a third as frequent, gains three times as frequent). Which
is closer to a real family is not known. The gain regime was added after the
first look at seed 1 of the loss regime showed its minority material to be
almost all inherited: it is a development choice, made before any rule was
written. The reconstruction reads the forms without `+`; a kept column is
*gained* when no language's material in it continues a proto-segment.

1,500 sets per regime. NED is the normalised edit distance to the gold,
length is the reconstruction's length minus the gold's. Majority is the
library's column-wise majority (which never chooses the gap); modal is the
most frequent reflex (ties to the medoid), a stand-in for a whole-form
baseline.

| regime | tree | v1 NED | v2 NED | v1 length | v2 length |
|---|---|---|---|---|---|
| loss | true | 0.118 | **0.088** | +0.42 | +0.14 |
| loss | UPGMA-NED (mean depth 6.9) | 0.246 | 0.253 | +0.59 | +0.03 |
| loss | star | 0.283 | 0.330 | +0.02 | −0.55 |
| gain | true | 0.213 | **0.123** | +1.46 | +0.62 |
| gain | UPGMA-NED | 0.389 | 0.317 | +2.33 | +1.26 |
| gain | star | 0.328 | 0.294 | +1.42 | +0.73 |

Baselines: loss regime, majority 0.304 (+1.41), modal 0.345 (−0.71); gain
regime, majority 0.482 (+4.05), modal **0.279** (+0.40). In the gain regime
version 2 on UPGMA and on the star is behind the modal form, as probatio
found on its families; on the true tree it is far ahead.

Kept columns under version 2, all ten seeds: kept / of them gained, and in
blocks kept / gained. Last column: inherited columns dropped, per set.

| regime, tree | majority | majority, tie | half, tie | minority, root tie | minority, nested | dropped inherited |
|---|---|---|---|---|---|---|
| loss, true | 5,988 / 18 | 394 / 66; blocks 32 / 17 | 7 / 0 | 443 / 69; blocks 69 / 39 | 966 / 2; blocks 45 / 0 | 0.31 |
| loss, UPGMA | 6,139 / 122 | 550 / 122; blocks 59 / 35 | 74 / 8 | 885 / 85; blocks 56 / 22 | 44 / 2 | 0.49 |
| loss, star | 6,734 / 211 | | 108 / 7; blocks 6 / 2 | | | 1.10 |
| gain, true | 6,850 / 19 | 701 / 201; blocks 218 / 105 | 19 / 1 | 551 / 197; blocks 206 / 122 | 423 / 9; blocks 56 / 5 | 0.70 |
| gain, UPGMA | 7,406 / 360 | 1,097 / 467; blocks 414 / 249 | 120 / 52; blocks 44 / 35 | 828 / 294; blocks 238 / 132 | 87 / 21 | 0.46 |
| gain, star | 8,586 / 783 | | 182 / 62; blocks 51 / 31 | | | 0.99 |

(Half, strict and pooling are small everywhere: at most 70 and 11 columns.)

What this shows:

* **Depth multiplying evidence is not an error on a true deep tree.** The
  nested class is large on the true trees (966 and 423 columns) and almost
  all inherited (2 and 9 gained): material lost in a large clade and kept in
  several small clades near the root is old, and the nesting says so. On
  UPGMA trees the class is small (44 and 87). A rule that counted a clade
  once whatever its nesting would drop it.
* **Ties carry the gained material, but most tied columns are inherited.**
  The ties (majority, half and minority together) hold 135 of the 161
  gained columns kept on the true tree in the loss regime and 399 of 430 in
  the gain regime (UPGMA: 215 of 343, and 813 of 1,200). Yet of the tied
  columns themselves only 16% (loss) and 31% (gain) are gained on the true
  tree, 14% and 40% on UPGMA. "A tie does not keep" would drop 1.5 (gain,
  UPGMA) to 6 (loss, UPGMA) inherited columns for each gained one.
* **Tied blocks are about half gained or more; tied single columns mostly
  inherited.**
  Of the tied columns in blocks, 55% (loss, true: 56 of 101), 53% (gain,
  true: 227 of 428), 49% (loss, UPGMA: 57 of 117) and 60% (gain, UPGMA: 416
  of 696) are gained; of the tied single columns, 11%, 20%, 11% and 29%.
  The block is the one property of a tied column, readable without the
  gold, found here that separates the two at about even or better; dropping
  the tied blocks would remove about as many gained as inherited columns in
  the loss regime, and more gained in the gain regime.
* **Star ties are a small part.** 108 (loss) and 182 (gain) half columns,
  7 and 62 of them gained. The star's excess in the gain regime is gained
  material in the majority of the languages (783 columns, 0.52 per set):
  material gained on a branch above most leaves, and material of different
  gain events aligned into one column (0.15 per set). No decision on the
  presence of a column can see it; the star's shortfall in the loss regime
  is inherited material lost in most languages (1.10 per set dropped).
* **Version 2 runs short on a star in the loss regime** (−0.55, NED 0.330
  against version 1's 0.283) and is worse than version 1 on UPGMA there
  (0.253 against 0.246). In the gain regime it is better than version 1 on
  every tree.

## 3. Romance (IE-CoR's six daughters, the pooled analysis, 199 sets)

| run | depth | majority | majority, tie | half, tie | half, strict | minority, root tie | minority, nested | minority, pooling |
|---|---|---|---|---|---|---|---|---|
| E0 (expert tree, expert units) | 2 | 928 (61) | 5 (0) | 68 (17) | 12 (0) | 16 (1) | 22 (2) | 4 (1) |
| B1 (UPGMA, no units) | 5 | 742 (10) | 183 (43) | 55 (18) | 6 (0) | 33 (2) | 6 (0) | 7 (1) |
| B3 (star, no units) | 1 | 946 (50) | | 110 (23) | | | | 11 (3) |
| B4 (star, inferred units) | 1 | 898 (33) | | 99 (14) | | | | 7 (0) |

(In brackets: in a block.) Romance is shallow and its ties are few, except on
UPGMA, whose caterpillar puts French at the root: everything French lacks is
a tie there (183 majority ties). Blocks among the tied columns: E0 18 of 89,
B1 63 of 271, B3 23 of 110, B4 14 of 99. What the Romance blocks are was not
read column by column; the diagnosis of version 2 named the kinds of
minority material (the Romanian particle and reflexive, material of
multi-word expressions, infinitive endings).

## 4. The seen reflexes (columns decided alone, as in the version-2 diagnosis)

| family, tree | depth | majority | majority, tie | half, tie | half, strict | minority, root tie | minority, nested | length − median reflex |
|---|---|---|---|---|---|---|---|---|
| Polynesian (660 sets), star | 1 | 2,968 (247) | | 267 (171) | | | | +0.30 |
| Polynesian, UPGMA-NED | 13 | 2,729 (170) | 184 (76) | 229 (156) | 18 (3) | 182 (88) | 53 (12) | +0.54 |
| Lalo (1,084 sets), star | 1 | 5,851 (1,174) | | 200 (103) | | | | +0.41 |
| Lalo, UPGMA-NED | 5 | 5,209 (868) | 537 (242) | 154 (90) | 40 (26) | 635 (327) | 110 (64) | +0.99 |

* The UPGMA tree of the Polynesian reflexes has depth 13, as probatio's.
* **Ties are the bulk of the kept non-majority material on UPGMA**: 595 of
  666 columns in Polynesian, 1,326 of 1,476 in Lalo (majority ties, half
  ties and minority root ties). The nested class is 53 and 110.
* **Far more of these ties are blocks than on Romance**: 320 of 595
  (Polynesian), 659 of 1,326 (Lalo); on the star 171 of 267 and 103 of 200.
  The version-2 diagnosis found a third to a half of the kept minority
  material in these families to be a whole morpheme the others lack.
* **The probatio example** (Polynesian set 48, 'mosquito'): on the UPGMA
  tree version 2 keeps five columns, `n n a m u`. The first `n` is a
  minority root tie (3 of 26 languages, p = a = 2), a single column; the
  second `n` is a majority tie (24 of 26, p = a = 1); the rest are majority
  columns. On the star, `n a m u`. A rule acting on tied blocks would leave
  this example as it is; only a rule acting on every tie would remove the
  first `n` (and "a tie does not keep" would remove the second `n` too).

## 5. What follows (no fix yet)

* probatio's two levers are not equal. **Depth multiplication is small on
  inferred trees and right on true ones**; it is not where the excess is.
  **The root tie is where most of the kept non-majority material is** on
  inferred trees, in every data set here.
* But a tie is mostly inherited material, in both synthetic regimes and on
  any tree: dropping ties (probatio's first suggestion, version 2's
  alternative A) would lose more than it removes. That is also what the
  Romance scoring of alternative A showed (worse than version 2 on the stars
  and UPGMA by 0.04 to 0.10).
* The tie rule rests on direction: a loss is the natural change, so between
  equal counts the segment is kept. That is a fact about sound change, which
  removes segments one at a time. A run of adjacent columns with the same
  languages having material is what a morphological change leaves (a suffix,
  a compound member or a reduplicant gained or lost as a whole), to which
  the direction of sound change does not speak. Tied blocks are the tied
  columns that are half gained or more here, and they are a large share of the
  ties in the two families probatio scored that we have seen.
* On a star the excess is mostly material in the majority of the languages,
  which no presence rule can remove; ties are a small share there, but on
  the Polynesian star most of them are blocks.
* Pooling does nothing measurable here either (pooling class: at most 11
  columns in any run).
