#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# ///
"""Compile and run the C++ in README.md and docs/.

A program has to print what the text block behind it says, where spaces and line ends don't count.
A block without main() only has to compile. One that begins with "// C++17" is compiled as that, and
one that begins with "// c++ -std=..." with these flags."""

import argparse
import os
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BLOCK = re.compile(r"^```cpp\n(.*?)^```\n(?:\s*^```text\n(.*?)^```)?", re.DOTALL | re.MULTILINE)


def blocks():
    """Every block of C++ with its place and with what it should print."""
    for path in [ROOT / "README.md", *sorted((ROOT / "docs").rglob("*.md"))]:
        text = path.read_text(encoding="utf-8")
        for found in BLOCK.finditer(text):
            line = text[:found.start()].count("\n") + 1
            yield f"{path.relative_to(ROOT)}:{line}", found[1], found[2] or ""


def flags_of(code):
    """What a compiler has to be told for a block."""
    first = code.partition("\n")[0]
    if first.startswith("// c++ "):
        return first.split()[2:]
    return ["-std=c++17" if first.startswith("// C++17") else "-std=c++20"]


def problem_of(block, compiler):
    """What is wrong with a block, or nothing."""
    place, code, says = block
    whole = "int main(" in code
    with tempfile.TemporaryDirectory() as folder:
        source, program = Path(folder, "docs.cpp"), Path(folder, "docs")
        source.write_text(code, encoding="utf-8")
        command = [*compiler.split(), *flags_of(code),
                   f"-I{ROOT / 'include'}", f"-I{ROOT / 'tests'}", str(source)]
        command += ["-o", str(program)] if whole else ["-fsyntax-only"]
        done = subprocess.run(command, check=False, capture_output=True, text=True)
        if done.returncode:
            return f"{place} doesn't compile:\n{done.stderr[:3000]}"
        if not whole:
            return ""
        done = subprocess.run([str(program)], check=False, capture_output=True, text=True)
    if done.returncode or done.stdout.split() != says.split():
        return f"{place} ends with {done.returncode} and prints:\n{done.stdout}instead of:\n{says}"
    return ""


def main():
    """Try all blocks at once."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", default=os.environ.get("CXX", "c++"),
                        help="with its own flags, if it needs any (default: $CXX, or c++)")
    compiler = parser.parse_args().compiler
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        results = list(pool.map(lambda block: problem_of(block, compiler), blocks()))
    problems = [result for result in results if result]
    good = len(results) - len(problems)
    print("\n".join([*problems, f"{good} of {len(results)} blocks of C++ in the docs work"]))
    sys.exit(1 if problems else 0)


if __name__ == "__main__":
    main()
