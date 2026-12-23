"""Interchange records: laws, cascades, audits, chronologies, induced laws and
hypothesis comparisons as versioned, content-addressed JSON
(docs/INTERCHANGE.md).

Each ``record_*`` function runs the computation itself and wraps its result,
so the ``compute_record`` always describes what was actually computed. A
record is an envelope:

    schema, schema_version, kind, role, payload, inputs, compute_record,
    watermarks, bundle_id

and obeys the framework's constitution:

- ``role`` is ``hypothesis`` (a cascade: a scholar's stated laws, with
  their source), ``diagnostic`` (audit, chronology, comparison: the
  deterministic consequences of stated hypotheses on a table), or ``q``
  (induced laws: proposal mass only). alteruphono never writes a
  ``claim_record`` and every record carries ``not_for_claim``.
- The reflex table is a ``proposal_tableau`` (``role: q``): its grouping of
  forms into sets is part of the hypothesis tested, never cognacy as data.
  Its rows are keyed ``set_ref`` and ``lect``, not ``cognate_set_id``.
- Sound classes used by a law are recorded with their extension (member
  graphemes) and the class pack's hash, so a pack swap can be checked.
- A chronology states which rival orders it beat: the reverse order only.
  Simultaneous application, a fused change and analogy are listed as not
  tested; such a precedence is a diagnostic, not an assertoric opacity claim.
- ``bundle_id`` is the SHA-256 of the canonical JSON of the record without
  it (sorted keys, no whitespace, UTF-8).
"""

from __future__ import annotations

import hashlib
import json
import subprocess
from pathlib import Path
from typing import Iterable, Mapping

import alteruphono
from alteruphono.derivation import Cascade, Law, _split, audit
from alteruphono.resources import _RESOURCES_DIR, sound_class_graphemes

SCHEMA = "alteruphono-interchange"
SCHEMA_VERSION = "1.0.0"
# Induction records that use any I1-I4 option carry the fields these add
# (additive: a 1.0 consumer reads them and may ignore the new keys). A record
# written with the default options stays 1.0.0 and byte-identical.
INDUCTION_EXTENDED_VERSION = "1.1.0"
KINDS = {"cascade": "hypothesis", "audit": "diagnostic", "chronology": "diagnostic",
         "comparison": "diagnostic", "induction": "q"}
CHRONOLOGY_RIVALS_TESTED = ("reverse_order",)
CHRONOLOGY_RIVALS_NOT_TESTED = ("simultaneous_application", "fused_change", "analogy")


# ---------------------------------------------------------------------------
# hashing and provenance


def canonical(obj) -> bytes:
    return json.dumps(obj, sort_keys=True, ensure_ascii=False, separators=(",", ":")).encode("utf-8")


def digest(obj) -> str:
    return "sha256:" + hashlib.sha256(canonical(obj)).hexdigest()


def _file_digest(path: Path) -> str:
    return "sha256:" + hashlib.sha256(path.read_bytes()).hexdigest()


def _git_pin() -> str | None:
    """The commit of the alteruphono checkout, if it is one and is clean."""
    root = Path(alteruphono.__file__).resolve().parent.parent
    try:
        sha = subprocess.run(["git", "-C", str(root), "rev-parse", "HEAD"], capture_output=True,
                             text=True, timeout=5, check=True).stdout.strip()
        dirty = subprocess.run(["git", "-C", str(root), "status", "--porcelain", "--untracked-files=no"],
                               capture_output=True, text=True, timeout=5, check=True).stdout.strip()
    except (OSError, subprocess.SubprocessError):
        return None
    return None if dirty or not sha else sha


def _merkmal_version() -> str | None:
    """merkmal's version, from its Python package if one is installed."""
    try:
        import merkmal

        return getattr(merkmal, "__version__", None)
    except ImportError:
        pass
    try:
        from importlib.metadata import PackageNotFoundError, version

        return version("merkmal")
    except (ImportError, PackageNotFoundError):
        return None


def _compute_record(seeds=(), data_profile="unspecified") -> tuple[dict, list[str]]:
    pin = _git_pin()
    mk = _merkmal_version()
    watermarks = ["not_for_claim"]
    if pin is None:
        watermarks.append("unpinned_code")
    if mk is None:
        watermarks.append("merkmal_version_unknown")
    return {
        "code_pins": {"alteruphono": {"version": alteruphono.__version__, "commit": pin},
                      "merkmal": {"version": mk}},
        "feature_system": "merkmal:descriptive",
        "class_pack": {"path": "resources/classes.tsv", "digest": _file_digest(_RESOURCES_DIR / "classes.tsv")},
        "seeds": list(seeds),
        "data_profile": data_profile,
        "compliance_level": "L0_dev",
        "approx_tier": None,  # exact computation over stated hypotheses, no likelihood
    }, watermarks


