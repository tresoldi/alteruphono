#!/usr/bin/env bash
# Install alteruphono with pip from a fresh clone of this checkout's HEAD, in
# throwaway virtual environments, and run the Python tests against each
# installed package.
#
#   scripts/check_pip_install.sh                      build isolation (pip fetches
#                                                     setuptools>=77 and wheel)
#   scripts/check_pip_install.sh --no-build-isolation the venvs get setuptools>=77
#                                                     and wheel first, and pip
#                                                     builds with them
#
# Four installs, each in its own venv:
#   1. `pip install .`, with merkmal checked out beside the clone (../merkmal);
#   2. `pip install .`, with no merkmal beside it and AP_MERKMAL_SOURCE_DIR set;
#   3. `pip install -e .` (editable), merkmal beside it;
#   4. `python setup.py build_ext --inplace`, merkmal beside it (the development
#      build), tested from the source tree.
# After each, the tests run from outside the tree (so `import alteruphono` is
# the installed package, checked), and version_info() must report the clone's
# commit and the cc-by profile.
#
# Only committed files are tested (a clone of HEAD); the script says so if the
# working tree has uncommitted changes. merkmal is taken from
# ${AP_MERKMAL_SOURCE_DIR:-../merkmal}. Work goes under ${AP_PIP_CHECK_DIR:-a new
# temporary directory}, removed at the end unless AP_KEEP_BUILDS=1. The Python
# is ${PYTHON:-python3} (3.12 or later).
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
MERKMAL="$(cd "${AP_MERKMAL_SOURCE_DIR:-$ROOT/../merkmal}" && pwd)"
PY="${PYTHON:-python3}"
ISOLATION=()
[[ "${1:-}" == "--no-build-isolation" ]] && ISOLATION=(--no-build-isolation)
WORK="${AP_PIP_CHECK_DIR:-$(mktemp -d)}"
mkdir -p "$WORK"
WORK="$(cd "$WORK" && pwd)"

[[ -f "$MERKMAL/include/merkmal.h" ]] || { echo "no merkmal at $MERKMAL"; exit 1; }
if [[ -n "$(git -C "$ROOT" status --porcelain --untracked-files=no)" ]]; then
    echo "note: uncommitted changes in $ROOT are not tested (a clone of HEAD is)"
fi
HEAD="$(git -C "$ROOT" rev-parse HEAD)"

clone() {  # clone <dir> [beside]: a fresh clone; with `beside`, merkmal next to it
    mkdir -p "$1"
    git clone -q "$ROOT" "$1/alteruphono"
    git -C "$1/alteruphono" checkout -q --detach "$HEAD"  # HEAD as the script began
    [[ "${2:-}" == beside ]] && ln -s "$MERKMAL" "$1/merkmal"
    return 0
}

venv() {  # venv <dir>: a venv with the test dependencies (and build deps if needed)
    "$PY" -m venv "$1"
    "$1/bin/python" -m pip install -q --upgrade pip
    "$1/bin/python" -m pip install -q pytest hypothesis
    if [[ ${#ISOLATION[@]} -gt 0 ]]; then
        "$1/bin/python" -m pip install -q "setuptools>=77" wheel
    fi
}

check() {  # check <venv> <tree> <installed|in-tree>
    local venv="$1" tree="$2" where="$3"
    (cd "$WORK" && "$venv/bin/python" - "$tree" "$where" "$HEAD" <<'EOF'
import sys
from pathlib import Path

import alteruphono

tree, where, head = Path(sys.argv[1]).resolve(), sys.argv[2], sys.argv[3]
path = Path(alteruphono.__file__).resolve()
inside = tree in path.parents
if (where == "installed") == inside:
    sys.exit(f"alteruphono imported from {path}, expected {where}")
info = alteruphono.version_info()
print("   ", path.parent, info)
assert info["git_commit"] == head, info
assert info["merkmal_data_profile"] == "cc-by", info
EOF
    )
    # outside the tree, so that `python -m pytest` puts no source tree on sys.path
    (cd "$WORK" && "$venv/bin/python" -m pytest -q -p no:cacheprovider "$tree/tests" | tail -1)
}

echo "== 1. pip install . (merkmal beside the clone)"
clone "$WORK/beside" beside
venv "$WORK/venv1"
(cd "$WORK/beside/alteruphono" && "$WORK/venv1/bin/python" -m pip install -q "${ISOLATION[@]}" .)
check "$WORK/venv1" "$WORK/beside/alteruphono" installed

echo "== 2. pip install . (AP_MERKMAL_SOURCE_DIR)"
clone "$WORK/alone"
venv "$WORK/venv2"
(cd "$WORK/alone/alteruphono" && AP_MERKMAL_SOURCE_DIR="$MERKMAL" \
    "$WORK/venv2/bin/python" -m pip install -q "${ISOLATION[@]}" .)
check "$WORK/venv2" "$WORK/alone/alteruphono" installed

echo "== 3. pip install -e . (merkmal beside the clone)"
clone "$WORK/editable" beside
venv "$WORK/venv3"
(cd "$WORK/editable/alteruphono" && "$WORK/venv3/bin/python" -m pip install -q "${ISOLATION[@]}" -e .)
check "$WORK/venv3" "$WORK/editable/alteruphono" in-tree

echo "== 4. python setup.py build_ext --inplace (merkmal beside the clone)"
clone "$WORK/inplace" beside
venv "$WORK/venv4"
"$WORK/venv4/bin/python" -m pip install -q "setuptools>=77" wheel
(cd "$WORK/inplace/alteruphono" && "$WORK/venv4/bin/python" setup.py -q build_ext --inplace > /dev/null)
(cd "$WORK/inplace/alteruphono" && "$WORK/venv4/bin/python" -m pytest -q -p no:cacheprovider tests | tail -1)
(cd "$WORK/inplace/alteruphono" && "$WORK/venv4/bin/python" -c \
    "import alteruphono; assert alteruphono.version_info()['git_commit'] == '$HEAD'")

[[ "${AP_KEEP_BUILDS:-0}" == 1 ]] || rm -rf "$WORK"
echo "all installs passed"
