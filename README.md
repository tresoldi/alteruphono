# AlteruPhono

AlteruPhono applies sound-change rules written in standard notation
(`p > b / V _ V`) forwards, to simulate change, and backwards, to propose
proto-forms.

**2.0.0** implements AlteruPhono strictly as a C99 sound-change and derivation
engine (`libalteruphono`, `include/alteruphono.h`) on the
[merkmal](https://github.com/tresoldi/merkmal) 1.0 feature library (`cc-by`
profile by default), consumed by a thin C CLI (`alteruphono`), Python
Stable-ABI wrapper (`alteruphono`), R package (`r/`), and WebAssembly adapter
(`web/`), with shared cross-binding golden checks
(`tests/golden/bindings.tsv`) and a `cms-catalogue-v1` consumer/replay bridge
(`alteruphono.cms_bridge`). It covers forward application, verified backward
search, non-local `...` contexts and compound syllable/stress predicates
(`_.open.stressed`), tonogenesis and register-split recovery, trace-licensed
latent backward (`ap_cascade_antecedents_latent` for vanished phonemes and
fused morpheme boundaries), morpheme-boundary-blocked laws
(`AP_LAW_BLOCK_MORPHEME`), probabilistic/optional/sporadic cascades with exact
distribution propagation and Shannon entropy (`ap_cascade_derive_prob`,
`ap_cascade_derive_dist`, `ap_cascade_antecedents_prob`), rule naturalness,
telescoping, and uncertainty diagnostics (`ap_diagnose_rule` / `diagnose_rule`),
cascade regularity audits, relative chronology, and residue law induction.
Multi-language comparative-method reconstruction (extracted from
`alteruphono.comparative`) now lives in the sibling C99 library `historia`.
The design is [docs/v2/DESIGN.md](docs/v2/DESIGN.md); what has been checked,
and how, is in [docs/v2/PARITY.md](docs/v2/PARITY.md) and
[docs/PAPER_EVAL.md](docs/PAPER_EVAL.md). The last Python-only release is
tagged `v1.0.0rc1-simultaneous`; use it to reproduce results made with 1.x.

## What the results mean

- **Rule application is deterministic and says nothing about probability.**
  `forward` applies a rule everywhere its pattern matches, all at once (SPE
  style: contexts are read from the input and never consumed). It does not
  model how likely a change is. A learned, directional model of change
  exists separately (`alteruphono.model`, C scorer `ap_model_*`). Its shape is
  calibrated and its rate is not, and in a pre-registered test it did not
  improve blindrec's reconstruction. See docs/v2/REPORT.md. The engine never
  uses it.
