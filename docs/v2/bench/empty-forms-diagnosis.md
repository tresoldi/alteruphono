# Empty proto-forms: where a column with material in every language goes

A diagnosis, with no fix. probatio (P5, part 3) reported two empty
proto-forms from `af4b2d4`: under the alternative A1
(`presence="counted-languages"`) on its UPGMA tree, a two-language
Polynesian set whose reflexes are `ʔ e v a` and `h e v a` (public Lexibank
data, quoted by probatio); and under version 3, one set of a simulated family
of blindrec's simulator. Its adapter fell back to majority-form for both.
It asked for a guard, or at least a recorded error under `on_error="record"`.

The counts come from `scripts/bench/reconstruction/empty_forms_diagnosis.py`
(base `af4b2d4`, every version as it is); aggregates are in
`empty-forms-diagnosis.json`. On Romance, Latin is not read; on
walworthpolynesian and yanglalo (reflexes only, both already in
`seen-data.md`; clones in a scratch directory, not committed) the
proto-languages are dropped as `languages.csv` is read; the synthetic
families are our own (`deep_families.py`, evaluation seeds 1001 to 1010,
both regimes, as scored in `v3-results.md`). No other Lexibank dataset was
read, no proto-form, nothing of blindrec's sealed data, and nothing of
probatio's gold.

## 1. The reported set, reproduced

The set is walworthpolynesian's cognate set 1255 (Raivavae `h e v a`, Rurutu
`ʔ e v a`; no other language). On the UPGMA-NED tree inferred from the
reflexes (first form per language, `+` removed, every set with two or more
languages, as probatio describes its input), and on the star:

| rule | UPGMA, sets | star, sets | columns alone (either tree) |
|---|---|---|---|
| version 1 | `h e v a` | `f e k a` | `ʔ e v a` |
| version 2 (default) | `h e` | `f e` | `ʔ e v a` |
| version 3 | `h e` | `f e` | `ʔ e v a` |
| A1 | **empty** | `f e` | `ʔ e v a` |
| A2 | **empty** | `f e` | `ʔ e v a` |

probatio's empty A1 form is reproduced on our tree. The set comes out wrong
under every rule of the pooled reconstruction, not only empty under A1:
version 2 drops the two final segments, and on the star every rule writes a
segment (`f`, `k`) that neither language has. Decided column by column,
every rule gives `ʔ e v a`.

## 2. The cause

**The hypothesis tested** was that a column in which every attesting
language has a segment (a *gap-free* column) can never lose it by its own
count, since keeping it costs no change, but that its set group decides
presence for all its members by pooling their counts, so that a gap-free
correspondence can be outvoted by gapped ones.

**What was found** is close to that, and more extreme: the gap-free
correspondence is not outvoted, it has no vote at all. Each of the four
correspondences of set 1255 (`h:ʔ`, `e:e`, `v:v`, `a:a`, with 28 of the 30
languages missing) joins its set group by the *missing* relation. A
correspondence that lacks a language agrees with any head having the same
segments in the languages it has, and set-group formation takes heads in
order of the number of languages present; so each joins a head with all 30
languages present, a column of a long form in which 20 to 26 of the 30
languages have the gap. By design (the module docstring), a correspondence
attached only by the missing relation *takes the group's proto-segment but
does not vote*: "it says nothing about the languages it lacks". The head's
decision is the gap, and it is applied to the two-language set. Under A1,
on the UPGMA tree:

| column of set 1255 | head of its group: languages present / with the gap | the group's voting counts p / a | decision |
|---|---|---|---|
| `h:ʔ` | 30 / 24 | 5 / 4 | gap (a < p) |
| `e:e` | 30 / 20 | 8 / 8 | tie; A1: 2m < n, gap |
| `v:v` | 30 / 26 | 3 / 2 | gap |
| `a:a` | 30 / 22 | 9 / 7 | gap |

Under version 2 and version 3 the same kind of membership leaves `h e` (the
groups are not quite the same, since set-group formation reads each rule's own
proto-segments; their details were not traced). On the star, the `f` of
`f e` shows the other half of the design: a missing member also takes its
group's *segment*, here one that neither of its languages has.

