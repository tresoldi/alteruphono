"""F2 scoring: the blind reconstructions against IE-CoR's Latin.

Run only after ``romance_blind.py reconstruct`` has written
``bench/reconstruction/out/reconstruction.jsonl``. The scorer records that
file's hash first, and only then reads Latin. The expected divergences are
fixed in docs/v2/bench/reconstruction-F2-expectations.md (committed before
this step was first run); their tags E1 to E13 are the items there.

For each reconstruction method (``majority``, ``columns``, ``sets``) and
each set with a Latin form in the same IE-CoR cognate set, it measures:

* against Latin as cited: the normalised segment edit distance and exact
  match, and per segment class (stressed vowel, other vowels, consonants,
  final syllable) the share of Latin segments not reproduced;
* against the Proto-Romance lattice built from the same Latin by the
  expectations: the same measures;
* a tally of the divergences: expected (by item), missed expectations, and
  real errors by class and type.

Classes are read on the Latin form: the stressed vowel by the penultimate
law; the final syllable is the last vowel and what follows it when that
vowel is unstressed, else only what follows; the rest are other vowels and
consonants.

With ``--per-set`` it also writes ``per_set.jsonl``: per scored set and
method, the NED against Latin and against Proto-Romance, the
reconstruction's length, and the length of each reference (Latin as cited;
for Proto-Romance, the reference form the scorer chose less the positions
the alignment realises as an accepted loss), for the paired bootstrap of the
blind runs (docs/v2/bench/romance-blind-expectations.md). Nothing else
changes.

    PYTHONPATH=. python3 scripts/bench/reconstruction/score.py \
        [--collatinus lemmes.la] [--report out.md] [--per-set]
"""

from __future__ import annotations

import argparse
import csv
import hashlib
import json
from collections import Counter, defaultdict
from pathlib import Path

try:
    import latin_morphology
except ImportError:
    from scripts.bench.induction import latin_morphology

from alteruphono.comparative.correspondence import JOIN, STRESS, ChangeCosts

IECOR = Path("/home/user/data/iecor/cldf")
OUT = Path("bench/reconstruction/out")
LATIN = "112"
METHODS = ("majority", "columns", "sets")
CLASSES = ("stressed", "vowel", "consonant", "final")
COSTS = ChangeCosts(system_name="ipa")
VOWELS = {"a", "e", "i", "o", "u", "aː", "eː", "iː", "oː", "uː"}
FRONT = {"e", "eː", "i", "iː"}
TONIC = {"iː": "i", "i": "e", "eː": "e", "e": "ɛ", "a": "a", "aː": "a", "o": "ɔ", "oː": "o", "u": "o", "uː": "u"}
ATONIC = {"iː": "i", "i": "e", "eː": "e", "e": "e", "a": "a", "aː": "a", "o": "o", "oː": "o", "u": "o", "uː": "u"}
FINAL = {"iː": {"i"}, "i": {"e"}, "eː": {"e"}, "e": {"e"}, "a": {"a"}, "aː": {"a"}, "o": {"o"}, "oː": {"o"},
         "u": {"o", "u"}, "uː": {"o", "u"}}
PAL_K = {"tʃ", "ts", "c", "kʲ"}
PAL_G = {"dʒ", "dz", "ɟ", "ʒ", "j"}
NULL = ""


# -- Latin ------------------------------------------------------------------

def latin_segments(raw: str) -> list[str]:
    out = []
    for s in raw.split():
        out += ["k", "w"] if s == "kʷ" else [s]
    return out


def load_latin(iecor: Path) -> dict[str, dict]:
    rows = {}
    with open(iecor / "forms.csv", encoding="utf-8") as f:
        for r in csv.DictReader(f):
            if r["Language_ID"] == LATIN and r["Phonemic_Segments"].strip():
                rows[r["ID"]] = r
    out: dict[str, dict] = {}
    with open(iecor / "cognates.csv", encoding="utf-8") as f:
        for r in csv.DictReader(f):
            row = rows.get(r["Form_ID"])
            if row is not None and r["Cognateset_ID"] not in out:
                out[r["Cognateset_ID"]] = row
    return out


