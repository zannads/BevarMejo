"""
Convert `Simulator` object to version `v26.12.00` from previous version (`v26.11.0`).

Breaking changes in this version:
- Reorganized the build system and repository. No more old versions emulation.
- Upgraded the `pagmo` dependency from `v2.19.1` to `v2.20.0`.
- Upgraded the `EPANET` dependency from `beme-v25.9.30 (EPANET-v2.3.3)` to
   `beme-v26.02.19 (EPANET-v2.3.5)`.
"""

from __future__ import annotations

from typing import TYPE_CHECKING
from packaging.version import Version
from .v251200 import VERSION as PREVIOUS_BC

__all__ = ["PREVIOUS_BC", "VERSION", "RESULTS_CHANGE", "WARNING_MESSAGE"]

if TYPE_CHECKING:
    from ...simulator import Simulator

VERSION = Version("26.12.0")
RESULTS_CHANGE = True
WARNING_MESSAGE = (
    f"Results from version {VERSION} are known to differ from previous "
    "versions because EPANET was upgraded from 2.3.3 to 2.3.5."
)

def _upgrade(simr: Simulator) -> None:
    pass

def _downgrade(simr: Simulator) -> None:
    pass