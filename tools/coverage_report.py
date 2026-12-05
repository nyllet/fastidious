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

"""Aggregate gcov's json output into a per-file and overall line coverage report.

This is a helper, not the way in: run tools/coverage.sh, which builds the json this
reads and prints the report. The json is left in <build dir>/coverage.json if you
want to run this by hand afterwards.

gcov emits one json document per object file, and a document repeats every source
the translation unit pulled in - so a header included by thirty files appears thirty
times. Counts for the same line are therefore summed across documents rather than
taken from whichever document happened to be read last.

With --uncovered it prints the lines of one file that never ran, instead of the
table. That works for src/fastidious.ll and src/fastidious.yy as well as for a .cpp:
flex and bison write #line directives into the generated code, so gcov attributes
each action back to the rule it came from.
"""

import argparse
import json
import os
import sys
from typing import Any, Iterator


def documents(path: str) -> Iterator[dict[str, Any]]:
    """Each line of gcov --stdout output is its own json document."""
    with open(path, encoding="utf-8") as handle:
        for line in handle:
            line = line.strip()
            if not line:
                continue
            try:
                yield json.loads(line)
            except json.JSONDecodeError:
                continue


def collect(path: str, repo_root: str) -> dict[str, dict[int, int]]:
    """Map source file -> {line number: times executed}, for this repo's sources only."""
    per_file: dict[str, dict[int, int]] = {}
    for document in documents(path):
        # a relative path in the document is relative to where the compiler ran,
        # which is the build directory, not the repository root
        base = document.get("current_working_directory", repo_root)
        for entry in document.get("files", []):
            name = entry.get("file", "")
            absolute = os.path.normpath(os.path.join(base, name))
            if not absolute.startswith(repo_root + os.sep):
                continue  # system headers and anything outside the checkout
            relative = os.path.relpath(absolute, repo_root)
            if not (relative.startswith("src/") or relative.startswith("include/")):
                continue
            lines = per_file.setdefault(relative, {})
            for line in entry.get("lines", []):
                number = line.get("line_number")
                if number is None:
                    continue
                lines[number] = lines.get(number, 0) + line.get("count", 0)
    return per_file


def report_uncovered(
    per_file: dict[str, dict[int, int]], repo_root: str, target: str
) -> int:
    """List the lines of one file that never ran, with the source text beside them."""
    wanted = os.path.relpath(os.path.abspath(target), repo_root)
    lines = per_file.get(wanted)
    if lines is None:
        print(f"no coverage data for {wanted}", file=sys.stderr)
        print("files with data:", file=sys.stderr)
        for name in sorted(per_file):
            print(f"  {name}", file=sys.stderr)
        return 1

    try:
        with open(os.path.join(repo_root, wanted), encoding="utf-8") as handle:
            source = handle.read().splitlines()
    except OSError as error:
        print(f"cannot read {wanted}: {error}", file=sys.stderr)
        return 1

    missed = sorted(number for number, times in lines.items() if times == 0)
    covered = 100.0 * (len(lines) - len(missed)) / len(lines) if lines else 0.0
    print(
        f"{wanted}: {len(missed)} of {len(lines)} executable lines never ran "
        f"({covered:.1f}% covered)"
    )
    if not missed:
        return 0
    print()
    previous = 0
    for number in missed:
        if previous and number != previous + 1:
            print()  # a blank line between runs, so each group reads as one thing
        # gcov can name a line past the end of a generated file, where the #line
        # directives run out; say so rather than crashing on the index
        text = source[number - 1] if number <= len(source) else "<past end of file>"
        print(f"{number:6d} | {text}")
        previous = number
    return 0


def main() -> int:
    """Print the coverage report for the gcov json named on the command line."""
    parser = argparse.ArgumentParser(
        description="Summarise gcov json as per-file line coverage.",
        epilog="this is a helper; run tools/coverage.sh instead",
    )
    parser.add_argument("gcov_json", help="the json tools/coverage.sh leaves behind")
    parser.add_argument("repo_root", help="the repository root the paths are relative to")
    parser.add_argument(
        "--uncovered",
        metavar="FILE",
        help="list this file's lines that never ran, instead of the summary table",
    )
    arguments = parser.parse_args()

    repo_root = os.path.abspath(arguments.repo_root)
    per_file = collect(arguments.gcov_json, repo_root)
    if not per_file:
        print("no coverage data for this repo's sources", file=sys.stderr)
        return 1

    if arguments.uncovered is not None:
        return report_uncovered(per_file, repo_root, arguments.uncovered)

    rows = []
    total_lines = 0
    total_hit = 0
    for name, lines in per_file.items():
        count = len(lines)
        if count == 0:
            continue  # a header with no executable line says nothing either way
        hit = sum(1 for times in lines.values() if times > 0)
        total_lines += count
        total_hit += hit
        rows.append((100.0 * hit / count if count else 0.0, hit, count, name))

    rows.sort()
    width = max(len(name) for _, _, _, name in rows)
    print(f"{'file':<{width}}  {'lines':>6}  {'hit':>6}  {'covered':>8}")
    print("-" * (width + 26))
    for percent, hit, count, name in rows:
        print(f"{name:<{width}}  {count:>6}  {hit:>6}  {percent:>7.1f}%")
    print("-" * (width + 26))
    overall = 100.0 * total_hit / total_lines if total_lines else 0.0
    print(f"{'TOTAL':<{width}}  {total_lines:>6}  {total_hit:>6}  {overall:>7.1f}%")
    return 0


if __name__ == "__main__":
    sys.exit(main())