- **`backward` proposes; it does not reconstruct.** It returns every form the
  rule could have come from, under the rule alone, including the unchanged
  form. It knows nothing of other rules, of the tree or of the lexicon. With
  more than 100,000 candidates it raises `OverflowError` instead of building
  them. Its inversion of feature modifiers is weak (1.x's, reproduced): it
  undoes `@1[+voiced]` by removing `voiced` without adding `voiceless`.
- **Features are merkmal's**, restricted to 1.x's label names (the
  `alteruphono-1` projection). For 7,342 of the 7,353 graphemes of 1.x's
  inventory that merkmal resolves, the labels equal 1.x's; the other 11 are
  listed in PARITY.md (one of them, `ʈʂː`, was a 1.x error).
- **`sound_distance` is 1.x's feature-geometry distance**, kept so that
  results that depended on it can be reproduced. It is not a metric, not a
  probability of change, and not evidence of direction. The same holds for
  merkmal's dissimilarities.
- **The speed figures are for this machine and this stream** (catalogue rules
  on catalogue words, mean 8.9 segments): forward is about 130–190× faster
  than 1.x in C and about 25× through the Python API; Python-level rule
  parsing is no faster than 1.x unless the parse is cached. PARITY.md has the
  numbers, including the targets that were missed.

## Documentation

- **[Historical Phonology with AlteruPhono (Handbook)](docs/handbook/README.md)** —
  A 7-chapter linguist-first handbook covering regularity, prosody & non-local
  rules, relative chronology, mergers & reconstruction entropy, optional/sporadic
  changes & lexical strata, morphology & vanished phonemes, and rule diagnostics
  & law induction (all Python examples CI-verified via
  `tests/test_handbook_examples.py`; [docs/guide.md](docs/guide.md) links here)
- **[API Reference](docs/api_reference.md)** — Signatures and descriptions
  for all 2.0 public Python, C99, CLI, and WASM interfaces
- **[Cross-Family Evaluation & Benchmarks](docs/PAPER_EVAL.md)** — Reproducible
  throughput benchmarks and four-family typological validation (Oceanic,
  Niger-Congo, Sino-Tibetan, Indo-European)
- **[2.0 design](docs/v2/DESIGN.md)**, **[parity record](docs/v2/PARITY.md)**,
  the **[closing report](docs/v2/REPORT.md)**,
  and design notes for [merkmal](docs/v2/notes/merkmal.md),
  [regulae](docs/v2/notes/regulae.md), [yvyra](docs/v2/notes/yvyra.md),
  [blindrec](docs/v2/notes/blindrec.md) and [historia](docs/v2/notes/historia.md)

## Installation

2.0 is built from source, next to a merkmal checkout (merkmal 1.0.0 or later;
the build refuses an older one):

```bash
git clone https://github.com/tresoldi/merkmal.git
```

```bash
git clone https://github.com/tresoldi/alteruphono.git
```

```bash
cd alteruphono && pip install -e ".[dev]"
```

`pip install .` (not editable) works the same way. `AP_MERKMAL_SOURCE_DIR`
points the build at another merkmal tree. The build mirrors merkmal's sources
into `build/merkmal-sources/` and compiles them from there. The extension
embeds merkmal's CC-BY-4.0 data only (its `cc-by` profile); P-base and PHOIBLE
are left out. Requires Python 3.12+ and a C99 compiler; no runtime
dependencies. `scripts/check_pip_install.sh` installs a fresh clone four ways
(beside merkmal, through `AP_MERKMAL_SOURCE_DIR`, editable, and
`python setup.py build_ext --inplace`) in throwaway venvs, and tests each.

`alteruphono.version_info()` says what was installed, for the provenance of
stored results: alteruphono's version and ABI, the commit the extension was
built from (`-dirty` if tracked files had uncommitted changes; `None` for a
build outside a git checkout), merkmal's version, data profile, behavior
version and the SHA-256 of its semantic fingerprint of the `descriptive`
system. The C counterpart is `ap_build_info_get()`; a CMake build records a
commit only if configured with `-DAP_GIT_COMMIT=...`.

```python
>>> alteruphono.version_info()
{'alteruphono': '2.0.0', 'abi': 1, 'git_commit': '875b482…', 'merkmal': '1.0.0',
 'merkmal_data_profile': 'cc-by', 'merkmal_system': 'descriptive',
 'merkmal_behavior_version': '10', 'merkmal_fingerprint': '339fdc03…'}
```

The C library and its checks:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build && (cd build && ctest)
```

```bash
scripts/check.sh --full
```

## Quick Start

### Python API

```python
import alteruphono

# Parse a rule and a sequence
rule = alteruphono.parse_rule("p > b / V _ V")
seq  = alteruphono.parse_sequence("# a p a #")

# Apply forward (simulate evolution)
result = alteruphono.forward(seq, rule)
print(" ".join(str(e) for e in result))
# → # a b a #

# Apply backward (reconstruct proto-forms)
daughter = alteruphono.parse_sequence("# a b a #")
protos = alteruphono.backward(daughter, rule)
for proto in protos:
    print(" ".join(str(e) for e in proto))
# → # a b a #
# → # a p a #
```

### Derivations: laws, chronology and the regularity test

`alteruphono.derivation` makes a reconstruction executable: laws with their provenance,
ordered cascades, verified backward search and a regularity audit
([docs/ROADMAP.md](docs/ROADMAP.md)). The laws below are illustrative.

```python
from alteruphono.derivation import Cascade, check, reconstruct

west = (Cascade("West").add("p > b / V _ V", id="lenition", source="handbook", locus="§12")
                       .add("u > o / _ #", id="final-u"))
east = Cascade("East")

print(check("l u p u", west, "l u b o").explain())
# *l u p u  (West)
#   > l u b u   [lenition]
#   > l u b o   [final-u]
#   = l u b o: regular

r = reconstruct({"West": "l u b o", "East": "l u p u"}, {"West": west, "East": east})
print(r.forms)   # proto-forms that derive every reflex: (('l', 'u', 'p', 'u'),)
```

`audit(protos, cascades, reflexes)` runs the test over a whole cognate table. It reports
regular rates per daughter, the cognate sets each law changed, laws that changed nothing,
and the residue correspondences that no law accounts for.

`infer_chronology(cascade, protos, reflexes)` asks the evidence for the relative chronology
instead of assuming it. It scores every order of the cascade's laws by the number of
regular reflexes (exhaustively up to 8 laws, by seeded local search beyond). For each pair
of laws it reports whether one order is *established*: the best order with A before B
explains more cognate sets than any order with B before A. The margin, the sets that decide
it, and the interaction (feeding, bleeding, counterfeeding, counterbleeding) come with it.

```python
from alteruphono.chronology import infer_chronology

west = (Cascade("West").add("p p > p", id="degemination")
                       .add("p > b / V _ V", id="voicing").add("u > o / _ #", id="final-u"))
protos = {"cup": "k u p p a", "wolf": "l u p u", "rope": "r u p p a"}
reflexes = {"cup": "k u p a", "wolf": "l u b o", "rope": "r u p a"}
print(infer_chronology(west, protos, reflexes).summary())
# West: given order 1/3 regular; best 3/3 (3 optimal of 6 orders)
#   best order: voicing > degemination > final-u
#   voicing before degemination: established by 2 set(s) (cup, rope); counterfeeding  [contradicts the given order]
#   undetermined: degemination / final-u; voicing / final-u
```

A pair with no deciding set stays *undetermined*; nothing is inferred from silence.

`induce_laws(cascade, protos, reflexes)` proposes laws for the residue a daughter's cascade
leaves. It splits the cognate sets into training and held-out sets (seeded). It builds
candidates from the training residue only: environments are generalised over the observed
neighbours, the word boundary and the sound classes, whose members come from merkmal
features. It ranks the candidates on training and scores each once on the held-out sets:
sets gained, sets broken, residue removed and created. Environments that the training data
cannot tell apart are counted as ties, not resolved silently. An optional change model
reports the direction separately, outside the ranking.

```python
from alteruphono.induction import induce_laws

# PROTOS, REFLEXES: the 12-set table of tests/test_induction.py, whose reflexes come
# from "p > b / V _ V" and "u > o / _ #"; the cascade given lacks the first law.
ind = induce_laws(Cascade("West").add("u > o / _ #"), PROTOS, REFLEXES, seed=1)
print(ind.summary())
# West: 2/8 training and 1/4 held-out sets regular; 81 candidate laws examined
#   p > b / V _   [p : b, from 6 set(s); 3 environments tie on training]
#     training: 6 gained, 0 broken of 8; residue -6 +0
#     held-out: 3 gained, 0 broken of 4; residue -3 +0
#   ...
```

Here the data cannot choose between `V _` and `V _ V`: no set has a *p* after a vowel and
before a consonant. The tie says so.

`compare_hypotheses([Hypothesis(...), Hypothesis(...)], reflexes)` audits rival
reconstructions on the same table. A hypothesis is its proto-forms plus its cascades. The
comparison reports the reflexes and whole sets each hypothesis explains, which ones only
some of them explain, and which none explains. Reflexes a hypothesis does not reach are
kept apart from those it derives irregularly. For every law, it gives the reflexes that
need it (they become irregular when that law alone is removed) and the laws nothing needs.
It does not declare a winner.

`alteruphono.interchange` writes all of these as versioned, content-addressed JSON
records, specified in [docs/INTERCHANGE.md](docs/INTERCHANGE.md). Each record carries the
code pins, the class pack's digest and the input digests. Its reflex table is labelled a
proposal whose grouping into sets is part of the hypothesis. Every record has the
`not_for_claim` watermark, and `validate(record)` checks the contract.

```
4 cognate sets, 7 reflexes
A (lenition): 7/7 reflexes, 4/4 sets regular; 1 law, 1 needed
B (devoicing): 5/7 reflexes, 2/4 sets regular; 2 laws, 1 needed
  explained by all: 5
  explained by only A: 2  (s3/East, s4/West)
  B: not reached (no proto-form or no cascade): s4/West
  B: not needed by any reflex: debuccalisation (West)
```

### Command Line

```bash
# Forward application
alteruphono forward "p > b / V _ V" "# a p a #"
# → # a b a #

# Backward reconstruction
alteruphono backward "p > b" "# a b a #"
# → # a b a #
# → # a p a #

# Inspect features
alteruphono features p
# → Grapheme: p
# → Partial: False
# → Features: bilabial, consonant, stop, voiceless

# JSON output
alteruphono --json forward "p > b / V _ V" "# a p a #"
# → {"rule": "p > b / V _ V", "input": "# a p a #", "output": "# a b a #"}
```

## Rule Notation

Rules follow the standard linguistic notation `ante > post / context`:

| Syntax | Meaning | Example |
|--------|---------|---------|
| `p > b` | p becomes b | Unconditional voicing |
| `p > b / V _ V` | p becomes b between vowels | Intervocalic voicing |
| `C > :null: / _ #` | Delete consonant before word boundary | Final consonant deletion |
| `C+ > :null: / _ #` | Delete consonant cluster before boundary | Cluster deletion |
| `C? V > :null: @2` | Optional consonant before vowel | Quantified pattern |
| `p\|b > f` | p or b becomes f | Choice in ante |
| `{p\|b} > {f\|v}` | p↔f, b↔v correspondence | Set correspondence |
| `C N > @1 / _ #` | Drop nasal, keep consonant | Back-reference (`@1` = matched C) |
| `C > @1[+voiced]` | Voice the matched consonant | Feature modifier |

### Key elements

- `#` — word boundary
- `_` — focus position in context
- `:null:` — deletion
- `@1`, `@2`, ... — back-references to matched positions (1-indexed)
- `@1[+voiced]` — back-reference with feature modification
- `p|b` — choice (match either)
- `{p|b}` — correspondence set
- `C+` — one or more consonants (quantifier)
- `V?` — zero or one vowel (quantifier)
- `_.onset`, `_.nucleus`, `_.coda` — syllable position conditions
- `V`, `C`, `N`, `S`, `L`, `K` — sound classes (loaded from TSV data)
- `>` or `→` — rule operator (`->` also accepted)

## Core API

All types are frozen dataclasses. Sequences are tuples.

### Types

```python
from alteruphono import Sound, Boundary, Rule, MatchResult

# Phonological primitives
Sound(grapheme="p", features=frozenset({"consonant", "voiceless", ...}), partial=False)
Boundary(marker="#")

# A parsed rule
Rule(source="p > b", ante=(...), post=(...))

# Match result
MatchResult(matched=True, bindings=(...))
```

### Token types (rule pattern elements)

```python
from alteruphono import (
    SegmentToken,      # Concrete sound
    BoundaryToken,     # Word boundary (#)
    BackRefToken,      # Back-reference (@1, @2)
    EmptyToken,        # Deletion (:null:)
    ChoiceToken,       # Alternatives (p|b)
    SetToken,          # Correspondence set ({p|b})
    FocusToken,        # Focus position (_)
    QuantifiedToken,   # Quantifier (C+, V?)
    SyllableCondToken, # Syllable condition (_.onset)
)
```

### Functions

```python
import alteruphono

# Parsing
rule = alteruphono.parse_rule("p > b / V _ V")
seq  = alteruphono.parse_sequence("# a p a #")

# Matching
result = alteruphono.match_pattern(seq, rule.ante)
# → MatchResult(matched=True/False, bindings=(...))

# Forward application (simulation)
output = alteruphono.forward(seq, rule)

# Backward reconstruction
protos = alteruphono.backward(seq, rule)
# → list of possible proto-form tuples
```

## Feature Systems

2.0 has one built-in system, `ipa`: 1.x's label names and categories (`voiced`,
`bilabial`, `stop`, …; `features/vocabulary.py`), with values from merkmal's
`descriptive` system. 1.x's own `tresoldi` and `distinctive` tables are gone:
every feature value now comes from merkmal.

