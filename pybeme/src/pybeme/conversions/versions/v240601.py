"""
Convert Simulator object to version 24.06.01 from previous version (24.06.00).

In this version, the following changed:
??
"""

from __future__ import annotations

from typing import TYPE_CHECKING
from packaging.version import Version
from .v240401 import VERSION as PREVIOUS_BC

__all__ = ["PREVIOUS_BC", "VERSION", "RESULTS_CHANGE", "WARNING_MESSAGE"]

if TYPE_CHECKING:
    from ...simulator import Simulator

VERSION = Version("24.06.01")
RESULTS_CHANGE = False
WARNING_MESSAGE = None

def _upgrade(simr: Simulator) -> None:
    pass

def _downgrade(simr: Simulator) -> None:
    pass