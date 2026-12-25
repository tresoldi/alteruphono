"""Synthetic families on deep, unbalanced trees, with proto-forms we own.

probatio found the correspondence-set reconstruction long on inferred trees
of depth 10 to 13. Romance (six daughters) cannot show what depth does, and
probatio's gold is not ours to read. This generator makes families whose
true tree is a caterpillar backbone of 10 to 13 internal nodes with small
clades hanging off it (15 to 30 leaves), and whose proto-forms are known, so
that the depth effect can be measured against a gold that nobody else holds.

Everything is drawn from ``random.Random(seed)``; nothing is read from any
data set. The parameters below were fixed before any reconstruction was run
on the output, and are the same for every seed (the diagnosis reads the
development seeds, the pre-registered scoring the evaluation seeds).

What evolves along each branch (the probabilities scale with the branch's
length, and each lineage has its own rate, so that distance trees err as
they do on real data):

* regular substitutions: an unconditioned change of x to y from a fixed list
  of natural changes, applied to every word of the lineage;
* sporadic losses: one segment of one word (a word-final vowel twice as
  likely as any other segment);
* minority material, gained and inherited by the clade below the branch,
  with ``+`` written at its boundary: a suffix from a small set of
  morphemes, a compound member (a new random morpheme), or a reduplicated
  first syllable. These are innovations: the gold never has them.

Two regimes share the tree and the lexicon of a seed: ``loss`` (sporadic
losses about eight times as frequent as gains of material) and ``gain``
(losses a third as frequent, gains three times as frequent), so that the
material a minority of the leaves has is mostly inherited in one and mostly
gained in the other. Which is closer to a real family is not known here.

A leaf lacks a word with probability 0.15 (replacement, not modelled
further); a set is kept when at least two leaves have it. Each reflex
segment carries its origin: the index of the proto-segment it continues, or
None if it was gained. The reconstruction reads the forms with ``+``
removed; the origins are read only by the diagnosis and the scorer.

The wide sparse family (``make_wide_sparse_family``, method version 4) is
the gain regime with a leaf lacking a word with probability 0.7.

    PYTHONPATH=. python3 scripts/bench/reconstruction/deep_families.py --seed 1 --show
"""

from __future__ import annotations

import argparse
import random
from dataclasses import dataclass, field

CONSONANTS = ["p", "t", "k", "b", "d", "g", "m", "n", "s", "l", "r", "h", "w", "j", "f", "v"]
VOWELS = ["a", "e", "i", "o", "u"]
# natural unconditioned changes, x to y; y may be the gap ("") for h and w
CHANGES = [
    ("p", "f"), ("b", "v"), ("t", "s"), ("k", "h"), ("h", ""), ("d", "r"), ("g", "k"),
    ("s", "h"), ("l", "r"), ("w", "v"), ("v", "w"), ("f", "h"), ("m", "n"), ("j", "i"),
    ("e", "i"), ("o", "u"), ("a", "e"), ("u", "o"), ("i", "e"), ("n", "l"), ("r", "l"),
]
SUFFIXES = [["n", "a"], ["k", "i"], ["r", "u", "a"], ["t", "e"], ["m", "o"], ["s", "i", "a"]]

WORDS = 150
LEAVES = (15, 30)
BACKBONE = (10, 13)
P_MISSING = 0.15
# two regimes: "loss" (sporadic losses about eight times as frequent as gains of
# material) and "gain" (losses a third as frequent, gains three times as frequent),
# so that minority material is mostly inherited in one and mostly gained in the other
RATES = {
    "loss": {"change": 0.35, "loss": 0.035, "suffix": 0.010, "compound": 0.008, "redup": 0.004},
    "gain": {"change": 0.35, "loss": 0.035 / 3, "suffix": 0.030, "compound": 0.024,
             "redup": 0.012},
}


@dataclass
class Seg:
    s: str
    origin: int | None  # index of the proto-segment continued, None if gained
    boundary: bool = False  # a "+" before this segment
    event: int = 0  # for a gained segment, the gain event that made it (0: inherited)