```python
from alteruphono.features import sound, get_system, list_systems

list_systems()   # → ['ipa']

s = sound("a")
print(s.features)  # → frozenset({'vowel', 'open', 'front', 'unrounded'})

v = sound("V")     # sound classes give partial sounds
print(v.partial, v.features)  # → True frozenset({'vowel'})
```

Lookups are exact over 1.x's grapheme inventory (`resources/graphemes_1x.txt`),
as in 1.x: a grapheme outside it has no features. Sound classes are the pack in
`resources/classes.tsv` (a class is a conjunction of features; `-stop` excludes
stops).

### Feature Geometry

The feature geometry tree (`alteruphono.features.geometry`) implements the
Clements & Hume (1995) hierarchical model of phonological features:

```
Root
├── Laryngeal (voice, spread glottis, constricted glottis, breathy, creaky)
├── Manner (sonorant, continuant, nasal, lateral, strident, ...)
├── Place
│   ├── Labial (round)
│   ├── Coronal (anterior, distributed)
│   ├── Dorsal (high, low, back)
│   ├── Pharyngeal
│   └── Glottal
├── TongueRoot (ATR)
└── Prosodic (long, nasalized, stress, ...)
```

The tree provides 1.x's feature distance and weighted sound distance, kept in
2.0 for reproducibility (DESIGN D3). It is not a metric.

