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
    - Operations in the anytown decision vector of mixed problems are at the 
      end. Basically tanks moved earlier. We rearrange the dv based on the 
      mixed anytown problem sub-formulation (f1, f2, etc.).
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

        if ptype.startswith("bevarmejo::anytown::mixed::"):

            mixed_subform = ptype.split("::")[-1]

            if mixed_subform in ["f1", "f2", "f3", "f4"]:
                dv_size = 2
            elif mixed_subform == "f5":
                dv_size = 6
            elif mixed_subform == "f6":
                dv_size = 4
            else:
                raise ValueError(f"Unkown sub-formulation of `anytown` problem `mixed`: {mixed_subform}")

            max_n_installable_tanks = 2

            new_tanks_gene = dv_size * max_n_installable_tanks
            operations_gene = 24 

            new_dv = simr.data['decision_vector']
            new_dv = (
                new_dv[:-operations_gene-new_tanks_gene] + 
                new_dv[-new_tanks_gene:] + 
                new_dv[-operations_gene-new_tanks_gene:-new_tanks_gene]
            )
            simr.data['decision_vector'] = new_dv
    
    simr.data['bemelib_version'] = f"v{VERSION}"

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

        if ptype.startswith("bevarmejo::anytown::mixed::"):
        
            mixed_subform = ptype.split("::")[-1]

            if mixed_subform in ["f1", "f2", "f3", "f4"]:
                dv_size = 2
            elif mixed_subform == "f5":
                dv_size = 6
            elif mixed_subform == "f6":
                dv_size = 4
            else:
                raise ValueError(f"Unkown sub-formulation of `anytown` problem `mixed`: {mixed_subform}")

            max_n_installable_tanks = 2

            new_tanks_gene = dv_size * max_n_installable_tanks
            operations_gene = 24 

            new_dv = simr.data['decision_vector']
            new_dv = (
                new_dv[:-new_tanks_gene-operations_gene] + 
                new_dv[-operations_gene:] + 
                new_dv[-new_tanks_gene-operations_gene:-operations_gene]
            )
            simr.data['decision_vector'] = new_dv

        if "eps_subnetworks" in problem['parameters']:
            _rename_problem_param(simr, "eps_subnetworks", "at_subnets")
        _rename_problem_param(simr, "eps_inp", "at_inp")    
    
    simr.data['bemelib_version'] = f"v{PREVIOUS}"

    return

def _rename_problem_param(simr: Simulator, old: str, new: str) -> None:
    problem = simr.data["problem"]

    params = problem["parameters"]
    if new in params:
        raise ValueError(f"Cannot rename {old}: {new} already exists")

    params[new] = params.pop(old)  # Raises KeyError if old is missing.

    return
