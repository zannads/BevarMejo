from __future__ import annotations

from copy import copy, deepcopy
from typing import TYPE_CHECKING

from packaging.version import Version

from . import (
    v240401, v240601, v241100, v241200, v250200, v251200, v261200, v261201,
    v261202, v261203, v261204
)
from .migration import Migration

if TYPE_CHECKING:
    from ...simulator import Simulator

MIGRATIONS = (
    Migration.from_module(v240401),
    Migration.from_module(v240601),
    Migration.from_module(v241100),
    Migration.from_module(v241200),
    Migration.from_module(v250200),
    Migration.from_module(v251200),
    Migration.from_module(v261200),
    Migration.from_module(v261201),
    Migration.from_module(v261202),
    Migration.from_module(v261203),
    Migration.from_module(v261204),
)

# Extreme version boundaries
from . import v230600
FIRST_VERSION = v230600.VERSION
from importlib.metadata import version as package_version
LATEST_KNOWN_VERSION = Version(package_version("pybeme"))

def to_version(
        simr: Simulator,
        requested_v: str | Version,
        *,
        silence: bool = False,
        keep_fv: bool = False,
    ) -> Simulator:
    source = Version(simr.data["bemelib_version"])
    target = Version(str(requested_v))

    for label, version in (("source", source), ("target", target)):
        if (version.is_prerelease or version.is_postrelease or version.is_devrelease
                or version.local is not None or version.epoch != 0
                or len(version.release) != 3 or not 1 <= version.release[1] <= 12
                or version.release[2] > 99
                or not FIRST_VERSION <= version <= LATEST_KNOWN_VERSION):
            raise ValueError(f"Unsupported {label} version: {version}")

    converted = copy(simr)
    converted.data = deepcopy(simr.data)

    if source < target:
        for migration in MIGRATIONS:
            if source < migration.version <= target:
                migration.upgrade(converted, silence=silence, keep_fv=keep_fv)
    elif target < source:
        for migration in reversed(MIGRATIONS):
            if target < migration.version <= source:
                migration.downgrade(converted, silence=silence, keep_fv=keep_fv)

    converted.data["bemelib_version"] = f"v{target}"
    return converted
