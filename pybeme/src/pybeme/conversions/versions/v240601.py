"""
Convert `Simulator` object to version `v24.06.01` from previous version (`v24.06.00`).

Breaking changes in this version:
- Fixed a bug with when calculating the integral of the reliability metric.
- Removed alternative `AliasedKey`s
    - `"Type", "Name"` -> `"Type"` (for pagmo containers serialisation)
    - `"nsga2"` -> `"pagmo::nsga2"`
    - `"WDS inp", "AT inp"` -> `"AT inp"`
    - `"WDS UDEGs", "AT subnets"` -> `"AT subnets"`
    - `"Tank costs", "Tank options"` -> `"Tank options"`
    - `"Operations", "Pump group operations"` -> `"Pump group operations"`
- Aligned `pagmo::nsga2` algorithm's default values with the `pagmo` library.
"""

from __future__ import annotations

from typing import TYPE_CHECKING
from packaging.version import Version
from .v240401 import VERSION as PREVIOUS_BC

__all__ = ["PREVIOUS_BC", "VERSION", "RESULTS_CHANGE", "WARNING_MESSAGE"]

if TYPE_CHECKING:
    from ...simulator import Simulator

VERSION = Version("24.06.01")
RESULTS_CHANGE = True
WARNING_MESSAGE = (
    f"Results from version {VERSION} are known to differ from previous "
    "versions because of a known bug in the code."
)

def _upgrade(simr: Simulator) -> None:
    pass

def _downgrade(simr: Simulator) -> None:
    pass