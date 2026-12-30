#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["pygit2"]
# ///
"""Bring headers of compile-time-containers into include/headstart/ctc, or check them.

  tools/ctc.py                       compares their hashes with those in README.md there
  tools/ctc.py REPOSITORY            compares each byte with the commit that README.md names
  tools/ctc.py REPOSITORY COMMIT     brings the headers of another commit

Nobody changes these headers here: what is wrong in them is mended there, and comes with the next commit."""

import argparse
import hashlib
import re
import sys
from pathlib import Path

import pygit2

ROOT = Path(__file__).resolve().parent.parent
HERE = ROOT / "include/headstart/ctc"
README = HERE / "README.md"
# These and what they include are all that Headstart needs.
WANTED = ["inplace_vector.hpp"]
TEXT = """# Headers of compile-time-containers

They come from compile-time-containers, unchanged, under the MIT license in
`LICENSE`. This is commit
{commit}.
`tools/ctc.py` brought them, and `./check` compares them with these hashes
(SHA-256):

```text
{hashes}
```
"""


def needed(read):
    """The wanted headers and all that they include, with their bytes."""
    found, waiting = {}, list(WANTED)
    while waiting:
        name = waiting.pop()
        if name not in found:
            found[name] = read(f"include/ctc/{name}")
            waiting += re.findall(r'^#include "(.*)"$', found[name].decode(), re.MULTILINE)
    return dict(sorted(found.items())) | {"LICENSE": read("LICENSE")}


def reader(repository, commit):
    """A function that reads a file of this commit."""
    tree = pygit2.Repository(str(repository)).revparse_single(commit).peel(pygit2.Commit).tree
    return lambda name: tree[name].data


def described(files, commit):
    """What README.md says about these files."""
    hashes = "\n".join(f"{hashlib.sha256(data).hexdigest()}  {name}"
                       for name, data in files.items())
    return TEXT.format(commit=commit, hashes=hashes)


def main():
    """Bring the headers, or check them."""
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("repository", nargs="?", type=Path)
    parser.add_argument("commit", nargs="?")
    chosen = parser.parse_args()
    if chosen.commit:
        commit = str(pygit2.Repository(str(chosen.repository)).revparse_single(chosen.commit).id)
        files = needed(reader(chosen.repository, commit))
        for old in HERE.glob("*"):
            old.unlink()
        HERE.mkdir(parents=True, exist_ok=True)
        for name, data in files.items():
            (HERE / name).write_bytes(data)
        README.write_text(described(files, commit))
        return
    commit = re.search(r"\b[0-9a-f]{40}\b", README.read_text())[0]
    here = {path.name: path.read_bytes() for path in sorted(HERE.glob("*.hpp"))}
    here["LICENSE"] = (HERE / "LICENSE").read_bytes()
    if README.read_text() != described(here, commit):
        sys.exit("include/headstart/ctc isn't as tools/ctc.py brought it")
    if chosen.repository and here != needed(reader(chosen.repository, commit)):
        sys.exit(f"include/headstart/ctc isn't the same as in {chosen.repository} at {commit}")


if __name__ == "__main__":
    main()
