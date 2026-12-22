"""Write synthetic families for the induction benchmark (INDUCTION-PLAN.md I0b).

A family is a simulated proto-lexicon (blindrec's ``synth4.Simulator4``) and an
ordered list of candidate laws drawn from blindrec's change mixture
(``changegen.sample_mixture``: Index Diachronica rules and rules generated
from its change model). ``run.py`` later keeps the laws that parse in
alteruphono 2.0 and do work, as the family's true cascade.

Run from blindrec's directory, with Index Diachronica fetched locally
(``scripts/fetch_data.sh``; CC BY-NC-SA, never committed). The output holds
Index Diachronica rules verbatim, so it goes to ``bench/induction/out/``,
which git ignores:

    cd prototypes/blind-reconstruction
    python <alteruphono>/scripts/bench/induction/make_families.py dev  \\
        <alteruphono>/bench/induction/out/families-dev.jsonl

Splits: ``dev`` uses seeds 1-200, ``eval`` seeds 10001-10200. They never
overlap; tuning is done on ``dev`` only.
"""

from __future__ import annotations

import json
import random
import sys
from pathlib import Path

sys.path.insert(0, str(Path.cwd()))

from blindrec import changegen, synth4  # noqa: E402

SEEDS = {"dev": range(1, 201), "eval": range(10001, 10201)}
N_LAWS = 30  # candidates per family; run.py keeps the first that work


def main(split: str, out: str, count: int = 60) -> None:
    rules = changegen.load_rules()
    model = changegen.ChangeModel().fit(rules)
    with open(out, "w", encoding="utf-8") as fh:
        for seed in list(SEEDS[split])[:count]:
            sim = synth4.Simulator4(synth4.Params4(seed=seed))
            lang = sim.proto("P", paradigms=False)
            words = [" ".join(w.segs) for w in lang.words()]
            cons, vows = sim.current_inventory(lang)
            rng = random.Random(seed)
            laws = []
            for _ in range(N_LAWS):
                rule, prov = changegen.sample_mixture(rng, cons, vows, 0.5, model=model, rules=rules)
                laws.append({"rule": rule, "source": "ID" if prov.startswith("ID") else "gen"})
            fh.write(json.dumps({"split": split, "seed": seed, "words": words, "laws": laws},
                                ensure_ascii=False) + "\n")


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2], *(int(a) for a in sys.argv[3:4]))
