# AlteruPhono API Reference

Signatures and brief descriptions for all public modules. See the
[AlteruPhono Handbook](handbook/README.md) for linguist-oriented chapters and
worked historical-phonology examples.

---

## `alteruphono` — Top-Level Exports

```python
from alteruphono import (
    __version__, version_info,
    Sound, Boundary,
    SegmentToken, BoundaryToken, BackRefToken, EmptyToken,
    ChoiceToken, SetToken, FocusToken, QuantifiedToken,
    SyllableCondToken, NegationToken,
    Rule, MatchResult,
    parse_rule, parse_sequence, match_pattern,
    forward, backward, diagnose_rule,
    watch_featureless, FeaturelessReport, FeaturelessWarning,
)
```

---

## `alteruphono.types`

### Phonological Primitives

| Class | Fields | Description |
|-------|--------|-------------|
| `Sound` | `grapheme: str`, `features: frozenset[str]`, `partial: bool` | A phonological sound. `partial=True` for sound classes (V, C, N, ...). |
| `Boundary` | `marker: str = "#"` | Word/morpheme boundary. |

**Type aliases:**

- `Element = Sound | Boundary`
- `Sequence = tuple[Element, ...]`

### Token Types (Rule Pattern Elements)

| Class | Key Fields | Description |
|-------|------------|-------------|
| `SegmentToken` | `sound: Sound` | Concrete sound in a pattern. |
| `BoundaryToken` | `marker: str = "#"` | Boundary in a pattern. |
| `BackRefToken` | `index: int`, `modifier: str \| None` | Back-reference (`@1`, `@1[+voiced]`). 0-indexed internally. |
| `EmptyToken` | — | Deletion target (`:null:`). |
| `ChoiceToken` | `choices: tuple[Token, ...]` | Alternatives (`p\|b`). |
| `SetToken` | `choices: tuple[Token, ...]` | Correspondence set (`{p\|b}`). |
| `FocusToken` | — | Focus position (`_`) in context. |
| `QuantifiedToken` | `inner: Token`, `quantifier: str` | `C+` (one-or-more), `C*` (zero-or-more), `V?` (optional), or `...` (non-local variable-span `!(#\|+)*`). |
| `SyllableCondToken` | `position: str` | Syllable/prosodic predicates: `_.onset`, `_.nucleus`, `_.coda`, `_.open`, `_.closed`, `_.stressed`, `_.unstressed`, or dot-joined compounds such as `_.open.stressed` / `_.closed.unstressed`. |
| `NegationToken` | `inner: Token` | Negated match (`!V`, `!p\|b`). |

**Type alias:** `Token = SegmentToken | BoundaryToken | BackRefToken | EmptyToken | ChoiceToken | SetToken | FocusToken | QuantifiedToken | SyllableCondToken | NegationToken`

### Rule and MatchResult

| Class | Fields | Description |
|-------|--------|-------------|
| `Rule` | `source: str`, `ante: tuple[Token, ...]`, `post: tuple[Token, ...]` | A parsed sound change rule. |
| `MatchResult` | `matched: bool`, `bindings: tuple[Element \| int \| None, ...]`, `span: int` | Result of matching a sequence against a pattern. |

---

## `alteruphono.parser`

```python
def parse_rule(source: str) -> Rule
```
Parse a sound change rule string (e.g., `"p > b / V _ V"`) into a `Rule`. Accepts `>`, `→`, `->`.

```python
def parse_sequence(source: str) -> tuple[Sound | Boundary, ...]
```
Parse a space-separated sequence (e.g., `"# a p a #"`) into a tuple of elements.

---

## `alteruphono.match`

```python
def match_pattern(
    sequence: Sequence,
    pattern: tuple[Token, ...],
    system_name: str | None = None,
    syllable_map: dict[int, str] | None = None,
    offset: int = 0,
) -> MatchResult
```
Match a sequence against a token pattern. Returns `MatchResult` with match status, bindings, and span.

```python
def build_syllable_map(
    sequence: Sequence,
    system_name: str | None = None,
) -> dict[int, str]
```
Build a position → syllable role (`"onset"`, `"nucleus"`, `"coda"`) map for a sequence.

---

## `alteruphono.forward`

```python
def forward(
    sequence: Sequence,
    rule: Rule,
    system_name: str | None = None,
) -> Sequence
```
Apply a sound change rule forward to a sequence. Returns the transformed sequence.

---

## `alteruphono.backward`

```python
def backward(
    sequence: Sequence,
    rule: Rule,
    system_name: str | None = None,
) -> list[Sequence]
```
Reconstruct possible proto-forms from a daughter sequence and a rule. Returns a list of candidate sequences. Supports non-local `...` contexts and restores explicit positive category constraints (such as register tones in Yin/Yang splits) during inversion.

