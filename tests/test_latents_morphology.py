"""Real linguistic and simulated stress tests for morpheme-boundary blocking
and trace-licensed latent backward search (C99 core + Python wrapper + CLI)."""

from __future__ import annotations

import json
import random
import subprocess
from pathlib import Path

from alteruphono.chronology import infer_chronology
from alteruphono.derivation import Cascade, Law, audit


def _form_strs(ant) -> set[str]:
    return {" ".join(f) for f in ant.forms}


class TestPIELaryngeals:
    def test_laryngeal_coloring_lengthening_and_latent_recovery(self) -> None:
        cas = (
            Cascade("PIE-laryngeals")
            .add("e > a / h₂ _", id="h2-color")
            .add("e > o / h₃ _", id="h3-color")
            .add("V > @1[+long] / _ h₁|h₂|h₃ C", id="comp-len")
            .add("h₁|h₂|h₃ > :null:", id="laryngeal-loss")
        )
        assert " ".join(cas.derive("h₂ e k").output) == "a k"
        assert " ".join(cas.derive("a h₂ t h₃ e k").output) == "aː t o k"

        # Without allow_latents, context-free deletion does not invent laryngeals
        plain = _form_strs(cas.antecedents("a k"))
        assert plain == {"a k"}

        # With allow_latents=True, h₂ e k is recovered; unlicensed positions are rejected
        lat = _form_strs(cas.antecedents("a k", allow_latents=True, max_latents=1))
        assert "h₂ e k" in lat
        assert "h₂ a k" not in lat
        assert "a h₂ k" not in lat
        assert "h₁ a k" not in lat
        assert "h₃ a k" not in lat

        # Two latents in one form: compensatory lengthening + coloring
        lat2 = _form_strs(cas.antecedents("aː t o k", allow_latents=True, max_latents=2))
        assert "a h₂ t h₃ e k" in lat2
        assert all(" ".join(cas.derive(f).output) == "aː t o k" for f in lat2)

    def test_no_trace_no_insertion(self) -> None:
        cas = Cascade("loss-only").add("h₂ > :null:", id="loss")
        lat = _form_strs(cas.antecedents("a k", allow_latents=True, max_latents=2))
        assert lat == {"a k"}


class TestMorphologyBlocking:
    def test_boundary_blocked_voicing_and_fusion(self) -> None:
        cas = (
            Cascade("Romance-morph")
            .add("p > b / V _ V", id="voicing", block_morpheme=True)
            .add("+ > :null:", id="fusion")
        )
        assert " ".join(cas.derive("r e + p u t a").output) == "r e p u t a"
        assert " ".join(cas.derive("r e + p a p a").output) == "r e p a b a"
        assert " ".join(cas.derive("l u p u").output) == "l u b u"

        # JSON serialization preserves block_morpheme
        reloaded = Cascade.from_json(cas.to_json())
        assert reloaded.laws[0].block_morpheme is True
        assert reloaded.laws[1].block_morpheme is False
        assert " ".join(reloaded.derive("r e + p u t a").output) == "r e p u t a"

        # Latent backward from reputa discovers the vanished morpheme boundary +
        lat = _form_strs(cas.antecedents("r e p u t a", allow_latents=True, max_latents=1))
        assert "r e + p u t a" in lat
        assert "r e p u t a" not in lat
        assert "r + e p u t a" not in lat

        # From lubu (where voicing fired), no spurious + is invented
        lat_lubu = _form_strs(cas.antecedents("l u b u", allow_latents=True, max_latents=1))
        assert "l u p u" in lat_lubu
        assert "l u + b u" not in lat_lubu

        # Relative chronology proves voicing < fusion
        protos = {"reputa": "r e + p u t a", "lupu": "l u p u"}
        reflexes = {"reputa": "r e p u t a", "lupu": "l u b u"}
        ch = infer_chronology(cas, protos, reflexes)
        assert ch.given_score == 2 and ch.best_score == 2
        est = ch.established()
        assert len(est) == 1 and (est[0].earlier, est[0].later) == ("voicing", "fusion")

        # Audit confirms 100% regularity
        aud = audit(protos, {"W": cas}, {k: {"W": v} for k, v in reflexes.items()})
        assert aud.regular_rate("W") == 1.0

    def test_syllabification_across_opaque_morpheme(self) -> None:
        trans = Cascade("t").add("b > p / _.coda")
        block = Cascade("b").add("b > p / _.coda", block_morpheme=True)
        assert " ".join(trans.derive("s u b + a r k").output) == "s u b + a r k"
        assert " ".join(block.derive("s u b + a r k").output) == "s u p + a r k"


