# Plan: the induction extensions (I0–I4)

Status: **I0 and I1 done** (2026-12-22). C3 runs in C, with results identical to the Python it replaced (§2.1). The knock-out benchmark runs, and C3's baseline is recorded (§2.3). The Latin > Spanish cascade gives 47 of 108 IE-CoR pairs, and C3's knock-outs on them are recorded (§2.4). Insertions are induced on request (§3). I2 is next.

Planned 2026-12-22. It follows C3
(`alteruphono.induction.induce_laws`, ROADMAP C3) and the decisions Tiago
took on 2026-12-22, listed in §1. Where this plan and the ROADMAP's summary
differ, this plan holds.

C3 proposes one-segment substitutions and deletions `x > y / L _ R`,
appended as the cascade's latest change. Their environments come from the
observed neighbours and the class pack. C3 ranks them on training sets and
scores them once on held-out sets. Four things are missing:
- insertions;
- feature-bundle environments and merged laws;
- multi-segment targets;
- placing a law earlier in the chronology.

## 1. Decisions

| question | decision |
|---|---|
| order | I1 insertions, I2 feature bundles, I3 multi-segment targets, I4 chronology. I0 comes first: the C port and the benchmark |
| benchmark data | synthetic families plus a real check (Latin > Spanish, IE-CoR) |
| synthetic laws | blindrec's change mixture: Index Diachronica plus alteruphono's catalogue |
| where the benchmark lives | alteruphono `scripts/bench/induction/`. Outputs go to an ignored local directory |
| ranking across kinds | side by side. Each kind is ranked within itself, and candidates for the same residue are reported as rivals. There is no winner across kinds |
| API | opt-in options. The defaults reproduce C3 exactly. The interchange record gets a minor version for the new fields |
| feature bundles | the minimal bundle the observed neighbours share, plus each one-feature relaxation of it |
| I4 scope | a law tried at every position, and the laws it interacts with may be re-ordered |
| re-ordering bound | only the laws that interact with the candidate on the training forms. They are permuted exhaustively up to C2's limit of 8; the rest keep their order |
| pre-registration | none. The benchmark is a development tool, and its numbers are development numbers, not claims. Negative results are still recorded |
| compute | in C from the start |
| how much in C | all of it: generation, scoring, placement and re-ordering, behind an `ap_induce_*` ABI. Python is a thin wrapper, and today's Python C3 is kept as the oracle |

Unchanged by any of this:
- candidates come from training residue only, and are ranked on training only;
- held-out sets are scored once and never feed back into the ranking;
- ties are counted and reported;
- the change model's direction is reported apart and never folded into the ranking;
- alteruphono authors no confidence. An induced law is `q`: a proposal, never an accepted law.

### What the licence decision implies

Index Diachronica is CC BY-NC-SA and is used only as fetched input.
- The benchmark scripts are committed. They contain no Index Diachronica
  text and load it at run time from blindrec's local
  `data/raw/diachronica`.
- Generated families, knocked-out laws, induced laws and per-law results
  go to `bench/induction/out/`, which is git-ignored. Each of these can
  contain Index Diachronica rules verbatim.
- Committed reports carry aggregate numbers only:
  - recovery rates, by kind and by position;
  - counts of ties and of false proposals;
  - timings.

  Examples of laws come only from the licence-clean part: alteruphono's
  own catalogue and the casebook.
- A guard, `scripts/bench/induction/check_licence.py`, runs before any
  commit of a report. With the fetched file present, it fails if a
  committed report contains any Index Diachronica rule text. It does the
  same job for these reports as blindrec's guard does for sealed data.

## 2. I0: foundations

### 2.1 C3 in C, byte-identical

A new `src/induction.c` holds the C3 algorithm. It is the reference before
anything new is added.

**Inputs:**
- the cascade (`ap_cascade`);
- a reflex table: set ids, proto-forms and attested forms, as
  `ap_seg` arrays;
- an `ap_class_pack`: class names and their member graphemes. The pack is
  built by the caller; Python builds it from `resources/classes.tsv`;
- options.

**The split.** Python's default split is `random.Random(seed).shuffle`. To
keep defaults byte-identical, the wrapper computes the split and passes
explicit held-out ids. The C ABI also has a seeded split of its own (a
documented PRNG, SplitMix64) for callers outside Python. Its splits differ
from Python's and are labelled so.

