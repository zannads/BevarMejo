"""
Convert Simulator object to version 26.12.00 from previous version (26.11.0).

In this version, the following changed:
1. Build system, like the code doesn't emulate older versions anymore.
2. Upgrade dependencies:
   - Pagmo 2.19.1 -> 2.20.0
   - EPANET 2.3.3 -> 2.3.5
"""

from __future__ import annotations

from typing import TYPE_CHECKING
from packaging.version import Version
from .v251200 import VERSION as PREVIOUS_BC

__all__ = ["PREVIOUS_BC", "VERSION", "RESULTS_CHANGE", "WARNING_MESSAGE"]

if TYPE_CHECKING:
    from ...simulator import Simulator

VERSION = Version("26.12.0")
RESULTS_CHANGE = False
WARNING_MESSAGE = None

def _upgrade(simr: Simulator) -> None:
    pass

def _downgrade(simr: Simulator) -> None:
    pass