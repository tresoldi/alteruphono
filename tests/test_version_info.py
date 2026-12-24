"""Tests for alteruphono.version_info() (the build's provenance)."""

import re

import alteruphono
from alteruphono import _native


def test_keys_and_values():
    info = alteruphono.version_info()
    assert list(info) == [
        "alteruphono",
        "abi",
        "git_commit",
        "merkmal",
        "merkmal_data_profile",
        "merkmal_system",
        "merkmal_behavior_version",
        "merkmal_fingerprint",
    ]
    assert info["alteruphono"] == alteruphono.__version__
    assert info["abi"] == _native.version()[1]
    assert re.fullmatch(r"\d+\.\d+\.\d+.*", info["merkmal"])
    assert info["merkmal_data_profile"] == "cc-by"  # setup.py builds the cc-by profile
    assert info["merkmal_system"] == "descriptive"
    assert re.fullmatch(r"\d+", info["merkmal_behavior_version"])
    assert re.fullmatch(r"[0-9a-f]{64}", info["merkmal_fingerprint"])


def test_git_commit():
    commit = alteruphono.version_info()["git_commit"]
    # None outside a git checkout; else a full hash, -dirty for local changes
    assert commit is None or re.fullmatch(r"[0-9a-f]{40}(-dirty)?", commit)


def test_native_build_info():
    version, abi, commit, merkmal, profile, behavior, digest = _native.build_info()
    assert (version, abi) == _native.version()
    info = alteruphono.version_info()
    assert (commit or None, merkmal, profile, behavior, digest) == (
        info["git_commit"],
        info["merkmal"],
        info["merkmal_data_profile"],
        info["merkmal_behavior_version"],
        info["merkmal_fingerprint"],
    )
    # an unknown system has no fingerprint; the rest is filled all the same
    assert _native.build_info("no such system")[5:] == ("", "")


def test_fallback_without_build_info(monkeypatch):
    class Old:  # an extension built before build_info existed
        version = staticmethod(_native.version)

    from alteruphono import _core

    monkeypatch.setattr(_core, "_native", Old)
    _core.version_info.cache_clear()
    try:
        info = _core.version_info()
        assert info["alteruphono"] == alteruphono.__version__
        assert info["git_commit"] is None and info["merkmal"] is None
    finally:
        monkeypatch.undo()
        _core.version_info.cache_clear()
    assert alteruphono.version_info()["merkmal"] is not None


def test_matches_merkmal_python_if_installed():
    try:
        import merkmal
    except ImportError:
        return
    if not hasattr(merkmal, "system_fingerprint"):
        return
    info = alteruphono.version_info()
    if merkmal.__version__ != info["merkmal"]:
        return
    payload, digest = merkmal.system_fingerprint(system="descriptive")
    assert digest == info["merkmal_fingerprint"]
    assert f"behavior_version={info['merkmal_behavior_version']}" in payload.splitlines()