def continued(citation: str, segs: list[str], lex) -> tuple[list[str], str | None]:
    """The form the daughters continue (E8): Penny's etymon, the oblique stem,
    or the -us and -is nominatives with -um and -em. Notation as the scorer's
    (single r as r, ae as a e̯)."""
    if citation in latin_morphology.PENNY:
        form, page, _ = latin_morphology.PENNY[citation]
        return [("r" if s == "ɾ" else s) for s in form.split()], f"Penny's etymon (p. {page})"
    entries = lex.get(latin_morphology._plain(citation)) if lex is not None else None
    if entries:
        conv = [{"r": "ɾ", "e̯": "j"}.get(s, s) for s in segs]
        e = latin_morphology.choose(entries, conv)
        if latin_morphology.third_declension(e[1], e[3]) and e[2]:
            if not (latin_morphology.neuter(e[3]) and segs[-3:] != ["m", "e", "n"]):
                form, _ = latin_morphology.oblique(e, conv)
                return [("r" if s == "ɾ" else s) for s in form], "oblique stem (p. 119)"
    if segs[-2:] == ["u", "s"]:
        return segs[:-1] + ["m"], "-us with -um (p. 118)"
    if segs[-2:] == ["i", "s"]:
        return segs[:-2] + ["e", "m"], "-is with -em (p. 118)"
    return segs, None


def stress_index(segs: list[str]) -> int | None:
    """The stressed vowel by the penultimate law (qu does not make position)."""
    nu = [i for i, s in enumerate(segs) if s in VOWELS]
    if not nu:
        return None
    if len(nu) <= 2:
        return nu[0]
    pen, ante = nu[-2], nu[-3]
    if segs[pen].endswith("ː") or (pen + 1 < len(segs) and segs[pen + 1] == "e̯"):
        return pen
    cons = 0
    for j in range(pen + 1, nu[-1]):
        s = segs[j]
        if s == "w" and segs[j - 1] == "k":
            continue
        cons += 2 if s.endswith("ː") else 1
    return pen if cons >= 2 else ante


def classes(segs: list[str]) -> list[str]:
    st = stress_index(segs)
    nu = [i for i, s in enumerate(segs) if s in VOWELS]
    last = nu[-1] if nu else len(segs)
    start = last if last != st else last + 1
    out = []
    for i, s in enumerate(segs):
        if i == st:
            out.append("stressed")
        elif i >= start:
            out.append("final")
        elif s in VOWELS:
            out.append("vowel")
        else:
            out.append("consonant")
    return out


def lattice(segs: list[str]) -> list[dict[str, str]]:
    """Per Latin position, the acceptable Proto-Romance segments, each with the
    tag that allows it ("=" for the Latin value itself, "N" for notation)."""
    st = stress_index(segs)
    cls = classes(segs)
    nu = [i for i, s in enumerate(segs) if s in VOWELS]
    first = nu[0] if nu else None
    mono = len(nu) == 1
    out: list[dict[str, str]] = []
    for i, s in enumerate(segs):
        prev = segs[i - 1] if i else None
        nxt = segs[i + 1] if i + 1 < len(segs) else None
        allow: dict[str, str] = {}
        if s in VOWELS:
            if nxt == "e̯" and s in ("a", "o"):  # ae, oe
                allow.update({"ɛ": "E5", "e": "E5"} if (s == "a" and i == st) else {"e": "E5"})
            elif cls[i] == "stressed":
                allow[TONIC[s]] = "E2" if TONIC[s] != s.rstrip("ː") else "E1"
            elif cls[i] == "final":
                for v in FINAL[s]:
                    allow[v] = "E4" if v != s.rstrip("ː") else "E1"
            else:
                v = ATONIC[s]
                allow[v] = "E3" if v != s.rstrip("ː") else "E1"
            if s == "a" and nxt == "w" and i + 2 < len(segs) and segs[i + 2] not in VOWELS:
                allow["o"] = "E5"  # au
            if i != st and nxt in VOWELS:  # hiatus
                allow["j" if s.rstrip("ː") in ("e", "i") else "w" if s.rstrip("ː") in ("o", "u") else s] = "E11"
                allow[NULL] = "E11"
            if i != st and cls[i] == "vowel" and i != first and ({prev, nxt} & {"r", "l", "rː", "lː"}):
                allow[NULL] = "E12"
        elif s == "e̯":
            allow[NULL] = "E5"
        elif s == "h":
            allow[NULL] = "E6"
        elif s == "m" and nxt is None and prev in VOWELS:
            allow[NULL] = "E7"
            if mono:
                allow["n"] = "E7"
        elif s == "w" and prev == "a" and (nxt is None or nxt not in VOWELS):
            allow.update({"w": "=", NULL: "E5"})  # second part of au
        elif s == "w" and prev not in ("k", "ɡ"):
            allow.update({"w": "=", "β": "E10", "v": "E10", "b": "E10"})
        elif s == "b" and prev in VOWELS and nxt in VOWELS:
            allow.update({"b": "=", "β": "E10", "v": "E10"})
        elif s in ("k", "ɡ") and (nxt in FRONT or (nxt in ("a", "o") and i + 2 < len(segs) and segs[i + 2] == "e̯")):
            allow[s] = "="
            for v in (PAL_K if s == "k" else PAL_G):
                allow[v] = "E9"
        elif s == "n" and nxt == "s":
            allow.update({"n": "=", NULL: "E13"})
        elif s == "r":
            allow.update({"r": "=", "ɾ": "N"})
        if not allow:
            allow[s] = "="
        out.append(allow)
    return out


