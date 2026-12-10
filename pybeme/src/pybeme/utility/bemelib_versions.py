from dataclasses import dataclass
from pathlib import Path
import subprocess
from typing import Tuple

from packaging import version
V = version.Version

from .._config import get_beme_project_path, get_use_quiet_builds

def _get_bemelib_compat_versions(
        dir: str | Path,
        subdir: str | Path,   
    ) -> Tuple[V, V]:

    dir = Path(dir)
    sim_exe = dir / subdir / "beme-sim"

    try:
        # Run the command: beme-sim --compat-range
        result = subprocess.run(
            [str(sim_exe), "--compat-range"],
            capture_output=True,
            text=True,    # Automatically decodes bytes to string
            check=True    # Raises an error if the C++ code crashes
        )
        
        # We expect the output to be "v25.1.0-v25.4.3", we parse it:
        output = result.stdout.strip()
        if "-" not in output:
            raise RuntimeError(
                f"Impossible to get the compatible versions for this beme executable: {dir}. "
                f"We expect a range of versions in output but we got: '{output}'"
            )

        start_v_str, end_v_str = output.split("-")
        start_v = version.parse(start_v_str)
        end_v = version.parse(end_v_str)
        
        return (start_v, end_v)
        
    except subprocess.CalledProcessError as e:
        raise RuntimeError(
            f"Impossible to get the compatible versions for this beme executable: {dir}. "
            "An error was raised while calling the beme executable.",
            f"Exit code: {e.returncode}\n"
            f"Stdout: {e.stdout}\n"
            f"Stderr: {e.stderr}"
        ) from e

def get_bemelib_build_compat_versions(version_dir: str | Path):
    return _get_bemelib_compat_versions(dir=version_dir, subdir="cli")

def get_bemelib_release_compat_versions(version_dir: str | Path):
    return _get_bemelib_compat_versions(dir=version_dir, subdir="bin")

def _get_bemelib_epanet_version(
        dir: str | Path,
        subdir: str | Path,   
    ) -> V:

    dir = Path(dir)
    sim_exe = dir / subdir / "beme-sim"
    
    try:
        # Run the command: beme-sim --epanet-version
        result = subprocess.run(
            [str(sim_exe), "--epanet-version"],
            capture_output=True,
            text=True,    # Automatically decodes bytes to string
            check=True    # Raises an error if the C++ code crashes
        )
        
        # We expect the output to be "v25.1.0", we simply parse it.
        output = result.stdout.strip()
        return version.parse(output)
        
    except subprocess.CalledProcessError as e:
        raise RuntimeError(
            f"Impossible to get the epanet versions for this beme executable: {version_dir}. "
            "An error was raised while calling the beme executable.",
            f"Exit code: {e.returncode}\n"
            f"Stdout: {e.stdout}\n"
            f"Stderr: {e.stderr}"
        ) from e

def get_bemelib_build_epanet_version(version_dir: Path):
    return _get_bemelib_epanet_version(dir=version_dir, subdir="cli")

def get_bemelib_release_epanet_version(version_dir: Path):
    return _get_bemelib_epanet_version(dir=version_dir, subdir="bin")

def get_owa_epanet_version(beme_epanet_version: str | V):
    if isinstance(beme_epanet_version, str):
        v = version.parse(beme_epanet_version)
    else:
        v = beme_epanet_version

    if v < V("25.7.17"):
        return 2.2
    else:
        return 2.3

