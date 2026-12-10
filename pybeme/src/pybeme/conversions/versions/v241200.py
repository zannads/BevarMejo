"""
Convert `Simulator` object to version `v24.12.00` from previous version (`v24.11.0`).

Breaking changes in this version:
- Reversed the direction of installed tanks' risers.
"""

from __future__ import annotations

from typing import TYPE_CHECKING
from packaging.version import Version
from .v241100 import VERSION as PREVIOUS_BC

__all__ = ["PREVIOUS_BC", "VERSION", "RESULTS_CHANGE", "WARNING_MESSAGE"]

if TYPE_CHECKING:
    from ...simulator import Simulator

VERSION = Version("24.12.00")
RESULTS_CHANGE = True
WARNING_MESSAGE = (
    f"Results from version {VERSION} are known to differ from previous "
    "versions because network elements in EPANET were installed with a different"
    " order."
)

def _upgrade(simr: Simulator) -> None:
    pass

def _downgrade(simr: Simulator) -> None:
    pass