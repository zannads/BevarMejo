# /// script
# requires-python = ">=3.14,<3.15"
# dependencies = ["pybeme", "tqdm"]
# [tool.uv.sources]
# pybeme = { path = "../pybeme", editable = true }
# ///
from concurrent.futures import ThreadPoolExecutor
from datetime import datetime, timezone
import json
from pathlib import Path
from typing import Dict, Tuple

import numpy as np
from tqdm import tqdm

# We need tests to be reproducible, otherwise each run different objects could
# be simulated.
from numpy.random import default_rng
SEED=29284665
RNG = default_rng(seed=SEED)

import pybeme

def test_bemelib_is_unchanged(
        build_dir: str | Path,
        test_experiments_dir: str | Path,
        coverage_pct: float,
        max_workers: int = 4,
    ) -> Tuple[bool, Dict[str, Dict[str, int]], Path]:
    """
    
    build_dir where the beme-sim executable will be
    test_experiments_dir where the experiments to test are
    coverage_pct: percentage of points to cover 
    max_workers: maximum number of concurrent simulations

    """

    if max_workers < 1:
        raise ValueError("max_workers must be at least 1")

    build_rel = pybeme.utility.bemelib_versions.BeMelibReleaseInfo.from_build_dir(
        build_dir
    )
    test_experiments_dir = Path(test_experiments_dir)
    test_exps = pybeme.load_experiments(test_experiments_dir, verbose=False)

    # flag if the test is passed (False means at least one failed or mismatch)
    unchanged = True 
    # Tolerance for numpy diff check on fitness vector
    rtol = 1e-8
    atol = 1e-10

    # Set up logging
    log_dir = Path.home() / ".local" / "var" / "log" / "bevarmejo.testing"
    log_dir.mkdir(parents=True, exist_ok=True)

    run_id = datetime.now(timezone.utc).isoformat(timespec="seconds")
    log_test_file = log_dir / f"test-bemelib-{run_id}.jsonl"
    log_test_dir = log_dir / f"test-bemelib-{run_id}.d"

    target_version = build_rel.version

    # Helper to wrtie line on log file, with reordering for better readability. 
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

    # Dictionary holding the "by experiment" results and "total"
    # "exp_name": {
    #     "n_samples": 0,
    #     "passed": 0,
    #     "failed": 0,
    #     "mismatch": 0,
    # }
    summary: dict[str, dict[str, int]] = { } 

    with log_test_file.open("a", encoding="utf-8") as log_file:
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

        for exp_index, (exp_name, exp) in enumerate(tqdm(
            test_exps.items(),
            total=len(test_exps),
            desc="Experiments",
            unit="experiment",
            colour="cyan",
            position=0,
        )):
            log_exp_dir = log_test_dir / exp_name
            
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

            def candidates():
                for sample_index, position in enumerate(selected):
                    island, generation, individual_index = all_dvs.index[position]
                    yield sample_index, {
                        "individual_id": int(all_ids.iloc[position]),
                        "island": island,
                        "generation": int(generation),
                        "individual_index": int(individual_index),
                        "decision_vector": all_dvs.iloc[position].to_numpy(dtype=float).tolist(),
                        "source_fitness": all_fvs.iloc[position].to_numpy(dtype=float).tolist(),
                    }

            def run_candidate(item):
                sample_index, candidate = item
                task_name = f"{run_id}__{exp_index}__{sample_index}__{candidate['individual_id']}"
                log_run_file = log_exp_dir / f"bemesim__{task_name}.log"
                sim_obj_name_src = f"{task_name}__src"
                sim_obj_name_tgt = f"{task_name}__tgt"
                sim_obj_file_src = log_exp_dir / f"bemesim__{sim_obj_name_src}.json"
                sim_obj_file_tgt = log_exp_dir / f"bemesim__{sim_obj_name_tgt}.json"

                try:
                    sim = exp.simulator((
                        candidate["island"],
                        candidate["generation"],
                        candidate["individual_index"],
                    )).set_name(sim_obj_name_src)

                    sim.save(directory=log_exp_dir)
                    sim.set_name(sim_obj_name_tgt)
                    sim.set_version(version=target_version, keep_fv=True)

                    target_fitness = np.asarray(
                        sim.run(
                            bemelib_rel=build_rel,
                            output_log=log_run_file,
                            save_option_directory=log_exp_dir
                        ),
                        dtype=float
                    )
                    error = None
                except Exception as exc:
                    target_fitness = None
                    error = f"{type(exc).__name__}: {exc}"

                return candidate, target_fitness, error, (
                    log_run_file, sim_obj_file_src, sim_obj_file_tgt
                )

            with ThreadPoolExecutor(max_workers=max_workers) as pool:
                results = pool.map(
                    run_candidate, candidates(), buffersize=max_workers * 2
                )
                for candidate, target_fitness, error, files in tqdm(
                    results,
                    total=n_samples,
                    desc=exp_name,
                    unit="individual",
                    colour="green",
                    position=1,
                    leave=False,
                ):
                    record = {
                        "record": "individual",
                        "run_id": run_id,
                        "experiment": exp_name,
                        **candidate,
                    }

                    if target_fitness is None:
                        record.update({
                            "status": "failed",
                            "error": error,
                        })
                        write_record(log_file, record)
                        summary[exp_name]['failed'] += 1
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
                    else:
                        summary[exp_name]['passed'] += 1
                        for file in files:
                            file.unlink(missing_ok=True)

            if (log_exp_dir.exists() and log_exp_dir.is_dir() and 
                not any(log_exp_dir.iterdir())
            ):
                log_exp_dir.rmdir()

    if (log_test_dir.exists() and log_test_dir.is_dir() and 
            not any(log_test_dir.iterdir())
        ):
            log_test_dir.rmdir()

    return unchanged, summary, log_test_file

