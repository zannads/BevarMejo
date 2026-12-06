# /// script
# requires-python = ">=3.14,<3.15"
# dependencies = ["pybeme", "tqdm"]
# [tool.uv.sources]
# pybeme = { path = "../pybeme", editable = true }
# ///
from datetime import datetime, timezone
import json
from pathlib import Path
from typing import Any, Tuple

import numpy as np
from tqdm import tqdm

from numpy.random import default_rng
SEED=29284665
RNG = default_rng(seed=SEED)

import pybeme

def test_bemelib_is_unchanged(
        build_dir: str | Path,
        test_experiments_dir: str | Path,
        coverage_pct: float,
    ) -> Tuple[bool, dict, Path]:
    """
    
    build_dir where the beme-sim executable will be
    test_experiments_dir where the experiments to test are
    coverage_pct: percentage of points to cover 

    """
    # Setup the log directory and file
    
    # Parse the inputs 
    build_rel = pybeme.utility.bemelib_versions.BeMelibReleaseInfo.from_build_dir(
        build_dir
    )
    test_experiments_dir = Path(test_experiments_dir)
    test_exps = pybeme.load_experiments(test_experiments_dir, verbose=False)

    # Setup before running
    unchanged = True
    rtol = 1e-8
    atol = 1e-10

    log_dir = Path.home() / ".local" / "var" / "log" / "bevarmejo.testing"
    log_dir.mkdir(parents=True, exist_ok=True)

    run_id = datetime.now(timezone.utc).isoformat(timespec="seconds")
    log_path = log_dir / f"test-bemelib-{run_id}.jsonl"

    target_version = build_rel.version

    def write_record(log_file, record, reorder=True):
        if reorder:
            d = {k: record[k]
                for k in [
                    'record',
                    'run_id',
                    'experiment',
                    'individual_id',
                    'status',
                    'absolute_difference',
                    'relative_difference',
                    'target_fitness',
                    'source_fitness',
                    'island',
                    'generation',
                    'individual_index',
                    'decision_vector',
                    'error',
                ]
                if k in record
            }
        else:
            d = record
        log_file.write(json.dumps(d, allow_nan=False) + "\n")
        log_file.flush()

    summary: dict[str, dict[str, Any]] = {
        "total": {
            "n_samples": 0,
            "passed": 0,
            "failed": 0,
            "mismatch": 0,
        }
    }

    with log_path.open("a", encoding="utf-8") as log_file:
        write_record(log_file, {
            "record": "run",
            "run_id": run_id,
            "started_utc": run_id,
            "seed": SEED,
            "coverage_pct": coverage_pct,
            "target_version": str(target_version),
            "rtol": rtol,
            "atol": atol,
        }, reorder=False)

        for exp_name, exp in tqdm(
            test_exps.items(),
            total=len(test_exps),
            desc="Experiments",
            unit="experiment",
            colour="cyan",
            position=0,
        ):
            all_dvs = exp.decision_vectors
            all_fvs = exp.fitness_vectors
            all_ids = exp.ids

            n_samples = int(np.floor(len(all_dvs) * coverage_pct))
            if coverage_pct > 0 and n_samples == 0:
                n_samples = 1
            n_samples = min(n_samples, len(all_dvs))

            selected = RNG.choice(len(all_dvs), size=n_samples, replace=False)

            summary[exp_name] = {
                "n_samples": n_samples,
                "passed": 0,
                "failed": 0,
                "mismatch": 0,
            }
            summary["total"]["n_samples"] += n_samples

            for position in tqdm(
                selected,
                total=n_samples,
                desc=exp_name,
                unit="individual",
                colour="green",
                position=1,
                leave=False,
            ):
                island, generation, individual_index = all_dvs.index[position]

                candidate = {
                    "individual_id": int(all_ids.iloc[position]),
                    "island": island,
                    "generation": int(generation),
                    "individual_index": int(individual_index),
                    "decision_vector": all_dvs.iloc[position].to_numpy(dtype=float).tolist(),
                    "source_fitness": all_fvs.iloc[position].to_numpy(dtype=float).tolist(),
                }

                record = {
                    "record": "individual",
                    "run_id": run_id,
                    "experiment": exp_name,
                    **candidate,
                }

                log_run_file = Path(
                    log_path.parent,
                    (str(log_path.name) + ".d"),
                    exp_name,
                    f"{candidate['individual_id']}.log"
                )
                try:
                    sim = exp.simulator((
                        candidate["island"],
                        candidate["generation"],
                        candidate["individual_index"],
                    ))
                    
                    sim.set_version(version=target_version)

                    target_fitness = np.asarray(
                        sim.run(
                            bemelib_rel=build_rel,
                            output_log=log_run_file
                        ),
                        dtype=float
                    )
                except Exception as exc:
                    record.update({
                        "status": "failed",
                        "error": f"{type(exc).__name__}: {exc}",
                    })
                    write_record(log_file, record)
                    summary[exp_name]['failed'] += 1
                    summary['total']['failed'] += 1
                    unchanged = False
                    continue

                source_fitness = np.asarray(candidate["source_fitness"], dtype=float)
                difference = target_fitness - source_fitness
                mismatch = not np.allclose(
                    source_fitness, target_fitness, rtol=rtol, atol=atol
                )

                record.update({
                    "status": "passed" if not mismatch else "mismatch",
                    "target_fitness": target_fitness.tolist(),
                    "absolute_difference": np.abs(difference).tolist(),
                    "relative_difference": [
                        None if old == 0 else float(delta / abs(old))
                        for old, delta in zip(source_fitness, difference)
                    ],
                })
                write_record(log_file, record)

                if mismatch:
                    unchanged = False
                    summary[exp_name]['mismatch'] += 1
                    summary['total']['mismatch'] += 1
                else:
                    log_run_file.unlink(missing_ok=True)
                    summary[exp_name]['passed'] += 1
                    summary['total']['passed'] += 1

    return unchanged, summary, log_path

import argparse

def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument(
        "--build-dir",
        type=Path,
        default=Path(__file__).parent / ".." / "bemelib" / "builds" / "releases" / "latest" 
    )
    parser.add_argument(
        "--experiments-dir",
        type=Path,
        default=Path(__file__).parent / ".." / "data" / "test_fixtures"
    ) 
    parser.add_argument(
        "--coverage-pct",
        type=float,
        default=0.01
    )
    args = parser.parse_args()

    unchanged, summary, log_path = test_bemelib_is_unchanged(
        args.build_dir,
        args.experiments_dir,
        args.coverage_pct,
    )

    print("Summary:")
    print(f"Status: {'success' if unchanged else 'failed'}")
    print(json.dumps(summary, indent=2))
    print(f"Detailed log: {log_path}")

    return 0 if unchanged else 1

if __name__ == "__main__":
    raise SystemExit(main())