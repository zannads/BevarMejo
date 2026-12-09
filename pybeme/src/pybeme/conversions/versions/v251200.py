"""
Convert Simulator object to version 25.12.00 from previous version (25.06.2)

In this version, the following changed:
1. Build system and repo organisation
2. Upgrade `pagmo` dependency from v2.19.0 -> 2.19.1
"""

from __future__ import annotations

from typing import TYPE_CHECKING
from packaging.version import Version
from .v250200 import VERSION as PREVIOUS_BC

__all__ = ["PREVIOUS_BC", "VERSION", "RESULTS_CHANGE", "WARNING_MESSAGE"]

if TYPE_CHECKING:
    from ...simulator import Simulator

VERSION = Version("25.12.0")
RESULTS_CHANGE = False
WARNING_MESSAGE = None

def _upgrade(simr: Simulator) -> None:
    pass

def _downgrade(simr: Simulator) -> None:
    pass