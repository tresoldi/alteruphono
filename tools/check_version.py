#!/usr/bin/env python3
"""Check that every file that states alteruphono's version agrees with include/alteruphono.h.

Mirrors merkmal/tools/check_version.py. Pre-release suffixes such as `.dev0`
(Python) or `.9000` (R) are accepted while matching the same MAJOR.MINOR.PATCH
triple.

    python3 tools/check_version.py
"""

from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def found(path: str, pattern: str) -> list[str]:
    text = (ROOT / path).read_text(encoding="utf-8")
    return [".".join(m.groups()) for m in re.finditer(pattern, text, re.MULTILINE)]


def header_triple(path: str) -> str | None:
    parts = [found(path, rf"^#define AP_VERSION_{k} (\d+)$") for k in ("MAJOR", "MINOR", "PATCH")]
    if not all(len(p) == 1 for p in parts):
        return None
    return ".".join(p[0] for p in parts)


def main() -> int:
    ref = header_triple("include/alteruphono.h")
    if ref is None:
        print("include/alteruphono.h: could not read AP_VERSION_MAJOR/MINOR/PATCH", file=sys.stderr)
        return 1

    checks: dict[str, tuple[list[str], str]] = {
        "CMakeLists.txt": (found("CMakeLists.txt", r"^\s*VERSION (\d+\.\d+\.\d+)$"), rf"^{re.escape(ref)}$"),
        "pyproject.toml": (
            found("pyproject.toml", r'^version = "([^"]+)"$'),
            rf"^{re.escape(ref)}(?:\.dev\d+|a\d+|b\d+|rc\d+)?$",
        ),
        "alteruphono/__init__.py": (
            found("alteruphono/__init__.py", r'^__version__ = "([^"]+)"$'),
            rf"^{re.escape(ref)}(?:\.dev\d+|a\d+|b\d+|rc\d+)?$",
        ),
        "r/DESCRIPTION": (
            found("r/DESCRIPTION", r"^Version: (\S+)$"),
            rf"^{re.escape(ref)}(?:\.\d+)?$",
        ),
        "CITATION.cff": (
            found("CITATION.cff", r"^version:\s*\"?([^\"\s]+)\"?$"),
            rf"^{re.escape(ref)}$",
        ),
    }

    r_hdr = ROOT / "r" / "src" / "alteruphono" / "include" / "alteruphono.h"
    if r_hdr.exists():
        rt = header_triple("r/src/alteruphono/include/alteruphono.h")
        checks["r/src/alteruphono/include/alteruphono.h"] = ([rt] if rt else [], rf"^{re.escape(ref)}$")

    problems = []
    for path, (vals, pat) in checks.items():
        if not vals:
            problems.append(f"{path}: no version found")
        elif any(not re.match(pat, v) for v in vals):
            problems.append(f"{path}: {', '.join(vals)} (expected base {ref})")

    if problems:
        print(f"version mismatch against include/alteruphono.h ({ref}):", file=sys.stderr)
        for p in problems:
            print(f"  {p}", file=sys.stderr)
        return 1
    print(f"every file matches alteruphono version {ref}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