Set-group formation already refuses a member whose difference from the head
is a gap when its own proto-segment differs from the head's ("the gap changes
what the set points to: not a mere loss"). No such check applies to the
missing relation, nor to a member joined by a split that also differs by a
gap.

**A minimal case**, our own forms (in `tests/test_empty_forms.py`): six
languages on a star, a long set `t u` in A to D and `t u h e v a`,
`t u ʔ e v a` in R and S, and the set `h e v a` / `ʔ e v a` in R and S alone.
The long set's last four columns have material in 2 of 6 languages, so they
go to the gap; the short set's columns join them by the missing relation and
the short set comes back empty under versions 2 and 3, A1 and A2 (version 1,
whose weighted presence keeps material in more than 2/7 of the languages,
gives `ʔ e v a`). With three languages A to C on one side of a binary root
and R, S on the other, the long set's extra material is a tie: version 2
keeps it (and the short set), while version 3 (a block), A1 (2m < n) and A2
send it to the gap and the short set is empty.

**A second cause, rarer:** a group with no gap-free column at all. On an
inferred tree, the progressive alignment can split what is one segment in
every language into two columns (one per side of the root), each a tie at a
binary root; a rule that sends every tie to the gap then empties the group in
both paths, sets and columns alone. This is what A2's empty outputs on the
synthetic families are (none of them has a gap-free column). It has not been
seen under versions 1 to 3 here.

**probatio's simulated version-3 case** is not reproduced: no version-3
output is empty on any bench here. Either cause can give it (the second
through a split pair of columns, which is a block, decided at a tie); which
one it was cannot be told without the set.

## 3. The counts

Every pooled analysis (`reconstruct_by_correspondences`) and every group
decided alone (`reconstruct_by_columns`), under each rule. *Gap-free
dropped*: gap-free columns whose proto-segment is the gap. *Path*: in every
one of them the column decided alone keeps the segment, and its set group
drops it (the set-group path); the column path never drops a gap-free
column, under any rule, on any bench (0 everywhere). *Relation*: every
dropped gap-free column joined its group by the missing relation, except one
on yanglalo's star (a split that also differs from the head by a gap).

Empty outputs (sets path; columns path in brackets where not 0):

| bench | sets | tree | v1 | v2 | v3 | A1 | A2 |
|---|---|---|---|---|---|---|---|
| Romance (E0, B1, B3, B4, B5) | 199 each | | 0 | 0 | 0 | 0 | 0 |
| synthetic, loss regime | 1,500 | true | 0 | 0 | 0 | 0 | 0 |
| | | UPGMA | 0 | 0 | 0 | 0 | 2 (2) |
| | | star | 0 | 0 | 0 | 0 | 0 |
| synthetic, gain regime | 1,500 | true | 0 | 0 | 0 | 0 | 1 (2) |
| | | UPGMA | 0 | 0 | 0 | 0 | 3 (3) |
| | | star | 0 | 0 | 0 | 0 | 0 |
| walworthpolynesian | 660 | UPGMA | 0 | 0 | 0 | **1** | 3 (1) |
| | | star | 0 | 0 | 0 | 0 | 0 |
| yanglalo | 1,084 | UPGMA | 0 | 0 | 0 | 0 | 1 (1) |
| | | star | 0 | 0 | 0 | 0 | 0 |

Of the empty pooled outputs, the four on Polynesian have gap-free columns
(the first cause: set 1255 under A1 and under A2, and two more sets under A2);
the others have none (the second cause).

Gap-free columns dropped by the pooled sets (sets affected in brackets):

