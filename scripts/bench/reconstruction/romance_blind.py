"""F2: blind Proto-Romance from six Romance daughters, Latin hidden.

Two steps, run separately:

``reconstruct`` reads IE-CoR's Spanish, Portuguese, Catalan, French,
Italian and Romanian forms with their expert cognate sets, drops every
Latin row as it reads, and writes three reconstructions of each set to
``bench/reconstruction/out/reconstruction.jsonl`` with the correspondence
sets to ``sets.jsonl``:

* ``majority``: the library's column-wise majority
  (``reconstruct_proto(..., method="majority")``), on the forms as IE-CoR
  gives them: the baseline;
* ``columns``: the same tokenisation, alignment, tree and directional costs
  as the correspondence-set method, decided column by column within each
  set (no pooling): what the criteria alone do;
* ``sets``: the correspondence-set method
  (``reconstruct_by_correspondences``).

``score`` reads that file, records its hash, and only then loads Latin and
scores each reconstruction against it (see ``score.py`` and
docs/v2/bench/reconstruction-F2-expectations.md).

Declared steps on the daughters' side (no Latin):

* notation: ``kʷ`` is read as ``k w`` and the morpheme boundary ``+`` is
  dropped (with ``--drop-particle``, a correction made after the first
  scoring and reported apart, so is the Romanian infinitive particle *a*
  before it, with a following reflexive *se*);
* stress: taken from the spelling by each language's accent rules (Spanish,
  Portuguese, Catalan, Italian, French; Romanian has none and is left
  unmarked); Italian proparoxytones are unmarked in the spelling and come
  out wrong;
* units: a glide before a stressed vowel forms one unit with it (Spanish
  ``j e``, ``w e``; Italian ``j ɛ``, ``w ɔ``; French ``w a``, ``j ɛ``,
  ``j e``, ``ɥ i``), except a w after a velar (the labiovelar onset); in
  Romanian, which is unmarked, ``e̯ a``, ``o̯ a`` and ``j e`` are units
  wherever they occur;
* tree: Romanian, Italian and Western Romance (Spanish, Portuguese,
  Catalan, French) as three independent branches, the standard first split
  (Eastern versus Italo-Western, then Italo-Dalmatian versus Western).

IE-CoR (Heggarty et al. 2023) is CC BY 4.0.

    PYTHONPATH=. python3 scripts/bench/reconstruction/romance_blind.py reconstruct
"""

from __future__ import annotations

import argparse
import csv
import json
import unicodedata
from collections import Counter
from pathlib import Path

from alteruphono.comparative import reconstruct_proto
from alteruphono.comparative.correspondence import (
    GAP, JOIN, STRESS, ChangeCosts, reconstruct_by_columns, reconstruct_by_correspondences,
)

IECOR = Path("/home/user/data/iecor/cldf")
OUT = Path("bench/reconstruction/out")
DAUGHTERS = {"68": "spa", "56": "por", "17": "cat", "25": "fra", "39": "ita", "59": "ron"}
HIDDEN = "112"  # Latin: never read by this step
TREE = (("spa", "por", "cat", "fra"), "ita", "ron")
COSTS = ChangeCosts(system_name="ipa")
GLIDES = {"j", "w", "ɥ"}
VELAR = {"k", "ɡ", "g"}
UNITS = {
    "spa": {("j", "e"), ("w", "e")},
    "ita": {("j", "ɛ"), ("w", "ɔ")},
    "fra": {("w", "a"), ("j", "ɛ"), ("j", "e"), ("ɥ", "i")},
}
RON_UNITS = {("e̯", "a"), ("o̯", "a"), ("j", "e")}


DROP_PARTICLE = False  # set by --drop-particle (a correction made after the first scoring)


def segments(raw: str, lang: str | None = None) -> list[str]:
    toks = raw.split()
    if DROP_PARTICLE and lang == "ron" and toks[:2] == ["a", "+"]:
        toks = toks[2:]  # the infinitive particle a, and a following reflexive se
        if toks[:2] == ["s", "e"] and toks[2:3] == ["+"]:
            toks = toks[3:]
    out = []
    for s in toks:
        if s == "+":
            continue
        out += ["k", "w"] if s == "kʷ" else [s]
    return out


