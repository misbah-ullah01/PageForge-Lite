#!/usr/bin/env python3
"""
Generate comparison plots for PageForge-Lite buffer pool and index experiments.

Reads CSV results produced by run_experiments.py and outputs PNG figures
into the specified output directory (default: report/figures).
"""

import argparse
import csv
from collections import defaultdict
from pathlib import Path

import matplotlib.pyplot as plt


def load_csv(path: Path) -> list[dict[str, str]]:
    with path.open("r", newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def plot_hit_rates(rows: list[dict[str, str]], out_dir: Path) -> None:
    grouped: dict[tuple[str, str], dict[str, float]] = defaultdict(dict)
    for row in rows:
        trace = row.get("trace", "")
        frames = row.get("frames", "")
        policy = row.get("policy", "")
        hit_rate = float(row.get("hit_rate", 0.0))
        if trace and frames and policy:
            grouped[(trace, frames)][policy] = hit_rate

    if not grouped:
        return

    policies = sorted({p for vals in grouped.values() for p in vals})
    labels = [f"{t}\n({f} frames)" for t, f in sorted(grouped.keys())]
    x = list(range(len(labels)))
    width = 0.8 / max(len(policies), 1)

    fig, ax = plt.subplots(figsize=(10, 5))
    for i, policy in enumerate(policies):
        vals = [grouped[k].get(policy, 0.0) for k in sorted(grouped.keys())]
        offsets = [xi + (i - (len(policies) - 1) / 2) * width for xi in x]
        ax.bar(offsets, vals, width=width, label=policy.upper())

    ax.set_ylabel("Hit Rate")
    ax.set_title("Buffer Pool Hit Rate by Policy and Workload")
    ax.set_xticks(x)
    ax.set_xticklabels(labels, fontsize=9)
    ax.set_ylim(0.0, 1.05)
    ax.legend()
    ax.grid(axis="y", linestyle="--", alpha=0.4)
    fig.tight_layout()
    fig.savefig(out_dir / "hit_rates.png", dpi=150)
    plt.close(fig)


def plot_evictions(rows: list[dict[str, str]], out_dir: Path) -> None:
    grouped: dict[tuple[str, str], dict[str, int]] = defaultdict(dict)
    for row in rows:
        trace = row.get("trace", "")
        frames = row.get("frames", "")
        policy = row.get("policy", "")
        evictions = int(row.get("evictions", 0))
        if trace and frames and policy:
            grouped[(trace, frames)][policy] = evictions

    if not grouped:
        return

    policies = sorted({p for vals in grouped.values() for p in vals})
    labels = [f"{t}\n({f} frames)" for t, f in sorted(grouped.keys())]
    x = list(range(len(labels)))
    width = 0.8 / max(len(policies), 1)

    fig, ax = plt.subplots(figsize=(10, 5))
    for i, policy in enumerate(policies):
        vals = [grouped[k].get(policy, 0) for k in sorted(grouped.keys())]
        offsets = [xi + (i - (len(policies) - 1) / 2) * width for xi in x]
        ax.bar(offsets, vals, width=width, label=policy.upper())

    ax.set_ylabel("Evictions")
    ax.set_title("Buffer Pool Evictions by Policy and Workload")
    ax.set_xticks(x)
    ax.set_xticklabels(labels, fontsize=9)
    ax.legend()
    ax.grid(axis="y", linestyle="--", alpha=0.4)
    fig.tight_layout()
    fig.savefig(out_dir / "evictions.png", dpi=150)
    plt.close(fig)


def plot_index_point_comparison(rows: list[dict[str, str]], out_dir: Path) -> None:
    grouped: dict[tuple[str, str], dict[str, float]] = defaultdict(dict)
    for row in rows:
        if row.get("trace") != "idx_point_hash" and row.get("trace") != "idx_point_btree":
            continue
        index = row.get("index", "")
        frames = row.get("frames", "")
        policy = row.get("policy", "")
        if index and frames and policy:
            grouped[(frames, index)][policy] = float(row.get("hit_rate", 0.0))

    if not grouped:
        return

    policies = sorted({p for vals in grouped.values() for p in vals})
    labels = ["32 frames", "128 frames"]
    x = list(range(len(labels)))
    width = 0.8 / max(len(policies) * 2, 1)

    fig, ax = plt.subplots(figsize=(10, 5))
    offset_index = 0
    for frames in ("32", "128"):
        for index in ("hash", "btree"):
            vals = [grouped[(frames, index)].get(policy, 0.0) for policy in policies]
            positions = [
                x[int(frames == "128")] + (offset_index - 3.5) * width
                for _ in policies
            ]
            ax.bar(
                [positions[i] for i in range(len(policies))],
                vals,
                width=width,
                label=f"{index.upper()} ({frames})",
            )
            offset_index += 1

    ax.set_ylabel("Hit Rate")
    ax.set_title("Index Point Lookup: Hash vs. B+Tree")
    ax.set_xticks(x)
    ax.set_xticklabels(labels)
    ax.set_ylim(0.0, 1.05)
    ax.legend(ncol=2)
    ax.grid(axis="y", linestyle="--", alpha=0.4)
    fig.tight_layout()
    fig.savefig(out_dir / "index_point_comparison.png", dpi=150)
    plt.close(fig)


def main() -> None:
    parser = argparse.ArgumentParser(description="Plot PageForge-Lite experiment graphs.")
    parser.add_argument(
        "--input",
        type=Path,
        default=Path("report/results.csv"),
        help="Path to experiment results CSV.",
    )
    parser.add_argument(
        "--output-dir",
        type=Path,
        default=Path("report/figures"),
        help="Directory to write PNG figures.",
    )
    args = parser.parse_args()

    if not args.input.exists():
        raise FileNotFoundError(f"Input CSV not found: {args.input}")

    args.output_dir.mkdir(parents=True, exist_ok=True)
    rows = load_csv(args.input)
    plot_hit_rates(rows, args.output_dir)
    plot_evictions(rows, args.output_dir)
    plot_index_point_comparison(rows, args.output_dir)
    print(f"Saved figures to {args.output_dir}")


if __name__ == "__main__":
    main()