| bench | tree | gap-free columns | v1 | v2 | v3 | A1 | A2 |
|---|---|---|---|---|---|---|---|
| Romance E0 | expert | 633 | 2 (2) | 2 (2) | 2 (2) | 2 (2) | 8 (8) |
| Romance B1 | UPGMA | 614 | 2 (2) | 7 (7) | 14 (14) | 7 (7) | 69 (43) |
| Romance B3 | star | 632 | 1 (1) | 0 | 2 (2) | 0 | 10 (9) |
| Romance B4 | star, units | 607 | 1 (1) | 1 (1) | 3 (3) | 1 (1) | 12 (11) |
| Romance B5 | feature tree | 620 | 2 (2) | 9 (7) | 18 (16) | 9 (7) | 73 (43) |
| synthetic loss | true | 2,533 | 0 | 0 | 0 | 0 | 1 (1) |
| synthetic loss | UPGMA, star | 2,494, 2,373 | 0 | 0 | 0 | 0 | 0 |
| synthetic gain | true | 4,092 | 0 | 1 (1) | 1 (1) | 1 (1) | 1 (1) |
| synthetic gain | UPGMA, star | 4,267, 4,073 | 0 | 0 | 0 | 0 | 0 |
| walworthpolynesian | UPGMA | 2,260 | 9 (6) | 150 (94) | 153 (96) | 202 (111) | 242 (139) |
| walworthpolynesian | star | 2,270 | 19 (14) | 120 (72) | 120 (72) | 120 (72) | 131 (81) |
| yanglalo | UPGMA | 3,425 | 5 (5) | 1 (1) | 10 (9) | 5 (5) | 16 (13) |
| yanglalo | star | 3,416 | 6 (6) | 6 (6) | 6 (6) | 6 (6) | 6 (6) |

## 4. What this says

* **The empty form is the visible end of a general fault**, present in every
  version, the default included: a correspondence attached by the missing
  relation takes a decision made by other columns, about other sets, which
  can drop material that every language of its own set has. On the
  30-language Polynesian reflexes it drops 150 gap-free columns in 94 of 660
  sets under version 2 on the UPGMA tree, 120 in 72 on the star; on Romance
  (six languages, few sets lacking languages) 0 to 9 under version 2, more
  under the rules that send more ties to the gap. On our synthetic families
  it almost never happens (a missing language is drawn independently, with
  probability 0.15, so sets lacking most languages are rare); they cannot
  show its effect.
* The rules that send more to the gap (A2, then A1 and version 3 on
  inferred trees) expose it more, since more heads are decided as the gap;
  version 1, whose weighted presence keeps more, least.
* Decided alone, no gap-free column is ever dropped: the column path is not
  affected by the first cause.
* A guard against empty outputs (the next commit) changes nothing else. It
  does not touch the gap-free columns dropped from non-empty forms, which are
  most of the fault: changing those would change version 2's default output,
  which is the maintainer's decision; a draft pre-registration is in
  `gapfree-prereg.md`.

## 5. Beside: where version 3 and A1 disagree

probatio suggested looking at where the two tie rules disagree, since they
seem to fail in different places. `v3_a1_disagreement.py` describes that
(aggregates in `v3-a1-disagreement.json`; no rule fitted): it is reported in
the draft pre-registration, `gapfree-prereg.md` §6, as material for a combined
rule that would be pre-registered before it is scored.

## Reproducing

```
PYTHONPATH=.:scripts/bench/reconstruction python3 \
  scripts/bench/reconstruction/empty_forms_diagnosis.py --work W \
  --lexibank LEXIBANK --jobs 4 --aggregate docs/v2/bench/empty-forms-diagnosis.json
```

then, for §5 (with the Romance runs of each rule written by
`romance_blind.py reconstruct --presence P --out DIR/<run>-<P>` and scored by
`score.py --per-set --out DIR/<run>-<P>`):

```
PYTHONPATH=.:scripts/bench/reconstruction python3 \
  scripts/bench/reconstruction/v3_a1_disagreement.py --work W \
  --romance-scored DIR --lexibank LEXIBANK --out docs/v2/bench/v3-a1-disagreement.json
```

The first takes about three hours on four cores (the Polynesian pooled runs
are the slowest; the work files make it resumable). `LEXIBANK` holds the
walworthpolynesian and yanglalo clones; without it the Lexibank rows are
skipped. The work files
hold every output (local only, not committed).