# -- alignment ----------------------------------------------------------------

def recon_segments(segs: list[str]) -> list[str]:
    out = []
    for s in segs:
        for p in s.replace(STRESS, "").split(JOIN):
            out += ["k", "w"] if p == "kʷ" else [p]
    return out


def align(rec: list[str], lat: list[dict[str, str]]):
    """Edit alignment of a reconstruction to a lattice: a position costs 0 when
    the segment is acceptable, a lost position 0 when loss is acceptable,
    else 1. Returns (distance, ops) with ops (kind, rec index, lattice index)."""
    m, n = len(rec), len(lat)
    INF = float("inf")
    dp = [[INF] * (n + 1) for _ in range(m + 1)]
    bt = [[None] * (n + 1) for _ in range(m + 1)]
    dp[0][0] = 0
    for i in range(m + 1):
        for j in range(n + 1):
            if i and j:
                c = 0 if rec[i - 1] in lat[j - 1] else 1
                if dp[i - 1][j - 1] + c < dp[i][j]:
                    dp[i][j], bt[i][j] = dp[i - 1][j - 1] + c, "sub"
            if j:
                c = 0 if NULL in lat[j - 1] else 1
                if dp[i][j - 1] + c < dp[i][j]:
                    dp[i][j], bt[i][j] = dp[i][j - 1] + c, "del"
            if i and dp[i - 1][j] + 1 < dp[i][j]:
                dp[i][j], bt[i][j] = dp[i - 1][j] + 1, "ins"
    ops, i, j = [], m, n
    while i or j:
        k = bt[i][j]
        if k == "sub":
            ops.append(("sub", i - 1, j - 1)); i, j = i - 1, j - 1
        elif k == "del":
            ops.append(("del", None, j - 1)); j -= 1
        else:
            ops.append(("ins", i - 1, None)); i -= 1
    return dp[m][n], ops[::-1]


def plain_lattice(segs: list[str]) -> list[dict[str, str]]:
    """Latin as cited, as a lattice (only notation tolerated)."""
    return [({"r": "=", "ɾ": "N"} if s == "r" else {s: "="}) for s in segs]


def class_errors(ops, cls: list[str], lat) -> tuple[Counter, Counter]:
    """Per class: Latin positions, and those not matched (insertions are
    charged to the class of the next Latin position, or to the final)."""
    total, wrong = Counter(cls), Counter()
    pending = 0
    for kind, ri, li in ops:
        if kind == "ins":
            pending += 1
            continue
        if pending:
            wrong[cls[li]] += pending
            pending = 0
        if kind == "del" and NULL not in lat[li]:
            wrong[cls[li]] += 1
    if pending:
        wrong["final" if "final" in cls else cls[-1]] += pending
    return total, wrong


