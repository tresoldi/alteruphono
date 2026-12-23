# Interchange records (schema 1.0.0; induction 1.1.0)

alteruphono's laws, cascades, audits, chronologies, induced laws and hypothesis
comparisons, as versioned and content-addressed JSON. The implementation is
`alteruphono.interchange`. Each `record_*` function runs the computation itself,
so the `compute_record` always describes what was computed. `validate(record)`
checks a record against this contract.

Section 4 is a draft addition to the framework's `interchange.md`. It is offered
there, not applied: the framework file is normative and is edited by its owner.

## 1. Envelope

| field | content |
|---|---|
| `schema` | `"alteruphono-interchange"` |
| `schema_version` | semver; consumers accept a matching major version |
| `kind` | `cascade`, `audit`, `chronology`, `induction` or `comparison` |
| `role` | fixed by kind: `hypothesis` (cascade); `diagnostic` (audit, chronology, comparison); `q` (induction) |
| `payload` | kind-specific (§2) |
| `inputs` | digests of the hypotheses and of the tableau the result was computed on |
| `compute_record` | code pins (alteruphono version and commit, merkmal version), feature system, class-pack digest, seeds, `data_profile`, `compliance_level` (`L0_dev`), `approx_tier` (null: exact computation over stated hypotheses, no likelihood) |
| `watermarks` | always `not_for_claim`; also `unpinned_code` when the alteruphono commit cannot be pinned (an installed wheel, or a checkout with local changes), and `merkmal_version_unknown` when merkmal's version cannot be read (no merkmal Python package installed; the C engine links merkmal statically) |
| `bundle_id` | `sha256:` + SHA-256 of the canonical JSON of the record without `bundle_id` (sorted keys, separators `,` `:`, UTF-8, no ASCII escaping) |

There is no `claim_record`. alteruphono supplies the deterministic consequences
of stated hypotheses. Grading them into claims belongs to historia's claim law,
which needs a likelihood, a background model and rival sets that alteruphono
does not have.

## 2. Payloads

- **cascade**: `name`, `source`, and `laws` (`rule`, `id`, `source`, `locus`,
  `note`) in order, with `classes`: every sound class the rules name, with its
  extension (member graphemes) under the pinned class pack. `cascade_from_record`
  reads it back.
- **audit**: the `hypothesis` (proto-forms and cascades), the `tableau`, per
  reflex `results` (`set_ref`, `lect`, `regular`, `derived`, `attested`, the
  `steps` that changed the form, and the aligned `residue`), and per-lect
  `regular` counts, `law_work`, `idle_laws` and `not_checked`.
- **chronology**: scores, `best_order`, `optimal_orders`, `orders_evaluated`,
  `exhaustive`, and `precedences` with status `beats_reverse` or `undetermined`,
  margin, the deciding sets, interaction kinds and `in_given_order`. It states
  `rivals_tested: ["reverse_order"]` and `rivals_not_tested:
  ["simultaneous_application", "fused_change", "analogy"]`.
- **induction**: the split (`train`, `held_out`), and `candidates`, each with its
  law, correspondence, environment slots and the extension of any class they
  name, `generality`, `tied`, `support`, `train_score`, `held_out_score`, and
  `direction_prior`. The direction prior is the change model's log P of x > y
  and of the reverse; it is not part of the ranking. Insertions not proposed are
  listed in `uninduced`.

  With any option beyond the defaults (`kinds`, `environments`, `place`,
  `reorder`, `max_reorder`), the record is `schema_version` 1.1.0. This is
  additive: a 1.0 consumer reads it and may ignore the new keys. The payload
  states the `options`, and each candidate also carries:
  - `kind`: substitution, deletion, insertion, merged or multi-segment;
  - `members`: a merged law's correspondences, each with the training and
    held-out sets it gains (empty for other kinds);
  - `rivals`: indices into `candidates` of the candidates of another kind
    that derive in full one of the same training sets. The link is
    symmetric, and it ranks nothing;
  - `placement` (null without `place`): `position`, `tied_positions`, the
    `train` and `held_out` counts there, the relations with the laws before
    (`earlier`) and after (`later`), `end_rule` (the end reading, where an
    output read at an earlier stage scored better and was taken),
    `alt_rule` and `alt_tied_positions` (an earlier output that scores as
    well, not taken), and `reordering` (null unless asked for: whether it
    was evaluated, the interaction closure's size and the direct part, the
    orders evaluated and tying, whether the best improves, its counts, and
    the best `order` as law labels with `*` for the candidate).

  A record written with the default options is 1.0.0 and has exactly the
  fields above. `validate` rejects a rival that is not another candidate,
  or is of the same kind.
- **comparison**: the `hypotheses`, the `tableau`, `groups` (reflexes by the
  exact set of hypotheses that explain them), `per_hypothesis` (reflexes and
  sets explained, `not_reached`, law count, `needs` per law), and `ablation:
  "one_law_at_a_time"`.

## 3. Constitutional constraints these records keep

1. **The reflex table is `q`.** Every table is a `proposal_tableau` with `role:
   "q"` and `grouping: "hypothesis"`. Its rows are `(set_ref, lect, form)`.
   Grouping forms into sets is part of the hypothesis under test, not cognacy as
   data (CONSTITUTION 4.2). The field name `cognate_set_id` is rejected.
2. **Induced laws are proposal mass** (4.1): `role: "q"`, always.
3. **Classes are extensional.** A class used in a law is recorded with its
   members and the class pack's digest (6.4). A consumer can therefore check
   whether swapping the pack redraws the law (`class_dominated`).
4. **Chronology is a diagnostic.** An assertoric counterfeeding or bleeding
   claim must beat the reverse order, simultaneous application, a fused change
   and analogy (6.4). alteruphono tests only the reverse order and says so.
   Its precedence status is `beats_reverse`, not "established".
5. **No direction is authored.** Cascades are directed because a scholar
   stated them (with `source`/`locus`). The change model's direction prior is
   reported apart from every score.
6. **Pins.** Unpinned code is watermarked (interchange §1.7).

## 4. Draft for the framework's `interchange.md`

> **§2 row.** alteruphono to historia / dossiers: derivation records (cascade,
> audit, chronology, induction, comparison), schema `alteruphono-interchange`.
> Role `hypothesis`, `diagnostic` or `q`. Always `not_for_claim`; no
> `claim_record`.
>
> **§3.7 alteruphono derivation records.** Envelope `{schema, schema_version,
> kind, role, payload, inputs, compute_record, watermarks, bundle_id}` as in
> alteruphono `docs/INTERCHANGE.md` §1. Reflex tables inside are
> `proposal_tableau` (`role: q`, `grouping: hypothesis`, rows `set_ref`, `lect`,
> `form`). Sound classes are carried extensionally, with the class-pack digest.
> Chronology records list `rivals_tested` / `rivals_not_tested`.
>
> **§6 rule.** Reject or force `not_for_claim` when an alteruphono record is
> used as a claim without historia's rival set: a `beats_reverse` precedence
> exported as an opacity claim, or an induced law exported as a directed regular
> change.
>
> **§5 open items.** A bundle-hash canonicalisation shared with historia; this
> one is "sorted keys, compact separators, UTF-8".

## 5. Not yet

- A JSON Schema file. The contract is `validate()` plus this document.
- Records for antecedent searches and reconstructions (`reconstruct`).
- Reading back anything except cascades.
