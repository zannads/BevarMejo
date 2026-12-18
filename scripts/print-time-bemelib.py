#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["pandas"]
# ///
"""Aggregate per-call profiling timings from the beme-opt hyperfine runs.

For every output file
    bemeisl__T{test}-{commit}-{iteration}__{island_seed}.json
it keeps only ["problem"]["profiling"], computes total_ns / n_calls for each
profiled key, and reports mean, std, min and max per (test, key).

Usage:
    uv run profiling_stats.py
    uv run profiling_stats.py --commit c7ba36c --dir ./data/test/fixtures/performance/output
"""

import argparse
import json
import re
from pathlib import Path

import pandas as pd

FILE_RE = re.compile(
    r"bemeisl__T(?P<test>\d+)-(?P<commit>[^-]+)-(?P<iteration>[^_]+)__(?P<seed>.+)\.json$"
)


def load_rows(out_dir: Path, commit: str) -> list[dict]:
    rows = []
    for path in sorted(out_dir.glob(f"bemeisl__T*-{commit}-*__*.json")):
        m = FILE_RE.match(path.name)
        if not m or m["commit"] != commit:
            continue

        with path.open() as f:
            profiling = json.load(f)["problem"]["profiling"]

        for key, stats in profiling.items():

            if isinstance(stats, int) and key in [
                "cleaned_pipes", "duplicated_pipes", "new_pipes", "new_tanks"
            ]:
                n_calls = stats
                rows.append(
                    {
                        "test": int(m["test"]),
                        "iteration": m["iteration"],
                        "seed": m["seed"],
                        "key": key,
                        "total_ns": float("nan"),
                        "n_calls": n_calls,
                        "ns_per_call": n_calls,
                    }
                )

            elif isinstance(stats, dict) and "total_ns" in stats:
                n_calls = stats.get("n_calls", 0)
                rows.append(
                    {
                        "test": int(m["test"]),
                        "iteration": m["iteration"],
                        "seed": m["seed"],
                        "key": key,
                        "total_ns": stats["total_ns"],
                        "n_calls": n_calls,
                        "ns_per_call": stats["total_ns"] / n_calls if n_calls else float("nan"),
                    }
                )

            else:
                pass

    return rows


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument(
        "--dir",
        type=Path,
        default=Path("./data/test/fixtures/performance/"),
        help="directory holding the bemeisl__*.json outputs",
    )
    parser.add_argument("--commit", default="c7ba36c", help="commit hash in the file names")
    args = parser.parse_args()

    a_dir = args.dir
    a_commit = args.commit
    rows = load_rows(
        a_dir / a_commit / "output",
        a_commit
    )
    if not rows:
        raise SystemExit(f"No matching files for commit {args.commit} in {args.dir}")

    df = pd.DataFrame(rows)

    # I want the profiling keys to be printed out in a given order
    key_order = [
        "apply_dv", "cleaned_pipes", "duplicated_pipes", "new_pipes", "new_tanks",
        "compute_metrics", "compute_fitness", "reset_dv"
    ]
    key_order += [k for k in df["key"].dropna().unique() if k not in key_order]

    df["key"] = pd.Categorical(df["key"], categories=key_order, ordered=True)

    summary = (
        df.groupby(["test", "key"])["ns_per_call"]
        .agg(runs="count", mean="mean", std="std", min="min", max="max")
        .sort_index()
    )

    with pd.option_context(
        "display.max_rows", None,
        "display.max_columns", None,
        "display.width", None,
        "display.float_format", "{:,.1f}".format,
    ):
        print("ns per call (total_ns / n_calls)\n")
        print(summary)


if __name__ == "__main__":
    main()