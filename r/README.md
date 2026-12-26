# alteruphono for R

Thin R bindings to the `libalteruphono` C99 library (compiled directly into the
package alongside `merkmal`'s CC-BY-4.0 `descriptive` tables).

## Syncing C sources and installing

```sh
python3 tools/sync_r_sources.py
R CMD INSTALL r
```

## API

Every function mirrors the Python, C CLI, and WebAssembly interfaces and is
checked against `tests/golden/bindings.tsv`:

- `alteruphono_version()`, `alteruphono_build_info()`
- `validate_rule(rule)`
- `grapheme_features(grapheme)`, `segment_distance(a, b)`
- `apply_forward(rule, sequence)`, `apply_backward(rule, sequence)`
- `derive_cascade(rules, form)`, `cascade_antecedents(rules, reflex, limit = 64L)`
- `check_cascade(rules, proto, attested)`
- `replay_window(rule, input_tokens, expected_tokens = NULL)`
