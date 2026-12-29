"""
Convert `Simulator` objects from v26.12.3 to v26.12.4.

Anytown now requires an explicit objectives array. The migration expands the
previous formulation defaults or existing objective entries with their
v26.12.3 parameter defaults. Systol all-reliability mechanical and fire
objectives are replaced with their constraint-gated counterparts, carrying
over the tiered constraints from the Todini objective. Fitness values are
preserved for the existing experiments.
"""

from __future__ import annotations

from copy import deepcopy
from typing import TYPE_CHECKING

from packaging.version import Version

from .v261203 import VERSION as PREVIOUS_BC, _DEFAULT_OBJECTIVES

if TYPE_CHECKING:
    from ...simulator import Simulator

VERSION = Version("26.12.4")
RESULTS_CHANGE = False
WARNING_MESSAGE = None

_NPC = "anytown_net_present_cost"
_OPEX = "anytown_daily_opex"
_PRESSURE_ADJUSTED = "anytown_todini_res_idx_pressure_adj"
_CONSTRAINTS = "anytown_tiered_constraints"
_TRI = "todini_resilience_index"
_TIERED_TRI = "anytown_tiered_todini_res_idx"
_MRE = "mechanical_reliability_estimator"
_TIERED_MRE = "anytown_tiered_mechanical_reliability_estimator"
_FIRE = "anytown_fire_undelivered_demand"
_TIERED_FIRE = "anytown_tiered_fire_undelivered_demand"
_MULTI_MRE = "anytown_systol_multi_mechanical_reliability_estimator"
_MULTI_FIRE = "anytown_systol_multi_fire_undelivered_demand"
_SYSTOL_AR = "bevarmejo::anytown::systol25::all_rel"

_OBJECTIVES_KEYS = (
    "objectives", "Objectives",
)
_TYPE_KEYS = ("type", "Type")
_PARAMETER_KEYS = ("parameters", "Parameters", "params", "Params")
_ALIASES = {
    "discount_rate": (
        "discount_rate", "Discount rate", "discountRate", "DiscountRate",
        "discount-rate",
    ),
    "amortization_years": (
        "amortization_years", "Amortization years", "amortizationYears",
        "AmortizationYears", "amortization-years",
    ),
    "n_ds_failed_sols": (
        "n_ds_failed_sols", "N ds failed sols", "nDsFailedSols",
        "NDsFailedSols", "n-ds-failed-sols",
    ),
    "n_ds_unsati_sols": (
        "n_ds_unsati_sols", "N ds unsati sols", "nDsUnsatiSols",
        "NDsUnsatiSols", "n-ds-unsati-sols",
    ),
    "time_reduction": (
        "time_reduction", "Time reduction", "timeReduction", "TimeReduction",
        "time-reduction",
    ),
}

_CONSTRAINT_DEFAULTS = {"n_ds_failed_sols": 0, "n_ds_unsati_sols": 0}
_PARAMETER_DEFAULTS = {
    _NPC: {"discount_rate": 0.12, "amortization_years": 20},
    _OPEX: {},
    _PRESSURE_ADJUSTED: {},
    _CONSTRAINTS: _CONSTRAINT_DEFAULTS,
    _TRI: {"time_reduction": "mean"},
    _TIERED_TRI: {
        _CONSTRAINTS: _CONSTRAINT_DEFAULTS,
        _TRI: {"time_reduction": "mean"},
    },
    _MRE: {},
    _TIERED_MRE: {_CONSTRAINTS: _CONSTRAINT_DEFAULTS, _MRE: {}},
    _FIRE: {},
    _TIERED_FIRE: {_CONSTRAINTS: _CONSTRAINT_DEFAULTS, _FIRE: {}},
    _MULTI_MRE: {_CONSTRAINTS: _CONSTRAINT_DEFAULTS, _MRE: {}},
    _MULTI_FIRE: {_CONSTRAINTS: _CONSTRAINT_DEFAULTS, _FIRE: {}},
}

def _key(data: dict, aliases: tuple[str, ...]) -> str | None:
    present = [key for key in aliases if key in data]
    if len(present) > 1:
        raise ValueError(f"Multiple aliases for {aliases[0]}: {present}")
    return present[0] if present else None


def _expand_parameters(params: object, defaults: dict) -> dict:
    if not isinstance(params, dict):
        raise ValueError("Objective parameters must be an object.")
    expanded = deepcopy(params)
    for name, default in defaults.items():
        key = _key(expanded, _ALIASES.get(name, (name,)))
        value = expanded.pop(key) if key is not None else deepcopy(default)
        if isinstance(default, dict):
            value = _expand_parameters(value, default)
        expanded[name] = value
    return expanded


