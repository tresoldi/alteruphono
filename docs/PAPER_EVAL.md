# `alteruphono 2.0.0` Cross-Family Evaluation & Microbenchmark Report

Reproduced deterministically by [`bench/paper_eval.py`](../bench/paper_eval.py) (`python3 bench/paper_eval.py --json` / `--markdown` / `--latex`) and regression-tested in [`tests/test_non_ie_showcases.py`](../tests/test_non_ie_showcases.py).

## 1. Engine Throughput (`bench_engine`, 5-run Mean ± SD, Linux x86\_64, GCC 14.2 `-O3`)

| Operation | Benchmark Scope | Mean ± SD Latency |
|---|---|---:|
| C99 `ap_forward` | 801 rules × 20,000 word pairs (mean len. 8.9) | **0.210 ± 0.003 µs** |
| C99 `ap_backward` | 2,000 word pairs (forward-verified) | **1.028 ± 0.030 µs** |
| C99 `ap_rule_parse` | 801 catalogue rules | **1.947 ± 0.866 µs** |
| C99 `ap_parse_sequence` | 801 catalogue sequences | **1.510 ± 0.657 µs** |
| Python `forward()` (Stable ABI) | 5,000 calls (`p > b / V _ V`) | **1.972 ± 0.529 µs** |
| 84-law Latin → Spanish (Penny 2002) | 100 full multi-law derivations | **24–38 ms** *(typical)* |

## 2. Five-Family Typological Validation (100% Forward-Verified Soundness)

| Language Family | Mechanisms Exercised | Verified Outcome |
|---|---|---|
| **Oceanic** (Proto-Polynesian → Hawaiian, 7 laws; POLLEX) | Double counterfeeding drag chain (`*h > ∅ < f\|s > h`, `*ʔ > ∅ < k > ʔ < t > k`), exhaustive relative chronology, merger posterior entropy, held-out law induction | `10/10` exact; 4 precedences established across `5,040` orders (`420` optimal); *hala* yields 4 historically valid antecedents (`*fala`, `*fara`, `*sala`, `*sara`; `H = 2.000` bits, `4/4` sound); induction recovers `t > k` (`2/2` train, `2/2` held-out) |
| **Niger-Congo** (Kikuyu Dahl's Law, 1 law; IPA) | Trans-vocalic dissimilation (`k > ɣ / _ V C[-voiced]`), intervening voiced-consonant blocking | `5/5` exact (`k e t e > ɣ e t e`, `k o t ɛ m a > ɣ o t ɛ m a`, `k u t a > ɣ u t a`, controls `k o ɾ o t a` & `k o ɣ o ɾ a` unchanged); backward recovers `*kotɛma` (`H = 1.000` bits, `2/2` sound) |
| **East/SE Asian** (Schematic tonogenesis & optional variation, 6 laws) | Coda tonogenesis (`ʔ` → rising, `h` → falling, `ʔ\|h > :null:`) preceding register split + devoicing, plus stylized `[optional][prob=0.6]` `p > f / _ j u` | Coda & register tonogenesis exact; latent backward recovers vanished `*ʔ` (`4/4` sound); register backward recovers `*b a⁵⁵`; optional `p > f / _ j u` `H = 0.971` bits |
| **Andean** (Cusco Quechua coda lenition, 3 laws) | Language-specific syllabification (`max_onset=1` vs. default `max_onset=3`) | `6/6` exact (`tʃaxra`, `puxju`, `raxra`, `uxja`, `ʎaχta`, `usqa`) under `max_onset=1` vs. `2/6` under `max_onset=3` |
| **Indo-European** (PIE + Old Latin + Sanskrit + Tuscan + Latin → Spanish) | Trace-licensed PIE laryngeals, Old Latin vanished `+` (`block_morpheme=True`), unbounded `...` Grassmann's Law, `_.open.stressed` (`ˈɛ > j ˈɛ`), 84-law Spanish | PIE `*h₂ek` (`H = 1.000`), Old Latin `d eː + s i n oː` (`H = 1.000`), Grassmann `3/3` + `*bʰudʰa`, Tuscan `p j ˈɛ d e` exact (`6/6` sound) |

## 3. Rule Naturalness, Telescoping & Ambiguity Diagnostics (`diagnose_rule`, prior-only)

| Rule | `merkmal` d | Δ | Direction | Telescoped | Prior Score | Ambiguity `H` (bits) | Suggested Intermediate |
|---|---:|---:|---:|---|---:|---:|---|
| `p > b / V _ V` | `0.143` | `2` | `+1` | No | `0.859` | `0.587` | — |
| `b > p / V _ V` | `0.143` | `2` | `-1` | No | `0.427` | `0.985` | — |
| `s > h / _ #` | `0.343` | `3` | `+1` | No | `0.746` | `0.817` | — |
| `e > a` | `0.150` | `2` | `0` | No | `0.608` | `0.966` | — |
| `k > tʃ / _ i` | `0.500` | `5` | `+1` | **Yes** | `0.231` | `0.781` | multi-step (high feature delta) |
| `k > s / _ i` | `0.552` | `5` | `+1` | **Yes** | `0.210` | `0.741` | `k > tʃ > s` |
| `p > h` | `0.500` | `4` | `+1` | **Yes** | `0.198` | `0.718` | `p > f > h` |
| `v > p` | `0.514` | `6` | `-1` | **Yes** | `0.017` | `0.127` | multi-step (high feature delta) |