**ABI sketch** (final names in review):

```c
typedef struct ap_induce_options {
    size_t struct_size;          /* versioned, as ap_context_options */
    uint32_t kinds;              /* AP_INDUCE_SUBST | _DELETE (C3 default); _INSERT (I1); _MERGED (I2); _MULTI (I3) */
    uint32_t environments;       /* AP_ENV_CLASSES (C3 default) | AP_ENV_BUNDLES (I2) */
    uint32_t placement;          /* AP_PLACE_LAST (C3 default) | AP_PLACE_ALL (I4) */
    int reorder;                 /* I4: permute the laws that interact with the candidate */
    size_t max_reorder;          /* default 8, C2's limit */
    size_t min_support, top;     /* C3: 2, 3 */
} ap_induce_options;

AP_API ap_status ap_reflex_table_new(ap_reflex_table **out);
AP_API ap_status ap_reflex_table_add(ap_reflex_table *t, const char *set_id,
    const ap_seg *proto, size_t plen, const ap_seg *attested, size_t alen);
AP_API ap_status ap_class_pack_new(ap_class_pack **out);
AP_API ap_status ap_class_pack_add(ap_class_pack *p, const char *name, const char *const *members, size_t n);
AP_API ap_status ap_induce(ap_context *ctx, const ap_cascade *c, const ap_reflex_table *t,
    const char *const *held_out, size_t n_held_out, const ap_class_pack *classes,
    const ap_induce_options *opt, ap_induction **out);
/* accessors: candidates, scores (train, held-out), rivals, uninduced, examined */
```

**The oracle.** The present Python implementation moves to
`tests/induction_reference.py`, as `derivation_reference.py` did for C1b.
The test is byte-identical output on:
- `tests/test_induction.py`;
- a seeded random stream of reflex tables;
- the interchange records' induction payloads.

**Checks**, as for every milestone: gcc `-Werror`, ASan and UBSan, and a
new fuzzer, `fuzz_induce`, over small tables and cascades.

**Done (I0a, 2026-12-22).**
- `src/induction.c` and the ABI above, with options `min_support`, `top`,
  `held_out_fraction` and `seed`. The extension fields (`kinds`,
  `placement`, …) are added by their milestones.
- `ap_induction_occurrence` gives each correspondence's training
  environments. The wrapper needs them for the change model's direction,
  which stays in Python.
- **Parity:** identical results on `tests/test_induction.py`, on a seeded
  stream of 120 random tables in `tests/test_induction_parity.py` (66 of
  which induce a law), and on a 2000-case stream with new seeds, run once
  (2000 identical, 963 inducing). The tables come from templated and
  catalogue laws, with one law that did work knocked out and 15% of
  reflexes perturbed. The 0.3 split is checked through the wrapper, which
  computes it.
- **Checks:** a C unit test (`tests/c/test_induction.c`), ASan/UBSan (which
  caught a `qsort` on a NULL array, fixed), and `fuzz_induce`: 28,590 runs
  in 150 s, no failures.
- **Speed.** Profiling showed merkmal's segment distance at about a
  quarter of the time, computed afresh for every aligned pair. It is now
  cached per pair of segment ids in the context; the result cannot change.
  On the 120-case stream: the Python reference took 11.7 s before the
  cache; with the cache, the reference takes 2.7 s and the C port 1.3 s.
  On one 300-set table the two are level, at about 0.6 s, because nearly
  all the time is in derivation, which both share.
- **C3 behaviours kept, for identical results**, to be revisited as
  opt-in options in I1:
  - a candidate is scored in a cascade of its own, without the given
    cascade's `max_onset` or tags;
  - a set whose derived form is empty makes the induction raise
    (`ValueError`; `AP_ERR_INVALID_ARGUMENT` in C).

### 2.2 The benchmark harness

The harness lives in `scripts/bench/induction/`:
- `make_families.py`: seeded synthetic families from blindrec's simulator
  (`synth4.Simulator4`, `changegen.sample_mixture`). Run from blindrec's
  directory, as `tests/parity/make_blindrec_cases.py` is. It records each
  family's true cascade, ordered, with the kind of each law.
- `knockout.py`: removes one law from a true cascade. Every law of every
  family is knocked out in turn, and the reflex table is regenerated from
  the true cascade. The question for the engine: from the reduced cascade
  and the table, is the missing law proposed?
