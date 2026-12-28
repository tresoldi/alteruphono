# Contributing to alteruphono

Bug reports, linguistic test cases, questions about results, and pull requests
are welcome. This file covers how to build and test the project, what
invariants a change must preserve, and how commits and pull requests are
structured.

## Reporting a problem

Open an issue with the alteruphono version and build provenance
(`alteruphono.version_info()` in Python, `ap_build_info_get` in C, or
`alteruphono_build_info()` in WebAssembly), the exact rule or cascade, the
space-separated input form, and the output you obtained versus what you
expected.

## Building and testing

`alteruphono` builds against a sibling `merkmal` checkout (default
`../merkmal`, override via `-DAP_MERKMAL_SOURCE_DIR=...`) using merkmal's
`cc-by` data profile.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DAP_WERROR=ON
cmake --build build -j4
ctest --test-dir build --output-on-failure
```

For GCC + Clang `-Werror` (and optionally ASan, UBSan, and libFuzzer):

```sh
bash scripts/check.sh
bash scripts/check.sh --full
```

For the Python Stable ABI binding and full Python test suite (including all
executable examples in `docs/handbook/`):

```sh
python -m pip install --no-build-isolation -e ".[dev]"
python -m pytest tests -q
```

For the R package (built from a synchronized copy of the C core in
`r/src/alteruphono/`):

```sh
python tools/sync_r_sources.py
R CMD build r && R CMD check --no-manual alteruphono_*.tar.gz
```

For the WebAssembly build (requires Emscripten `emcc`; native C unit tests of
the WASM adapter run automatically in `ctest` via `test_wasm_adapter`):

```sh
bash web/build-wasm.sh
```

## Checks

CI (`.github/workflows/ci.yml`) runs these checks. Run the ones your change
touches:

| After changing | Run |
| --- | --- |
| C sources (`src/`, `include/`, `web/alteruphono_wasm.c`) | `bash scripts/check.sh` (GCC + Clang `-Werror`) and ASan + UBSan builds (`-DAP_ENABLE_SANITIZER=address` and `=undefined`) |
| `src/`, `include/` | `python tools/sync_r_sources.py --check` |
| anything affecting forward/backward/cascade behavior | `python tools/record_bindings.py --check --cli build/alteruphono` and `python -m pytest tests -q` |
| `docs/handbook/*.md` | `python -m pytest tests/test_handbook_examples.py -q` (executes every fenced Python block and checks `# =>` outputs and featureless-grapheme warnings) |
| Python (`alteruphono/`, `tests/`, `bench/`, `tools/`) | `python -m ruff check alteruphono tests bench tools` and `python -m mypy alteruphono` |
| version numbers | `python tools/check_version.py` (checks `include/alteruphono.h`, `CMakeLists.txt`, `pyproject.toml`, `alteruphono/__init__.py`, `r/DESCRIPTION`, and `CITATION.cff`) |

## Architectural boundaries

- `include/alteruphono.h` is the entire public C99 API. All bindings — the
  Python C extension (`python/src/alteruphono_module.c`), the R bindings
  (`r/src/alteruphono_r.c`), the CLI (`tools/alteruphono_cli.c`), and the
  WebAssembly adapter (`web/alteruphono_wasm.c`) — call only the public
  `ap_*` API (and `mk_*` where needed for registry initialization).
- All backward, latent-backward, and probabilistic-backward proposals must
  remain 100% forward-verified against the cascade before being returned.
- Probabilistic and diagnostic outputs must report uncertainty explicitly
  (e.g., Shannon entropy in bits for distributions and posteriors; binary
  entropy for rule naturalness).
- The C core and Python extension have no runtime dependencies beyond
  `merkmal` and the C99 math library (`-lm`).
- Source code is licensed under MIT; bundled data derived from `merkmal`
  (`cc-by` profile) and CLTS retain CC-BY-4.0. Empirical change-rate packs
  derived from external catalogues (such as Index Diachronica / `cms`) are
  loaded at runtime and are not committed unless their license permits it.

## Generated and synchronized files

| Files | Regenerate with |
| --- | --- |
| `src/generated/compat1x.c` | `python scripts/gen_compat1x.py` |
| `tests/golden/bindings.tsv` | `python tools/record_bindings.py --cli build/alteruphono` |
| `r/src/alteruphono/` | `python tools/sync_r_sources.py` |
| `web/alteruphono_em.js`, `web/alteruphono_em.wasm` | `bash web/build-wasm.sh` |
| `docs/PAPER_EVAL.md` / paper tables | `python bench/paper_eval.py --json` or `--latex` |

## Commits and pull requests

- Keep one logical concern per commit.
- Record user-visible changes in [CHANGELOG.md](CHANGELOG.md). Changes to
  public C struct layouts, enums, signatures, or ownership rules must bump
  `AP_ABI_VERSION` in `include/alteruphono.h`.
- Every bug fix should include a regression test that fails without the fix.
- Never disable, skip, or weaken an existing test to make a change pass.
