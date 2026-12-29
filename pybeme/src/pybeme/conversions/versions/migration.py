from __future__ import annotations

from dataclasses import dataclass
from typing import TYPE_CHECKING, Callable, Protocol, Self
import warnings

from packaging.version import Version

if TYPE_CHECKING:
    from ...simulator import Simulator

MigrationFn = Callable[["Simulator"], None]


class MigrationModule(Protocol):
    @property
    def PREVIOUS_BC(self) -> Version: ...

    @property
    def VERSION(self) -> Version: ...

    @property
    def RESULTS_CHANGE(self) -> bool | Callable[["Simulator"], bool]: ...

    @property
    def WARNING_MESSAGE(self) -> str | None: ...

    @property
    def _upgrade(self) -> MigrationFn: ...

    @property
    def _downgrade(self) -> MigrationFn | None: ...


@dataclass(frozen=True)
class Migration:
    previous_bc: Version
    version: Version
    upgrade_fn: MigrationFn
    downgrade_fn: MigrationFn | None
    results_change: bool | Callable[["Simulator"], bool]
    warning_message: str | None = None

    @classmethod
    def from_module(cls, module: MigrationModule) -> Self:
        return cls(
            previous_bc=module.PREVIOUS_BC,
            version=module.VERSION,
            upgrade_fn=module._upgrade,
            downgrade_fn=module._downgrade,
            results_change=module.RESULTS_CHANGE,
            warning_message=module.WARNING_MESSAGE,
        )

    def upgrade(self, simr: Simulator, *, silence: bool = False, keep_fv: bool = False) -> None:
        current = Version(simr.data["bemelib_version"])
        if not self.previous_bc <= current < self.version:
            raise ValueError(
                f"Cannot upgrade to {self.version}: the current version must be "
                f">= {self.previous_bc} and < {self.version}, but is {current}."
            )
        self.upgrade_fn(simr)
        self._finish(simr, self.version, silence=silence, keep_fv=keep_fv)

    def downgrade(self, simr: Simulator, *, silence: bool = False, keep_fv: bool = False) -> None:
        current = Version(simr.data["bemelib_version"])
        if current < self.version:
            raise ValueError(
                f"Cannot downgrade across {self.version}: the current version must be "
                f">= {self.version}, but is {current}."
            )
        if self.downgrade_fn is None:
            raise ValueError(f"Downgrade across {self.version} is not supported")
        self.downgrade_fn(simr)
        self._finish(simr, self.previous_bc, silence=silence, keep_fv=keep_fv)

    def _finish(self, simr: Simulator, version: Version, *, silence: bool, keep_fv: bool) -> None:
        results_change = (
            self.results_change(simr)
            if callable(self.results_change) else self.results_change
        )
        if results_change:
            if not silence:
                warnings.warn(
                    self.warning_message or f"Results may change across version {self.version}.",
                    UserWarning,
                    stacklevel=3,
                )
            if not keep_fv:
                simr.data["fitness_vector"] = []
        simr.data["bemelib_version"] = f"v{version}"
