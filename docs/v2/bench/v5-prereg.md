# Method version 5: pre-registration (correspondence-set pooling, alignment, and tone fixes)

Committed alone, before any code of method version 5 is written and before any
fresh evaluation seed is generated or scored.

## 1. Diagnosis of version 4 (what was seen before this plan)

Four structural defects were found by inspecting `alteruphono/comparative/correspondence.py`
and running a read-only diagnostic on the already-scored PO1 sparse pooling
benchmark (`make_sparse_family`, seeds 2001–2010, scored in `v3-results.md`):

1. **Hapax group heads hijack sparse correspondences (`group_correspondences`).**
   `order` and `fits.sort()` rank candidate heads by `(-present, -support, -shared_env)`.
   A `support == 1` hapax (sporadic loss, irregular reflex, misalignment) with
   one more language attested outranks a regular correspondence with
   `support >= min_support`. On `make_sparse_family` (seeds 2001–2010, true
   tree, v4), pooling was worse than column-by-column by +0.0158 NED, and
   **426 of 435 worse sets (97.9%) were caused by `support == 1` hapax heads**.
2. **Conflicting ambiguous attachments overwrite proto-segments.**
   When a sparse correspondence fits multiple recurrent heads whose own
   proto-segments disagree (`ambig=True`), version 4 still forces every column
   attesting that correspondence onto whichever head won the tie-break. Blocking
   hapax heads and refraining from forcing conflicting ambiguous attachments on
   seeds 2001–2010 turned PO1 from +0.0158 worse to −0.0015 better than columns.
3. **Bugs in `_fits()` and complementary merge slack:**
   - `"split"` merges correspondences differing on a pair in `splits[langs[k]]`
     without checking that their environments are disjoint (merging contrasting
     correspondences in the same environment);
   - when a correspondence differs from a head by both a gap and a split,
     `relation` becomes `"split"`, bypassing the gap proto-agreement guard;
   - sparse correspondences (`present < head.present`) attached by `"gap"` or
     `"split"` become voters in `g.voters()`;
   - complementary merge slack scales by `support(small)` (including non-voting
     `"missing"` members) instead of `voter_support(small)`.
4. **Tones treated as consonants and linear gap alignment:**
   - Tone tokens (Chao tone letters `˥˦˧˨˩`, superscript digits `¹²³⁴⁵`,
     multi-digit pitch numbers `55`, `21`) have `grapheme_to_features == None`,
     so `is_vowel` is `False` (treated as consonants), `_pair_score("²¹", "55")`
     is `-1.0` (identical to the gap penalty and to `_pair_score("²¹", "t")`),
     and `column_environments()` lets tone columns trigger `VK` cluster
     epenthesis.
   - `_profile_align()` uses linear `gap = -1.0` with no affine gap-open/extend
     penalty, encouraging affixes and reduplicants to scatter across root columns
     rather than opening one contiguous gap.

No `probatio` gold and no new Lexibank dataset was read for this diagnosis.

## 2. Method version 5 (fixed before any code)

Versions 1–4 remain **byte-identical** to `2d135cd` (all existing version flags
and defaults stay unchanged; **version 4 remains the default** until version 5
is scored on fresh synthetic seeds here and externally on `probatio`).

Two new orthogonal fields on `ChangeCosts` (defaulting to the v4 values for
`version=1..4` and `ChangeCosts()`):

- `pooling: str`: `"legacy"` (versions 1–4) or `"recurrent"` (version 5):
  1. Only correspondences with `support >= min_support` may act as heads
     absorbing other correspondences. Non-recurrent correspondences stay
     singleton groups unless they fit a recurrent head.
  2. Fitting heads are ranked by `(-hc.support, -hc.present, -shared_env, gi)`.
  3. If fitting recurrent heads disagree on `own_proto(g.head)`, the
     correspondence is recorded as ambiguous on the first fitting head for
     diagnostics and forms its own singleton group (not forced onto an arbitrary
     head).
  4. In `_fits()` under `"recurrent"`:
     - a `"split"` match requires disjoint environments (`not (set(corr[s].environments) & set(corr[h].environments))`);
     - the gap proto-agreement guard (`own_proto(s) == own_proto(h)`) is checked
       whenever `gaps > 0`, even when `"split"` is also present;
     - members with `present < head.present` attached by `"gap"` or `"split"`
       are marked non-voting (`gap-sparse`, `split-sparse`) so sparse sets never
       outvote full heads.
  5. Complementary merge slack scales by `voter_support(small)` (sum of support
     of `small.voters()`).
