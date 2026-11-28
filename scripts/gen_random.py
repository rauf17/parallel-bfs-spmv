#!/usr/bin/env python3
"""Random directed graph generator for the parallel BFS project.

Rule: every directed pair (u, v) with u != v is equally likely to be chosen.
There are no self loops, and no pair appears twice, so the graph has exactly
m distinct edges. The same seed always gives the same file.

Output format (the project edge list format):
  line 1: a comment starting with '#' naming this script and its parameters
  line 2: the header "n m"
  then one directed edge "u v" per line, vertex numbers from 0 to n - 1,
  in increasing order of u and then v.

Usage: python scripts/gen_random.py --n 1000 --m 8000 --seed 20261128 --out g.txt
Python 3 standard library only.
"""
import argparse
import os
import random
import sys


def fail(message):
    """Print an error message and stop with a non zero exit code."""
    sys.stderr.write("gen_random: error: " + message + "\n")
    sys.exit(1)


def parse_args():
    """Read the command line. All four of --n, --m, --seed and --out are required."""
    p = argparse.ArgumentParser(description="Write a random directed graph as an edge list.")
    p.add_argument("--n", type=int, required=True, help="number of vertices (at least 1)")
    p.add_argument("--m", type=int, required=True, help="number of directed edges (0 up to n*(n-1))")
    p.add_argument("--seed", type=int, required=True, help="seed for the random generator")
    p.add_argument("--out", required=True, help="path of the output file")
    p.add_argument("--force", action="store_true", help="overwrite the output file if it exists")
    return p.parse_args()


def check_args(args):
    """Stop with a clear message if n, m or the output path is not acceptable."""
    if args.n < 1:
        fail("n must be at least 1, got %d" % args.n)
    if args.m < 0:
        fail("m must be at least 0, got %d" % args.m)
    most = args.n * (args.n - 1)
    if args.m > most:
        fail("m = %d is larger than n*(n-1) = %d, the most edges without self loops or repeats" % (args.m, most))
    if os.path.exists(args.out) and not args.force:
        fail("output file %s already exists (use --force to overwrite)" % args.out)


def pair_from_index(k, n):
    """Turn a number k in 0 .. n*(n-1)-1 into the k-th pair (u, v) with u != v.
    Each source u owns n-1 numbers; the destination skips the value u itself."""
    u, r = divmod(k, n - 1)
    v = r if r < u else r + 1
    return u, v


def make_edges(n, m, seed):
    """Choose m distinct pair numbers uniformly with random.Random(seed), sort them,
    and convert them to edges. Sampling pair numbers cannot produce a self loop
    or a repeat, and it stays fast even when m is close to n*(n-1)."""
    rng = random.Random(seed)
    if n == 1:
        return []
    picked = sorted(rng.sample(range(n * (n - 1)), m))
    return [pair_from_index(k, n) for k in picked]


def write_graph(path, n, seed, edges):
    """Write the comment line, the header line and the edges to the file."""
    with open(path, "w", newline="\n") as f:
        f.write("# gen_random.py n=%d m=%d seed=%d directed uniform no_self_loops no_repeats\n" % (n, len(edges), seed))
        f.write("%d %d\n" % (n, len(edges)))
        for u, v in edges:
            f.write("%d %d\n" % (u, v))


def main():
    """Parse and check the arguments, build the edges, and write the file."""
    args = parse_args()
    check_args(args)
    edges = make_edges(args.n, args.m, args.seed)
    write_graph(args.out, args.n, args.seed, edges)
    print("wrote %s: n=%d m=%d seed=%d" % (args.out, args.n, len(edges), args.seed))


if __name__ == "__main__":
    main()
