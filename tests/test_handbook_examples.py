"""Execute and verify every Python example in docs/handbook/*.md.

Every fenced ``python`` code block in the handbook is executed in an isolated
namespace. Any ``# => <expected>`` annotation is checked against the actual
printed stdout lines, ensuring that every derivation, probability, entropy,
chronology, and diagnosis quoted in the prose matches live alteruphono 2.0.0
behavior without unexpected featureless graphemes.
"""

from __future__ import annotations

import ast
import contextlib
import io
import re
from pathlib import Path

import pytest

from alteruphono import watch_featureless

HANDBOOK_DIR = Path(__file__).resolve().parent.parent / "docs" / "handbook"
_CODE_BLOCK_RE = re.compile(r"```python[ \t]*\r?\n(.*?)```", re.DOTALL)
_EXPECT_RE = re.compile(r"#\s*=>\s*(.+)$")


def _collect_blocks() -> list[tuple[str, int, str]]:
    blocks: list[tuple[str, int, str]] = []
    if not HANDBOOK_DIR.exists():
        return blocks
    for path in sorted(HANDBOOK_DIR.glob("*.md")):
        text = path.read_text(encoding="utf-8")
        for idx, m in enumerate(_CODE_BLOCK_RE.finditer(text), start=1):
            blocks.append((path.name, idx, m.group(1)))
    return blocks


def _expected_outputs(code: str) -> list[str]:
    expected: list[str] = []
    for line in code.splitlines():
        m = _EXPECT_RE.search(line)
        if m:
            expected.append(m.group(1).strip())
    return expected


def _uses_watch_featureless(code: str) -> bool:
    tree = ast.parse(code)
    for node in ast.walk(tree):
        if isinstance(node, ast.Call):
            fn = node.func
            if isinstance(fn, ast.Name) and fn.id == "watch_featureless":
                return True
            if isinstance(fn, ast.Attribute) and fn.attr == "watch_featureless":
                return True
    return False


_BLOCKS = _collect_blocks()


def test_handbook_exists_and_has_examples() -> None:
    assert HANDBOOK_DIR.is_dir(), "docs/handbook directory missing"
    assert len(_BLOCKS) > 0, "No Python examples found in docs/handbook/*.md"


@pytest.mark.parametrize(
    "filename,block_index,code",
    _BLOCKS,
    ids=[f"{fn}::block{i}" for fn, i, _ in _BLOCKS],
)
def test_handbook_python_block(filename: str, block_index: int, code: str) -> None:
    buf = io.StringIO()
    uses_watch = _uses_watch_featureless(code)
    ns: dict[str, object] = {}

    if uses_watch:
        with contextlib.redirect_stdout(buf):
            exec(compile(code, f"{filename}#block{block_index}", "exec"), ns)
        seen_graphemes: tuple[str, ...] = ()
    else:
        with watch_featureless(warn=False) as seen, contextlib.redirect_stdout(buf):
            exec(compile(code, f"{filename}#block{block_index}", "exec"), ns)
        seen_graphemes = seen.graphemes

    unexpected = tuple(g for g in seen_graphemes if g != "+")
    assert not unexpected, (
        f"{filename} block {block_index} used featureless graphemes: {unexpected}"
    )

    expected = _expected_outputs(code)
    if expected:
        actual = [ln.strip() for ln in buf.getvalue().splitlines() if ln.strip()]
        assert actual == expected, (
            f"{filename} block {block_index} stdout mismatch:\n"
            f"  expected: {expected}\n"
            f"  actual:   {actual}"
        )
