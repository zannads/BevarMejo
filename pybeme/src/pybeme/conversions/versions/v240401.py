"""
Convert Simulator object to version 24.04.01 from previous version (24.06.00).

In this version, the following changed:
??
"""

from __future__ import annotations

from typing import TYPE_CHECKING
from packaging.version import Version

# from .v261200 import VERSION as PREVIOUS
PREVIOUS = Version("23.06.00")

if TYPE_CHECKING:
    from ...simulator import Simulator

VERSION = Version("24.04.01")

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