- `score.py`: computes the metrics of §2.3, with outputs to
  `bench/induction/out/`.

Development and evaluation seeds are separate ranges, so that the
evaluation numbers are not tuned on. No pre-registration was chosen, so
this separation is the only guard against fitting the benchmark, and the
reports say so.

### 2.3 Metrics

- **Recovery@k.** The knocked-out law is among the top k candidates, for
  k = 1 and k = 3. Two match tests are reported side by side:
  - *exact*: the same rule text after normalisation;
  - *extensional*: the same effect on every training and held-out form,
    and on the family's lexicon.
- **Position (I4).** Whether the true position is the best one, or lies
  inside the reported tie set; the size of the tie set.
- **Held-out evidence.** The net residue the recovered law removes on
  held-out sets.
- **False proposals.** The number of top candidates whose held-out net
  residue is ≤ 0.
- **Ties.** The mean `tied` count, and the share of correspondences with
  more than one environment tied.
- **Cost.** Wall time and candidates examined, by table size.

Every metric is broken down by the kind of the knocked-out law and by its
position (last, middle, first).

**Done (I0b, 2026-12-22).** The harness is in `scripts/bench/induction/`:
`make_families.py`, `run.py` and `check_licence.py`.

How it differs from the sketch above:
- **Two stages.** blindrec puts its vendored alteruphono first on the
  path. So `make_families.py` (run in blindrec's directory) writes only the
  proto-lexicon and 30 mixture laws per family. `run.py` (alteruphono
  2.0) builds the true cascade from them: the first 6 laws that parse in
  2.0, raise on no form, delete no whole form, and change at least 3 of
  the family's 150 sampled forms.
- **The kind** of a knock-out comes from its effect, not its rule text.
  Each form is aligned before and after the law. A run of adjacent
  positions is multi-segment if it mixes gaps and segments or changes
  position by position. Several one-segment correspondences make a
  merged law.
- **Splits.** Dev seeds 1–60 and eval seeds 10001–10060. I0b tunes
  nothing, so both were run once.
- The guard fails on any family law found in a report, or on any line
  shaped like a rule. Both committed reports passed it against 1798 local
  rules.

**C3's baseline**, visible knock-outs (`docs/v2/bench/induction-C3-dev.md`,
`-eval.md`):

| | dev | eval |
|---|---|---|
| knock-outs (visible) | 360 (353) | 360 (350) |
| full@1, all | 76% | 77% |
| substitution, full@1 | 80% (286) | 81% (291) |
| deletion, full@1 | 75% (53) | 67% (45) |
| merged, full@1 | 0% (12) | 0% (11) |
| last position, full@1 | 93% | 95% |
| middle position, full@1 | 78% | 76% |
| first position, full@1 | 54% | 61% |
| false proposals / candidates | 56/421 | 45/401 |
| seconds per induction | 0.21 | 0.2 |

What it shows:
- **Interaction, not grammar, is C3's main loss.** Recovery falls from
  93–95% for the last law to 54–61% for the first. A law appended last
  cannot reproduce one that later laws feed or bleed. For first-position
  laws, exact@3 (66–72%) is above full@3 (54–63%): the right rule is
  proposed but in the wrong place. That is what I4 is for.
- **Merged laws are never recovered whole** (0%, as expected). Their
  parts are proposed separately, and sets@1 is 0.66–0.80. That is I2's
  target.
