"""Which compiler the tools ask, and whether they may."""

import os
import sys
from pathlib import Path

FORBIDDEN = Path(__file__).resolve().parents[1] / ".no-compiling"


def compiler(default="c++"):
    """The words that call the compiler: those in $CXX, or else this one.

    A file .no-compiling in the clone forbids it, for a computer that is too small to compile."""
    if FORBIDDEN.exists():
        sys.exit("Nothing is compiled in this clone, because it has a file .no-compiling.")
    return os.environ.get("CXX", default).split()
