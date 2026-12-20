#!/usr/bin/env python3
"""
Automated 48-run benchmark runner for PageForge Lite.

Runs all 4 replacement policies (lru, clock, lru2, arc) at 32 and 128 frames
across:
  - Buffer pool traces (./sim): zipf_reads, scan_pollution, mixed       (24 runs)
  - Index workloads (./index_sim): idx_point (hash, btree), idx_range   (24 runs)

Exports results to CSV (default: report/results.csv) with columns directly
compatible with scripts/plot_graphs.py.
"""

import argparse
import csv
import subprocess
import sys
from pathlib import Path

POLICIES = ["lru", "clock", "lru2", "arc"]
FRAME_SIZES = [32, 128]

BUFFER_TRACES = [
    ("zipf_reads", "zipf_reads.trace"),
    ("scan_pollution", "scan_pollution.trace"),
    ("mixed", "mixed.trace"),
]

INDEX_WORKLOADS = [
    ("idx_point_hash", "idx_point.ops", "hash"),
    ("idx_point_btree", "idx_point.ops", "btree"),
    ("idx_range_btree", "idx_range.ops", "btree"),
]


def find_executable(build_dir: Path, name: str) -> Path | None:
    for candidate in (build_dir / name, build_dir / f"{name}.exe"):
        if candidate.is_file():
            return candidate
    return None


def parse_pool_line(line: str) -> dict[str, str]:
    parts = [p.strip() for p in line.strip().split(",")]
    if len(parts) != 7:
        raise ValueError(f"Unexpected buffer pool output format: {line!r}")
    return {
        "policy": parts[0],
        "frames": parts[1],
        "hits": parts[2],
        "misses": parts[3],
        "evictions": parts[4],
        "writebacks": parts[5],
        "hit_rate": parts[6],
    }


def run_command(cmd: list[str]) -> tuple[bool, str, str]:
    proc = subprocess.run(cmd, capture_output=True, text=True, check=False)
    return proc.returncode == 0, proc.stdout.strip(), proc.stderr.strip()


def main() -> int:
    parser = argparse.ArgumentParser(description="Run all 48 PageForge-Lite experiments.")
    parser.add_argument(
        "--build-dir",
        type=Path,
        default=Path("build"),
        help="Directory containing compiled sim and index_sim binaries.",
    )
    parser.add_argument(
        "--traces-dir",
        type=Path,
        default=Path("student_traces/traces"),
        help="Directory containing .trace and .ops files.",
    )
    parser.add_argument(
        "--output",
        type=Path,
        default=Path("report/results.csv"),
        help="Output CSV path (default: report/results.csv).",
    )
    args = parser.parse_args()

    sim_bin = find_executable(args.build_dir, "sim")
    index_sim_bin = find_executable(args.build_dir, "index_sim")

    if sim_bin is None and index_sim_bin is None:
        print(
            f"Error: neither sim nor index_sim found in {args.build_dir}. Build the project first.",
            file=sys.stderr,
        )
        return 1

    rows: list[dict[str, str]] = []
    skipped: list[str] = []

    # 1. Buffer pool trace runs (24 runs)
    if sim_bin is not None:
        for label, filename in BUFFER_TRACES:
            trace_path = args.traces_dir / filename
            for frames in FRAME_SIZES:
                for policy in POLICIES:
                    ok, stdout, stderr = run_command(
                        [str(sim_bin), str(trace_path), str(frames), policy]
                    )
                    if not ok:
                        skipped.append(f"sim {label} {frames} {policy}: {stderr}")
                        continue
                    parsed = parse_pool_line(stdout.splitlines()[-1])
                    rows.append(
                        {
                            "trace": label,
                            "index": "none",
                            **parsed,
                        }
                    )
    else:
        skipped.append("All 24 ./sim runs skipped (sim binary not built)")

    # 2. Index simulator runs (24 runs)
    if index_sim_bin is not None:
        for label, filename, index_type in INDEX_WORKLOADS:
            ops_path = args.traces_dir / filename
            for frames in FRAME_SIZES:
                for policy in POLICIES:
                    ok, stdout, stderr = run_command(
                        [str(index_sim_bin), str(ops_path), index_type, str(frames), policy]
                    )
                    if not ok:
                        skipped.append(f"index_sim {label} {frames} {policy}: {stderr}")
                        continue
                    lines = [ln for ln in stdout.splitlines() if ln.strip()]
                    parsed = parse_pool_line(lines[-1])
                    rows.append(
                        {
                            "trace": label,
                            "index": index_type,
                            **parsed,
                        }
                    )
    else:
        skipped.append("All 24 ./index_sim runs skipped (index_sim binary not built yet)")

    args.output.parent.mkdir(parents=True, exist_ok=True)
    fieldnames = [
        "trace",
        "index",
        "frames",
        "policy",
        "hits",
        "misses",
        "evictions",
        "writebacks",
        "hit_rate",
    ]
    with args.output.open("w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=fieldnames)
        writer.writeheader()
        writer.writerows(rows)

    print(f"Completed {len(rows)}/48 runs -> {args.output}")
    if skipped:
        print(f"Skipped {len(skipped)} run(s):")
        for msg in skipped[:8]:
            print(f"  - {msg}")
        if len(skipped) > 8:
            print(f"  ... and {len(skipped) - 8} more")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