- `align: str`: `"linear"` (versions 1–4) or `"affine"` (version 5):
  1. **Tone awareness:** `is_tone(segment)` recognises Chao tone letters
     (`˥˦˧˨˩`), superscript digits (`¹²³⁴⁵`), and pure pitch digits (`1`–`5`,
     length 1–3) when `grapheme_to_features(segment)` is `None`.
     - `_pair_score`: identical tone `+1.0`, two distinct tones `+0.5`, tone vs
       non-tone `-2.0`.
     - `ChangeCosts.cost`: tone vs non-tone `cv` (2.0), two distinct tones
       `floor` (0.5), tone deletion `deletion` (0.8), tone insertion `insertion`
       (2.0).
     - `column_environments()`: tone columns receive label `"T"` and are skipped
       when finding left/right segment neighbours or `VK` consonant clusters.
  2. **Affine-gap profile alignment (Gotoh 3-matrix DP):** `gap_open = -1.5`,
     `gap_extend = -0.5` (fixed from first principles, not tuned; single-column
     gap costs `-1.5`, a 2-column contiguous gap `-2.0` vs `-3.0` for two split
     gaps, preferring one contiguous affix/reduplicant gap over interleaved
     single-column gaps).

`version=5` sets:
- `presence="counted"`
- `members="gap-free"`
- `pooling="recurrent"`
- `align="affine"`

Pre-registered comparators scored beside `version=5` (not new versions):
- `v5-pool`: `presence="counted", members="gap-free", pooling="recurrent", align="linear"` (isolates pooling fixes from alignment).
- `v5-blocks`: `presence="counted-blocks", members="gap-free", pooling="recurrent", align="affine"` (version 5 with version 3's tied-block rule).
- `v5-langs`: `presence="counted-languages", members="gap-free", pooling="recurrent", align="affine"` (version 5 with A1's language-count tie rule).

## 3. Fresh evaluation sets (never generated or read before scoring)

All synthetic evaluation runs use fresh seeds **5001–5010** (never used in v2,
v3, or v4):
1. **Sparse pooling** (`make_sparse_family`, seeds 5001–5010; true tree and UPGMA).
2. **Wide sparse** (`make_wide_sparse_family`, seeds 5001–5010; true tree and UPGMA).
3. **Deep loss & deep gain** (`make_family`, seeds 5001–5010; true tree, UPGMA, star).
4. **Unit tests & tone/affix bench cases:** hand-crafted deterministic cases in
   `tests/test_v5.py` verifying (a) byte-identity of versions 1–4, (b) hapax
   isolation, (c) ambiguous conflict preservation, (d) split contrast safety,
   (e) tone separation from consonants/clusters, and (f) contiguous affix gaps.

## 4. Expectations (stated so they can fail)

Paired per-set bootstrap (10,000 resamples, `random.Random(20261226)`), 95%
percentile intervals; D = NED difference (negative is better):

- **V5-0 (Reproduction):** versions 1–4 produce byte-identical outputs to `2d135cd`
  across all existing tests and fixtures.
- **V5-1 (Sparse pooling fixed):** on fresh sparse seeds 5001–5010 (true tree),
  `D(v5-pool − v4) < 0` (interval wholly below zero), and `v5-pool` is not worse
  than column-by-column (`D(v5-pool − columns)` upper bound <= 0.002).
- **V5-2 (Wide sparse gain):** on fresh wide-sparse seeds 5001–5010,
  `D(v5 − v4) < 0` on both true and UPGMA trees (intervals below zero).
- **V5-3 (Deep gain regime):** on fresh deep-gain seeds 5001–5010 (true and
  UPGMA trees), `D(v5 − v4) < 0` (affine gaps stop affixes/reduplicants from
  scattering across roots).
- **V5-4 (No harm on deep loss regime):** on fresh deep-loss seeds 5001–5010,
  `D(v5 − v4)` upper bound <= +0.005 on true, UPGMA, and star trees.

## 5. Default policy

**Version 4 remains the default in `alteruphono`** after this round regardless
of synthetic results. Promotion of version 5 (or `v5-blocks`/`v5-langs`) to
default requires external evaluation on `probatio` (respecting `seen-data.md`).
