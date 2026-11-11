from dataclasses import dataclass
import pathlib
import subprocess

from packaging import version
V = version.Version

from .._config import get_beme_project_path

def get_bemelib_release_compat_versions(version_dir: pathlib.Path):
    try:
        # Run the command: beme-sim --compat-range
        result = subprocess.run(
            [str(version_dir)+"/cli/beme-sim", "--compat-range"],
            capture_output=True,
            text=True,    # Automatically decodes bytes to string
            check=True    # Raises an error if the C++ code crashes
        )
        
        # We expect the output to be "v25.1.0-v25.4.3", we parse it:
        output = result.stdout.strip()
        if "-" not in output:
            raise RuntimeError(
                f"Impossible to get the compatible versions for this beme executable: {version_dir}. "
                f"We expect a range of versions in output but we got: '{output}'"
            )

        start_v_str, end_v_str = output.split("-")
        start_v = version.parse(start_v_str)
        end_v = version.parse(end_v_str)
        
        return (start_v, end_v)
        
    except subprocess.CalledProcessError as e:
        raise RuntimeError(
            f"Impossible to get the compatible versions for this beme executable: {version_dir}. "
            "An error was raised while calling the beme executable.",
            f"Exit code: {e.returncode}\n"
            f"Stdout: {e.stdout}\n"
            f"Stderr: {e.stderr}"
        ) from e
    
def get_bemelib_release_epanet_versions(version_dir: pathlib.Path):
    try:
        # Run the command: beme-sim --epanet-version
        result = subprocess.run(
            [str(version_dir)+"/cli/beme-sim", "--epanet-version"],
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
    full_path: pathlib.Path
    epanet_beme_version: V
    epanet_owa_version: float
    compat_range: tuple[V, V]

def get_bemelib_installed_releases():
    """
    Returns a dictionary with the bemelib releases installed on the beme project path.
    """

    beme_dir = get_beme_project_path()
    releases_dir = beme_dir / "releases"
    if not releases_dir.exists():
        raise RuntimeError(
                f"Impossible to retrieve the bemelib releases in the beme project.",
                "Path doesn't contain the 'releases' folder",
                f"Path: '{beme_dir}'"
            )
    
    releases = [item for item in releases_dir.iterdir() if item.is_dir()]

    installed_releases: set[BeMelibReleaseInfo] = set()
    for release in releases:
        try:
            compat_range = get_bemelib_release_compat_versions( release )
            effective_ver = compat_range[1] # max compatible version is this executable version
            epanet_beme_ver = get_bemelib_release_epanet_versions( release )
            epanet_owa_ver = get_owa_epanet_version(epanet_beme_ver)

            installed_releases.add(
                BeMelibReleaseInfo(
                    name=release.name,
                    version=effective_ver,
                    full_path=release,
                    epanet_beme_version=epanet_beme_ver,
                    epanet_owa_version=epanet_owa_ver,
                    compat_range=compat_range
                )
            )
        except Exception as e:
            print(
                f"Folder {release} in 'releases' directory does not contain a compatible bemelib release."
            )
            print(f"Exception: {e}")

    return installed_releases


def get_working_bemelib_release(problem_version: str):
    """
    Given a problem version (as int or string), returns the appropriate release version
    based on the version compatibility ranges.
    
    Args:
        problem_version: The version number of the problem file, either as int (e.g., 250200) 
                        or string (e.g., 'v25.02.0')
        
    Returns:
        str: The release version that can run this problem in format 'release/XX.XX.XX'
    """
    # Convert string version to integer if needed
    if isinstance(problem_version, str) and problem_version.startswith('v'):
        # Remove 'v' prefix and split by dots
        ver = version.parse(problem_version[1:])
        
    releases = get_bemelib_installed_releases()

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