def _expand_objective(objective: object) -> dict:
    if isinstance(objective, str):
        objective_type = objective
        params = {}
    elif isinstance(objective, dict):
        type_key = _key(objective, _TYPE_KEYS)
        params_key = _key(objective, _PARAMETER_KEYS)
        if type_key is None:
            raise ValueError("An Anytown objective is missing its type.")
        objective_type = objective[type_key]
        params = objective[params_key] if params_key is not None else {}
    else:
        raise ValueError("An Anytown objective must be a string or an object.")

    if not isinstance(objective_type, str) or objective_type not in _PARAMETER_DEFAULTS:
        raise ValueError(f"Unknown Anytown objective: {objective_type!r}")
    return {
        "type": objective_type,
        "parameters": _expand_parameters(params, _PARAMETER_DEFAULTS[objective_type]),
    }


def _compact_parameters(params: dict, defaults: dict) -> dict:
    compact = deepcopy(params)
    for name, default in defaults.items():
        value = compact[name]
        if isinstance(default, dict):
            value = _compact_parameters(value, default)
        if value == default or (isinstance(default, dict) and not value):
            del compact[name]
        else:
            compact[name] = value
    return compact


def _upgrade(simr: Simulator) -> None:
    problem = simr.data["problem"]
    problem_type = problem["type"]
    if not problem_type.startswith("bevarmejo::anytown::"):
        return
    if problem_type not in _DEFAULT_OBJECTIVES:
        raise ValueError(f"Unknown Anytown formulation: {problem_type}")

    parameters = problem["parameters"]
    key = _key(parameters, _OBJECTIVES_KEYS)
    source = parameters[key] if key is not None else _DEFAULT_OBJECTIVES[problem_type]
    if not isinstance(source, (list, tuple)) or not source:
        raise ValueError("Anytown objectives must be a non-empty array.")
    objectives = [_expand_objective(objective) for objective in source]

    if problem_type == _SYSTOL_AR:
        if len(objectives) < 4 or [obj["type"] for obj in objectives[1:4]] != [
            _TIERED_TRI, _MRE, _FIRE
        ]:
            raise ValueError(
                "Cannot migrate Systol all-reliability objectives with the "
                "legacy fixed-index fitness behavior."
            )
        constraints = objectives[1]["parameters"][_CONSTRAINTS]
        for index, new_type, component in (
            (2, _MULTI_MRE, _MRE), (3, _MULTI_FIRE, _FIRE)
        ):
            objectives[index] = {
                "type": new_type,
                "parameters": {
                    _CONSTRAINTS: deepcopy(constraints),
                    component: objectives[index]["parameters"],
                },
            }

    if key is not None:
        del parameters[key]
    parameters["objectives"] = objectives


def _downgrade(simr: Simulator) -> None:
    problem = simr.data["problem"]
    problem_type = problem["type"]
    if not problem_type.startswith("bevarmejo::anytown::"):
        return

    parameters = problem["parameters"]
    key = _key(parameters, _OBJECTIVES_KEYS)
    if key is None or not isinstance(parameters[key], list) or not parameters[key]:
        raise ValueError("Anytown objectives must be a non-empty array.")
    objectives = [_expand_objective(objective) for objective in parameters[key]]

    if problem_type == _SYSTOL_AR:
        if len(objectives) < 4 or [obj["type"] for obj in objectives[1:4]] != [
            _TIERED_TRI, _MULTI_MRE, _MULTI_FIRE
        ]:
            raise ValueError("Cannot downgrade these Systol all-reliability objectives.")
        constraints = objectives[1]["parameters"][_CONSTRAINTS]
        for index, component in ((2, _MRE), (3, _FIRE)):
            params = objectives[index]["parameters"]
            if params[_CONSTRAINTS] != constraints:
                raise ValueError("Cannot downgrade differing Systol constraints.")
            objectives[index] = {"type": component, "parameters": params[component]}

    converted = []
    for objective in objectives:
        objective_type = objective["type"]
        if objective_type in (_MULTI_MRE, _MULTI_FIRE):
            raise ValueError("Cannot downgrade a Systol multi objective.")
        if objective_type == _TRI:
            time_reduction = objective["parameters"]["time_reduction"]
        elif objective_type == _TIERED_TRI:
            time_reduction = objective["parameters"][_TRI]["time_reduction"]
        else:
            time_reduction = "mean"
        if time_reduction != "mean":
            raise ValueError(
                "Cannot downgrade a Todini objective with a non-mean "
                "time reduction."
            )
        params = _compact_parameters(
            objective["parameters"], _PARAMETER_DEFAULTS[objective_type]
        )
        converted.append(
            {"type": objective_type, "parameters": params} if params else objective_type
        )
    del parameters[key]
    parameters["objectives"] = converted