---

## `alteruphono.diagnose_rule` (C99: `ap_diagnose_rule`, WASM: `alteruphono_diagnose_rule`)

```python
def diagnose_rule(
    rule: str,
    *,
    model: object | None = None,
) -> dict[str, object]
```
Diagnose a sound-change rule's phonological naturalness, telescoping, and epistemic uncertainty. Evaluates `merkmal` feature geometry distance, feature delta, typological directionality, and multi-step telescoping heuristics, and optionally applies a Bayesian logit update using a loaded `alteruphono.model.ChangeModel` (e.g., exported from `cms`).

Returned dictionary keys:

| Key | Type | Description |
|-----|------|-------------|
| `valid` | `bool` | Whether the rule parses cleanly. |
| `is_deletion` / `is_insertion` / `is_class_rule` / `has_context` | `bool` | Structural rule flags. |
| `feature_delta` | `int` | Count of differing phonological features between source and target. |
| `merkmal_distance` | `float \| None` | `merkmal` phonological distance in `[0, 1]`, or `None` if inapplicable. |
| `direction` | `int` | `+1` typologically natural (e.g., lenition, palatalization, debuccalization), `-1` unnatural, `0` neutral. |
| `likely_telescoped` | `bool` | `True` when the change likely compresses multiple diachronic steps. |
| `naturalness_prob` | `float` | Calibrated $P(\text{natural single-step}) \in (0, 1)$. |
| `uncertainty` | `float` | Binary Shannon entropy $H(P) \in [0, 1]$ bits. |
| `has_empirical` | `bool` | `True` when `model` scored this rule. |
| `empirical_eta` / `empirical_logprob` | `float` | Empirical linear predictor and log-probability from `ap_model`. |
| `source_seg` / `target_seg` | `str` | Primary source/target segments analyzed. |
| `suggested_intermediate` | `str` | Suggested intermediate path for telescoped rules (e.g. `"p > f > h"`, `"k > tʃ > s"`), or `""`. |
| `summary` | `str` | Human-readable one-line diagnosis. |

---

## `alteruphono.modifiers`

```python
def apply_modifiers(
    features: frozenset[str],
    modifier_str: str,
    system: FeatureSystem,
) -> frozenset[str]
```
Apply `+feature`/`-feature` modifiers to a feature set. E.g., `"+voiced,-voiceless"`.

```python
def invert_modifiers(modifier_str: str) -> str
```
Flip `+`/`-` prefixes for backward reconstruction.

---

## `alteruphono.features`

```python
def sound(grapheme: str, system_name: str | None = None) -> Sound
```
Create a `Sound` from a grapheme. Sound classes (V, C, N, ...) return `partial=True`.

```python
def get_system(name: str | None = None) -> FeatureSystem
```
Get a feature system by name. Default: `"ipa"`.

```python
def set_default(name: str) -> None
```
Set the default feature system.

```python
def list_systems() -> list[str]
```
List registered system names (default: `['ipa', 'tresoldi', 'distinctive']`).

```python
def register(name: str, system: FeatureSystem) -> None
```
Register a custom feature system.

```python
def normalize_output(grapheme: str) -> str
```
Map canonical ASCII forms back to IPA codepoints (e.g., ASCII `g` → IPA `ɡ`).

---

## `alteruphono.features.protocol`

```python
class FeatureSystem(Protocol):
    @property
    def name(self) -> str: ...
    def grapheme_to_features(self, grapheme: str) -> frozenset[str] | None: ...
    def features_to_grapheme(self, features: frozenset[str]) -> str | None: ...
    def is_class(self, grapheme: str) -> bool: ...
    def class_features(self, grapheme: str) -> frozenset[str] | None: ...
    def add_features(self, base: frozenset[str], added: frozenset[str]) -> frozenset[str]: ...
    def partial_match(self, pattern: frozenset[str], target: frozenset[str]) -> bool: ...
    def feature_distance(self, feat_a: str, feat_b: str) -> float: ...
    def sound_distance(self, feats_a: frozenset[str], feats_b: frozenset[str]) -> float: ...
```

---

## `alteruphono.features.geometry`

```python
@dataclass(frozen=True)
class FeatureNode:
    name: str         # e.g., "voice"
    positive: str     # e.g., "voiced"
    negative: str     # e.g., "voiceless"
```

```python
@dataclass(frozen=True)
class GeometryNode:
    name: str
    children: tuple[GeometryNode | FeatureNode, ...]

    def all_features(self) -> frozenset[str]: ...
    def find_feature(self, value: str) -> FeatureNode | None: ...
    def find_parent(self, value: str) -> GeometryNode | None: ...
    def siblings_of(self, value: str) -> frozenset[str]: ...
    def feature_distance(self, a: str, b: str) -> int: ...
    def sound_distance(self, feats_a: frozenset[str], feats_b: frozenset[str]) -> float: ...
```