- **blindrec's mixture has no insertions and no multi-segment laws.** All
  1800 dev laws are one segment to one segment, or a deletion. The 2–3
  "multi-segment" knock-outs per split are one-segment laws whose
  alignment happens to look like a run. **The mixture alone cannot
  measure I1 or I3.** Decision (Tiago, 2026-12-22): add our own templated
  laws (prothesis, anaptyxis, epenthesis, metathesis, fusion, fission,
  over each family's inventory), plus the 70 multi-segment rules of
  alteruphono's catalogue. They are mixed into the families at a fixed
  rate beside the blindrec laws. These laws are licence-clean and can be
  committed. Built at the start of I1, after I0c.

### 2.4 The real check: Latin > Spanish

**Data.** The IE-CoR clone (`/home/user/data/iecor`, expert cognate
coding) gives Latin and Spanish forms for about 170 concepts.

**Prerequisite.** A Latin > Spanish cascade built from Penny's laws, as
quoted with loci in histling's `foundations/f1a/penny-laws.md`. It is
measured first: its regular rate on the cognate pairs is the baseline.

**The test.** Knock-outs on the real data are run only for laws whose
removal breaks at least `min_support` sets. A law that no attested pair
needs cannot be recovered from this data, and that is reported, not
hidden.

**Expected weakness, stated in advance.** Real residue mixes missing laws
with loans, analogy and learned words. Low recovery here is a measurement
of that mix, not necessarily a fault of the engine.

**I0c done (2026-12-22).** `scripts/bench/induction/latin_spanish.py`;
report `docs/v2/bench/induction-I0c.md` (IE-CoR is CC BY 4.0, so the
failing pairs are listed; rule texts stay local, as the licence guard
requires).

- The cascade has 47 laws, 46 with a Penny page: the accent (p. 41), the
  vowel mergers (pp. 54–57), hiatus and syncope (pp. 59–60), the palatals
  (pp. 63–73), lenition (pp. 77–81), final consonants and apocope (pp. 58,
  85), prothesis (p. 43), f- (p. 90), and the modern sibilants and yeísmo
  (pp. 98, 106). One law is ancillary (quattuor's -u-). Penny's text was
  read from the PDF. The laws' quotes go into histling's `penny-laws.md`.
- Inputs need three declared steps:
  - notation: kʷ is read as k w, e̯ as j, and single r as ɾ;
  - three mechanical oblique-stem substitutions on IE-CoR's citation
    forms (-us, -is, unstressed -ere), applied to 45 pairs;
  - stress marks are removed before comparison.
- **Regular rate: 47 of 108 pairs (44%).** Of the 61 failures, 26 are
  citation forms with no mechanical oblique stem (third-declension
  nominatives: mōns, nox, carō…) and 5 are suffixed or compound Spanish
  forms. The remaining 30 are within 1–3 segments; they include learned
  words (rectus, plūma), Penny's own exceptions, and laws left out
  (yod metaphony beyond ɛ and ɔ, the late veer > ver contraction).
- **Testable laws: 19 of 47.** The 28 untestable laws include all the
  palatal laws but k before front vowels, ll/nn and yeísmo, and both
  hiatus laws. 108 pairs are too few to test them.
- **C3 on real pairs** (all knock-outs in the report):
  - On all 108 pairs, it fully recovers 2 of the 19 testable laws (full@3).
    Mean back@1 is 15%. The residue of the 61 underived pairs outranks
    the knocked-out law; the usual top candidate deletes word-final s,
    the nominative ending.
  - On the 47 derived pairs only, full@3 is 4 of 19 and back@1 42%. Four
    laws are recovered whole: apocope, f- > h, the loss of h, and the loss
    of intervocalic voiced stops.
  - Three kinds of law are never recovered: the accent laws (they condition
    other laws, and change no segment themselves); the merged tonic vowel
    law (23%, I2); and diphthongisation, an insertion plus a substitution
    (0%, I1/I3).
  - Five laws have too few broken pairs left in training to propose
    anything. The real-data knock-outs measure the background more than
    the engine. Deliverable of I1 onwards: report both tables.
- **Notation found missing and added (N4):** the zero-or-more quantifier
  `*`, needed for the accent's syllable counting. Before N4, `C*` parsed as
  a grapheme and silently matched nothing. No rule in blindrec's stream or
  the catalogue uses it.

## 3. I1: insertions

**Candidates.** A residue position with a gap on the derived side
(`x == "-"`, now listed in `uninduced`) gives `:null: > y / L _ R`. The
slots are C3's options, `#` and N3's `+` included. An insertion's
environment is its two neighbours, so both slots are always conditioned.
The unconditioned option is dropped: it would insert y between every two
segments.

**Overgeneration.** An insertion with a weak environment applies in many
places, which shows as `broken` and `residue_created`. The ranking already
puts net residue first. Nothing new is needed, but the benchmark tracks
false proposals for insertions separately.

**Rivals.** An insertion often competes with a substitution for the same
residue: a derived `e s t` attested as `e s t e`, read as an insertion or
as a shifted alignment. Both are reported, as side-by-side rivals.

**Known shapes for tests:**
- prothesis before `#sC`;
- anaptyxis in clusters;
- the casebook's `arabana-prestopping`;
- the linking and intrusive r of `intrusive-r`.

### I1 done (2026-12-22)

- **API.** `kinds` (`ap_induce_options.kinds`, a bitmask of
  `AP_INDUCE_SUBSTITUTION`, `AP_INDUCE_DELETION`, `AP_INDUCE_INSERTION`;
  `induce_laws(kinds=...)`). The default is substitutions and deletions,
  and it reproduces C3: the suite's parity stream and a 2000-table stream
  are identical. A pattern of a kind not asked for goes to `uninduced`. A
  caller's options struct from before `kinds` existed keeps the default
  (`struct_size` at least `offsetof(kinds)`). `Candidate.kind` and
  `Induction.best(kind)` keep the kinds side by side.
- **Changed from the plan.** At least one slot conditioned, not both. With
  both required, prothesis before a word-initial vowel (`# _ V`) and fission
  (`a > j a`, conditioned on the right only) were out of reach.
- **Families.** `templates.py` instantiates six templates on each family's
  words, on a sequence found in at least 3 words: prothesis, anaptyxis,
  epenthesis, metathesis, fusion and fission. The catalogue's 70
  multi-segment rules are also drawn. `run.py --mix 0.5` mixes one extra law
  into each family with probability 0.5 per draw. At `--mix 0` the families
  and knock-outs are those of I0b, exactly.
- **Results** ([bench/induction-I1.md](bench/induction-I1.md), dev and
  eval). Insertion knock-outs fully recovered at 3: 0% → 74% on dev, 3% →
  83% on eval. Prothesis 68%/94%, epenthesis 82%/92%, anaptyxis 75%/75%
  (small n), fission 61%/65%. Substitution and deletion recovery is
  unchanged. False proposals over all kinds rise from 55/375 to 98/482
  (dev) and 69/371 to 99/473 (eval); among the insertion knock-outs, 19/69
  and 17/78. Cost barely moves (0.16 s and about 200 candidates per
  induction).
- **Correction (2026-12-22, after the merge).** The first I1 report gave
  65%/67% for insertions and 17%/4% for fission. Those runs used a stale
  Python extension, built before the rule was relaxed from both slots
  conditioned to one: the C library had been rebuilt, the extension not.
  The figures above are from a re-run on the committed code (a worktree of
  2c5e312 with its own extension). The difference is the case the
  relaxation was made for: fission, `a > j a`, conditioned on one side. The
  known-shape test that had passed on the stale build was also wrong, and
  is corrected (`test_insertion_environment_underdetermined`). A test-time
  check now fails when the extension is older than its C sources
  (`tests/conftest.py`).
- **Not reached.** Metathesis, fusion and the catalogue's rules stay at 0
  or near it: they are multi-segment, I3's work.
- **Known shapes** (`tests/test_induction_insertions.py`). Prothesis,
  anaptyxis and Arabana prestopping are recovered with held-out gains and no
  breaks. Intrusive r is not: its condition, the next word's vowel, lies two
  segments away (`_ # V`), and C3's slots are one segment wide. The best
  candidate, `{ɑː|ɔː} _ #`, also inserts before consonants. A strict xfail
  records it, for I2 or a wider slot.
- **Real check.** Latin > Spanish (`latin_spanish.py --kinds ...`) is
  unchanged with insertions on: every recovery figure is the same, and only
  the number of candidates examined grows (by about a third on all pairs).
  None of the 19 testable laws is an insertion (prothesis is not testable on
  the 108 pairs), so this checks only that insertions add no false top.

## 4. I2: feature bundles and merged laws

### Environments

A slot's options gain, beside C3's:
- the minimal bundle: the features all observed neighbours share, written
  `C[...]` or `V[...]` when they are all consonants or all vowels,
  `[...]` otherwise;
- each relaxation of that bundle by one feature.

The features come from the context's labels, the projection's vocabulary
plus N3's stress and tone, so `V[-stress]` and `V[H]` are reachable.
Generality is the number of inventory graphemes the bundle admits, as
for classes.

### Merged laws

Correspondences whose segments differ by the same feature change, such as
p:b, t:d and k:g (voicing), are grouped. The group gives one modifier law,
`[shared features of the x's] > @1[changed features]` with the
environment generalised as above. For example, `C[-voice,+stop] >
@1[+voiced] / V _ V`.

The merged law is proposed beside its parts, never instead of them. Its
rivals are its own parts, and both are scored.

**Negative result to look for:** a merged law whose held-out gain comes
from one member only. It is reported per member.

**Cost.** Bundles add at most (number of shared features + 1) options per
slot. Merging is per group of correspondences, not per pair.

**Known shapes:** the casebook's `grimms-law` and `verner` (with N3
stress), and synthetic voicing.

### I2 done (2026-12-22)

Built as planned, with three departures:

- Bundles drop a feature that changes nothing in the universe extension
  (nasals are all voiced: `C[+nasal]`), and `V[-stress]` is offered only
  where the forms carry stress. The grapheme universe has no stressed
  vowels, so "unstressed" can only be said, not found as a shared feature.
- Merged laws group in three ways, not one: the same feature change, as
  planned; deletions of consonants or of vowels; and substitutions with
  one target. The last two are the shapes of the benchmark's merged laws,
  which are mostly class deletions and neutralisations.
- A group whose members change place and manner (Grimm's p, t, k to f, θ,
  x) has no modifier that maps all three in this feature model. Tiago
  chose a set-law fallback: members sharing a core change (here, stop
  lost and fricative gained) are grouped; the core change's modifier is
  tried, and failing it a set law over the members, `{k|p|t} > {x|f|θ}`.
  A group with one change throughout gets no set law beside its modifier.
  The fallback changes no benchmark count (no family's merged law shifts
  place); its tests are Grimm and Verner's four fricatives.

Results (`docs/v2/bench/induction-I2.md`; development numbers):

- merged knock-outs: 0% to 55% (dev) and 56% (eval) fully recovered at 3;
- the negative result asked for: of 38 merged candidates, 5 have their
  held-out gain from one member only and 15 from none; members are
  reported each;
- bundles alone: no gain on these families and a cost: insertion exact@3
  29 to 10 (dev), since every bundle relaxation fits an insertion's one
  conditioned slot equally;
- Latin > Spanish, the 47 derived pairs: 6 of 19 laws, from 4 (velar
  palatalisation and the sibilant affrication); all 108 pairs: 2, as before.

## 5. I3: multi-segment targets

**Runs.** Adjacent residue positions of one set's alignment form a run.
Runs are grouped before patterns are counted, so a run's support is
counted once, not once per position.

**Kinds** (all fixed-length, so they work in simultaneous laws too):
- `x1 x2 > y1 y2`;
- fusion, `x1 x2 > y`;
- fission, `x > y1 y2`;
- metathesis, `x1 x2 > @2 @1`, when the run is a swap.

**Alignment ties.** `check` resolves ties in a fixed way (a substitution
first, then a gap in the attested form). A run can therefore come out
differently in two sets that show the same change. Runs are normalised by
their segment content before counting, and the benchmark measures how
often support is split by this.

**Rivals.** A run's candidate competes with its one-segment parts from C3.
They are reported side by side.

**Known shapes:** the casebook's metatheses (`rotuman-strata`, the liquid
metathesis of `latin-sporadic`) and synthetic runs.