### Custom feature systems

An object satisfying the `FeatureSystem` protocol can still be registered with
`alteruphono.features.register`; it serves the Python-level code
(`match_pattern`, prosody, comparative analysis). `forward` and `backward` run
in the C engine on `ipa` only.

## Sound Change Engine

For ordered rule application and change tracking:

```python
from alteruphono.engine import SoundChangeEngine, CategoricalRule, GradientRule, RuleSet
from alteruphono.parser import parse_sequence

# Build a rule set
rs = RuleSet(name="Grimm's Law")
rs.add(CategoricalRule(source="p > f", name="p→f"))
rs.add(CategoricalRule(source="t > θ", name="t→θ"))
rs.add(CategoricalRule(source="k > x", name="k→x"))

# Apply
engine = SoundChangeEngine()
seq = parse_sequence("# p a t e r #")
result = engine.apply_ruleset(seq, rs)
print(" ".join(str(e) for e in result))
# → # f a θ e r #

# Track each step
trajectory = engine.apply_with_trajectory(seq, rs)
for step in trajectory.steps:
    if step.changed:
        print(f"{step.rule_name}: {step.input_str} → {step.output_str}")
```

### Gradient rules

```python
from alteruphono.engine import GradientRule, apply_gradient

# Full-strength application
rule = GradientRule(source="p > b", strength=1.0, name="voicing")

# Or use the function directly
result = apply_gradient(seq, "p > b", strength=1.0)
```