def _envelope(kind, payload, inputs, seeds=(), data_profile="unspecified", version=SCHEMA_VERSION) -> dict:
    compute, watermarks = _compute_record(seeds, data_profile)
    rec = {"schema": SCHEMA, "schema_version": version, "kind": kind, "role": KINDS[kind],
           "payload": payload, "inputs": inputs, "compute_record": compute, "watermarks": watermarks}
    rec["bundle_id"] = digest(rec)
    return rec


# ---------------------------------------------------------------------------
# inputs


def _form(f) -> list[str]:
    return list(_split(f))


def tableau(reflexes: Mapping[str, Mapping[str, object]]) -> dict:
    """A reflex table as a proposal tableau: rows (set_ref, lect, form)."""
    rows = []
    for s in sorted(reflexes):
        for lect in sorted(reflexes[s]):
            f = reflexes[s][lect]
            if f is None or (isinstance(f, str) and not f.strip()):
                continue
            rows.append({"set_ref": s, "lect": lect, "form": _form(f)})
    return {"kind": "proposal_tableau", "role": "q", "grouping": "hypothesis", "rows": rows}


def _single(reflexes: Mapping[str, object], lect: str) -> dict:
    return {s: {lect: f} for s, f in reflexes.items()}


def _hypothesis(protos, cascades, name="", source="") -> dict:
    return {"name": name, "source": source,
            "protos": {s: _form(f) for s, f in sorted(protos.items())},
            "cascades": {b: c.to_dict() for b, c in sorted(cascades.items())}}


def _inputs(hyps: list[dict], table: dict) -> dict:
    return {"hypotheses": [{"name": h["name"], "digest": digest(h)} for h in hyps],
            "tableau_digest": digest(table)}


def _classes_in(rule: str) -> dict[str, list[str]]:
    """Sound classes named in a rule, with their extension."""
    members = sound_class_graphemes()
    toks = rule.replace("/", " ").replace("_", " ").replace("|", " ").replace(">", " ").split()
    return {t: sorted(members[t]) for t in toks if t in members}


# ---------------------------------------------------------------------------
# records


def record_cascade(cascade: Cascade) -> dict:
    payload = cascade.to_dict()
    payload["classes"] = {k: v for law in cascade for k, v in _classes_in(law.rule).items()}
    return _envelope("cascade", payload, {})


def cascade_from_record(rec: Mapping) -> Cascade:
    if rec.get("kind") != "cascade":
        raise ValueError("not a cascade record")
    return Cascade.from_dict(rec["payload"])


def record_audit(protos, cascades: Mapping[str, Cascade], reflexes, data_profile="unspecified") -> dict:
    hyp = _hypothesis(protos, cascades)
    table = tableau(reflexes)
    a = audit(protos, cascades, reflexes)
    results = []
    for (s, b), c in sorted(a.checks.items()):
        results.append({
            "set_ref": s, "lect": b, "regular": c.regular,
            "derived": list(c.derivation.output), "attested": list(c.attested),
            "steps": [{"law": st.law.label, "form": list(st.after)} for st in c.derivation.steps if st.changed],
            "residue": [{"position": r.position, "derived": r.derived, "attested": r.attested,
                         "left": r.left, "right": r.right} for r in c.residue]})
    payload = {"hypothesis": hyp, "tableau": table, "results": results,
               "regular": {b: [sum(1 for (_, bb), c in a.checks.items() if bb == b and c.regular),
                               sum(1 for (_, bb) in a.checks if bb == b)] for b in a.branches()},
               "law_work": a.law_work, "idle_laws": a.idle_laws(cascades),
               "not_checked": [list(m) for m in a.missing]}
    return _envelope("audit", payload, _inputs([hyp], table), data_profile=data_profile)


