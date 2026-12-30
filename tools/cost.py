#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# ///
"""Say what headers cost: millions of instructions of the compiler, more than for an empty file.

  tools/cost.py optional tuple

Each one stands beside the same header of the compiler's own library. It needs `perf`."""

import argparse
import os
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def cost(line, standard):
    """The instructions for a file with this one line."""
    compiler = os.environ.get("CXX", "c++").split()
    with tempfile.NamedTemporaryFile("w", suffix=".cpp") as source:
        source.write(line)
        source.flush()
        done = subprocess.run(["perf", "stat", "-x,", "-e", "instructions:u", *compiler,
                               f"-std=c++{standard}", "-fsyntax-only", f"-I{ROOT / 'include'}",
                               source.name], capture_output=True, text=True, check=True)
    return float(done.stderr.splitlines()[-1].split(",")[0]) / 1e6


def main():
    """Measure each header and its counterpart."""
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("names", nargs="+", metavar="NAME")
    parser.add_argument("--standard", default="20")
    chosen = parser.parse_args()
    empty = cost("", chosen.standard)
    print(f"{'header':<20} {'Headstart':>10} {'std':>10} {'share':>7}")
    for name in chosen.names:
        ours = cost(f"#include <headstart/{name}.hpp>\n", chosen.standard) - empty
        theirs = cost(f"#include <{name}>\n", chosen.standard) - empty
        print(f"{name:<20} {ours:>10.1f} {theirs:>10.1f} {ours / theirs:>6.0%}")


if __name__ == "__main__":
    main()