def nuclei(segs: list[str]) -> list[int]:
    return [i for i, s in enumerate(segs) if COSTS.is_vowel(s)]


def _strip(text: str) -> tuple[str, list[int]]:
    """Lower-case letters of the spelling, and the indices of accented vowels."""
    out, acc = [], []
    for ch in unicodedata.normalize("NFD", text.lower()):
        if unicodedata.combining(ch):
            if ch in "\u0301\u0300\u0302" and out and out[-1] in "aeiou":
                acc.append(len(out) - 1)
            if ch == "\u0303" and out and out[-1] in "ao":
                acc.append(len(out) - 1)  # Portuguese ã, õ: tonic unless another accent
            continue
        out.append(ch)
    return "".join(out), acc


def stressed(lang: str, form: str, segs: list[str]) -> int | None:
    """Index of the stressed segment by the spelling's accent rules, or None."""
    nu = nuclei(segs)
    if not nu or " " in form.strip() or lang == "ron":
        return None
    if len(nu) == 1:
        return nu[0]
    if lang == "fra":
        full = [i for i in nu if segs[i] != "ə"]
        return full[-1] if full else nu[-1]
    word, acc = _strip(form)
    if acc and lang in ("spa", "por", "cat", "ita"):
        a = acc[0] if lang != "por" or len(acc) == 1 else next(
            (x for x in acc if unicodedata.normalize("NFD", form.lower())), acc[0])
        # the accented vowel's rank among the spelling's vowels, counted from the end
        letters = [i for i, ch in enumerate(word) if ch in "aeiou"]
        rank = len([x for x in letters if x > a])
        # map to nuclei from the end, approximately (spelling vowels may be glides)
        k = max(0, len(nu) - 1 - min(rank, len(nu) - 1))
        return nu[k]
    last = word.rstrip()[-1:]
    if lang == "spa":
        pen = last in "aeiouns"
    elif lang == "por":
        pen = last in "aeos" or word.endswith(("am", "em", "ens"))
    elif lang == "cat":
        pen = last in "aeiou" or word.endswith(("es", "as", "os", "en", "in", "is", "us"))
    elif lang == "ita":
        pen = True
    else:
        return None
    return nu[-2] if pen else nu[-1]


def tokenise(lang: str, form: str, raw: str) -> tuple[list[str], list[str]]:
    """(plain segments, segments with stress mark and units)."""
    segs = segments(raw, lang)
    st = stressed(lang, form, segs)
    marked = [(STRESS + s if i == st else s) for i, s in enumerate(segs)]
    out, i = [], 0
    while i < len(marked):
        s = marked[i]
        nxt = marked[i + 1] if i + 1 < len(marked) else None
        prev = segs[i - 1] if i > 0 else None
        if nxt is not None and prev not in VELAR:
            pair = (s, nxt.replace(STRESS, ""))
            if lang == "ron" and pair in RON_UNITS:
                out.append(JOIN.join(pair)); i += 2; continue
            if lang in UNITS and pair in UNITS[lang] and nxt.startswith(STRESS):
                out.append(STRESS + JOIN.join(pair)); i += 2; continue
        out.append(s)
        i += 1
    return segs, out


def load_daughters(iecor: Path) -> tuple[dict, dict, dict]:
    """Daughter forms grouped by cognate set; Latin rows are dropped unread."""
    with open(iecor / "forms.csv", encoding="utf-8") as f:
        rows = {}
        for r in csv.DictReader(f):
            lid = r["Language_ID"]
            if lid == HIDDEN:
                continue  # hidden language: dropped as read, never stored
            if lid in DAUGHTERS and r["Phonemic_Segments"].strip():
                rows[r["ID"]] = r
    groups: dict[str, dict[str, dict]] = {}
    with open(iecor / "cognates.csv", encoding="utf-8") as f:
        for r in csv.DictReader(f):
            row = rows.get(r["Form_ID"])
            if row is None:
                continue
            groups.setdefault(r["Cognateset_ID"], {})[DAUGHTERS[row["Language_ID"]]] = row
    concept = {c: next(iter(g.values()))["Parameter_ID"] for c, g in groups.items()}
    return groups, concept, rows


