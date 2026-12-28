#!/usr/bin/env bash
# Build web/alteruphono_em.wasm + web/alteruphono_em.js using Emscripten (emcc).
# Uses merkmal's cc-by data profile (MIT + CC-BY-4.0 only, no NC-SA/SA tables).
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
MERKMAL="${AP_MERKMAL_SOURCE_DIR:-$ROOT/../merkmal}"
OUT_DIR="$ROOT/web"

if ! command -v emcc >/dev/null 2>&1; then
    echo "alteruphono: emcc not found in PATH; install Emscripten SDK first" >&2
    exit 1
fi
if [ ! -f "$MERKMAL/include/merkmal.h" ]; then
    echo "alteruphono: merkmal sources not found at $MERKMAL; set AP_MERKMAL_SOURCE_DIR" >&2
    exit 1
fi

COMMIT="$(git -C "$ROOT" rev-parse HEAD 2>/dev/null || echo "")"
MERKMAL_SRCS=()
for f in "$MERKMAL"/src/*.c "$MERKMAL"/src/generated/unicode_data.c "$MERKMAL"/src/generated/cc-by/builtin_data.c; do
    MERKMAL_SRCS+=("$f")
done

EXPORTED='["_alteruphono_version","_alteruphono_free","_alteruphono_build_info","_alteruphono_validate","_alteruphono_features","_alteruphono_distance","_alteruphono_forward","_alteruphono_backward","_alteruphono_derive","_alteruphono_derive_tagged","_alteruphono_derive_prob","_alteruphono_derive_dist","_alteruphono_antecedents","_alteruphono_antecedents_latent","_alteruphono_antecedents_prob","_alteruphono_check","_alteruphono_check_tagged","_alteruphono_audit","_alteruphono_infer_chronology","_alteruphono_replay_window","_alteruphono_diagnose_rule"]'

emcc -std=c99 -O2 -Wall -Wextra \
    -DAP_GIT_COMMIT="\"$COMMIT\"" \
    -I"$ROOT/include" -I"$ROOT/src" \
    -I"$MERKMAL/include" -I"$MERKMAL/src" \
    "$ROOT/web/alteruphono_wasm.c" \
    "$ROOT"/src/*.c "$ROOT/src/generated/compat1x.c" \
    "${MERKMAL_SRCS[@]}" \
    -lm \
    -sFILESYSTEM=0 \
    -sMODULARIZE=1 \
    -sEXPORT_NAME=AlteruPhonoModule \
    -sEXPORTED_FUNCTIONS="$EXPORTED" \
    -sEXPORTED_RUNTIME_METHODS='["ccall","cwrap","UTF8ToString"]' \
    -sALLOW_MEMORY_GROWTH=1 \
    -o "$OUT_DIR/alteruphono_em.js"

echo "Built $OUT_DIR/alteruphono_em.js and $OUT_DIR/alteruphono_em.wasm"
