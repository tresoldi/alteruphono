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
| **C3** | **Law induction from residue.** `alteruphono.induction.induce_laws`. The cognate sets are split, seeded, into training and held-out sets. Candidates `x > y / L _ R` come from training residue only, with each environment slot generalised over: no condition, `#`, observed neighbours, their choice, and the sound classes of `resources/classes.tsv`, whose members come from merkmal features. Each candidate is appended to the cascade as its latest change, ranked on training (net residue removed, then fewer created, then generality), and scored once on the held-out sets: sets gained and broken, residue removed and created. The held-out numbers never feed back into the ranking. `tied` counts the environments the training data cannot tell apart, so an underdetermined conditioning is reported, not hidden. The change model's direction (log P of x > y and of the reverse) is reported separately and never folded in. Not yet: insertions (listed as `uninduced`), multi-segment targets, inserting a law at an earlier point of the chronology (combine with C2), and feature-bundle environments beyond the class pack (the notation now has feature bundles, N1, but induction does not yet generalise over them). 300 sets × 144 candidates take about 0.9 s. | **done (2026-12-21)** |
| **C4** | **Rival hypotheses side by side.** `alteruphono.hypotheses.compare_hypotheses`: two or more hypotheses (proto-forms plus cascades, with a source) are audited on one reflex table, which the table alone fixes, so every hypothesis answers for the same data. Reflexes are grouped by the exact subset of hypotheses that explain them, and whole sets likewise. A reflex a hypothesis does not reach (no proto-form, no cascade) is kept apart from one it derives irregularly. For each law it lists the reflexes that need it, by one-at-a-time ablation; laws that can stand in for each other each show as unneeded, which the docs note. It reports law counts and declares no winner: weighing a set explained against a law saved is the argument. Next: per-hypothesis C3 induction on each one's residue, and histling's dossier rivals (C5). | **done (2026-12-21)** |
| **C5** | **Interop.** (a) **Interchange records, done.** `alteruphono.interchange` and [INTERCHANGE.md](INTERCHANGE.md): versioned, content-addressed records for cascades, audits, chronologies, induced laws and comparisons, built to keep the constitution (q tableaux with hypothesised grouping, extensional classes, chronology rivals stated, always `not_for_claim`). The section for the framework's `interchange.md` is drafted in INTERCHANGE.md §4 and offered, not applied. (b) **histling Layer A pilot, done** (histling `tools/layer_a.py`, branch `claude/optimistic-ptolemy-otlkig`): `clm.rs-agua-cuatro` is run through Penny's per-place laws. Results: Table 2.6's numbering read as a sequence fails (*cuadro); voicing before simplification beats the reverse order; 9/9 derivable with declared ancillary laws; single-t *quatuor gives *cuadro. (c) **blindrec audit, blocked**: it needs v8's stage-5 reconstructions and stage-6 `soundlaws.tsv` (data/derived), which are not in this container. | **(a), (b) done (2026-12-21); (c) blocked on data** |
| **N1** | **Notation gaps found by histling's casebook.** Each was a form 1.x refused or accepted and never matched, so a law using it silently did nothing (casebook `REVIEW.md`). Added, as notation only: insertion (`:null: > u / f _ r`); feature bundles as patterns (`[-voice]`, `C[+long]`; unknown features refused); back-references in the match (`V C @2 > @1 @2`); `_.onset`/`_.nucleus`/`_.coda` as the focus; simultaneous laws (`e > i ; o > u`) and sets of sequences (`{n k\|š k} > {h k\|s k}`), in C as `ap_forward_group` and `ap_law_split`, with antecedents that invert them; boundaries inside a form kept by cascades (sandhi); a feature fallback for graphemes merkmal does not know (`ɚ`, `á`, `h₃`, diphthongs `aɪ`). The prestop place copy was already notation (`N > @1[-nasal,+stop] @1`), now documented. Guide §2.5; tests `tests/test_notation_v2.py`. **Parity:** see PARITY.md, "N1". Not done: a tone or stress tier, morphological conditioning. | **done (2026-12-21)** |

## Rules this work keeps

- A law always carries its provenance, or is marked as the user's own. Results name laws by `id`.
- Backward results are verified forward, always. An over-generating proposal is never returned as an antecedent.
- Truncated searches say so (`complete = False`). A form may be missing from them, but none is wrongly included.
- Negative results are reported, as in M3–M4b.
