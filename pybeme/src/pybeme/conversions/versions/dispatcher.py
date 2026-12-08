from __future__ import annotations
from copy import copy, deepcopy
from dataclasses import dataclass
from typing import TYPE_CHECKING, Callable

from packaging.version import Version

if TYPE_CHECKING:
    from ...simulator import Simulator
from . import v251199
from . import v261100
from . import v261200
from . import v261201

MigrationFn = Callable[["Simulator"], None]

@dataclass(frozen=True)
class Migration:
    version: Version
    upgrade: Callable[[Simulator], None]
    downgrade: Callable[[Simulator], None] | None

MIGRATIONS = (
    Migration(v251199.VERSION, v251199.upgrade, v251199.downgrade),
    Migration(v261100.VERSION, v261100.upgrade, v261100.downgrade),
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