@dataclass(frozen=True)
class BeMelibReleaseInfo:
    name: str
    version: V
    full_path: Path
    epanet_beme_version: V
    epanet_owa_version: float
    compat_range: tuple[V, V]
    _is_build: bool

    @classmethod
    def from_build_dir(cls, build_dir: Path) -> "BeMelibReleaseInfo":
        compat_range = get_bemelib_build_compat_versions(build_dir)
        epanet_beme_ver = get_bemelib_build_epanet_version(build_dir)

        return cls(
            name=build_dir.name,
            version=compat_range[1],
            full_path=build_dir,
            epanet_beme_version=epanet_beme_ver,
            epanet_owa_version=get_owa_epanet_version(epanet_beme_ver),
            compat_range=compat_range,
            _is_build=True,
        )

    @classmethod
    def from_release_dir(cls, release_dir: Path) -> "BeMelibReleaseInfo":
        compat_range = get_bemelib_release_compat_versions(release_dir)
        epanet_beme_ver = get_bemelib_release_epanet_version(release_dir)

        return cls(
            name=release_dir.name,
            version=compat_range[1],
            full_path=release_dir,
            epanet_beme_version=epanet_beme_ver,
            epanet_owa_version=get_owa_epanet_version(epanet_beme_ver),
            compat_range=compat_range,
            _is_build=False,
        )

    @property
    def _exe_dir(self) -> Path:
        return self.full_path / ("cli" if self._is_build else "bin")

    @property
    def sim_exe(self) -> Path:
        return self._exe_dir / "beme-sim"

    @property
    def opt_exe(self) -> Path:
        return self._exe_dir / "beme-opt"

def get_bemelib_installed_releases() -> set[BeMelibReleaseInfo]:
    """
    Return the bemelib releases installed in the project's 'releases' folder.

    Args:
        
    Returns:
        set[BeMelibReleaseInfo]: Releases whose executable could be queried
            successfully. Folders that fail are skipped with a printed warning.

    Raises:
        RuntimeError: If the project has no 'releases' folder.
    """

    beme_dir = get_beme_project_path()
    releases_dir = beme_dir / "releases"
    if not releases_dir.exists():
        raise RuntimeError(
                f"Impossible to retrieve the bemelib releases in the beme project.",
                "Path doesn't contain the 'releases' folder",
                f"Path: '{beme_dir}'"
            )

    releases:list[Path] = []
    for item in releases_dir.iterdir():
        if not item.is_dir():
            continue
        if not get_use_quiet_builds() and item.name.endswith("-quiet"):
            continue
        if get_use_quiet_builds() and not item.name.endswith("-quiet"):
            continue

        releases.append(item)

    installed_releases: set[BeMelibReleaseInfo] = set()
    for release in releases:
        try:
            installed_releases.add(
                BeMelibReleaseInfo.from_release_dir(release)
            )
        except Exception as e:
            print(
                f"Folder {release} in 'releases' directory does not contain a compatible bemelib release."
            )
            print(f"Exception: {e}")

    return installed_releases


def get_working_bemelib_release(
        problem_version: str | V,
    ) -> BeMelibReleaseInfo:
    """
    Find the installed bemelib release able to run a given problem version.

    A release is selected when the problem version falls inside its
    compatibility range (as reported by `beme-sim --compat-range`).

    Args:
        problem_version: Version of the problem file, either as a string
            (e.g. 'v25.2.0' or '25.2.0') or as a `packaging.version.Version`.
        
    Returns:
        BeMelibReleaseInfo: The first matching release found in the project's
            'releases' folder.

    Raises:
        RuntimeError: If no installed release is compatible with the version.
    """
    ver = (version.parse(problem_version.lstrip("v"))
           if isinstance(problem_version, str) else problem_version)

    # Sorted by (version, name) so the choice never depends on set order
    releases = sorted(
        get_bemelib_installed_releases(),
        key=lambda r: (r.version, r.name),
    )

    for release in releases:
        min_v, max_v = release.compat_range
        if min_v <= ver <= max_v:
            return release

    raise RuntimeError(
        "Impossible to find a working release of bemelib in the set project path."
    )

def is_latest_bemelib_release(v: BeMelibReleaseInfo | V | str) -> bool:
    if isinstance(v, BeMelibReleaseInfo):
        v = v.version
    elif isinstance(v, str):
        v = V(v.lstrip("v"))

    releases = get_bemelib_installed_releases()
    return (len(releases)>0) and (v == max(r.version for r in releases))