#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# ///
"""Write the skeleton of a new header: the header, a first test and its area in MAINTAINERS.

  tools/new_header.py stack containers "A stack on top of another container."

The second argument is the folder of tests/ that the header belongs to, which is named after a
chapter of the standard."""

import argparse
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

HEADER = """#ifndef HEADSTART_{upper}_HPP
#define HEADSTART_{upper}_HPP

#include "detail/core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \\file
/// {about}

namespace headstart {{
inline namespace HEADSTART_ABI {{

}} // namespace HEADSTART_ABI
}} // namespace headstart

#endif
"""

TEST = """#include "check.hpp"

#include <headstart/{name}.hpp>

namespace hs = headstart;

// One small file for each function or property. A CONSTEXPR_TEST is tried
// twice: in a constant, and when the test runs.
CONSTEXPR_TEST({name}, first) {{ CHECK(true); }}
"""

AREA = """
{upper}
M:	Alexios Angel
S:	Growing
F:	include/headstart/{name}.hpp
T:	tests/{chapter}/{name}
"""


def add_to_all(name):
    """Name the header in headstart.hpp, where they are sorted."""
    path = ROOT / "include/headstart/headstart.hpp"
    text = path.read_text()
    names = set(re.findall(r'#include "(.*)"', text)) | {f"{name}.hpp"}
    lines = "".join(f'#include "{each}"\n' for each in sorted(names))
    path.write_text(re.sub(r'(#include ".*"\n)+', lines, text, count=1))


def main():
    """Read the arguments and write the files."""
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("name", help="the name in std, such as stack")
    parser.add_argument("chapter", help="the folder of tests/, such as containers")
    parser.add_argument("about", help="one sentence about it")
    chosen = parser.parse_args()
    header = ROOT / f"include/headstart/{chosen.name}.hpp"
    if header.exists():
        parser.error(f"{header.relative_to(ROOT)} exists already")
    words = {**vars(chosen), "upper": chosen.name.upper()}
    test = ROOT / "tests" / chosen.chapter / chosen.name / "first.cpp"
    test.parent.mkdir(parents=True, exist_ok=True)
    header.write_text(HEADER.format(**words))
    test.write_text(TEST.format(**words))
    with (ROOT / "MAINTAINERS").open("a") as maintainers:
        maintainers.write(AREA.format(**words))
    add_to_all(chosen.name)
    print(f"Now fill in {header.relative_to(ROOT)} and {test.relative_to(ROOT)}, try them with\n"
          f"  ./check {chosen.name}\nand write the table of names with\n  tools/status.py")


if __name__ == "__main__":
    main()
