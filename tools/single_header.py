#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# ///
"""Write all of Headstart into one file, build/single/headstart.hpp, for websites with a compiler.

With --check it also compiles a program that has nothing but this file."""

import argparse
import re
import subprocess
from pathlib import Path

from compiling import compiler

ROOT = Path(__file__).resolve().parent.parent
HEADERS = ROOT / "include/headstart"
# What is in another folder comes from somewhere else, and has its LICENSE beside it.
OURS = {HEADERS, HEADERS / "arch", HEADERS / "detail", HEADERS / "system"}
RESULT = ROOT / "build/single/headstart.hpp"
PROGRAM = '#include "headstart.hpp"\nint main() { return headstart::is_same_v<int, int> ? 0 : 1; }\n'


# In a file of its own the pragma is of no use: GCC warns about it there.
PRAGMA = "#if HEADSTART_SYSTEM_HEADER\n#pragma GCC system_header\n#endif\n\n"


def inlined(path, seen, inside=frozenset()):
    """The text of a header, with ours in place of the first #include that names them.

    What stands inside of an #if is missing for those who skip that, so it comes again where they
    need it. The #ifndef that each header begins with keeps it from being read twice."""
    if any(before <= inside for before in seen.setdefault(path, [])):
        return ""
    seen[path].append(inside)
    text = path.read_text(encoding="utf-8").replace(PRAGMA, "")
    lines, conditions = [], []
    for line in text.splitlines(keepends=True):
        if line.startswith("#if"):
            conditions.append(line)
        elif line.startswith("#el"):
            conditions[-1] += line
        elif line.startswith("#endif"):
            conditions.pop()
        elif found := re.match(r'#include "(.*)"$', line):
            # The first one is the #ifndef of the header itself.
            here = inside | set(conditions[1:])
            line = inlined((path.parent / found[1]).resolve(), seen, here)
        elif line == "#include CTC_STD_HEADER\n":
            continue  # inplace_vector.hpp has just included the file that this names
        lines.append(line)
    return "".join(lines)


def main():
    """Write the file, and try it."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    chosen = parser.parse_args()
    seen = {}
    text = inlined(HEADERS / "headstart.hpp", seen)
    licence = (ROOT / "LICENSE").read_text(encoding="utf-8")
    for folder in sorted({path.parent for path in seen} - OURS):
        licence += (f"\n\nWhat comes from {folder.relative_to(ROOT)} has this licence:\n\n"
                    + (folder / "LICENSE").read_text(encoding="utf-8"))
    RESULT.parent.mkdir(parents=True, exist_ok=True)
    RESULT.write_text(f"/* Headstart in one file, made by tools/single_header.py.\n\n{licence}*/\n"
                      + text, encoding="utf-8")
    if chosen.check:
        source = RESULT.with_name("try.cpp")
        source.write_text(PROGRAM)
        words = compiler()
        for standard in ("17", "20"):
            subprocess.run([*words, f"-std=c++{standard}", "-Wall", "-Wextra", "-Werror",
                            "-fsyntax-only", str(source)], check=True)


if __name__ == "__main__":
    main()
