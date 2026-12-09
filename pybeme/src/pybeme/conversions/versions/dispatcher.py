from __future__ import annotations
from copy import copy, deepcopy
from dataclasses import dataclass
from typing import TYPE_CHECKING, Callable

from packaging.version import Version

if TYPE_CHECKING:
    from ...simulator import Simulator

from . import v240401
from . import v240601
from . import v241100
from . import v241200
from . import v250200
from . import v251200
from . import v261200
from . import v261201

MigrationFn = Callable[["Simulator"], None]

@dataclass(frozen=True)
class Migration:
    version: Version
    upgrade: Callable[[Simulator], None]
    downgrade: Callable[[Simulator], None] | None

MIGRATIONS = (
    Migration(v240401.VERSION, v240401.upgrade, v240401.downgrade),
    Migration(v240601.VERSION, v240601.upgrade, v240601.downgrade),
    Migration(v241100.VERSION, v241100.upgrade, v241100.downgrade),
    Migration(v241200.VERSION, v241200.upgrade, v241200.downgrade),
    Migration(v250200.VERSION, v250200.upgrade, v250200.downgrade),
    Migration(v251200.VERSION, v251200.upgrade, v251200.downgrade),
    Migration(v261200.VERSION, v261200.upgrade, v261200.downgrade),
    Migration(v261201.VERSION, v261201.upgrade, v261201.downgrade),
)

def to_version(
        simr: Simulator,
        requested_v: str | Version,
    ) -> Simulator:

    source = Version(simr.data["bemelib_version"])
    target = Version(str(requested_v))

    # Also validate source and target against the range of versions
    # whose migration history is known.
    converted = copy(simr)
    converted.data = deepcopy(simr.data)

    if source < target:
        for migration in MIGRATIONS:
            if source < migration.version <= target:
                migration.upgrade(converted)

    elif target < source:
        for migration in reversed(MIGRATIONS):
            if target < migration.version <= source:
                if migration.downgrade is None:
                    raise ValueError(
                        f"Downgrade across {migration.version} is not supported"
                    )
                migration.downgrade(converted)

    return converted
