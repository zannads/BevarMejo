import os 
import json
import subprocess
from pathlib import Path
from typing import Optional, Self

import numpy as np
from packaging.version import Version

try:
    import wntr
    wntr_available = True
except ImportError:
    wntr_available = False

try:
    from epyt import epanet
    epyt_available = True
except ImportError:
    epyt_available = False

from .utility import formulations_conversions as fc
from .utility.bemelib_versions import BeMelibReleaseInfo, get_bemelib_installed_releases, get_working_bemelib_release
from .conversions.versions.dispatcher import to_version

class Simulator:
    # I need to create a dict with:
    # - the individual dv
    # - user defined problem settings
    # - the individual fv (optional)
    # - the individual id (optional)
    # - print message (optional)
    # - version of bemelib used (optional)
    # - lookup paths (optional)
    def __init__(
        self,
        # Mandatory positional arguments
        decision_vector: list,
        problem: dict,

        # Optional keyword arguments
        fitness_vector: list = [],
        id: int = 0,
        name: Optional[str] = None,
        print_message: str = "",
        bemelib_version: Optional[str] = None,
        lookup_paths: Optional[list] = None
    ):
        
        # default bemelib version is the max of the latest
        if bemelib_version is None:
            all_releases = get_bemelib_installed_releases()
            bemelib_version =  str(max(all_releases, key=lambda rel: rel.version).version)

        self.data = {
            "decision_vector": decision_vector,
            "problem": problem,
            "id": id,
            "fitness_vector": fitness_vector,
            "print": print_message,
            "bemelib_version": bemelib_version,
            "lookup_paths": lookup_paths
        }

        self.set_name(value=name)

    @property
    def name(self) -> str:
        return self._name

    def set_name(self, value: str | None) -> Self:
        self._name = f"{self.data['id']}" if value is None else value
        return self

    @property
    def filename(self) -> str:
        return f'bemesim__{self.name}.json'
        
    def save(
            self,
            directory: Optional[str | Path] = None,
            filename: Optional[str | Path] = None
        ) -> str:

        if directory is None:
            directory = ".tmp"
        directory = Path(directory)
        directory.mkdir(parents=True, exist_ok=True)

        if filename is None:
            filename = self.filename

        full_path = directory / filename
        
        with open(f'{full_path}', 'w') as file:
            json.dump(self.data, file)

        return str(full_path)
    
    def run(
            self,
            bemelib_rel: Optional[BeMelibReleaseInfo] = None,
            cli_flags: str = "",
            verbose: bool = False,
            output_log: str | Path | None = None,
            save_option_directory: Optional[str | Path] = None,
            save_option_filename: Optional[str | Path] = None,
        ) -> np.ndarray:
        # Run the c++ simulator from command line
        
        # Save the data to a file that the cli will read
        simu_filepath = self.save(
            directory=save_option_directory,
            filename=save_option_filename
        )

        # Get the release version to run the correct executable unless explicitly set
        if bemelib_rel is None:
            bemelib_rel = get_working_bemelib_release(self.data["bemelib_version"])

        command = f'{bemelib_rel.sim_exe} {simu_filepath} {cli_flags} --savefv --savemetrics'

        # Run the command
        simre = subprocess.run(command, shell=True, check=False, capture_output=True, text=True)
        
        if output_log is not None:
            log_path = Path(output_log)
            log_path.parent.mkdir(parents=True, exist_ok=True)
            with log_path.open("w", encoding="utf-8") as f:
                f.write(f"Return code: {simre.returncode}\n")
                f.write("\n--- stdout ---\n")
                f.write(simre.stdout or "")
                f.write("\n--- stderr ---\n")
                f.write(simre.stderr or "")

        elif verbose:
            print("Standard output:")
            print(simre.stdout)
            print("Standard error:")
            print(simre.stderr)
            print("Return code:")
            print(simre.returncode)
        
        else:
            pass

        # Upload the resulting fitness vector and delete the temporary file
        with open(f"{self.name}.fv.json", 'r') as file:
            fv = json.load(file)
        os.remove(f"{self.name}.fv.json")

        self.result = np.array(fv)

        # Same thing for the metrics file
        metrics_file = f"{self.name}.mtr.json"
        if os.path.exists(metrics_file):
            with open(metrics_file, 'r') as file:
                metrics = json.load(file)
            os.remove(metrics_file)
            self.metrics = metrics
        else:
            self.metrics = {}

        return self.result
    
    def save_inps(self, directory: str = ".tmp") -> list:
        # Save the network models to inp files
        os.makedirs(directory, exist_ok=True)
        
        # Run the simulator with the saveinp flag
        self.run(cli_flags="--saveinp")

        # List the inp files with the id in the name
        inp_files = [f for f in os.listdir() if f.startswith(f"{self.data['id']}") and f.endswith(".inp")]

        # Move the inp files to the specified directory
        for i, inp_file in enumerate(inp_files):
            os.rename(inp_file, os.path.join(directory, inp_file))
            inp_files[i] = os.path.join(directory, inp_file)

        return inp_files

    if wntr_available:
        def wntr_networks(self) -> list:
            # Return the water network models
            # Run with the saveinp flag
            # List the inp files with the id in the name
            # Load them one on one and return a list of wntr.epanet.io.WaterNetworkModel objects

            inp_files = self.save_inps()
            
            networks = []
            for inp_file in inp_files:
                wnet = wntr.network.WaterNetworkModel(inp_file)
                networks.append(wnet)
                os.remove(inp_file)

            self.networks = networks

            return self.networks
        
    if epyt_available:
        def epanet_networks(self, remove_files: bool = True) -> list[epanet]:
            # Return the water network models
            # Run with the saveinp flag
            # List the inp files

            inp_files = self.save_inps()

            # Get the release version to run the correct executable
            release_info = get_working_bemelib_release(self.data["bemelib_version"])
            
            networks = []
            for inp_file in inp_files:
                enet = epanet(inp_file, ph=True, loadfile=True,
                    version=release_info.epanet_owa_version,
                    customlib = str(release_info.full_path / "lib" / "libepanet2.dylib"),
                    display_msg=True,
                    display_warnings=True,
                )
                networks.append(enet)
                if remove_files:
                    os.remove(inp_file)

            self.networks = networks

            return self.networks
            
    def convert_to_formulation(self, formulation: str) -> "Simulator":

        suite = self.data['problem']['type'].split('::')[0]
        assert suite == 'bevarmejo'

        problem = self.data['problem']['type'].split('::')[1]

        if problem == 'anytown':
            # We use a numerical convention here
            f = int(formulation)
            fc.anytown__from_fx_to_fy(self, f)

        elif problem == 'anytown_systol25':
            # just pass the name along
            fc.anytown_systol25__from_a_to_b(self, formulation)

        else:
            raise ValueError(f"Unsupported problem type: {problem}")

    def set_version(
            self, version: str | Version, *, silence: bool = False, keep_fv: bool = False
        ) -> Self:
        """
        Convert this simulator to a supported version, returning self.

        For migrations that may change results, warn and discard the stored
        fitness vector by default. Set silence to suppress warnings or keep_fv
        to retain the vector for comparisons.
        """
        converted = to_version(self, requested_v=version, silence=silence, keep_fv=keep_fv)
        self.data = converted.data
        return self