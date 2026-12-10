"""
Convert `Simulator` object to version `v24.04.01` from previous version (`v24.04.00`).

Breaking changes in this version:
- Fixed a bug for which some time steps of the EPANET simulations were being
  skipped.
"""

from __future__ import annotations

from typing import TYPE_CHECKING
from packaging.version import Version
from .v230600 import VERSION as PREVIOUS_BC

__all__ = ["PREVIOUS_BC", "VERSION", "RESULTS_CHANGE", "WARNING_MESSAGE"]

if TYPE_CHECKING:
    from ...simulator import Simulator

VERSION = Version("24.04.01")
RESULTS_CHANGE = True
WARNING_MESSAGE = (
    f"Results from version {VERSION} are known to differ from previous "
    "versions because of a known bug in the code."
)

def _upgrade(simr: Simulator) -> None:
    pass

def _downgrade(simr: Simulator) -> None:
    pass