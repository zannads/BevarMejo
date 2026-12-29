"""
Convert `Simulator` object to version `v26.12.3` from previous version (`v26.12.2`).

Breaking changes in this version:
- The keys "n_ds_failed_sols" and "n_ds_unsati_sols" are now parameters of
  the tiered objective functions rather than the Anytown problem.
"""

from __future__ import annotations

from typing import TYPE_CHECKING
from packaging.version import Version
from .v261202 import VERSION as PREVIOUS_BC

__all__ = ["PREVIOUS_BC", "VERSION", "RESULTS_CHANGE", "WARNING_MESSAGE"]

if TYPE_CHECKING:
    from ...simulator import Simulator

VERSION = Version("26.12.3")
WARNING_MESSAGE = "The Todini Resilience Index Pressure Adjusted returns a different value when a simulation fails (Todini Ir = 0.0)."

_NPC = "anytown_net_present_cost"
_OPEX = "anytown_daily_opex"
_PRESSURE_ADJUSTED = "anytown_todini_res_idx_pressure_adj"
_TIERED_TRI = "anytown_tiered_todini_res_idx"
_TIERED_MRE = "anytown_tiered_mechanical_reliability_estimator"
_TIERED_FIRE = "anytown_tiered_fire_undelivered_demand"
_TIERED_CONSTRAINTS = "anytown_tiered_constraints"

_DEFAULT_OBJECTIVES = {
    **{
        f"bevarmejo::anytown::{kind}::{form}": (_NPC, _PRESSURE_ADJUSTED)
        for kind in ("rehab", "mixed")
        for form in ("f1", "f2")
    },
    "bevarmejo::anytown::operations::f1": (_OPEX, _PRESSURE_ADJUSTED),
    "bevarmejo::anytown::twophases::f1": (_NPC, _PRESSURE_ADJUSTED),
    **{
        f"bevarmejo::anytown::{kind}::{form}": (_NPC, _TIERED_TRI)
        for kind in ("rehab", "mixed")
        for form in ("f3", "f4", "f5", "f6")
    },
    "bevarmejo::anytown::operations::f2": (_NPC, _TIERED_TRI),
    "bevarmejo::anytown::systol25::hyd_rel": (_NPC, _TIERED_TRI),
    "bevarmejo::anytown::systol25::mec_rel": (_NPC, _TIERED_MRE),
    "bevarmejo::anytown::systol25::fire_rel": (_NPC, _TIERED_FIRE),
    "bevarmejo::anytown::systol25::all_rel": (
        _NPC, _TIERED_TRI, "mechanical_reliability_estimator",
        "anytown_fire_undelivered_demand",
    ),
}

_LEGACY_KEYS = {
    "n_ds_failed_sols": (
        "n_ds_failed_sols", "N ds failed sols", "n-ds-failed-sols",
        "nDsFailedSols", "NDsFailedSols",
    ),
    "n_ds_unsati_sols": (
        "n_ds_unsati_sols", "N ds unsati sols", "n-ds-unsati-sols",
        "nDsUnsatiSols", "NDsUnsatiSols",
    ),
}
_OBJECTIVES_KEYS = (
    "objectives", "Objectives",
)
_TIERED_OBJECTIVES = {_TIERED_TRI, _TIERED_MRE, _TIERED_FIRE}

def _results_change(simr: Simulator) -> bool:
    problem = simr.data["problem"]
    if not problem["type"].startswith("bevarmejo::anytown::"):
        return False

    return any(f == _PRESSURE_ADJUSTED for f in _DEFAULT_OBJECTIVES[problem["type"]])

RESULTS_CHANGE = _results_change


def _upgrade(simr: Simulator) -> None:

    problem = simr.data["problem"]
    problem_type = problem["type"]
    if not problem_type.startswith("bevarmejo::anytown::"):
        return
    
    parameters = problem["parameters"]
    legacy = {}
    keys_to_remove = []
    for canonical, aliases in _LEGACY_KEYS.items():
        present = [key for key in aliases if key in parameters]
        if len(present) > 1:
            raise ValueError(f"Multiple aliases for {canonical}: {present}")
        if present:
            legacy[canonical] = parameters[present[0]]
            keys_to_remove.append(present[0])

    if not legacy:
        return

    if any(key in parameters for key in _OBJECTIVES_KEYS):
        raise ValueError(
            "Cannot migrate legacy Anytown parameters: objectives already exist."
        )
    if problem_type not in _DEFAULT_OBJECTIVES:
        raise ValueError(f"Unknown Anytown formulation: {problem_type}")

    objectives = []
    for objective_type in _DEFAULT_OBJECTIVES[problem_type]:
        if objective_type in _TIERED_OBJECTIVES:
            objectives.append({
                "type": objective_type,
                "parameters": {_TIERED_CONSTRAINTS: legacy.copy()},
            })
        else:
            objectives.append(objective_type)

    for key in keys_to_remove:
        del parameters[key]
    parameters["objectives"] = objectives


def _downgrade(simr: Simulator) -> None:
    problem = simr.data["problem"]
    problem_type = problem["type"]
    if not problem_type.startswith("bevarmejo::anytown::"):
        return

    parameters = problem["parameters"]
    objective_keys = [key for key in _OBJECTIVES_KEYS if key in parameters]
    if not objective_keys:
        return

    def unsupported() -> None:
        raise ValueError(
            "Cannot downgrade custom Anytown objectives to version 26.12.2."
        )

    if len(objective_keys) != 1 or problem_type not in _DEFAULT_OBJECTIVES:
        unsupported()

    objectives = parameters[objective_keys[0]]
    defaults = _DEFAULT_OBJECTIVES[problem_type]
    if not isinstance(objectives, list) or len(objectives) != len(defaults):
        unsupported()

    legacy = {}
    for objective, default in zip(objectives, defaults):
        if objective == default:
            continue
        if (default not in _TIERED_OBJECTIVES or not isinstance(objective, dict)
                or set(objective) != {"type", "parameters"}
                or objective["type"] != default):
            unsupported()

        obj_params = objective["parameters"]
        if not isinstance(obj_params, dict) or set(obj_params) != {_TIERED_CONSTRAINTS}:
            unsupported()
        constraints = obj_params[_TIERED_CONSTRAINTS]
        if (not isinstance(constraints, dict)
                or not constraints
                or not set(constraints).issubset(_LEGACY_KEYS)):
            unsupported()
        legacy.update(constraints)

    if any(key in parameters for aliases in _LEGACY_KEYS.values() for key in aliases):
        raise ValueError("Cannot downgrade: legacy Anytown parameters already exist.")

    del parameters[objective_keys[0]]
    parameters.update(legacy)
