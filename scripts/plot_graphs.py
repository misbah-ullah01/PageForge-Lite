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


def plot_hash_vs_btree_idx_point(rows: list[dict[str, str]], out_dir: Path) -> None:
    grouped: dict[tuple[str, str], dict[str, float]] = defaultdict(dict)
    for row in rows:
        trace = row.get("trace", "")
        if trace in ("idx_point_hash", "idx_point_btree"):
            grouped[(trace, row["frames"])][row["policy"]] = float(row["hit_rate"])

    if not grouped:
        return

    policies = ["lru", "clock", "lru2", "arc"]
    series = [
        ("Hash (32 frames)", ("idx_point_hash", "32")),
        ("B+Tree (32 frames)", ("idx_point_btree", "32")),
        ("Hash (128 frames)", ("idx_point_hash", "128")),
        ("B+Tree (128 frames)", ("idx_point_btree", "128")),
    ]
    x = list(range(len(policies)))
    width = 0.8 / len(series)

    fig, ax = plt.subplots(figsize=(9, 5))
    for i, (label, key) in enumerate(series):
        vals = [grouped[key].get(p, 0.0) for p in policies]
        offsets = [xi + (i - (len(series) - 1) / 2) * width for xi in x]
        ax.bar(offsets, vals, width=width, label=label)

    ax.set_ylabel("Hit Rate")
    ax.set_title("Extendible Hash vs. B+Tree Hit Rate on idx_point")
    ax.set_xticks(x)
    ax.set_xticklabels([p.upper() for p in policies])
    ax.set_ylim(0.0, 1.0)
    ax.legend()
    ax.grid(axis="y", linestyle="--", alpha=0.4)
    fig.tight_layout()
    fig.savefig(out_dir / "hash_vs_btree_idx_point.png", dpi=150)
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
    plot_hash_vs_btree_idx_point(rows, args.output_dir)
    print(f"Saved figures to {args.output_dir}")


if __name__ == "__main__":
    main()
