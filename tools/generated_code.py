#!/usr/bin/env python3

# fastidious - a transpiler from a subset of python to modern c++
# Copyright (C) 2026 Martin Nylin
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program.  If not, see <https://www.gnu.org/licenses/>.


"""Print what fastidious generated for one python file, in a form that can be pinned.

A regression test asks whether the program behaves as python does, which cannot see the
shape of the generated c++. This prints that shape; `--regenerate` writes it beside the
test as `<name>.expected-cpp`, and the gate diffs it from then on.

The text is taken unformatted, so that a pin does not depend on which clang-format is
installed. A doc comment keeps its @brief line and loses its body, which is the test's
own docstring reprinted. The runtime headers are left out, being copied rather than
generated; the CMakeLists is kept, since what it holds varies per program - but the
cmake version in it is the build machine's rather than the program's, so it is written
out as a placeholder and the pin stays the same wherever it is checked.
"""

import argparse
import re
import subprocess
import sys
import tempfile
from pathlib import Path

DOC_COMMENT = re.compile(
    r"^[ \t]*/\*\*[ \t]*\n[ \t]*\*[ \t]*@brief[ \t]*([^\n]*)\n.*?\*/[ \t]*$\n?",
    re.DOTALL | re.MULTILINE,
)

# the cmake the transpiler ran under, which is the BUILD machine's rather than
# anything about the program - so a pin holding it could only ever match here
CMAKE_VERSION = re.compile(r"^(cmake_minimum_required\(VERSION )[0-9][^)]*\)", re.MULTILINE)

# a c++ line never begins this way
SECTION = "===="


def elided(text: str) -> str:
    """The text of one generated file, with each doc comment's body dropped."""
    without_bodies = DOC_COMMENT.sub(lambda found: f"/** @brief {found.group(1)} ... */\n", text)
    return CMAKE_VERSION.sub(r"\g<1><the cmake this ran under>)", without_bodies)


def canonical(project: Path) -> str:
    """Everything the transpiler wrote, sorted by path, as one pinnable text."""
    sections = []
    for path in sorted(p for p in project.rglob("*") if p.is_file()):
        relative = path.relative_to(project).as_posix()
        if relative.startswith("include/fastidious/"):
            continue
        sections.append(f"{SECTION} {relative}\n{elided(path.read_text()).rstrip()}\n")
    if not sections:
        raise SystemExit("fastidious wrote nothing, so there is nothing to pin")
    return "\n".join(sections)


def generated_by(transpiler: Path, source: Path) -> str:
    """Transpile into a directory of its own and answer the canonical text."""
    with tempfile.TemporaryDirectory() as scratch:
        subprocess.run(
            [str(transpiler), "--skip-clang-format", "--output-dir", scratch, str(source)],
            check=True,
            stdout=subprocess.DEVNULL,
        )
        return canonical(Path(scratch))


def main() -> int:
    """Print the canonical text, or write it beside the test it belongs to."""
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("source", type=Path, help="the python file to transpile")
    parser.add_argument(
        "--fastidious",
        type=Path,
        default=Path("build_debug/fastidious"),
        help="the transpiler to run (default: build_debug/fastidious)",
    )
    parser.add_argument(
        "--regenerate",
        action="store_true",
        help="write <source>.expected-cpp rather than printing. Read the diff it makes",
    )
    arguments = parser.parse_args()
    text = generated_by(arguments.fastidious, arguments.source)
    if arguments.regenerate:
        pin = arguments.source.with_suffix(".expected-cpp")
        pin.write_text(text)
        print(f"wrote {pin}")
        return 0
    sys.stdout.write(text)
    return 0


if __name__ == "__main__":
    sys.exit(main())