def record_chronology(cascade: Cascade, protos, reflexes: Mapping[str, object], lect: str | None = None,
                      data_profile="unspecified", **kw) -> dict:
    from alteruphono.chronology import infer_chronology

    lect = lect or cascade.name
    ch = infer_chronology(cascade, protos, reflexes, **kw)
    hyp = _hypothesis(protos, {lect: cascade})
    table = tableau(_single(reflexes, lect))
    payload = {
        "lect": lect, "laws": list(ch.laws), "given_score": ch.given_score, "best_score": ch.best_score,
        "total": ch.total, "best_order": list(ch.best_order), "optimal_orders": ch.optimal_orders,
        "orders_evaluated": ch.orders_evaluated, "exhaustive": ch.exhaustive,
        "rivals_tested": list(CHRONOLOGY_RIVALS_TESTED),
        "rivals_not_tested": list(CHRONOLOGY_RIVALS_NOT_TESTED),
        "precedences": [{
            "earlier": p.earlier, "later": p.later,
            "status": "beats_reverse" if p.status == "established" else "undetermined",
            "margin": p.margin, "support": list(p.support), "against": list(p.against),
            "interactions": [{"set_ref": s, "kinds": list(k)} for s, k in p.interactions],
            "in_given_order": p.in_given_order} for p in ch.precedences],
        "regular_in_best": list(ch.regular_in_best), "irregular_in_best": list(ch.irregular_in_best)}
    seeds = [] if ch.exhaustive else [kw.get("seed", 0)]
    return _envelope("chronology", payload, _inputs([hyp], table), seeds, data_profile)


def record_induction(cascade: Cascade, protos, reflexes: Mapping[str, object], lect: str | None = None,
                     data_profile="unspecified", model=None, **kw) -> dict:
    from alteruphono.induction import induce_laws

    from alteruphono.induction import DEFAULT_ENVIRONMENTS, DEFAULT_KINDS

    lect = lect or cascade.name
    ind = induce_laws(cascade, protos, reflexes, model=model, **kw)
    options = {"kinds": sorted(kw.get("kinds", DEFAULT_KINDS)),
               "environments": sorted(kw.get("environments", DEFAULT_ENVIRONMENTS)),
               "place": bool(kw.get("place", False)), "reorder": int(kw.get("reorder", 0)),
               "max_reorder": int(kw.get("max_reorder", 8))}
    extended = options != {"kinds": sorted(DEFAULT_KINDS), "environments": sorted(DEFAULT_ENVIRONMENTS),
                           "place": False, "reorder": 0, "max_reorder": 8}

    def counts(sc):
        return None if sc is None else {
            "sets": sc.sets, "gained": sc.gained, "broken": sc.broken,
            "residue_removed": sc.residue_removed, "residue_created": sc.residue_created}

    def placement(pl):
        if pl is None:
            return None
        ro = pl.reordering
        return {
            "position": pl.position, "tied_positions": list(pl.tied),
            "train": counts(pl.train), "held_out": counts(pl.held_out),
            "earlier": dict(pl.earlier), "later": dict(pl.later),
            "end_rule": pl.end_rule, "alt_rule": pl.alt_rule, "alt_tied_positions": list(pl.alt_tied),
            "reordering": None if ro is None else {
                "evaluated": ro.evaluated, "interacting": ro.interacting, "direct": ro.direct,
                "orders": ro.orders, "tied": ro.tied, "improves": ro.improves,
                "train": counts(ro.train), "held_out": counts(ro.held_out),
                "order": None if ro.order is None else list(ro.order)}}

    def extension(c):
        return {} if not extended else {
            "kind": c.kind,
            "members": [{"pattern": list(m.pattern), "train_gained": m.train_gained,
                         "held_out_gained": m.held_out_gained} for m in c.members],
            "rivals": list(c.rivals), "placement": placement(c.placement)}

    def score(sc):
        return None if sc is None else {
            "sets": sc.sets, "gained": list(sc.gained), "broken": list(sc.broken),
            "residue_removed": sc.residue_removed, "residue_created": sc.residue_created}

    hyp = _hypothesis(protos, {lect: cascade})
    table = tableau(_single(reflexes, lect))
    payload = {
        "lect": lect, "train": list(ind.train_sets), "held_out": list(ind.held_out_sets),
        "train_regular": ind.train_regular, "held_out_regular": ind.held_out_regular,
        "examined": ind.examined,
        "candidates": [{
            "law": c.law.to_dict(), "pattern": list(c.pattern), "left": c.left, "right": c.right,
            "classes": _classes_in(c.law.rule), "generality": c.generality, "tied": c.tied,
            "support": list(c.support), "train_score": score(c.train), "held_out_score": score(c.held_out),
            "direction_prior": None if c.direction is None else
            {"log_p_forward": c.direction[0], "log_p_reverse": c.direction[1]}, **extension(c)}
            for c in ind.candidates],
        "uninduced": [{"pattern": list(p), "support": list(s)} for p, s in ind.uninduced]}
    if extended:
        payload["options"] = options
    seeds = [kw.get("seed", 0)] if ind.held_out_sets else []
    return _envelope("induction", payload, _inputs([hyp], table), seeds, data_profile,
                     INDUCTION_EXTENDED_VERSION if extended else SCHEMA_VERSION)


