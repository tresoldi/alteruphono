"""The change model (docs/v2/DESIGN.md section 6): data extraction, fitting
and calibration. Training data and its split are fixed by TRAINING_SPLIT.md.
Needs numpy and scipy (the [fit] extra); the rule engine and ChangeModel do not."""

from alteruphono.model.pack import ChangeModel

__all__ = ["ChangeModel"]
