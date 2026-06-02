#!/usr/bin/env python3
"""Times the same program under the interpreter, the JIT (-O0/-O2) and AOT.

Usage:
  IGNIS=build/bin/ignis python3 bench/bench.py [program.ig]
"""
import os
import subprocess
import sys
import time

IGNIS = os.environ.get("IGNIS", "build/bin/ignis")
PROG = sys.argv[1] if len(sys.argv) > 1 else "examples/primes.ig"


def timed(cmd):
    start = time.perf_counter()
    result = subprocess.run(cmd, capture_output=True, text=True)
    elapsed = time.perf_counter() - start
    return elapsed, result.stdout.strip(), result.returncode


def main():
    exe = "/tmp/ignis_bench_exe"
    subprocess.run([IGNIS, "build", PROG, "-o", exe, "-O2"], check=True)

    variants = [
        ("interpreter", [IGNIS, "interp", PROG]),
        ("JIT -O0", [IGNIS, "run", PROG, "-O0"]),
        ("JIT -O2", [IGNIS, "run", PROG, "-O2"]),
        ("AOT -O2", [exe]),
    ]

    print(f"program: {PROG}\n")
    baseline = None
    for name, cmd in variants:
        dt, out, rc = timed(cmd)
        if baseline is None:
            baseline = dt
        speedup = baseline / dt if dt > 0 else 0.0
        print(f"{name:14s} {dt * 1000:9.2f} ms   {speedup:6.1f}x   output={out}")


if __name__ == "__main__":
    main()
