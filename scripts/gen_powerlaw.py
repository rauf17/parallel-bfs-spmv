#!/usr/bin/env python3
"""Power-law directed graph generator for the parallel BFS project.

Generates a directed scale-free / power-law graph with n vertices and m
distinct edges (no self-loops, no duplicate pairs) using Zipf/power-law
vertex weights with exponent gamma (default 2.1). High-weight hub vertices
receive and emit disproportionately many edges, creating the skewed degree
distribution characteristic of real-world networks.

Output format (the project edge list format):
  line 1: a comment starting with '#' naming this script and its parameters
  line 2: the header "n m"
  then one directed edge "u v" per line, vertex numbers from 0 to n - 1,
  in increasing order of u and then v.

Usage: python3 scripts/gen_powerlaw.py --n 10000 --m 80000 --seed 20261130 --out data/powerlaw10k.txt
Python 3 standard library only.
"""
import argparse
import bisect
import os
import random
import sys


def fail(message):
    """Print an error message and stop with a non-zero exit code."""
    sys.stderr.write("gen_powerlaw: error: " + message + "\n")
    sys.exit(1)


def parse_args():
    """Read the command line."""
    p = argparse.ArgumentParser(description="Write a power-law directed graph as an edge list.")
    p.add_argument("--n", type=int, required=True, help="number of vertices (at least 1)")
    p.add_argument("--m", type=int, required=True, help="number of directed edges (0 up to n*(n-1))")
    p.add_argument("--seed", type=int, required=True, help="seed for the random generator")
    p.add_argument("--gamma", type=float, default=2.1, help="power-law exponent (default 2.1)")
    p.add_argument("--out", required=True, help="path of the output file")
    p.add_argument("--force", action="store_true", help="overwrite the output file if it exists")
    return p.parse_args()


def check_args(args):
    """Validate arguments before generating edges."""
    if args.n < 1:
        fail("n must be at least 1, got %d" % args.n)
    if args.m < 0:
        fail("m must be at least 0, got %d" % args.m)
    if args.gamma <= 1.0:
        fail("gamma must be greater than 1.0, got %g" % args.gamma)
    most = args.n * (args.n - 1)
    if args.m > most:
        fail("m = %d is larger than n*(n-1) = %d, the most edges without self loops or repeats" % (args.m, most))
    if os.path.exists(args.out) and not args.force:
        fail("output file %s already exists (use --force to overwrite)" % args.out)


def make_powerlaw_edges(n, m, seed, gamma):
    """Sample m distinct directed edges (u, v) with u != v using power-law weights."""
    if n <= 1 or m == 0:
        return []

    rng = random.Random(seed)

    # Assign Zipf weights (i + 1)^(-1 / (gamma - 1)) and shuffle vertex IDs so hubs
    # are spread across all vertex indices rather than clustered at 0..k.
    alpha = 1.0 / (gamma - 1.0)
    raw_weights = [(i + 1) ** (-alpha) for i in range(n)]
    order = list(range(n))
    rng.shuffle(order)

    weights = [0.0] * n
    for rank, v in enumerate(order):
        weights[v] = raw_weights[rank]

    # Build cumulative distribution function (CDF) for O(log n) sampling via bisect
    cdf = []
    running = 0.0
    for w in weights:
        running += w
        cdf.append(running)

    edges = set()
    # Guard against excessive collisions if m is close to n*(n-1)
    max_attempts = max(m * 20, 10000)
    attempts = 0

    while len(edges) < m and attempts < max_attempts:
        attempts += 1
        u = bisect.bisect_left(cdf, rng.random() * running)
        v = bisect.bisect_left(cdf, rng.random() * running)
        if u >= n:
            u = n - 1
        if v >= n:
            v = n - 1
        if u != v:
            edges.add((u, v))

    # Deterministic fallback fill if graph is extremely dense and random trials plateau
    if len(edges) < m:
        for u in order:
            if len(edges) >= m:
                break
            for v in order:
                if u != v and (u, v) not in edges:
                    edges.add((u, v))
                    if len(edges) >= m:
                        break

    return sorted(edges)


def write_graph(path, n, seed, gamma, edges):
    """Write the comment line, the header line and the edges to the file."""
    parent_dir = os.path.dirname(path)
    if parent_dir:
        os.makedirs(parent_dir, exist_ok=True)
    with open(path, "w", newline="\n") as f:
        f.write(
            "# gen_powerlaw.py n=%d m=%d seed=%d gamma=%.2f directed powerlaw no_self_loops no_repeats\n"
            % (n, len(edges), seed, gamma)
        )
        f.write("%d %d\n" % (n, len(edges)))
        for u, v in edges:
            f.write("%d %d\n" % (u, v))


def main():
    args = parse_args()
    check_args(args)
    edges = make_powerlaw_edges(args.n, args.m, args.seed, args.gamma)
    write_graph(args.out, args.n, args.seed, args.gamma, edges)
    print("wrote %s: n=%d m=%d seed=%d gamma=%.2f" % (args.out, args.n, len(edges), args.seed, args.gamma))


if __name__ == "__main__":
    main()
