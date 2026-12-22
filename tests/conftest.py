"""Shared fixtures for alteruphono tests."""

from pathlib import Path

import pytest

_ROOT = Path(__file__).resolve().parent.parent


def pytest_sessionstart(session):
    """Refuse to test a stale in-tree extension.

    In a source checkout, the Python extension is built separately from the
    C library (setup.py build_ext). Rebuilding only the library leaves the
    tests running the old engine, which once put wrong numbers into a
    benchmark report (INDUCTION-PLAN.md §3, correction). An installed
    package has no sources beside it, and is not checked.
    """
    ext = sorted((_ROOT / "alteruphono").glob("_native*.so"))
    sources = [*(_ROOT / "src").rglob("*.c"), *(_ROOT / "src").rglob("*.h"),
               *(_ROOT / "include").glob("*.h"), *(_ROOT / "python").glob("*.c")]
    if not ext or not sources:
        return
    built = max(p.stat().st_mtime for p in ext)
    newer = [p for p in sources if p.stat().st_mtime > built]
    if newer:
        names = ", ".join(sorted(str(p.relative_to(_ROOT)) for p in newer)[:5])
        raise pytest.UsageError(
            f"the Python extension is older than its C sources ({names}); rebuild it "
            "(python setup.py build_ext --inplace) before testing")