def print_summary(
        unchanged: bool,
        summary: Dict[str, Dict[str, int]],
        log_test_file: Path
    ) -> None:

    print("Summary:")
    
    status = (
        "\033[32msuccess\033[0m"
        if unchanged
        else "\033[31mfailed\033[0m"
    )
    def print_exp(
            name:str,
            counts: Dict[str, int],
            indent: str
        ) -> None:
        print(f"{indent}{name}:")
        print(f"{indent}  tested decision vectors: {counts['n_samples']}")
        for result in ("passed", "failed", "mismatch"):
            count = counts[result]
            percent = count / counts['n_samples'] * 100
            print(f"{indent}  {result}: {count} ({percent:.2f}%)")

    total_counts = {
        result: sum(experiment[result] for experiment in summary.values())
        for result in ("n_samples", "passed", "failed", "mismatch")
    }
    print_exp(f"  Status: {status}", total_counts, "  ")
    print("Detailed logs:")
    print(f"  file: {log_test_file}")
    print(f"  experiments: {log_test_file.with_suffix('.d')}")
    for experiment_name, counts in sorted(summary.items()):
        print_exp(experiment_name, counts, "    ")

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
        default=Path(__file__).parent / ".." / "data" / "test"/ "fixtures" / "latest"
    ) 
    parser.add_argument(
        "--coverage-pct",
        type=float,
        default=0.01
    )
    parser.add_argument(
        "--workers",
        type=int,
        default=4,
        help="Maximum number of concurrent simulations (default: 4)",
    )
    args = parser.parse_args()
    if args.workers < 1:
        parser.error("--workers must be at least 1")

    unchanged, summary, log_test_file = test_bemelib_is_unchanged(
        args.build_dir,
        args.experiments_dir,
        args.coverage_pct,
        args.workers,
    )

    print_summary(unchanged, summary, log_test_file)
    
    return 0 if unchanged else 1

if __name__ == "__main__":
    raise SystemExit(main())