```python
GEOMETRY: GeometryNode  # The Clements & Hume (1995) feature geometry tree.
FEATURE_TO_GEOMETRY_NODE: dict[str, str]  # Maps IPA features to geometry node names.
```

---

## `alteruphono.engine`

### Rules

```python
@dataclass(frozen=True)
class CategoricalRule:
    source: str               # Rule source string
    rule: Rule                # Auto-parsed (init=False)
    name: str = ""
    description: str = ""
```

```python
@dataclass(frozen=True)
class GradientRule:
    source: str
    rule: Rule                # Auto-parsed (init=False)
    strength: float = 1.0     # 0.0–1.0; per-site probability
    name: str = ""
    description: str = ""
    seed: int | None = None   # RNG seed for reproducibility
```

```python
@dataclass
class RuleSet:
    name: str = ""
    rules: list[CategoricalRule | GradientRule]

    def add(self, rule: CategoricalRule | GradientRule) -> None: ...
```

### Engine

```python
class SoundChangeEngine:
    def __init__(self, system_name: str | None = None) -> None: ...
    def apply_rule(self, sequence: Sequence, rule: CategoricalRule | GradientRule) -> Sequence: ...
    def apply_ruleset(self, sequence: Sequence, ruleset: RuleSet) -> Sequence: ...
    def apply_with_trajectory(self, sequence: Sequence, ruleset: RuleSet) -> Trajectory: ...
```

```python
@dataclass(frozen=True)
class StepResult:
    rule_name: str
    input_str: str
    output_str: str
    changed: bool

@dataclass
class Trajectory:
    input_seq: Sequence
    steps: list[StepResult]
    output_seq: Sequence
    @property
    def changed(self) -> bool: ...
```

### Gradient

```python
def apply_gradient(
    sequence: Sequence,
    rule_source: str,
    strength: float = 1.0,
    system_name: str | None = None,
    seed: int | None = None,
) -> Sequence
```
Apply a rule at given strength. `strength >= 1.0` = full apply; `<= 0.0` = no-op; between = per-site coin flip.

### Ordering Analysis

```python
class Interaction(Enum):
    FEEDING = "feeding"
    BLEEDING = "bleeding"
    COUNTERFEEDING = "counterfeeding"
    COUNTERBLEEDING = "counterbleeding"
    INDEPENDENT = "independent"

@dataclass(frozen=True)
class RuleInteraction:
    rule_a: str
    rule_b: str
    interaction: Interaction
    example_input: str
    ab_output: str
    ba_output: str
```

```python
def analyze_interactions(
    ruleset: RuleSet | list[str],
    test_sequences: list[str] | None = None,
    system_name: str | None = None,
) -> list[RuleInteraction]
```
Analyze pairwise rule interactions. Auto-generates probes if `test_sequences` is `None`.

```python
def recommend_ordering(interactions: list[RuleInteraction]) -> list[str]
```
Generate human-readable ordering recommendations with topological sort.

---

## `alteruphono.derivation`, `alteruphono.chronology`, `alteruphono.induction`, `alteruphono.cms_bridge`

*(Multi-language comparative reconstruction from `alteruphono.comparative` was
extracted to the sibling C99 library `historia` prior to 2.0.0.)*

