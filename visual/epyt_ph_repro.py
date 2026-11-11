# /// script
# requires-python = ">=3.12"
# dependencies = ["epyt==2.3.5.2"]
# ///
"""Run with: uv run --script visual/epyt_ph_repro.py"""

from contextlib import chdir
from importlib.metadata import version
from pathlib import Path
from shutil import copyfile
from tempfile import TemporaryDirectory
import warnings

from epyt import epanet, epyt_root


def main():
    print(f"EPyT version: {version('epyt')}", flush=True)
    example = Path(epyt_root) / "networks" / "asce-tf-wdst" / "Net1.inp"

    with TemporaryDirectory(prefix="epyt-ph-") as directory, chdir(directory):
        copyfile(example, "Net1.inp")
        net = epanet("Net1.inp", ph=True, loadfile=True)
        try:
            print(f"Link count: {net.getLinkCount()}", flush=True)
            # Stop at the first toolkit error instead of continuing the simulation.
            warnings.filterwarnings(
                "error", category=UserWarning, module=r"epyt\.src\.epanetapi"
            )
            results = net.getComputedHydraulicTimeSeries()
            print(f"Hydraulic time steps: {len(results.Time)}")
        finally:
            net.unload()


if __name__ == "__main__":
    main()