@dataclass
class Family:
    seed: int
    regime: str
    tree: tuple
    depth: int
    proto: dict[str, list[str]]
    reflexes: dict[str, dict[str, list[Seg]]] = field(default_factory=dict)

    def forms(self, boundaries: bool = False) -> dict[str, dict[str, list[str]]]:
        """Set -> language -> segments (``+`` written only if ``boundaries``)."""
        out = {}
        for c, g in self.reflexes.items():
            out[c] = {}
            for lang, segs in g.items():
                f = []
                for x in segs:
                    if boundaries and x.boundary and f:
                        f.append("+")
                    f.append(x.s)
                out[c][lang] = f
        return out


def _morpheme(rng: random.Random, n: int) -> list[str]:
    out = []
    while len(out) < n:
        out.append(rng.choice(CONSONANTS))
        if len(out) < n:
            out.append(rng.choice(VOWELS))
    return out


def _word(rng: random.Random) -> list[str]:
    w = []
    for _ in range(rng.choice((2, 2, 3))):
        w += [rng.choice(CONSONANTS), rng.choice(VOWELS)]
        if rng.random() < 0.2:
            w.append(rng.choice(["n", "s", "r", "l", "k"]))
    return w


def _subtree(rng: random.Random, names: list[str]):
    if len(names) == 1:
        return names[0]
    k = rng.randint(1, len(names) - 1)
    return (_subtree(rng, names[:k]), _subtree(rng, names[k:]))


def _depth(t) -> int:
    return 0 if isinstance(t, str) else 1 + max(_depth(c) for c in t)


def make_tree(rng: random.Random) -> tuple:
    """A caterpillar backbone with small clades (1 to 3 leaves) hanging off it."""
    n = rng.randint(*LEAVES)
    d = rng.randint(*BACKBONE)
    d = min(d, n - 1)
    sizes = [1] * d
    for _ in range(n - 1 - d):
        i = rng.randrange(d)
        if sizes[i] < 3:
            sizes[i] += 1
        else:
            j = min(range(d), key=lambda k: sizes[k])
            sizes[j] += 1
    names = [f"L{i:02d}" for i in range(1, n + 1)]
    rng.shuffle(names)
    pos = 0
    sides = []
    for k in sizes:
        sides.append(_subtree(rng, sorted(names[pos:pos + k])))
        pos += k
    node = names[pos]
    for side in reversed(sides):
        node = (side, node) if rng.random() < 0.5 else (node, side)
    return node


_EVENTS = [0]


def _event() -> int:
    _EVENTS[0] += 1
    return _EVENTS[0]


def _evolve(rng: random.Random, words: dict[str, list[Seg]], length: float, rate: dict) -> dict:
    words = {c: [Seg(x.s, x.origin, x.boundary, x.event) for x in w] for c, w in words.items()}
    # regular changes: every word of the lineage
    n_changes = sum(rng.random() < rate["change"] * length for _ in range(3))
    for _ in range(n_changes):
        x, y = rng.choice(CHANGES)
        for c, w in words.items():
            new = []
            for seg in w:
                if seg.s == x:
                    if y:
                        new.append(Seg(y, seg.origin, seg.boundary, seg.event))
                    elif new or len(w) >= 3:
                        continue
                    else:
                        new.append(seg)
                else:
                    new.append(seg)
            words[c] = new if len(new) >= 2 else w
    for c, w in words.items():
        if len(w) >= 3 and rng.random() < rate["loss"] * length * len(w):
            i = len(w) - 1 if (w[-1].s in VOWELS and rng.random() < 0.4) else rng.randrange(len(w))
            w = w[:i] + w[i + 1:]
            if w and i < len(w) and words[c][i].boundary:
                w[i] = Seg(w[i].s, w[i].origin, True, w[i].event)
        r = rng.random()
        if r < rate["suffix"] * length:
            e = _event()
            w = w + [Seg(s, None, k == 0, e) for k, s in enumerate(rng.choice(SUFFIXES))]
        elif r < (rate["suffix"] + rate["compound"]) * length:
            e = _event()
            w = w + [Seg(s, None, k == 0, e)
                     for k, s in enumerate(_morpheme(rng, rng.randint(3, 5)))]
        elif r < (rate["suffix"] + rate["compound"] + rate["redup"]) * length and len(w) >= 2:
            e = _event()
            first = [Seg(w[0].s, None, False, e), Seg(w[1].s, None, False, e)]
            w = first + [Seg(w[0].s, w[0].origin, True, w[0].event)] + w[1:]
        words[c] = w
    return words


