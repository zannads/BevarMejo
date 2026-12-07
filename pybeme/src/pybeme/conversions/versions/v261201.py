"""
Convert Simulator object to version 26.12.01 from previous version (26.12.0).

In this version, the following changed:
1. `anytown` and `anytown_systol25` problems have been merged.
    - The `anytown_systol25` problem doesn't exist anymore on its own and its
        formulations can be retrieved as `anytown::systol25::<formulation>`, 
        making it coherent with the other anytown formulations.
    - Some problem parameters' keys changed for both problems:
        - anytown_systol25:
            - "anytown_eps_inp" -> "eps_inp"
            - "anytown_fireflow_inp" -> "fireflow_inp" (optional)
        - anytown
            - "at_inp" -> "eps_inp"
            - "at_subnets" -> "eps_subnetworks" (optional)
"""
from __future__ import annotations

from typing import TYPE_CHECKING
from packaging.version import Version

# from .v261200 import VERSION as PREVIOUS
PREVIOUS = Version("26.12.0")

if TYPE_CHECKING:
    from ...simulator import Simulator

VERSION = Version("26.12.1")

def upgrade(simr: Simulator) -> None:
    current = Version(simr.data["bemelib_version"])
    if not PREVIOUS <= current < VERSION:
        raise ValueError(
            f"Cannot upgrade to {VERSION}: the current version must be "
            f">= {PREVIOUS} and < {VERSION}, but is {current}."
        )

    problem = simr.data['problem']
    ptype: str = problem['type']
    pparams = problem['parameters']

    if ptype.startswith("bevarmejo::anytown_systol25::"):
        
        systol25_form = ptype.split("::")[-1]
        problem['type'] = "::".join(["bevarmejo", "anytown", "systol25", systol25_form])
        
        _rename_problem_param(simr, "anytown_eps_inp", "eps_inp")
        if "anytown_fireflow_inp" in pparams:
            _rename_problem_param(simr, "anytown_fireflow_inp", "fireflow_inp")

    elif ptype.startswith("bevarmejo::anytown::"):
        
        _rename_problem_param(simr, "at_inp", "eps_inp")
        if "at_subnets" in problem['parameters']:
            _rename_problem_param(simr, "at_subnets", "eps_subnetworks")

        # TODO: dvs order
    
    simr.data["bemelib_version"] = f"v{VERSION}"

    return

def downgrade(simr: Simulator) -> None:
    current = Version(simr.data["bemelib_version"])
    if current < VERSION:
        raise ValueError(
            f"Cannot downgrade across {VERSION}: the current version must be "
            f">= {VERSION}, but is {current}."
        )

    problem = simr.data['problem']
    ptype: str = problem['type']
    pparams = problem['parameters']

    if ptype.startswith("bevarmejo::anytown::systol25::"):

        if "fireflow_inp" in pparams:
            _rename_problem_param(simr, "fireflow_inp", "anytown_fireflow_inp")
        _rename_problem_param(simr, "eps_inp", "anytown_eps_inp")

        systol25_form = ptype.split("::")[-1]
        problem['type'] = "::".join(["bevarmejo", "anytown_systol25", systol25_form])        

    elif ptype.startswith("bevarmejo::anytown"):

        # TODO: dvs order

        if "eps_subnetworks" in problem['parameters']:
            _rename_problem_param(simr, "eps_subnetworks", "at_subnets")
        _rename_problem_param(simr, "eps_inp", "at_inp")    
    
    simr.data["bemelib_version"] = f"v{PREVIOUS}"

    return

def _rename_problem_param(simr: Simulator, old: str, new: str) -> None:
    problem = simr.data["problem"]

    params = problem["parameters"]
    if new in params:
        raise ValueError(f"Cannot rename {old}: {new} already exists")

    params[new] = params.pop(old)  # Raises KeyError if old is missing.

    return
