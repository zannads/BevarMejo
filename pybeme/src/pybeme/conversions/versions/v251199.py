"""
Convert Simulator object to version 25.11.99 from previous version (25.01.99).

In this version, the following changed:
??
"""

from __future__ import annotations

from typing import TYPE_CHECKING
from packaging.version import Version

# from .v261200 import VERSION as PREVIOUS
PREVIOUS = Version("25.01.99")

if TYPE_CHECKING:
    from ...simulator import Simulator

VERSION = Version("25.11.99")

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