def substitution_errors(ops, rec, lat, cls):
    for kind, ri, li in ops:
        if kind == "sub" and rec[ri] not in lat[li]:
            yield li, rec[ri]


def describe(latin: str, got: str) -> str:
    """A coarse type for a substitution error."""
    fa, fb = COSTS.features(latin.rstrip("ː") or latin), COSTS.features(got)
    va, vb = "vowel" in fa, "vowel" in fb
    if va != vb:
        return "vowel for consonant" if vb else "consonant for vowel"
    if va:
        height = {"close", "near-close", "close-mid", "mid", "open-mid", "near-open", "open"}
        if (fa & height) != (fb & height) and (fa - height) == (fb - height):
            return "vowel height"
        return "vowel quality"
    diff = (fa ^ fb) - {"consonant"}
    if diff <= {"voiced", "voiceless"}:
        return "voicing"
    if diff <= {"long"}:
        return "length"
    manners = {"stop", "affricate", "fricative", "approximant", "tap", "trill", "nasal", "lateral", "sibilant"}
    if diff & manners and not (diff - manners - {"voiced", "voiceless"}):
        return "manner"
    if not (diff & manners):
        return "place"
    return "other consonant"


# -- scoring ------------------------------------------------------------------

def score(out: Path, iecor: Path, lex, per_set: bool = False) -> dict:
    rec_file = out / "reconstruction.jsonl"
    digest = hashlib.sha256(rec_file.read_bytes()).hexdigest()
    records = [json.loads(line) for line in rec_file.open(encoding="utf-8")]
    latin = load_latin(iecor)  # read only now
    res: dict = {"reconstruction_sha256": digest, "sets": len(records), "methods": {}}
    scored = [r for r in records if r["set"] in latin]
    res["scored"] = len(scored)
    res["by_daughters"] = dict(sorted(Counter(len(r["daughters"]) for r in scored).items()))
    rows = []
    per: dict[str, dict] = {r["set"]: {} for r in scored}
    for method in METHODS:
        agg = defaultdict(float)
        cls_tot, cls_raw, cls_pr = Counter(), Counter(), Counter()
        expected, errors, missed = Counter(), Counter(), Counter()
        attested = Counter()
        for r in scored:
            lrow = latin[r["set"]]
            cit = latin_segments(lrow["Phonemic_Segments"])
            cont, step = continued(lrow["Form"], cit, lex)
            rec = recon_segments(r[method])
            # against Latin as cited
            lat0 = plain_lattice(cit)
            d0, ops0 = align(rec, lat0)
            c0 = classes(cit)
            t0, w0 = class_errors(ops0, c0, lat0)
            for li, _ in substitution_errors(ops0, rec, lat0, c0):
                w0[c0[li]] += 1
            # against Proto-Romance: the closer of the two lattices
            cands = []
            for form, st in ((cit, None), (cont, step)) if step else ((cit, None),):
                lat = lattice(form)
                d, ops = align(rec, lat)
                cands.append((d, st is not None, form, st, lat, ops))
            d1, _, form, st, lat1, ops1 = min(cands, key=lambda c: (c[0], c[1]))
            c1 = classes(form)
            t1, w1 = class_errors(ops1, c1, lat1)
            daughters = {p for v in r["segments"].values() for s in v.split() for p in recon_segments([s])}
            for li, got in substitution_errors(ops1, rec, lat1, c1):
                w1[c1[li]] += 1
            n0, n1 = max(len(rec), len(cit)), max(len(rec), len(form))
            accepted_loss = sum(1 for kind, _, li in ops1 if kind == "del" and NULL in lat1[li])
            per[r["set"]][method] = {
                "ned_latin": d0 / n0 if n0 else 0, "ned_pr": d1 / n1 if n1 else 0,
                "exact_latin": d0 == 0, "exact_pr": d1 == 0, "length": len(rec),
                "gold_latin": len(cit), "gold_pr": len(form) - accepted_loss,
            }
            agg["ned_latin"] += d0 / n0 if n0 else 0
            agg["exact_latin"] += d0 == 0
            agg["ned_pr"] += d1 / n1 if n1 else 0
            agg["exact_pr"] += d1 == 0
            cls_tot.update(t0)
            cls_raw.update(w0)
            cls_pr.update({f"{k}": v for k, v in w1.items()})
            # tally on the Proto-Romance alignment
            if st is not None:
                dm, _ = align(form, plain_lattice(cit))
                expected["E8"] += dm
            pending = 0
            for kind, ri, li in ops1:
                if kind == "ins":
                    pending += 1
                    continue
                if pending:
                    errors[(c1[li], "insertion")] += pending
                    pending = 0
                latseg = form[li]
                allow = lat1[li]
                if kind == "del":
                    if NULL in allow:
                        expected[allow[NULL]] += 1
                    else:
                        errors[(c1[li], "loss")] += 1
                    continue
                got = rec[ri]
                if got in allow:
                    tag = allow[got]
                    if got != latseg and tag not in ("=", "N"):
                        expected[tag] += 1
                elif got == latseg.rstrip("ː") or got == latseg:
                    missed[(c1[li], f"{latseg} kept")] += 1
                else:
                    t = describe(latseg, got)
                    errors[(c1[li], t)] += 1
                    attested["a daughter has an acceptable value" if set(allow) & daughters
                             else "no daughter has an acceptable value"] += 1
            if pending:
                errors[("final", "insertion")] += pending
        n = len(scored)
        m = {
            "ned_latin": round(agg["ned_latin"] / n, 3), "exact_latin": int(agg["exact_latin"]),
            "ned_pr": round(agg["ned_pr"] / n, 3), "exact_pr": int(agg["exact_pr"]),
            "classes": {c: {"latin_segments": cls_tot[c],
                            "wrong_vs_latin": round(cls_raw[c] / cls_tot[c], 3) if cls_tot[c] else None,
                            "wrong_vs_pr": round(cls_pr[c] / cls_tot[c], 3) if cls_tot[c] else None}
                        for c in CLASSES},
            "expected": dict(sorted(expected.items(), key=lambda kv: int(kv[0][1:]))),
            "expected_total": sum(expected.values()),
            "missed": {f"{a}: {b}": v for (a, b), v in sorted(missed.items(), key=lambda kv: -kv[1])},
            "missed_total": sum(missed.values()),
            "errors": {f"{a}: {b}": v for (a, b), v in sorted(errors.items(), key=lambda kv: -kv[1])},
            "errors_total": sum(errors.values()),
            "substitution_errors_by_attestation": dict(attested),
        }
        res["methods"][method] = m
    for r in scored:
        lrow = latin[r["set"]]
        cit = latin_segments(lrow["Phonemic_Segments"])
        cont, step = continued(lrow["Form"], cit, lex)
        rows.append({"set": r["set"], "latin": lrow["Form"], "latin_segments": " ".join(cit),
                     "continued": " ".join(cont), "step": step,
                     **{m: " ".join(recon_segments(r[m])) for m in METHODS},
                     "daughters": r["daughters"]})
    with open(out / "scored.jsonl", "w", encoding="utf-8") as f:
        for row in rows:
            f.write(json.dumps(row, ensure_ascii=False) + "\n")
    if per_set:
        with open(out / "per_set.jsonl", "w", encoding="utf-8") as f:
            for sid in sorted(per):
                f.write(json.dumps({"set": sid, **per[sid]}, ensure_ascii=False) + "\n")
    return res


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--iecor", type=Path, default=IECOR)
    ap.add_argument("--out", type=Path, default=OUT)
    ap.add_argument("--collatinus", type=Path, default=None)
    ap.add_argument("--per-set", action="store_true",
                    help="also write per_set.jsonl (per-set NED and lengths, for the bootstrap)")
    a = ap.parse_args()
    lex = latin_morphology.lemmas(a.collatinus) if a.collatinus else None
    res = score(a.out, a.iecor, lex, a.per_set)
    res["collatinus"] = a.collatinus is not None
    (a.out / "scores.json").write_text(json.dumps(res, ensure_ascii=False, indent=1), encoding="utf-8")
    print(json.dumps(res, ensure_ascii=False, indent=1))


if __name__ == "__main__":
    main()