class TestSimulatedValidation:
    def test_simulated_150_forms_soundness_and_recovery(self) -> None:
        rng = random.Random(20261226)
        cons = ["p", "t", "k", "m", "n", "s", "l", "r"]
        vows = ["a", "e", "i", "o", "u"]

        c_lar = (
            Cascade("sim-lar")
            .add("e > a / h₂ _", id="h2-color")
            .add("e > o / h₃ _", id="h3-color")
            .add("V > @1[+long] / _ h₂|h₃ C", id="len")
            .add("h₂|h₃ > :null:", id="loss")
        )
        c_mor = (
            Cascade("sim-mor")
            .add("p > b / V _ V", id="voicing", block_morpheme=True)
            .add("t > d / V _ V", id="t-voicing", block_morpheme=True)
            .add("+ > :null:", id="fusion")
        )
        c_uml = (
            Cascade("sim-uml")
            .add("u > y / _ C C i", id="umlaut")
            .add("i > :null: / _ #", id="apocope")
        )

        # 50 laryngeal + lengthening forms
        rec_lar = 0
        for _ in range(50):
            lar = rng.choice(["h₂", "h₃"])
            proto = f"{lar} e {rng.choice(cons)} {rng.choice(vows)} {rng.choice(cons)}"
            daughter = " ".join(c_lar.derive(proto).output)
            cands = _form_strs(c_lar.antecedents(daughter, allow_latents=True, max_latents=1, limit=128))
            assert cands
            for f in cands:
                assert " ".join(c_lar.derive(f).output) == daughter
            if proto in cands:
                rec_lar += 1
        assert rec_lar == 50

        # 50 morphology-blocked + fusion forms
        rec_mor = 0
        for _ in range(50):
            stop = rng.choice(["p", "t"])
            proto = f"{rng.choice(cons)} {rng.choice(vows)} + {stop} {rng.choice(vows)} {rng.choice(cons)}"
            daughter = " ".join(c_mor.derive(proto).output)
            cands = _form_strs(c_mor.antecedents(daughter, allow_latents=True, max_latents=1, limit=128))
            assert cands
            for f in cands:
                assert " ".join(c_mor.derive(f).output) == daughter
            if proto in cands:
                rec_mor += 1
        assert rec_mor == 50

        # 50 counterbleeding umlaut + apocope forms
        rec_uml = 0
        for _ in range(50):
            proto = f"{rng.choice(cons)} u {rng.choice(cons)} {rng.choice(cons)} i"
            daughter = " ".join(c_uml.derive(proto).output)
            cands = _form_strs(c_uml.antecedents(daughter, allow_latents=True, max_latents=1, limit=128))
            assert cands
            for f in cands:
                assert " ".join(c_uml.derive(f).output) == daughter
            if proto in cands:
                rec_uml += 1
        assert rec_uml == 50


def test_cli_block_morpheme_and_latents(tmp_path: Path) -> None:
    cli = Path(__file__).resolve().parents[1] / "build" / "alteruphono"
    if not cli.exists():
        return
    rules_file = tmp_path / "morph.rules"
    rules_file.write_text("[block-morpheme] p > b / V _ V\n+ > :null:\n", encoding="utf-8")
    der = json.loads(
        subprocess.check_output(
            [str(cli), "--json", "derive", str(rules_file), "r e + p u t a"], text=True
        )
    )
    assert der["output"] == "r e p u t a"
    ant = json.loads(
        subprocess.check_output(
            [str(cli), "--json", "antecedents", "--latents", "1", str(rules_file), "r e p u t a"],
            text=True,
        )
    )
    assert "r e + p u t a" in ant["antecedents"]
    assert "r e p u t a" not in ant["antecedents"]