## Cascades, Morpheme-Boundary Blocking, and Latent Antecedents

Ordered sound-law cascades, regularity audits, relative chronology,
morpheme-boundary blocking (`block_morpheme=True` / `AP_LAW_BLOCK_MORPHEME`),
and trace-licensed latent backward (`allow_latents=True` /
`ap_cascade_antecedents_latent`) all execute in the C99 core:

```python
from alteruphono.derivation import Cascade, audit
from alteruphono.chronology import infer_chronology

# PIE laryngeals: vanished segments recovered strictly where an earlier law licenses them
pie = (
    Cascade("PIE")
    .add("e > a / h₂ _", id="h2-color")
    .add("e > o / h₃ _", id="h3-color")
    .add("V > @1[+long] / _ h₁|h₂|h₃ C", id="comp-len")
    .add("h₁|h₂|h₃ > :null:", id="loss")
)
pie.derive("h₂ e k").output                                    # ('a', 'k')
pie.antecedents("a k", allow_latents=True, max_latents=1).forms  # includes ('h₂', 'e', 'k')

# Morphology-blocked voicing + later boundary fusion
morph = (
    Cascade("Romance")
    .add("p > b / V _ V", id="voicing", block_morpheme=True)
    .add("+ > :null:", id="fusion")
)
morph.derive("r e + p u t a").output                           # ('r', 'e', 'p', 'u', 't', 'a')
morph.antecedents("r e p u t a", allow_latents=True).forms     # recovers ('r', 'e', '+', 'p', 'u', 't', 'a')
```

