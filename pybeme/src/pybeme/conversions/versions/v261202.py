"""
Convert `Simulator` object to version `v26.12.02` from previous version (`v26.12.1`).

Breaking changes in this version:
- Default value of velocity constraint is "infinity", meaning it is deactivated.
    User must specify it to activate it.
    Before, `anytown::{mixed,rehab}::f{4,5,6}` and `anytown::operations::f2` 
    had default value 2.0, and `anytown::systol::*` had default value 1.5.
- Renamed serialized Anytown option keys to remove double underscores.
    Existing saved experiments use the previous spellings:
    - `diameter__in` -> `diameter_in`
    - `cost_dup_city__per_ft` -> `cost_dup_city_per_ft`
    - `cost_dup_resi__per_ft` -> `cost_dup_resi_per_ft`
    - `cost_clean_city__per_ft` -> `cost_clean_city_per_ft`
    - `cost_clean_resi__per_ft` -> `cost_clean_resi_per_ft`
    - `cost__per_ft` -> `cost_per_ft`
    - `volume__gal` -> `volume_gal`
"""

from __future__ import annotations

from typing import TYPE_CHECKING
from packaging.version import Version
from .v261201 import VERSION as PREVIOUS_BC

__all__ = ["PREVIOUS_BC", "VERSION", "RESULTS_CHANGE", "WARNING_MESSAGE"]

if TYPE_CHECKING:
    from ...simulator import Simulator

VERSION = Version("26.12.2")
RESULTS_CHANGE = False
WARNING_MESSAGE = None

# ------------------------------------------------------------------------------
# To handle the new default velocity value 
_VELOCITY_KEYS = (
    "pipe_max_velocity",
    "Pipe max velocity",
    "pipe-max-velocity",
    "pipeMaxVelocity",
    "PipeMaxVelocity",
)

_OLD_DEFAULTS = {
    **{
        f"bevarmejo::anytown::{kind}::{form}": 2.0
        for kind in ("rehab", "mixed")
        for form in ("f4", "f5", "f6")
    },
    "bevarmejo::anytown::operations::f2": 2.0,
    **{
        f"bevarmejo::anytown::systol25::{form}": 1.5
        for form in ("hyd_rel", "mec_rel", "fire_rel", "all_rel")
    },
}

def _velocity_key(parameters: dict) -> str | None:
    keys = [key for key in _VELOCITY_KEYS if key in parameters]
    if len(keys) > 1:
        raise ValueError(f"Multiple pipe velocity keys: {keys}")
    return keys[0] if keys else None

# ------------------------------------------------------------------------------

# ------------------------------------------------------------------------------
# To handle the renamed option keys

_OLD_TO_NEW_KEYS = {
    "diameter__in": "diameter_in",
    "cost_dup_city__per_ft": "cost_dup_city_per_ft",
    "cost_dup_resi__per_ft": "cost_dup_resi_per_ft",
    "cost_clean_city__per_ft": "cost_clean_city_per_ft",
    "cost_clean_resi__per_ft": "cost_clean_resi_per_ft",
    "cost__per_ft": "cost_per_ft",
    "volume__gal": "volume_gal",
}
_NEW_TO_OLD_KEYS = {new: old for old, new in _OLD_TO_NEW_KEYS.items()}

def _rename_keys_recursive(value: object, renames: dict[str, str]) -> None:
    if isinstance(value, dict):
        for old, new in renames.items():
            if old in value:
                if new in value:
                    raise ValueError(f"Cannot rename {old!r}: {new!r} already exists")
                value[new] = value.pop(old)

        for child in value.values():
            _rename_keys_recursive(child, renames)
    elif isinstance(value, list):
        for child in value:
            _rename_keys_recursive(child, renames)

# ------------------------------------------------------------------------------

def _upgrade(simr: Simulator) -> None:
    problem = simr.data["problem"]
    parameters = problem["parameters"]
    
    old_default = _OLD_DEFAULTS.get(problem["type"])
    if old_default is not None:
        if _velocity_key(parameters) is None:
            parameters["pipe_max_velocity"] = old_default

    _rename_keys_recursive(parameters, renames=_OLD_TO_NEW_KEYS)

def _downgrade(simr: Simulator) -> None:
    problem = simr.data["problem"]
    parameters = problem["parameters"]

    old_default = _OLD_DEFAULTS.get(problem["type"])
    if old_default is not None:        
        key = _velocity_key(parameters)

        if key is None:
            raise ValueError(
                f"Cannot downgrade {problem['type']}: the velocity limit is "
                f"disabled, but the old default is {old_default} m/s."
            )

        if parameters[key] == old_default:
            del parameters[key]

    _rename_keys_recursive(parameters, renames=_NEW_TO_OLD_KEYS)