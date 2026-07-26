#!/usr/bin/env python3
"""
generate_workload.py
────────────────────────────────────────────────────────────
Generates synthetic page-access workloads that mimic realistic
database query patterns (Selection and Join).

Usage:
    python scripts/generate_workload.py [options]

Options:
    --num-pages   N      Total number of distinct pages   (default: 50)
    --num-ops     N      Total page-access operations     (default: 1000)
    --output      PATH   Output CSV file                  (default: data/workloads/workload.csv)
    --seed        N      Random seed for reproducibility  (default: 42)
    --skew        F      Zipf skew parameter (0=uniform)  (default: 1.2)
    --write-ratio F      Fraction of writes (0–1)         (default: 0.2)

Output CSV columns:
    op,page_id
    R or W, integer
"""

import argparse
import csv
import os
import random
from pathlib import Path


# ─────────────────────────────────────────────
#  Workload Generators
# ─────────────────────────────────────────────

def uniform_workload(num_pages: int, num_ops: int,
                     write_ratio: float, rng: random.Random) -> list[dict]:
    """Purely random access – baseline distribution."""
    ops = []
    for _ in range(num_ops):
        op = "W" if rng.random() < write_ratio else "R"
        ops.append({"op": op, "page_id": rng.randint(0, num_pages - 1)})
    return ops


def zipf_workload(num_pages: int, num_ops: int,
                  skew: float, write_ratio: float,
                  rng: random.Random) -> list[dict]:
    """
    Zipf-distributed access – a small set of 'hot' pages is accessed
    far more frequently than others.  This mimics the locality seen in
    real SELECT / JOIN queries.
    """
    # Precompute Zipf weights
    weights = [1.0 / (i ** skew) for i in range(1, num_pages + 1)]
    total   = sum(weights)
    weights = [w / total for w in weights]

    pages = list(range(num_pages))
    ops   = []
    for _ in range(num_ops):
        page_id = rng.choices(pages, weights=weights, k=1)[0]
        op = "W" if rng.random() < write_ratio else "R"
        ops.append({"op": op, "page_id": page_id})
    return ops


def selection_workload(num_pages: int, num_ops: int,
                       write_ratio: float, rng: random.Random) -> list[dict]:
    """
    Simulates a linear scan (table scan for a WHERE clause).
    Pages are accessed sequentially, then repeated.
    """
    ops = []
    for i in range(num_ops):
        page_id = i % num_pages
        op = "W" if rng.random() < write_ratio else "R"
        ops.append({"op": op, "page_id": page_id})
    return ops


def join_workload(num_pages: int, num_ops: int,
                  write_ratio: float, rng: random.Random) -> list[dict]:
    """
    Simulates a nested-loop join pattern.
    Outer table pages (first half) are accessed frequently;
    inner table pages (second half) cycle inside each outer page.
    """
    half   = max(num_pages // 2, 1)
    outer  = list(range(half))
    inner  = list(range(half, num_pages))
    if not inner:
        inner = list(range(num_pages))

    ops = []
    for _ in range(num_ops):
        outer_page = rng.choice(outer)
        inner_page = rng.choice(inner)
        op = "W" if rng.random() < write_ratio else "R"
        ops.append({"op": op, "page_id": outer_page})
        if len(ops) < num_ops:
            ops.append({"op": "R", "page_id": inner_page})

    return ops[:num_ops]


# ─────────────────────────────────────────────
#  Entry point
# ─────────────────────────────────────────────

def main():
    parser = argparse.ArgumentParser(
        description="Generate synthetic page-access workloads for buffer manager benchmarking."
    )
    parser.add_argument("--num-pages",   type=int,   default=50,
                        help="Total distinct pages in the simulated DB (default: 50)")
    parser.add_argument("--num-ops",     type=int,   default=1000,
                        help="Number of page-access operations (default: 1000)")
    parser.add_argument("--output",      type=str,   default="data/workloads/workload.csv",
                        help="Output CSV path (default: data/workloads/workload.csv)")
    parser.add_argument("--seed",        type=int,   default=42,
                        help="Random seed (default: 42)")
    parser.add_argument("--skew",        type=float, default=1.2,
                        help="Zipf skew; 0 = uniform (default: 1.2)")
    parser.add_argument("--write-ratio", type=float, default=0.2,
                        help="Fraction of write ops, 0–1 (default: 0.2)")
    parser.add_argument("--pattern",     type=str,   default="zipf",
                        choices=["uniform", "zipf", "selection", "join"],
                        help="Access pattern (default: zipf)")

    args = parser.parse_args()
    rng  = random.Random(args.seed)

    print(f"Generating workload:")
    print(f"  Pattern     : {args.pattern}")
    print(f"  Num pages   : {args.num_pages}")
    print(f"  Num ops     : {args.num_ops}")
    print(f"  Write ratio : {args.write_ratio:.0%}")
    print(f"  Seed        : {args.seed}")
    if args.pattern == "zipf":
        print(f"  Zipf skew   : {args.skew}")

    if args.pattern == "uniform":
        ops = uniform_workload(args.num_pages, args.num_ops, args.write_ratio, rng)
    elif args.pattern == "zipf":
        ops = zipf_workload(args.num_pages, args.num_ops, args.skew, args.write_ratio, rng)
    elif args.pattern == "selection":
        ops = selection_workload(args.num_pages, args.num_ops, args.write_ratio, rng)
    elif args.pattern == "join":
        ops = join_workload(args.num_pages, args.num_ops, args.write_ratio, rng)
    else:
        raise ValueError(f"Unknown pattern: {args.pattern}")

    # Ensure output directory exists
    Path(args.output).parent.mkdir(parents=True, exist_ok=True)

    with open(args.output, "w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=["op", "page_id"])
        writer.writeheader()
        writer.writerows(ops)

    reads  = sum(1 for o in ops if o["op"] == "R")
    writes = sum(1 for o in ops if o["op"] == "W")
    unique = len({o["page_id"] for o in ops})

    print(f"\n  Total ops   : {len(ops)}  (reads={reads}, writes={writes})")
    print(f"  Unique pages: {unique} / {args.num_pages}")
    print(f"\n✓ Workload written to: {args.output}")


if __name__ == "__main__":
    main()