### I3 done (2026-12-22)

Built as planned, with these departures:

- A run is two or three adjacent residue entries covering one or two
  segments a side (three in all at least). Longer runs are not formed.
- Alignment ties: beyond normalising a run by its segments, a metathesis
  whose moved segment equals its other neighbour aligns as an insertion
  and a deletion (one or two positions apart), not as a swap. Those
  shapes are read back as the metathesis; without this, the benchmark's
  metatheses were recovered in 2 of 15 (dev) and 0 of 12 (eval), with it
  10 of 15 and 6 of 12.
- With merged laws asked for, metatheses of segments of the same kinds
  are grouped over each position's minimal bundle (Rotuman's final
  consonant-vowel swap as `C V > @2 @1 / _ #`).
- A fission that adds a segment beside an unchanged one (`o > w o`) is an
  insertion and is induced as one (I1); only a fission that changes the
  segment (`o > w a`) is a run.

Results (`docs/v2/bench/induction-I3.md`; development numbers):

- multi-segment knock-outs: 2 to 35 of 47 (dev), 5 to 27 of 49 (eval)
  fully recovered at 3; fusion 0 to 18 of 21 (dev);
- the support-split measure: the best run is seen in all of a
  knock-out's residue sets in 33 of 41 (dev) and 25 of 40 (eval);
