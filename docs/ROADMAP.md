# Roadmap: alteruphono as the engine of the computational comparative method

Written 2026-12-21. Tiago's direction: alteruphono should become the standard tool for this kind of work, and the building block his projects use to offer actual reconstructions.

## What "actual reconstruction" requires of a library

A reconstruction states three things:
- a proto-form for each cognate set;
- for each daughter, the ordered sound laws that lead from proto-language to daughter;
- the claim that those laws derive the attested reflexes *regularly*.

The comparative method's test is that last claim. A library that wants to be its engine has to make the whole statement **executable**, so the claim can be run rather than asserted:
- run the proto-form forward through the laws;
- compare the output with what is attested;
- count what is regular and what is not, and say where the rest goes: a missing law, a wrong chronology, a loan, analogy, or a wrong cognate judgment.

## Where it sits among the other projects

This follows the framework's constitution, and nothing here changes it:
- **merkmal** gives features and distances.
- **regulae** describes correspondences synchronically, without direction.
- **historia** does historical inference with "alteruphono internal" (framework `00_overview.md`).
- **blindrec** is the testbed, with its own sealed evaluation.
- **histling's Layer A** ("executable derivations") is a consumer of exactly this layer.

alteruphono supplies the diachronic primitives: rules, cascades, derivations, verified backward search, regularity audits and the change-model prior. It does not author confidence. Majority-leaf direction stays a proposal, as the constitution requires. A `Reconstruction` here is a set of forms *consistent with* stated laws, not a verdict between rival hypotheses.

## Milestones