def record_comparison(hypotheses: Iterable, reflexes, data_profile="unspecified") -> dict:
    from alteruphono.hypotheses import compare_hypotheses

    hyps = list(hypotheses)
    cmp = compare_hypotheses(hyps, reflexes)
    hrecs = [_hypothesis(h.protos, h.cascades, h.name, h.source) for h in hyps]
    table = tableau(reflexes)
    payload = {
        "hypotheses": hrecs, "tableau": table,
        "groups": [{"explained_by": sorted(k), "reflexes": [list(r) for r in v]}
                   for k, v in sorted(cmp.groups().items(), key=lambda kv: (-len(kv[0]), sorted(kv[0])))],
        "per_hypothesis": {h: {
            "reflexes_explained": len(cmp.explains[h]), "sets_explained": list(cmp.sets_explained(h)),
            "not_reached": [list(r) for r in sorted(cmp.unreached[h])], "laws": cmp.laws[h],
            "needs": [{"lect": b, "law": law, "reflexes": [list(r) for r in rs]}
                      for (b, law), rs in cmp.needs[h].items()]} for h in cmp.names},
        "ablation": "one_law_at_a_time"}
    return _envelope("comparison", payload, _inputs(hrecs, table), data_profile=data_profile)


# ---------------------------------------------------------------------------
# validation


def validate(rec: Mapping) -> list[str]:
    """Contract violations of a record (empty when it conforms)."""
    errs = []
    if rec.get("schema") != SCHEMA:
        errs.append("schema is not alteruphono-interchange")
    if str(rec.get("schema_version", "")).split(".")[0] != SCHEMA_VERSION.split(".")[0]:
        errs.append("unsupported schema_version")
    kind = rec.get("kind")
    if kind not in KINDS:
        errs.append(f"unknown kind {kind!r}")
    elif rec.get("role") != KINDS[kind]:
        errs.append(f"a {kind} record must have role {KINDS[kind]!r}")
    if "claim_record" in rec:
        errs.append("alteruphono records carry no claim_record")
    if "not_for_claim" not in rec.get("watermarks", []):
        errs.append("missing not_for_claim watermark")
    cr = rec.get("compute_record") or {}
    if not cr.get("code_pins"):
        errs.append("compute_record without code_pins")
    elif not (cr["code_pins"].get("alteruphono") or {}).get("commit") and "unpinned_code" not in rec.get("watermarks", []):
        errs.append("unpinned code without unpinned_code watermark")
    body = {k: v for k, v in rec.items() if k != "bundle_id"}
    if rec.get("bundle_id") != digest(body):
        errs.append("bundle_id does not match the content")
    p = rec.get("payload") or {}
    tab = p.get("tableau")
    if tab is not None and (tab.get("role") != "q" or tab.get("grouping") != "hypothesis"):
        errs.append("a reflex table must be a q tableau with hypothesised grouping")
    if kind == "chronology":
        if list(p.get("rivals_tested", [])) != list(CHRONOLOGY_RIVALS_TESTED):
            errs.append("chronology must state the rivals it tested")
        if any(q.get("status") == "established" for q in p.get("precedences", [])):
            errs.append("chronology precedences are 'beats_reverse', not 'established'")
    if kind == "induction" and rec.get("role") != "q":
        errs.append("induced laws are proposals (role q)")
    if kind == "induction":
        cands = p.get("candidates", [])
        for i, c in enumerate(cands):
            for r in c.get("rivals", []):
                if not (isinstance(r, int) and 0 <= r < len(cands) and r != i):
                    errs.append(f"candidate {i}: rival {r!r} is not another candidate")
                elif cands[r].get("kind") == c.get("kind"):
                    errs.append(f"candidate {i}: a rival is of another kind (kinds are not ranked together)")
    if "cognate_set_id" in json.dumps(p):
        errs.append("field name cognate_set_id is not allowed (grouping is hypothesis, not data)")
    return errs


__all__ = ["INDUCTION_EXTENDED_VERSION", "SCHEMA", "SCHEMA_VERSION", "canonical", "cascade_from_record", "digest", "record_audit",
           "record_cascade", "record_chronology", "record_comparison", "record_induction", "tableau",
           "validate"]