- false proposals 101 to 120 (dev), 104 to 128 (eval);
- Latin > Spanish, the 47 derived pairs: 7 of 19 laws (from 6, the
  disyllable accent law); diphthongisation and the long-penult accent
  law now restore half their sets.

## 6. I4: placing the law, and re-ordering

### Placement

Each candidate, of any kind, is tried at every position 0..n of the
cascade. Derivations are cached per prefix: the stage before position k
is computed once per set, so a position costs the candidate plus the
suffix.

For each candidate the result gives:
- the best position;
- the positions that tie with it (a set: the data often cannot date a
  law);
- the candidate's relations with its neighbours at that position:
  feeding, bleeding and the counter-relations, classified as `chronology`
  does.

### Re-ordering (interacting laws only)

At the best position (and at each tied one), the laws that interact with
the candidate on the training forms are found by the same classification.
Only those may move. They are permuted exhaustively, together with the
candidate, up to `max_reorder` (8, C2's limit), and the other laws keep
their relative order. The result reports:
- whether a re-ordering scores better on training;
- its held-out score, computed once;
- the orders that tie.

A re-ordering is a proposal about the existing chronology, so it is
reported beside the placement and never replaces the cascade.

**Cost bound.** Without re-ordering: candidates × (n + 1) positions ×
sets, each an incremental suffix derivation. Re-ordering adds at most
8! orders per candidate, and only for candidates with that many
interacting laws. The benchmark reports the distribution of the number
of interacting laws, so the bound can be revisited with evidence.

**Evaluation.** Knock-outs from the middle and the start of the true
cascade. The test is whether the law is proposed and its true position is
in the tie set; for counterfeeding or counterbleeding laws, whether the
re-ordering finds the true order.

### I4 done (2026-12-22)

Built as planned, with these departures:

- Placement enters the ranking. Placing only the top 3 per correspondence
  (scored after the last law) loses exactly the laws I4 is for: a law a
  later law counterfeeds breaks sets when appended, and falls below the
  cut. Every scored environment option is placed, and the top 3 are
  chosen by the best placed score. The score after the last law is still
  reported (`Candidate.train`).
- Re-ordering moves the candidate's interaction closure, not only the
  laws interacting with it (Tiago's choice, 2026-12-22). With misordered
  cascades, the true law with direct interaction alone could repair 3 of
  55 damaged dev knock-outs, the closure 16; the rest are misorders among
  laws unconnected to the missing one, left to `infer_chronology`.
- Relations are reported with the two neighbouring laws only; the
  closure is reported as counts (`direct`, `interacting`).
- A law's environment was read from the forms after the last law, so one
  whose environment a later law changed was proposed with the environment
  as it ends up. Fixed after the merge (`docs/v2/bench/induction-I4env.md`):
  with `place`, each one-segment residue entry is aligned back to every
  earlier stage, and its neighbours there give slot options of their own;
  a candidate is kept if it removes residue at its best position. Placed
  full@3 311 to 313 (dev), 309 to 312 (eval); one dev loss, from the
  filter, not the environments. Merged and multi-segment laws keep the
  derived forms' environments.
- The focus is read the same way (`docs/v2/bench/induction-I4focus.md`):
  where a residue segment was another segment at an earlier stage, the
  change is proposed on that segment as well, and such patterns merge
  only among themselves. Placed full@3 313 to 318 (dev), 312 to 315
  (eval), none lost; false proposals 130 to 158 (dev). Latin > Spanish
  derived pairs 11/19 (the long l/n palatalisation, on the long
  consonants). The output is still read from the derived forms.
- The output is read at earlier stages too (`docs/v2/bench/induction-I4out.md`).
  Taking an earlier output on an equal score proved to be a prior, not
  evidence (exact matches won and lost evenly), so it is taken only when it
  scores better (end_rule), and otherwise reported as an alternative
  reading (alt_rule, with its positions). exact@3 +1 on each split, none
  lost; alternatives in 14/16 knock-outs, the true law in 4/6. Latin: the
  j reading, with Penny's lateral palatal beside it at positions 27-34.
- All positions are scored in one pass per set, reusing the candidate's
  output and the residue where a law left a form unchanged (exact; about
  five times faster than position by position). Not a prefix cache of
  derivations, which the rows already hold as stages.

Results (`docs/v2/bench/induction-I4.md`; development numbers):

- full@3 at the placement: 255 to 311 of 346 (dev), 251 to 309 of 347
  (eval); first-position laws 30 to 48 and 32 to 47; none lost;
- the true position in the tie set in 300 of 311 and 291 of 309; most tie
  sets span every slot (the data cannot date a law that interacts with
  nothing);
- misordered cascades, where the swap matters: placement 0, re-ordering
  7 of 55 (dev) and 12 of 47 (eval);
- Latin > Spanish, derived pairs: 10 of 19 laws (from 7), the true position
  tying in 7; all pairs unchanged at 2 of 19.

### Morphology in the Latin check (2026-12-23)

`latin_spanish.py --collatinus` replaces IE-CoR's citation forms with the
form Spanish continues: Penny's etymon where he cites one, the -ir verb
class, and third-declension oblique stems from Collatinus (GPL, local
input). 57 of 108 pairs derive (from 47); 26 laws are testable (from 19).
On all pairs, the 19 earlier laws go from 2 to 4 full@3 and from 21% to
56% mean back@3. On the derived pairs the changed split leaves ll-nn and
the disyllable accent with one training set each, so they are not formed
(`docs/v2/bench/induction-I0c-morph.md`).

## 7. Python, records and docs

Done (2026-12-23): `Candidate.rivals` (C:
`ap_induction_candidate_rival_count`, `ap_induction_candidate_rival`) links
candidates of another kind that derive in full one of the same training
sets, at their placements when placed. Induction records with any
non-default option are schema 1.1.0, with the options, and per candidate the
kind, members, rivals and placement (`docs/INTERCHANGE.md`); records with
the defaults are unchanged. Benchmark rows are identical, and no slower.

- `induce_laws(..., kinds=..., environments=..., placement=...,
  reorder=..., max_reorder=8)`. The defaults are C3's. With them the
  output is byte-identical to today's, checked against the oracle.
- `Candidate` gains:
  - `kind`;
  - `position` and `tied_positions` (I4);
  - `relations` (I4);
  - `rivals`: the indices of other-kind candidates for the same residue;
  - `reorder` (I4).

  Older fields are unchanged.
- The interchange induction record gets a minor version with the new
  fields. A record written with the defaults stays identical.
- Each milestone updates:
  - guide (a new section on induction);
  - ROADMAP;
  - CHANGELOG;
  - the benchmark report, development numbers with negative results.

## 8. Milestones and checks

| | content | done when |
|---|---|---|
| I0a | C3 in C, Python wrapper, oracle | byte-identical on tests, a random stream and records; ASan/UBSan; `fuzz_induce` clean |
| I0b | benchmark harness, licence guard | families and knock-outs generated locally; metrics for C3 itself recorded as the baseline |
| I0c | Latin > Spanish cascade and baseline | its regular rate on IE-CoR measured; the laws it has that the data can test listed |
| I1 | insertions | recovery for insertion knock-outs reported against the I0b baseline (which recovers none) |
| I2 | bundles, merged laws | recovery and ties reported; merged-law gains broken down per member |
| I3 | multi-segment targets | recovery for run knock-outs; how often support is split by alignment ties |
| I4 | placement, re-ordering | position-in-tie-set rate; re-ordering found the true order for counter- relations; cost distribution |

Each milestone is committed on the development branch and merged only on
Tiago's word.

## 9. Risks

- **Ties grow with bundles and positions.** They are reported as they
  are, not resolved by convention. If the reports become unreadable, the
  summary groups ties, and the record keeps all of them.
- **Cost of I4 with re-ordering.** Measured in I0b and I4. The
  interacting-laws bound is the first thing to revisit with evidence.
- **Synthetic success that does not transfer.** The Latin > Spanish check
  exists for this. A gap between the two is a finding.
- **Licence leakage.** The guard and the ignored output directory. The
  committed reports are aggregate.
- **Index Diachronica rules that alteruphono cannot parse.** blindrec's
  mixture already filters to parseable rules. Knock-outs of laws the
  candidate grammar cannot express are counted as "inexpressible" and
  shown apart, so they do not lower recovery silently.
