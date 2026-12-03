from __future__ import annotations
from copy import copy, deepcopy
from typing import TYPE_CHECKING
from packaging.version import Version
from packaging.version import parse as parse_v

if TYPE_CHECKING:
    from ...simulator import Simulator

def to_version(
        simr: Simulator,
        requested_v: str | Version,
    ) -> Simulator:

    if not isinstance(requested_v, Version):
        requested_v = Version(requested_v)

    converted = copy(simr)
    converted.data = deepcopy(simr.data)
    
    # Logic will go here

    # For now just chnage the version
    converted.data["bemelib_version"] = "v"+str(requested_v)

    return converted