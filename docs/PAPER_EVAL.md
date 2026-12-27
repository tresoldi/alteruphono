# `alteruphono 2.0.0` Cross-Family Evaluation & Microbenchmark Report

Reproduced deterministically by [`bench/paper_eval.py`](../bench/paper_eval.py) (`python3 bench/paper_eval.py --json` / `--latex`) and regression-tested in [`tests/test_non_ie_showcases.py`](../tests/test_non_ie_showcases.py).

## 1. Engine Throughput (`bench_engine`, 801 Catalogue Rules × 20,000 Pairs)

| Operation | Latency (µs) | Throughput |
|---|---:|---:|
| C99 `ap_forward` | **0.213 µs** | ~4.7M / s |
| C99 `ap_backward` | **1.010 µs** | ~1.0M / s |
| C99 `ap_rule_parse` | **1.192 µs** | ~840k / s |
| C99 `ap_parse_sequence` | **0.945 µs** | ~1.06M / s |
| Python `forward()` (Stable ABI) | **0.873 µs** | ~1.15M / s |
| 84-law Latin → Spanish `v2` (100 derivations) | **24.91 ms** | ~4,014 derivations / s |

## 2. Four-Family Typological Validation (100% Forward-Verified Soundness)

| Language Family | Mechanisms Exercised | Verified Outcome |
|---|---|---|
| **Oceanic** (Proto-Polynesian → Hawaiian, 5 laws) | Counterfeeding chain shift (`k > ʔ` before `t > k`), C99 relative chronology, merger posterior uncertainty | `8/8` exact; `k > ʔ < t > k` established; *hala* yields 6 verified antecedents (`*sara`, `*fara`, …) with `H = 2.585` bits (`6/6` sound) |
| **Niger-Congo** (Proto-Bantu → Kikuyu, 3 laws) | Non-local `...` Dahl's Law (`k > ɣ / _ ... C[-voiced]`), Bantu Spirantization (`p > f / _ i`, `t > s / _ i`) | `6/6` exact; Dahl backward recovers `*keka` (`H = 1.000` bits, `2/2` sound) |
| **Sino-Tibetan** (Tonogenesis + *wen/bai*, 6 laws) | Voicing → Yin/Yang tone split, coda tonogenesis (`ʔ` → rising, `h` → falling), optional *wen/bai* doublets (`[optional p=0.6]`) | Register & coda tonogenesis exact; latent backward recovers vanished `*ʔ`; register backward recovers `*b a⁵⁵`; *wen/bai* `P(fu)=0.60, P(pu)=0.40` (`H = 0.971` bits, `4/4` sound) |
| **Indo-European** (PIE + Italian + Latin → Spanish) | Trace-licensed PIE laryngeals, `_.open.stressed` diphthongization, 84-law Latin → Spanish `v2` | PIE recovers `*h₂ek` (`H = 1.000` bits, `2/2` sound); Italian open vs. closed stressed exact; 100 84-law Spanish derivations in `24.91 ms` |

## 3. Rule Naturalness, Telescoping & Uncertainty Diagnostics (`diagnose_rule`)

| Rule | Direction | Telescoped | `P(natural)` | Uncertainty `H` (bits) | Suggested Intermediate |
|---|---:|---|---:|---:|---|
| `p > b / V _ V` | `+1` | No | `0.859` | `0.587` | — |
| `s > h / _ #` | `+1` | No | `0.746` | `0.817` | — |
| `e > a` (unconditioned) | `0` | No | `0.608` | `0.966` | — |
| `k > s / _ i` | `+1` | **Yes** | `0.210` | `0.741` | `k > tʃ > s` |
| `p > h` | `+1` | **Yes** | `0.198` | `0.718` | `p > f > h` |
| `v > p` | `-1` | **Yes** | `0.017` | `0.127` | multi-step (high feature delta) |
