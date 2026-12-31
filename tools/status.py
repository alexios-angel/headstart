#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# ///
"""Write docs/status.md: which names of the standard library Headstart has.

It asks a compiler for each name, so the table can't say more than the code. The names come from
std_names.txt. With --check it writes nothing, and fails if the page isn't what it would write."""

import argparse
import difflib
import os
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from compiling import compiler

ROOT = Path(__file__).resolve().parent.parent
PAGE = ROOT / "docs/status.md"
STANDARDS = ("17", "20", "23", "26")
# People write what comes below this line, so it stays as it is.
BY_HAND = "\n## What it doesn't reach yet\n"
TOP = """# Status

Which names of the standard library Headstart has, counted by the C++ that brought them. A name
counts for `<optional>` when `headstart/optional.hpp` has it. `tools/status.py` writes this page
from the code.

| header | C++17 | C++20 | C++23 | C++26 | missing |
|---|---|---|---|---|---|
"""


def std_names():
    """For each header the names in it, with the C++ that brought them."""
    found = {}
    for line in (ROOT / "tools/std_names.txt").read_text().splitlines():
        header, since, name = line.split()
        found.setdefault(header, {})[name] = since
    return found


def missing(header, names):
    """The names that the header doesn't have."""
    lines = [f"#include <headstart/{header}.hpp>\n"]
    lines += [f"namespace n{i} {{ using headstart::{name}; }}\n" for i, name in enumerate(names)]
    words = compiler("clang++")
    with tempfile.TemporaryDirectory() as folder:
        source = Path(folder, "names.cpp")
        source.write_text("".join(lines))
        done = subprocess.run([*words, "-std=c++2b", "-fsyntax-only", "-ferror-limit=0", "-w",
                               f"-I{ROOT / 'include'}", str(source)],
                              capture_output=True, text=True, check=False)
    wrong = {int(line) for line in re.findall(r"names\.cpp:(\d+):\d+: error", done.stderr)}
    if done.returncode and not wrong:
        sys.exit(done.stderr)
    return [name for i, name in enumerate(names) if i + 2 in wrong]


def row(header, names):
    """The line of the table for a header."""
    absent = missing(header, names)
    cells = []
    for standard in STANDARDS:
        wanted = [name for name, since in names.items() if since == standard]
        done = sum(name not in absent for name in wanted)
        cells.append(f"{done} of {len(wanted)}" if wanted else "")
    listed = ", ".join(f"`{name}`" for name in absent)
    return f"| `<{header}>` | {' | '.join(cells)} | {listed} |\n"


def page():
    """The whole page."""
    names = std_names()
    done = [name for name in names if (ROOT / f"include/headstart/{name}.hpp").exists()]
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        rows = pool.map(lambda header: row(header, names[header]), done)
        table = "".join(rows)
    rest = ", ".join(f"`<{name}>`" for name in names if name not in done)
    _, line, by_hand = PAGE.read_text().partition(BY_HAND)
    return f"{TOP}{table}\nNot begun yet: {rest}.\n{line}{by_hand}"


def main():
    """Write the page or compare it."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    chosen = parser.parse_args()
    text = page()
    if not chosen.check:
        PAGE.write_text(text)
    elif PAGE.read_text() != text:
        sys.stdout.writelines(difflib.unified_diff(PAGE.read_text().splitlines(True),
                                                   text.splitlines(True), "is", "should be"))
        sys.exit("docs/status.md is out of date: run tools/status.py")


if __name__ == "__main__":
    main()
