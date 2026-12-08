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

# from .v261200 import VERSION as PREVIOUS
PREVIOUS = Version("26.11.0")

if TYPE_CHECKING:
    from ...simulator import Simulator

VERSION = Version("26.12.0")

def upgrade(simr: Simulator) -> None:
    current = Version(simr.data["bemelib_version"])
    if not PREVIOUS <= current < VERSION:
        raise ValueError(
            f"Cannot upgrade to {VERSION}: the current version must be "
            f">= {PREVIOUS} and < {VERSION}, but is {current}."
        )

    simr.data['bemelib_version'] = f"v{VERSION}"
    
    return

def downgrade(simr: Simulator) -> None:
    current = Version(simr.data["bemelib_version"])
    if current < VERSION:
        raise ValueError(
            f"Cannot downgrade across {VERSION}: the current version must be "
            f">= {VERSION}, but is {current}."
        )

    simr.data['bemelib_version'] = f"v{PREVIOUS}"
    
    return