def reconstruct(iecor: Path, out: Path) -> None:
    groups, concept, _ = load_daughters(iecor)
    usable = {c: g for c, g in groups.items() if len(g) >= 2}
    plain_forms, marked_forms, raw_forms = {}, {}, {}
    for c, g in sorted(usable.items()):
        plain_forms[c], marked_forms[c], raw_forms[c] = {}, {}, {}
        for lang, row in g.items():
            segs, marked = tokenise(lang, row["Form"], row["Phonemic_Segments"])
            plain_forms[c][lang], marked_forms[c][lang] = segs, marked
            raw_forms[c][lang] = row["Form"]
    analysis = reconstruct_by_correspondences(marked_forms, TREE, COSTS)
    out.mkdir(parents=True, exist_ok=True)
    with open(out / "reconstruction.jsonl", "w", encoding="utf-8") as f:
        for c in sorted(usable):
            rec = {
                "set": c, "concept": concept[c], "daughters": raw_forms[c],
                "segments": {k: " ".join(v) for k, v in marked_forms[c].items()},
                "majority": reconstruct_proto(plain_forms[c], method="majority", system_name="ipa"),
                "columns": reconstruct_by_columns(marked_forms[c], TREE, COSTS),
                "sets": analysis.proto_forms[c],
                "alignment": {k: v for k, v in analysis.aligned[c].items()},
                "environments": analysis.environments[c],
            }
            f.write(json.dumps(rec, ensure_ascii=False) + "\n")
    corr = analysis.correspondences
    with open(out / "sets.jsonl", "w", encoding="utf-8") as f:
        for gi, g in enumerate(analysis.groups):
            members = [{"values": list(k), "relation": rel, "support": corr[k].support,
                        "environments": dict(corr[k].environments),
                        "sets": sorted({a for a, _ in corr[k].attestations})}
                       for k, rel in [(g.head, "head")] + g.members]
            f.write(json.dumps({"group": gi, "proto": g.proto, "cost": round(g.cost, 3),
                                "support": sum(m["support"] for m in members),
                                "ambiguous": [list(a) for a in g.ambiguous], "members": members},
                               ensure_ascii=False) + "\n")
    stats = {
        "cognate_sets": len(groups), "usable": len(usable),
        "by_daughters": dict(sorted(Counter(len(g) for g in usable.values()).items())),
        "correspondences": len(corr), "recurrent": sum(c.support >= 2 for c in corr.values()),
        "set_groups": len(analysis.groups),
        "recurrent_groups": sum(sum(corr[k].support for k in g.tuples()) >= 2 for g in analysis.groups),
        "relations": dict(Counter(rel for g in analysis.groups for _, rel in g.members)),
        "ambiguous": sum(len(g.ambiguous) for g in analysis.groups),
        "splits": {k: len(v) for k, v in analysis.splits.items()},
        "contrasting_pairs": analysis.contrasts,
        "languages": analysis.languages,
    }
    (out / "stats.json").write_text(json.dumps(stats, ensure_ascii=False, indent=1), encoding="utf-8")
    (out / "splits.json").write_text(json.dumps(analysis.splits, ensure_ascii=False, indent=1), encoding="utf-8")
    print(json.dumps(stats, ensure_ascii=False))


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("step", choices=["reconstruct"])
    ap.add_argument("--iecor", type=Path, default=IECOR)
    ap.add_argument("--out", type=Path, default=OUT)
    ap.add_argument("--drop-particle", action="store_true",
                    help="drop the Romanian infinitive particle a (and reflexive se); a correction "
                         "made after the first scoring, reported separately")
    a = ap.parse_args()
    global DROP_PARTICLE
    DROP_PARTICLE = a.drop_particle
    reconstruct(a.iecor, a.out)


if __name__ == "__main__":
    main()