```python
@dataclass(frozen=True)
class Law:
    rule: str
    id: str = ""
    source: str = ""
    locus: str = ""
    note: str = ""
    only: tuple[str, ...] = ()
    unless: tuple[str, ...] = ()
    block_morpheme: bool = False  # AP_LAW_BLOCK_MORPHEME (0x1): "+" blocks matches and splits syllables
    optional: bool = False        # AP_LAW_OPTIONAL (0x2): branches apply (prob) vs skip (1 - prob); default prob=0.5
    sporadic: bool = False        # AP_LAW_SPORADIC (0x4): sporadic application; default prob=0.15
    prob: float | None = None     # Per-law application probability in (0.0, 1.0] (C: ap_cascade_set_law_prob)

@dataclass(frozen=True)
class FormDistribution:
    """Exact probability distribution over forms with Shannon entropy (bits)."""
    entries: tuple[tuple[tuple[str, ...], float, float], ...]  # (segments, prob, log_prob) sorted descending
    entropy: float        # Shannon entropy H = -sum p log2 p (bits)
    total_mass: float = 1.0
    complete: bool = True

    @property
    def probs(self) -> dict[tuple[str, ...], float]: ...
    @property
    def map_form(self) -> tuple[str, ...] | None: ...

@dataclass
class Cascade:
    name: str = ""
    laws: list[Law] = field(default_factory=list)
    source: str = ""
    max_onset: int | None = None

    def add(self, rule: str | Law, **meta) -> "Cascade": ...
    def derive(self, form: str | Iterable[str], tags: str | Iterable[str] = ()) -> Derivation: ...
    def derive_prob(
        self,
        form: str | Iterable[str],
        tags: str | Iterable[str] = (),
        *,
        max_states: int = 256,
    ) -> FormDistribution: ...
    def derive_dist(
        self,
        inputs: Iterable[tuple[str | Iterable[str], float]],
        tags: str | Iterable[str] = (),
        *,
        max_states: int = 256,
    ) -> FormDistribution: ...
    def antecedents(
        self,
        reflex: str | Iterable[str],
        limit: int = 1000,
        tags: str | Iterable[str] = (),
        *,
        allow_latents: bool = False,
        max_latents: int = 2,
    ) -> Antecedents: ...
    def antecedents_prob(
        self,
        reflex: str | Iterable[str],
        limit: int = 1000,
        tags: str | Iterable[str] = (),
        *,
        allow_latents: bool = False,
        max_latents: int = 2,
    ) -> FormDistribution: ...
```

C99 equivalents in `include/alteruphono.h`: `AP_LAW_BLOCK_MORPHEME`, `AP_LAW_OPTIONAL`, `AP_LAW_SPORADIC`, `ap_cascade_set_law_prob`, `ap_cascade_law_prob`, `ap_form_dist`, `ap_cascade_derive_prob`, `ap_cascade_derive_dist`, `ap_cascade_antecedents_latent`, and `ap_cascade_antecedents_prob`.

```python
def check(proto, cascade: Cascade, attested, tags=()) -> Check: ...
def audit(protos, cascades: Mapping[str, Cascade], reflexes) -> Audit: ...
def infer_chronology(cascade: Cascade, protos, reflexes, ...) -> Chronology: ...
def induce_laws(cascade: Cascade, protos, reflexes, ...) -> Induction: ...
def replay_reviewed_windows(windows_path, ...) -> dict: ...  # alteruphono.cms_bridge
```

---

## `alteruphono.prosody`

```python
DEFAULT_SONORITY: dict[str, int]  # {"vowel": 5, "approximant": 4, ...}
```

```python
@dataclass(frozen=True)
class Syllable:
    onset: tuple[Sound, ...] = ()
    nucleus: tuple[Sound, ...] = ()
    coda: tuple[Sound, ...] = ()
    @property
    def sounds(self) -> tuple[Sound, ...]: ...

@dataclass
class ProsodicWord:
    syllables: list[Syllable]
    @property
    def sounds(self) -> tuple[Sound, ...]: ...

@dataclass(frozen=True)
class SyllableConstraints:
    allow_s_cluster: bool = False
    max_onset: int = 3
    max_coda: int = 3
    sonority_scale: tuple[tuple[str, int], ...] = tuple(DEFAULT_SONORITY.items())
```

```python
def syllabify(
    sounds: tuple[Sound, ...],
    system_name: str | None = None,
    constraints: SyllableConstraints | None = None,
) -> ProsodicWord
```
Syllabify using the Sonority Sequencing Principle.

---

## `alteruphono.resources`

```python
def load_sounds() -> dict[str, str]                          # GRAPHEME → NAME
def load_features() -> list[tuple[str, str]]                 # [(VALUE, FEATURE), ...]
def load_classes() -> dict[str, tuple[str, str, list[str]]]  # CLASS → (DESC, FEATS, [GRAPHEMES])
def load_sound_changes() -> list[dict[str, str]]                  # TSV rows as dicts
def feature_values() -> dict[str, set[str]]                  # FEATURE → {VALUES}
def sound_class_graphemes() -> dict[str, frozenset[str]]     # CLASS → frozenset of graphemes
def sound_class_features() -> dict[str, str]                 # CLASS → FEATURES string
```

All loaders are `@cache`-decorated (loaded once per process).

---

## `alteruphono.cli` and Native C99 CLI

```python
def main(argv: list[str] | None = None) -> int
```

Python CLI subcommands: `forward`, `backward`, `features`, `systems`, `validate`, `apply-file`.

Native C99 CLI (`build/alteruphono`, `tools/alteruphono_cli.c`) adds cascade and diagnostic subcommands:
`derive <rules-file> <form>`, `antecedents [--limit N] [--latents N] <rules-file> <form>`, `check <rules-file> <proto> <attested>`, and `diagnose <rule> [--model <pack>]`. All subcommands support `--json`.
