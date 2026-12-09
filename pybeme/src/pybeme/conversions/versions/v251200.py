"""
Convert `Simulator` object to version `v25.12.00` from previous version (`v25.06.2`).

Breaking changes in this version:
- Reorganized the build system and repository.
- Upgraded the `pagmo` dependency from `v2.19.0` to `v2.19.1`.
- Upgraded the `EPANET` dependency from `beme-v24.12.21` to `beme-v25.9.30
  (EPANET-v2.3.3)`
"""

from __future__ import annotations

from typing import TYPE_CHECKING
from packaging.version import Version
from .v250200 import VERSION as PREVIOUS_BC

__all__ = ["PREVIOUS_BC", "VERSION", "RESULTS_CHANGE", "WARNING_MESSAGE"]

if TYPE_CHECKING:
    from ...simulator import Simulator

VERSION = Version("25.12.0")
RESULTS_CHANGE = True
WARNING_MESSAGE = (
    f"Results from version {VERSION} are known to differ from previous "
    "versions because EPANET was upgraded from a previous dev version"
    " (@2024-12-21) to 2.3.3."
)

def _upgrade(simr: Simulator) -> None:
    pass

def _downgrade(simr: Simulator) -> None:
    pass