def make_family(seed: int, regime: str = "loss", p_missing: float = P_MISSING) -> Family:
    rate = RATES[regime]
    rng = random.Random(seed)
    _EVENTS[0] = 0
    tree = make_tree(rng)
    proto = {f"s{i:03d}": _word(rng) for i in range(WORDS)}
    leaves: dict[str, dict[str, list[Seg]]] = {}

    def walk(node, words):
        if isinstance(node, str):
            leaves[node] = words
            return
        for child in node:
            # each branch its own length and rate (rate heterogeneity)
            length = rng.uniform(0.3, 1.2) * rng.choice((0.6, 1.0, 1.0, 1.6))
            walk(child, _evolve(rng, words, length, rate))

    start = {c: [Seg(s, i) for i, s in enumerate(w)] for c, w in proto.items()}
    walk(tree, start)
    fam = Family(seed, regime, tree, _depth(tree), proto)
    for c in proto:
        g = {lang: leaves[lang][c] for lang in sorted(leaves) if rng.random() >= p_missing}
        if len(g) >= 2:
            fam.reflexes[c] = g
    fam.proto = {c: proto[c] for c in fam.reflexes}
    return fam


WIDE_MISSING = 0.7


def make_wide_sparse_family(seed: int) -> Family:
    """The wide sparse family (docs/v2/bench/gapfree-prereg.md §4, v4-results.md):
    the deep generator, its tree (15 to 30 leaves, a backbone of 10 to 13
    nodes), its 150 words and the gain regime's rates, except that a leaf
    lacks a word with probability 0.7, so that many sets have a few of many
    languages and their correspondences recur in fuller sets with gained
    material. Sets with at least two leaves are kept. Fixed before any
    reconstruction was run on it."""
    fam = make_family(seed, "gain", WIDE_MISSING)
    fam.regime = "wide-sparse"
    return fam


SPARSE_LEAVES = 6
SPARSE_WORDS = 400
SPARSE_MISSING = 0.6


def make_sparse_family(seed: int) -> Family:
    """The pooling case (docs/v2/bench/v3-prereg.md §6): six leaves on a random
    binary tree, 400 words, the loss regime's rates of change and loss, no gains
    of material, and a leaf lacking a word with probability 0.6, so that most
    sets have two or three daughters and their correspondences recur in fuller
    sets. Sets with at least two leaves are kept."""
    rate = dict(RATES["loss"], suffix=0.0, compound=0.0, redup=0.0)
    rng = random.Random(seed)
    _EVENTS[0] = 0
    names = [f"L{i:02d}" for i in range(1, SPARSE_LEAVES + 1)]
    tree = _subtree(rng, names)
    proto = {f"s{i:03d}": _word(rng) for i in range(SPARSE_WORDS)}
    leaves: dict[str, dict[str, list[Seg]]] = {}

    def walk(node, words):
        if isinstance(node, str):
            leaves[node] = words
            return
        for child in node:
            length = rng.uniform(0.3, 1.2) * rng.choice((0.6, 1.0, 1.0, 1.6))
            walk(child, _evolve(rng, words, length, rate))

    walk(tree, {c: [Seg(x, i) for i, x in enumerate(w)] for c, w in proto.items()})
    fam = Family(seed, "sparse", tree, _depth(tree), proto)
    for c in proto:
        g = {lang: leaves[lang][c] for lang in sorted(leaves) if rng.random() >= SPARSE_MISSING}
        if len(g) >= 2:
            fam.reflexes[c] = g
    fam.proto = {c: proto[c] for c in fam.reflexes}
    return fam


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--regime", choices=[*sorted(RATES), "sparse", "wide-sparse"], default="loss")
    ap.add_argument("--show", action="store_true")
    a = ap.parse_args()
    if a.regime == "sparse":
        fam = make_sparse_family(a.seed)
    elif a.regime == "wide-sparse":
        fam = make_wide_sparse_family(a.seed)
    else:
        fam = make_family(a.seed, a.regime)
    print(f"seed {a.seed}: {len(fam.reflexes)} sets, depth {fam.depth}, tree {fam.tree}")
    if a.show:
        for c in list(fam.reflexes)[:3]:
            print(c, " ".join(fam.proto[c]))
            for lang, f in fam.forms(boundaries=True)[c].items():
                print("   ", lang, " ".join(f))


if __name__ == "__main__":
    main()
