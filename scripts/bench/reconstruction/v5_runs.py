"""Pre-registered fresh-seed evaluation for method version 5 (docs/v2/bench/v5-prereg.md).

Fresh seeds 5001..5010 (never previously generated or scored):
  - sparse pooling (make_sparse_family, true & UPGMA)
  - wide sparse (make_wide_sparse_family, true & UPGMA)
  - deep loss & deep gain (make_family, true, UPGMA & star)

Usage:
  PYTHONPATH=.:scripts/bench/reconstruction python3 scripts/bench/reconstruction/v5_runs.py
"""

from __future__ import annotations

import json
import random
import warnings
from pathlib import Path

from deep_families import make_family, make_sparse_family, make_wide_sparse_family

from alteruphono.comparative.blind import form_distance, infer_tree
from alteruphono.comparative.correspondence import (
    ChangeCosts,
    TreeShapeWarning,
    reconstruct_by_columns,
    reconstruct_by_correspondences,
    versioned,
)

SEEDS = list(range(5001, 5011))
N_BOOT = 10000
BOOT_SEED = 20261226


def paired_ci(xs: list[float], ys: list[float]) -> tuple[float, float, float]:
    diffs = [x - y for x, y in zip(xs, ys, strict=True)]
    n = len(diffs)
    mean = sum(diffs) / n
    rng = random.Random(BOOT_SEED)
    samples = sorted(sum(diffs[rng.randrange(n)] for _ in range(n)) / n for _ in range(N_BOOT))
    return mean, samples[int(0.025 * N_BOOT)], samples[int(0.975 * N_BOOT)]


def eval_corpus(name: str, families: list, trees: tuple[str, ...]) -> dict:
    base = ChangeCosts(system_name="ipa")
    configs = {
        "v4": versioned(base, 4),
        "v5-pool": ChangeCosts(
            system_name="ipa",
            presence="counted",
            members="gap-free",
            pooling="recurrent",
            align="linear",
        ),
        "v5": versioned(base, 5),
        "v5-blocks": ChangeCosts(
            system_name="ipa",
            presence="counted-blocks",
            members="gap-free",
            pooling="recurrent",
            align="affine",
        ),
        "v5-langs": ChangeCosts(
            system_name="ipa",
            presence="counted-languages",
            members="gap-free",
            pooling="recurrent",
            align="affine",
        ),
    }
    out: dict = {"corpus": name, "seeds": SEEDS, "trees": {}}
    with warnings.catch_warnings():
        warnings.simplefilter("ignore", TreeShapeWarning)
        for tkind in trees:
            scores: dict[str, list[float]] = {k: [] for k in (*configs, "cols-v4", "cols-v5")}
            for fam in families:
                forms = fam.forms()
                if tkind == "true":
                    tree = fam.tree
                elif tkind == "upgma":
                    tree = infer_tree(forms, method="upgma", distance="ned")
                else:
                    tree = infer_tree(forms, method="star")
                analyses = {
                    k: reconstruct_by_correspondences(forms, tree, cfg, plain=True, on_error="record")
                    for k, cfg in configs.items()
                }
                for gid, g in forms.items():
                    gold = fam.proto[gid]
                    for k, an in analyses.items():
                        pred = an.proto_forms.get(gid, [])
                        scores[k].append(form_distance(pred, gold))
                    for ck, cfg in (("cols-v4", configs["v4"]), ("cols-v5", configs["v5"])):
                        try:
                            pred = reconstruct_by_columns(g, tree, cfg, plain=True)
                        except ValueError:
                            pred = []
                        scores[ck].append(form_distance(pred, gold))
            n = len(scores["v4"])
            means = {k: round(sum(v) / n, 6) for k, v in scores.items()}
            diffs = {}
            for a, b in (
                ("v5-pool", "v4"),
                ("v5-pool", "cols-v4"),
                ("v5", "v4"),
                ("v5", "cols-v5"),
                ("v5-blocks", "v4"),
                ("v5-langs", "v4"),
            ):
                m, lo, hi = paired_ci(scores[a], scores[b])
                diffs[f"{a} - {b}"] = [round(m, 6), round(lo, 6), round(hi, 6)]
            out["trees"][tkind] = {"sets": n, "means": means, "diffs": diffs}
            print(f"[{name} | {tkind} | n={n}] means={means}")
            for k, (m, lo, hi) in diffs.items():
                print(f"   D({k}) = {m:+.4f} [{lo:+.4f}, {hi:+.4f}]")
    return out


def main() -> None:
    results = {
        "sparse": eval_corpus("sparse", [make_sparse_family(s) for s in SEEDS], ("true", "upgma")),
        "wide_sparse": eval_corpus(
            "wide-sparse", [make_wide_sparse_family(s) for s in SEEDS], ("true", "upgma")
        ),
        "deep_loss": eval_corpus(
            "deep-loss", [make_family(s, "loss") for s in SEEDS], ("true", "upgma", "star")
        ),
        "deep_gain": eval_corpus(
            "deep-gain", [make_family(s, "gain") for s in SEEDS], ("true", "upgma", "star")
        ),
    }
    out_path = Path("docs/v2/bench/v5-results.json")
    out_path.write_text(json.dumps(results, indent=2) + "\n", encoding="utf-8")
    print(f"Wrote {out_path}")


if __name__ == "__main__":
    main()