| | milestone | state |
|---|---|---|
| **C1** | **Derivations.** `Law` (rule + provenance), `Cascade` (ordered = chronology), `derive` with step trace, `antecedents` (backward through a cascade, each candidate verified forward), `check` (residue aligned with merkmal distance), `audit` (regularity over a cognate table: rates, law work, idle laws, residue patterns), `reconstruct` (proto-forms = intersection of each daughter's verified antecedents; on conflict, the daughters each candidate fails). JSON round-trip with provenance. C: `ap_segment_distance`. | **done (Python, 2026-12-21)** |
| C1b | Move cascades, derivations and verified backward into the C ABI (`ap_cascade_*`, `ap_derivation_*`, `ap_check_*`, in `src/derivation.c`), so that historia and other non-Python consumers get them. The Python layer is now a thin wrapper. `audit` and `reconstruct`, which only aggregate, stay in Python. **Parity:** identical to the pure-Python reference (`tests/derivation_reference.py`) on 400 random catalogue cascades: 1,200 derivations, 400 antecedent searches (36 truncated) and 400 checks. **C checks:** a C unit test and a fifth fuzz target (`fuzz_derivation`, 2 min clean under ASan and UBSan). **Speed:** derive about 8.5× faster than the reference. Antecedents are only about 1.5× faster, because each law re-reads the form as text, as the semantics require; this is the place to optimise. | **done (2026-12-21)** |
| R | **Release 2.0.** Tag; abi3 wheels from CI; an installed CMake package config and pkg-config file; the ABI frozen at 1 for 2.x. Pushing tags was refused by this environment's proxy, and PyPI needs Tiago's credentials. | needs Tiago |
| **C2** | **Chronology.** `alteruphono.chronology.infer_chronology`: every order of a cascade's laws is scored by regular reflexes over a cognate table (exhaustive up to 8 laws, about 1.4 s for 40,320 orders on 64 sets; seeded local search beyond, flagged `exhaustive=False`). A precedence A before B is *established* only when the best order with A first explains more sets than any order with B first; the margin is the difference, and the deciding sets are listed with their interaction (feeding, bleeding, counterfeeding, counterbleeding, classified on the form entering the earlier law). Pairs without deciding evidence stay *undetermined*. Precedences that contradict the given order are reported. The interaction classes are computed directly from the derivations, not imported from `engine/ordering.py`. Python only for now; it aggregates C derivations. | **done (2026-12-21)** |
| **C3** | **Law induction from residue.** `alteruphono.induction.induce_laws`. The cognate sets are split, seeded, into training and held-out sets. Candidates `x > y / L _ R` come from training residue only, with each environment slot generalised over: no condition, `#`, observed neighbours, their choice, and the sound classes of `resources/classes.tsv`, whose members come from merkmal features. Each candidate is appended to the cascade as its latest change, ranked on training (net residue removed, then fewer created, then generality), and scored once on the held-out sets: sets gained and broken, residue removed and created. The held-out numbers never feed back into the ranking. `tied` counts the environments the training data cannot tell apart, so an underdetermined conditioning is reported, not hidden. The change model's direction (log P of x > y and of the reverse) is reported separately and never folded in. Since I0a (2026-12-22) the search runs in C (`ap_induce`), with results identical to the Python it replaced. Not yet: insertions (listed as `uninduced`), multi-segment targets, placing a law earlier in the chronology, and feature-bundle environments; see [Next: induction extensions](#next-induction-extensions-c3-follow-ups). 300 sets × 113 candidates take about 0.6 s. | **done (2026-12-21)** |
| **C4** | **Rival hypotheses side by side.** `alteruphono.hypotheses.compare_hypotheses`: two or more hypotheses (proto-forms plus cascades, with a source) are audited on one reflex table, which the table alone fixes, so every hypothesis answers for the same data. Reflexes are grouped by the exact subset of hypotheses that explain them, and whole sets likewise. A reflex a hypothesis does not reach (no proto-form, no cascade) is kept apart from one it derives irregularly. For each law it lists the reflexes that need it, by one-at-a-time ablation; laws that can stand in for each other each show as unneeded, which the docs note. It reports law counts and declares no winner: weighing a set explained against a law saved is the argument. Next: per-hypothesis C3 induction on each one's residue, and histling's dossier rivals (C5). | **done (2026-12-21)** |
| **C5** | **Interop.** (a) **Interchange records, done.** `alteruphono.interchange` and [INTERCHANGE.md](INTERCHANGE.md): versioned, content-addressed records for cascades, audits, chronologies, induced laws and comparisons, built to keep the constitution (q tableaux with hypothesised grouping, extensional classes, chronology rivals stated, always `not_for_claim`). The section for the framework's `interchange.md` is drafted in INTERCHANGE.md §4 and offered, not applied. (b) **histling Layer A pilot, done** (histling `tools/layer_a.py`, branch `claude/optimistic-ptolemy-otlkig`): `clm.rs-agua-cuatro` is run through Penny's per-place laws. Results: Table 2.6's numbering read as a sequence fails (*cuadro); voicing before simplification beats the reverse order; 9/9 derivable with declared ancillary laws; single-t *quatuor gives *cuadro. (c) **blindrec audit, blocked**: it needs v8's stage-5 reconstructions and stage-6 `soundlaws.tsv` (data/derived), which are not in this container. | **(a), (b) done (2026-12-21); (c) blocked on data** |
| **N1** | **Notation gaps found by histling's casebook.** Each was a form 1.x refused or accepted and never matched, so a law using it silently did nothing (casebook `REVIEW.md`). Added, as notation only: insertion (`:null: > u / f _ r`); feature bundles as patterns (`[-voice]`, `C[+long]`; unknown features refused); back-references in the match (`V C @2 > @1 @2`); `_.onset`/`_.nucleus`/`_.coda` as the focus; simultaneous laws (`e > i ; o > u`) and sets of sequences (`{n k\|š k} > {h k\|s k}`), in C as `ap_forward_group` and `ap_law_split`, with antecedents that invert them; boundaries inside a form kept by cascades (sandhi); a feature fallback for graphemes merkmal does not know (`ɚ`, `á`, `h₃`, diphthongs `aɪ`). The prestop place copy was already notation (`N > @1[-nasal,+stop] @1`), now documented. Guide §2.5; tests `tests/test_notation_v2.py`. **Parity:** see PARITY.md, "N1". Not done: a tone or stress tier, morphological conditioning. | **done (2026-12-21)** |
| **N2** | **Two gaps found by moving the casebook to N1.** A pause is not a word boundary: `##` matches only the form's edges, while `#` still matches any boundary (non-rhotic r-loss `r > :null: / _ ##` keeps linking r in `k ɑː r # ɪ z`). Backward keeps a form's interior boundaries (before, any form with `#` inside had no antecedents). The longest syllable onset is the language's (`Cascade(max_onset=1)`, `ap_cascade_set_max_onset`, `ap_rule_set_max_onset`): Quechua up.ja and Hausa bak.na, where the default sonority maximisation gave u.pja and ba.kna. Defaults unchanged. Guide §2.5; tests `tests/test_notation_v2.py`. **Parity:** PARITY.md, "N2". Not done: other per-language syllable constraints (codas, sonority plateaus). | **done (2026-12-21)** |
| **N3** | **Stress, tone and morphology.** Stress (`ˈa`, `V[+stress]`) and tone (`á`, `a˥˩`, `a³¹`; `V[H]`, `V[tone_51]`, `V[-tone]`) are features of the vowel, read from its marks (`src/prosody.c`): merkmal leaves stress out on purpose, and the 1.x projection kept only five contours. A modifier keeps them across a quality change and writes a tone it sets in the form's own style. Laws can be conditioned on morphological tags (`Law(only=..., unless=...)`, `derive(..., tags=...)`; `ap_cascade_set_law_tags`, `ap_cascade_*_tagged`). `+` is a morpheme boundary, which a law sees only if its rule writes it; the cascade puts it back by alignment. Guide §2.5; tests `tests/test_notation_n3.py`. **Parity:** PARITY.md, "N3": blindrec's stream unchanged; on the random stream every new difference involves the prosodic labels. Not done: a stress mark before the onset (`ˈka`) is not read; tone categories that are not pitch stay letters or pseudo-segments (Baxter's Middle Chinese H and X; the Vietnamese tones, whose phonation N3 does not represent); codas and sonority plateaus. | **done (2026-12-22)** |
| **N4** | **Zero-or-more quantifier.** `C*` matches zero or more segments, greedily, forward and backward (before, it parsed as a grapheme and silently matched nothing). Needed for the Latin accent in I0c. Guide §5.4; tests `tests/test_notation_n4.py`. No rule in the catalogue or blindrec's stream uses it, so no parity result changes. | **done (2026-12-22)** |

## Next: induction extensions (C3 follow-ups)

C3 proposes one-segment substitutions `x > y / L _ R`, appended as the latest
change, with environments from observed neighbours and the class pack. Four
extensions, in the order proposed: insertions first, as the smallest step
(the engine has had insertion since N1); feature bundles next, because they
reuse C3's environment slots; multi-segment targets after, because they
change how residue is counted; and the chronology last, because it
multiplies the cost of everything before it. Each keeps C3's discipline: candidates
from training residue only, ranked on training only, scored once on held-out
sets, ties reported (`tied`), the change model's direction reported apart and
never folded in.

| | extension | what changes | evaluation |
|---|---|---|---|
| **I0a** | **C3 in C.** `src/induction.c`, `ap_induce` and its accessors; `induce_laws` is a thin wrapper. The Python it replaced is kept as the oracle, `tests/induction_reference.py`. Identical results on the unit tests, on a 120-case random stream in the suite, and on a 2000-case stream run once. C unit test, ASan/UBSan, and a new fuzzer, `fuzz_induce`. The residue alignment now caches merkmal's segment distances per pair, which made `check`, audits and induction several times faster without changing any result. | Two C3 behaviours are kept as they were, for identical results: a candidate is scored in a cascade of its own, without the given cascade's `max_onset` or tags; and a set whose derived form is empty makes the induction raise. Both are to be revisited in I1, as opt-in options. | `tests/test_induction_parity.py`, `tests/c/test_induction.c` | 
| **I1** | **Insertions** (done 2026-12-22, opt-in). With `kinds` including `"insertion"` (`AP_INDUCE_INSERTION`), residue where nothing was derived becomes candidates `:null: > y / L _ R`, with the same environment slots, `#` and the boundary `+` included, and at least one slot conditioned. The default kinds reproduce C3. On mixed synthetic families, insertion knock-outs go from 0–3% to 74–83% fully recovered at 3 (corrected from 65–67%, a stale-build run; INDUCTION-PLAN.md §3), at no cost to the other kinds; false proposals rise (98 against 55 on dev). One-segment slots cannot state intrusive r (`_ # V`). Report: [v2/bench/induction-I1.md](v2/bench/induction-I1.md). | An insertion with a weak environment applies everywhere; the `broken` count already penalises that, and the ranking keeps net residue first. | Synthetic families with known epenthesis (prothesis before `#sC`, anaptyxis in clusters); the casebook's insertions as known shapes (`arabana-prestopping`, the epenthetic r of `intrusive-r`). |
| **I2** | **Feature-bundle environments and focus** (done 2026-12-22, opt-in: `environments` with `"bundles"`, the `"merged"` kind). Merged knock-outs go from 0% to 55–56% fully recovered at 3; bundles alone cost a little on the synthetic families, whose laws the classes already state. Where no modifier fits (Grimm), a group falls back to a set law. Report: [v2/bench/induction-I2.md](v2/bench/induction-I2.md). Slots generalise over the smallest feature bundles that cover the observed neighbours (`C[-voice]`, `V[+stress]`, `V[H]`), not only over the class pack. Correspondences that differ by the same features (p > b, t > d, k > g) are merged into one modifier law, `C[-voice] > @1[+voiced] / V _ V`. | Generality is still measured as inventory coverage; a merged law is proposed beside its parts, not instead, and each is scored. | The casebook's `grimms-law` and `verner` (with N3 stress) as known shapes, and synthetic voicing: the merged law must recover the stated one on held-out sets. Negative result to look for: merges that the data support only through one member. |
| **I3** | **Multi-segment targets.** Adjacent residue positions of one set form a run: `x1 x2 > y1 y2`, fusion `x1 x2 > y`, fission `x > y1 y2`, and metathesis `x1 x2 > @2 @1`. | The residue alignment (`check`) already gives positions; runs are grouped before patterns are counted, so a run's support is counted once. | The casebook's metatheses (`rotuman-strata`, the liquid metathesis of `latin-sporadic`) as known shapes; synthetic runs. |
| **I4** | **Placing a law in the chronology (C2 + C3).** Each candidate is tried at every position of the cascade, not only last. Derivations are cached per prefix, so a position costs one law plus the suffix. The result gives the best position, the positions it cannot tell apart, and the candidate's relations with its neighbours (feeding, bleeding and the counter- relations, classified as `chronology` does). | Cost grows with positions × candidates × sets; the prefix cache and C's `ap_cascade_*` keep it within C3's order on 300 sets. A position is reported as a set when the data tie. | Knock-out tests: remove one law from a known cascade (casebook examples with several laws, synthetic cascades), induce, and check that the law and its position (or a tying set that contains it) come back on held-out sets. |

The detailed plan, with the decisions taken on 2026-12-22, is
[v2/INDUCTION-PLAN.md](v2/INDUCTION-PLAN.md). It adds I0 first: C3 ported to
C (`ap_induce_*`, byte-identical to today's Python, which becomes the
oracle), and a benchmark harness. The harness knocks laws out of synthetic
families from blindrec's mixture, plus a Latin > Spanish check on IE-CoR.
Index Diachronica stays local, and only aggregate numbers are committed.
There is no pre-registration: these are development numbers, with
development and evaluation seeds kept apart and negative results recorded.
Candidates of different kinds are reported side by side, never ranked
against each other. I4 also re-orders the laws that interact with the
candidate.

After these: tag-conditioned candidates (`only`), proposed when the residue
of a correspondence falls in one morphological tag; and per-hypothesis
induction for C4.

## Rules this work keeps

- A law always carries its provenance, or is marked as the user's own. Results name laws by `id`.
- Backward results are verified forward, always. An over-generating proposal is never returned as an antecedent.
- Truncated searches say so (`complete = False`). A form may be missing from them, but none is wrongly included.
- Negative results are reported, as in M3–M4b.
