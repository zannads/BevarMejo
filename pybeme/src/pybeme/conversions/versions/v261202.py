"""
Convert `Simulator` object to version `v26.12.02` from previous version (`v26.12.1`).

Breaking changes in this version:
- Default value of velocity constraint is "infinity", meaning it is deactivated.
    User must specify it to activate it.
    Before, `anytown::{mixed,rehab}::f{4,5,6}` and `anytown::operations::f2` 
    had default value 2.0, and `anytown::systol::*` had default value 1.5.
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

def _upgrade(simr: Simulator) -> None:
    problem = simr.data["problem"]
    old_default = _OLD_DEFAULTS.get(problem["type"])
    if old_default is None:
        return

    parameters = problem["parameters"]
    if _velocity_key(parameters) is None:
        parameters["pipe_max_velocity"] = old_default

def _downgrade(simr: Simulator) -> None:
    problem = simr.data["problem"]
    old_default = _OLD_DEFAULTS.get(problem["type"])
    if old_default is None:
        return

    parameters = problem["parameters"]
    key = _velocity_key(parameters)

    if key is None:
        raise ValueError(
            f"Cannot downgrade {problem['type']}: the velocity limit is "
            f"disabled, but the old default is {old_default} m/s."
        )

    if parameters[key] == old_default:
        del parameters[key]