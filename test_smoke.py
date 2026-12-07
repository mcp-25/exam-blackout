#!/usr/bin/env python3
"""Local correctness tests.

Usage: python3 test_smoke.py <ompmpi|cuda|ref>

Runs the selected program on the fixtures of fixtures.json and compares the
BLACKOUT_RESULT line with the expected one: all the integer fields must match
exactly, and the accumulated histogram sigma must match with a relative
tolerance of 1e-9.

Environment:
  FULL=1         also run the larger fixtures
  MPI_RANKS      MPI processes for ompmpi (default 4)
  OMP_THREADS    OpenMP threads per process for ompmpi (default 4)
  MPIEXEC        MPI launcher command, default "mpirun -np $MPI_RANKS"
  TEST_TIMEOUT   timeout of each run in seconds (default 300)
"""
import json
import math
import os
from pathlib import Path
import re
import shlex
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parent
FULL = os.environ.get("FULL", "0") == "1"
TIMEOUT = float(os.environ.get("TEST_TIMEOUT", "300"))

SIGMA_REL_TOL = 1e-9
INT_FIELDS = ("minute_max_demand", "max_demand", "minute_max_demand_unsatisfied",
              "max_demand_unsatisfied", "total_out", "total_unsatisfied")

BINARIES = {"ompmpi": "blackout_ompmpi.out", "cuda": "blackout_cuda.out", "ref": "blackout.out"}


def launcher(target):
    if target != "ompmpi":
        return []
    ranks = os.environ.get("MPI_RANKS") or "4"
    return shlex.split(os.environ.get("MPIEXEC") or f"mpirun -np {ranks}")


def run(target, args):
    env = os.environ.copy()
    if target == "ompmpi":
        env["OMP_NUM_THREADS"] = os.environ.get("OMP_THREADS") or "4"
    command = launcher(target) + [str(ROOT / BINARIES[target])] + args.split()
    started = time.time()
    result = subprocess.run(command, cwd=ROOT, env=env, text=True, capture_output=True, timeout=TIMEOUT)
    if result.returncode:
        raise RuntimeError(f"exit code {result.returncode}\n{result.stderr.strip()}")
    return result.stdout, time.time() - started


def parse(stdout):
    times = re.findall(r"^BLACKOUT_TIME_SECONDS (\S+)$", stdout, re.M)
    results = re.findall(r"^BLACKOUT_RESULT (.+)$", stdout, re.M)
    if len(times) != 1 or len(results) != 1:
        raise ValueError("expected exactly one BLACKOUT_TIME_SECONDS and one BLACKOUT_RESULT line")
    fields = dict(item.split("=", 1) for item in results[0].split())
    parsed = {name: int(fields[name]) for name in INT_FIELDS}
    parsed["histogram_sigma"] = float(fields["histogram_sigma"])
    return float(times[0]), parsed


def compare(actual, expected):
    for name in INT_FIELDS:
        if actual[name] != expected[name]:
            raise ValueError(f"{name}: got {actual[name]}, expected {expected[name]}")
    a, b = actual["histogram_sigma"], expected["histogram_sigma"]
    if not (math.isfinite(a) and math.isclose(a, b, rel_tol=SIGMA_REL_TOL, abs_tol=0.0)):
        raise ValueError(f"histogram_sigma: got {a!r}, expected {b!r} (relative tolerance {SIGMA_REL_TOL})")


def main():
    if len(sys.argv) != 2 or sys.argv[1] not in BINARIES:
        print(__doc__, file=sys.stderr)
        return 2
    target = sys.argv[1]
    if not (ROOT / BINARIES[target]).exists():
        print(f"FAIL: {BINARIES[target]} not found; build it first", file=sys.stderr)
        return 1
    fixtures = [f for f in json.loads((ROOT / "fixtures.json").read_text()) if FULL or not f["full"]]
    failures = 0
    for fixture in fixtures:
        try:
            stdout, wall = run(target, fixture["args"])
            seconds, actual = parse(stdout)
            compare(actual, fixture["expected"])
            print(f"PASS: {fixture['name']} ({seconds:.3f} s)")
        except (OSError, ValueError, RuntimeError, subprocess.TimeoutExpired) as error:
            failures += 1
            print(f"FAIL: {fixture['name']}: {error}", file=sys.stderr)
            print(f"      args: {fixture['args']}", file=sys.stderr)
    print(f"{len(fixtures) - failures}/{len(fixtures)} fixtures passed")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
