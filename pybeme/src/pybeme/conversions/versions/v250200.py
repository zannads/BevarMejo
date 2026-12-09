"""
Convert `Simulator` object to version `v25.02.00` from previous version (`v24.12.0`).

Breaking changes in this version:
- Upgraded the `EPANET` dependency from `beme-v24.6.18` to `beme-v24.12.21`
"""

from __future__ import annotations

from typing import TYPE_CHECKING
from packaging.version import Version
from .v241200 import VERSION as PREVIOUS_BC

__all__ = ["PREVIOUS_BC", "VERSION", "RESULTS_CHANGE", "WARNING_MESSAGE"]

if TYPE_CHECKING:
    from ...simulator import Simulator

VERSION = Version("25.02.00")
RESULTS_CHANGE = True
WARNING_MESSAGE = (
    f"Results from version {VERSION} are known to differ from previous "
    "versions because EPANET was upgraded from a previous dev version"
    " (@2024-06-18) to a newer one (@2024-12-21)."
)

def _upgrade(simr: Simulator) -> None:
    pass

def _downgrade(simr: Simulator) -> None:
    pass