Multi-language comparative reconstruction (correspondence algebra, phylogeny,
and rival-history inference) lives in the sibling C99 library `historia`.

## Prosody

Syllabification and prosodic structure:

```python
from alteruphono.prosody import syllabify, Syllable, ProsodicWord
from alteruphono.features import sound

sounds = tuple(sound(g) for g in ["p", "a", "t", "a"])
word = syllabify(sounds)

print(f"Syllables: {len(word)}")  # → 2
for syl in word.syllables:
    print(f"  onset={syl.onset} nucleus={syl.nucleus} coda={syl.coda}")
```

## CLI Reference

```
alteruphono [--json] [--version] <command> [args]
```

| Command | Description | Example |
|---------|-------------|---------|
| `forward` | Apply rule forward | `alteruphono forward "p > b" "# a p a #"` |
| `backward` | Reconstruct proto-forms | `alteruphono backward "p > b" "# a b a #"` |
| `features` | Show features for a grapheme | `alteruphono features p [--system tresoldi]` |
| `systems` | List feature systems | `alteruphono systems` |
| `validate` | Validate a rule | `alteruphono validate "p > b / V _ V"` |
| `apply-file` | Apply rules from TSV file | `alteruphono apply-file rules.tsv "# a p a #"` |

All commands support `--json` for machine-readable output.

## Resources

| File | Records | Contents |
|------|---------|----------|
| `sound_changes.tsv` | 801 | ID, RULE, WEIGHT, TEST_ANTE, TEST_POST (test pairs apply inside `# … #`) |
| `classes.tsv` | 20 | SOUND_CLASS, DESCRIPTION, FEATURES |
| `graphemes_1x.txt` | 7,356 | 1.x's grapheme inventory, one per line, in 1.x order |

```python
from alteruphono.resources import load_sound_changes, load_classes, load_graphemes
```

1.x's `sounds.tsv` (grapheme → feature description) and `features.tsv` were
its feature tables and are gone, with `load_sounds` and `load_features`.

## Architecture

```
include/alteruphono.h        # the C API (ap_*): contexts, segments, rules, forward, backward
src/                         # the C99 engine: parser, matcher, forward, backward, syllabifier
src/generated/compat1x.c     # 1.x vocabulary, class pack, grapheme inventory (scripts/gen_compat1x.py)
python/_native.c             # CPython extension alteruphono._native (abi3, Python >= 3.12)
alteruphono/                 # the 1.x Python API, on the engine (_core.py is the bridge)
tests/c/, fuzz/              # C tests and libFuzzer targets (scripts/check.sh)
tests/parity/                # differential harness against 1.x
bench/                       # speed benchmarks (C and Python API)
docs/v2/                     # design, parity record, design notes for the other libraries
```

C conventions follow regulae: one public header, `ap_status` returns,
caller-owned diagnoses, no global mutable state, one thread per context
(`ap_context_clone` for another thread), `-Werror` and sanitizer builds in
`scripts/check.sh`.

## Citation

```bibtex
@software{tresoldi2026alteruphono,
  author  = {Tresoldi, Tiago},
  title   = {AlteruPhono: Phonological Sound Change Modeling},
  year    = {2026},
  url     = {https://github.com/tresoldi/alteruphono}
}
```

## License

MIT. See [LICENSE](LICENSE).
