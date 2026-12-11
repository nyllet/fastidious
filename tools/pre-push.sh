#!/usr/bin/env bash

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

set -euo pipefail

# The top of the working tree, so this behaves the same however it is invoked - the
# script lives in tools/, hence the '..'. Each build then gets a directory of its own
# from mktemp
PROJECT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
# shellcheck source=tools/jobs.sh
. "$PROJECT_DIR/tools/jobs.sh"

# The line coverage a push must not take the project below.
#
# **Pinned to gcc on purpose.** The same sources measure differently under the two
# toolchains - about two points apart, gcc reading higher - because the instrumentation
# differs rather than the code, so one number cannot serve both. Only the g++ build is
# measured, and this is a gcc figure.
#
# It sits at the figure of the day it was written, so there is **no headroom**: a push
# that adds uncovered lines without covering others fails, and the answer is either a
# test or a deliberate edit of this line. That is what makes it a ratchet rather than a
# number nobody raises. Raise it when the real figure rises.
COVERAGE_FLOOR=96.0

# Function to check if a compiler exists
compiler_exists() {
    command -v "$1" >/dev/null 2>&1
}

# Function to build with a specific compiler
build_with_compiler() {
    local compiler="$1"
    echo "--- Building with $compiler ---"

    local build_dir
    build_dir=$(mktemp -d) || return 1
    # removed however this returns, so a failed build leaves nothing behind
    trap 'rm -rf "$build_dir"' RETURN

    # Configured out of tree with -S/-B rather than by cd-ing into the build
    # directory: nothing then depends on where the script was started from.
    #
    # BUILD_TOKENIZER is forced on: this build type is unset, so the tokenizer would
    # default to off and tools/tokenizer.cpp would quietly stop being compiled by
    # every compiler - which is the one thing this script is for.
    echo "Configuring with $compiler..."
    if ! CXX="$compiler" cmake -DBUILD_TOKENIZER=ON -S "$PROJECT_DIR" -B "$build_dir"; then
        echo "Error: CMake configuration failed for $compiler" >&2
        return 1
    fi

    echo "Building with $compiler..."
    if ! build_with_jobs "$build_dir" "$(cores)"; then
        echo "Error: Build failed for $compiler" >&2
        return 1
    fi

    echo "--- Successfully built with $compiler ---"
    return 0
}

# Iterate over g++ versions from 14 to 32
echo "=== Checking g++ versions ==="
gcc_found=false
for version in {14..32}; do
    compiler="g++-$version"
    if compiler_exists "$compiler"; then
        if build_with_compiler "$compiler"; then
            gcc_found=true
            #the newest g++ that worked is the one the coverage check below uses
            gcc_for_coverage="$compiler"
        else
            echo "Skipping $compiler due to errors."
        fi
    fi
done

if [ "$gcc_found" = false ]; then
    echo "could not find any installed version of g++ with version >= 14. at least one is required"
    exit 1
fi

# Iterate over clang++ versions from 19 to 32
echo "=== Checking clang++ versions ==="
clang_found=false
for version in {19..32}; do
    compiler="clang++-$version"
    if compiler_exists "$compiler"; then
        if build_with_compiler "$compiler"; then 
            clang_found=true
        else
            echo "Skipping $compiler due to errors."
        fi
    fi
done

if [ "$clang_found" = false ]; then
    echo "could not find any installed version of clang++ with version >= 19. at least one is required"
    exit 1
fi


# Coverage is checked once, against the floor at the top of this script. It is not run
# per compiler: the two toolchains instrument differently and would need two different
# floors, and the point here is to notice a push that loses coverage, not to compare
# gcc with clang.
echo "=== Checking coverage with $gcc_for_coverage ==="
# NOT removed on the way out when the check fails: the report and the raw json live in
# there, and they are what says which lines were lost. Removed on success.
coverage_dir=$(mktemp -d)

if ! CXX="$gcc_for_coverage" cmake -S "$PROJECT_DIR" -B "$coverage_dir" \
        -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=ON > /dev/null; then
    echo "Error: could not configure a coverage build" >&2
    exit 1
fi
if ! build_with_jobs "$coverage_dir" "$(cores)" > /dev/null; then
    echo "Error: the coverage build failed" >&2
    exit 1
fi

# tools/coverage.sh transpiles every .py under tests/, the negative and backlog ones
# included - refusing a program is as much a code path as accepting one
coverage_output=$("$PROJECT_DIR/tools/coverage.sh" "$coverage_dir") || {
    echo "Error: tools/coverage.sh failed" >&2
    exit 1
}
printf '%s\n' "$coverage_output" | tail -n 20

coverage_total=$(printf '%s\n' "$coverage_output" | awk '$1 == "TOTAL" { gsub("%", "", $NF); print $NF }')
if [ -z "$coverage_total" ]; then
    echo "Error: could not find a TOTAL line in the coverage report" >&2
    exit 1
fi

if awk -v had="$coverage_total" -v floor="$COVERAGE_FLOOR" 'BEGIN { exit (had < floor) ? 0 : 1 }'; then
    printf '\nCoverage is %s%%, below the floor of %s%%.\n' "$coverage_total" "$COVERAGE_FLOOR" >&2
    printf 'Either cover what was added, or raise COVERAGE_FLOOR in %s deliberately.\n' "$0" >&2
    printf 'The data is kept in %s - which lines were missed:\n' "$coverage_dir" >&2
    printf '  python3 tools/coverage_report.py %s/coverage.json . --uncovered <file>\n' "$coverage_dir" >&2
    exit 1
fi
rm -rf "$coverage_dir"
printf '\nCoverage is %s%%, at or above the floor of %s%%.\n' "$coverage_total" "$COVERAGE_FLOOR"

echo "All builds completed."
