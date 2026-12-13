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

# How much of fastidious does the test suite actually reach?
#
# Needs a build configured with coverage instrumentation, which the CMakeLists only
# allows for a Debug build - optimisation moves and merges lines, so the numbers
# would not describe the source being read:
#
#   cmake -B build_coverage -S . -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=ON
#   cmake --build build_coverage --parallel $(getconf _NPROCESSORS_ONLN)
#   tools/coverage.sh
#
# The workload is every .py under tests/ - the negative and backlog files included,
# since refusing a program is as much a code path as accepting one, and those are the
# paths nothing else exercises.

set -euo pipefail
cd "$(dirname "$0")/.." || exit 1
# shellcheck source=tools/jobs.sh
. tools/jobs.sh

if [ "${1:-}" = "-h" ] || [ "${1:-}" = "--help" ]; then
    sed -n '2,14p' "$0" | sed 's/^# \{0,1\}//'
    exit 0
fi

BUILD_DIR=${1:-build_coverage}

if [ ! -f "$BUILD_DIR/CMakeCache.txt" ]; then
    printf 'No cmake build in %s.\n' "$BUILD_DIR" >&2
    printf 'Configure one with:\n  cmake -B %s -S . -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=ON\n' "$BUILD_DIR" >&2
    exit 1
fi
if ! grep -q '^ENABLE_COVERAGE:BOOL=ON$' "$BUILD_DIR/CMakeCache.txt"; then
    printf '%s was not configured with -DENABLE_COVERAGE=ON, so it has no counters in it.\n' "$BUILD_DIR" >&2
    exit 1
fi
if [ ! -x "$BUILD_DIR/fastidious" ]; then
    printf '%s/fastidious is missing. Build it: cmake --build %s --parallel %s\n' \
        "$BUILD_DIR" "$BUILD_DIR" "$(cores)" >&2
    exit 1
fi

# the configure step writes this; CMAKE_CXX_COMPILER_ID never reaches CMakeCache.txt
if [ ! -f "$BUILD_DIR/coverage_compiler_id.txt" ]; then
    printf '%s/coverage_compiler_id.txt is missing. Re-run cmake on that directory:\n' "$BUILD_DIR" >&2
    printf '  cmake -B %s -S . -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=ON\n' "$BUILD_DIR" >&2
    exit 1
fi
compiler=$(tr -d '[:space:]' < "$BUILD_DIR/coverage_compiler_id.txt")

scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT

printf 'Clearing counters from any earlier run\n'
find "$BUILD_DIR" -name '*.gcda' -delete 2>/dev/null || true
rm -f "$scratch"/*.profraw

printf 'Transpiling every test under tests/ with the instrumented binary\n'
workload=0
while IFS= read -r file; do
    # each run writes its own raw profile under clang; gcc accumulates into .gcda
    LLVM_PROFILE_FILE="$scratch/fastidious-%p.profraw" \
        bash -c '"$1" --output-dir "$2" "$3" >/dev/null 2>&1' _ \
        "$BUILD_DIR/fastidious" "$scratch/out" "$file" 2>/dev/null || true
    workload=$((workload + 1))
done < <(find tests -type f -name '*.py' | sort)
printf '%d files transpiled\n\n' "$workload"

# How fastidious answers when it is called wrongly. The loop above only ever hands it
# a .py file, so nothing in it reaches the argument handling or the "I cannot read
# that" paths - the first three things a user is likely to meet.
#
# They live here rather than in pre-commit.sh so that one binary runs them and one
# tool owns the counters: pre-commit.sh deliberately skips an instrumented build, so
# anything it ran would be verified but never counted.
#
# Each case asserts the exit code AND the message: exiting non-zero for the wrong
# reason would pass a check that only looked at the status.
check_cli_error() {
    local description="$1" expected="$2"
    shift 2
    local output status=0
    output=$(LLVM_PROFILE_FILE="$scratch/fastidious-%p.profraw" "$BUILD_DIR/fastidious" "$@" 2>&1) || status=$?
    if [ "$status" -eq 0 ]; then
        printf 'fastidious accepted %s, and should not have\n' "$description" >&2
        exit 1
    fi
    if ! grep -qF -e "$expected" <<<"$output"; then
        printf 'fastidious rejected %s without saying %s\n' "$description" "'$expected'" >&2
        printf '  it said: %s\n' "$output" >&2
        exit 1
    fi
}

# The options that answer and stop. They are checked for **stdout and a zero exit**,
# which is what separates them from the usage line above: --help was asked for, and a
# missing argument was not. A tool whose --version goes to stderr or exits non-zero is
# a nuisance to script around.
check_cli_answer() {
    local description="$1" expected="$2"
    shift 2
    local output status=0
    output=$(LLVM_PROFILE_FILE="$scratch/fastidious-%p.profraw" "$BUILD_DIR/fastidious" "$@" 2>/dev/null) || status=$?
    if [ "$status" -ne 0 ]; then
        printf 'fastidious exited %d for %s, and should have exited 0\n' "$status" "$description" >&2
        exit 1
    fi
    if ! grep -qF -e "$expected" <<<"$output"; then
        printf '%s did not print %s on stdout\n' "$description" "'$expected'" >&2
        printf '  it printed: %s\n' "$output" >&2
        exit 1
    fi
    local noise
    noise=$(LLVM_PROFILE_FILE="$scratch/fastidious-%p.profraw" "$BUILD_DIR/fastidious" "$@" 2>&1 >/dev/null)
    if [ -n "$noise" ]; then
        printf '%s wrote to stderr, and should not have: %s\n' "$description" "$noise" >&2
        exit 1
    fi
}

printf 'Checking the options that answer and stop\n'
check_cli_answer "--version" "fastidious " --version
check_cli_answer "--help" "usage:" --help
check_cli_answer "-h" "--output-dir" -h
check_cli_answer "-h names --skip-clang-format" "--skip-clang-format" -h
printf '\n'

# --skip-clang-format must change the LAYOUT and nothing else, so the check is to run
# clang-format over the skipped output afterwards and compare: the same bytes mean the
# flag only ever decided who ran the formatter. Comparing the two directly would merely
# say they differ, which proves nothing about what was generated.
printf 'Checking that --skip-clang-format changes the layout and nothing else\n'
formatted="$scratch/formatted"
unformatted="$scratch/unformatted"
sample="tests/regression/hello_worlds/minimal.py"
LLVM_PROFILE_FILE="$scratch/fastidious-%p.profraw" "$BUILD_DIR/fastidious" \
    --output-dir "$formatted" "$sample" > /dev/null
LLVM_PROFILE_FILE="$scratch/fastidious-%p.profraw" "$BUILD_DIR/fastidious" \
    --skip-clang-format --output-dir "$unformatted" "$sample" > /dev/null
if diff -rq "$formatted" "$unformatted" > /dev/null; then
    printf '--skip-clang-format produced byte-identical output, so it did nothing\n' >&2
    exit 1
fi
if command -v clang-format > /dev/null; then
    find "$unformatted" \( -name '*.cpp' -o -name '*.hpp' \) -exec clang-format -i --style=Chromium {} +
    if ! diff -rq "$formatted" "$unformatted"; then
        printf 'the two differ by more than the formatting\n' >&2
        exit 1
    fi
    printf 'the same program either way\n'
else
    printf 'note: clang-format is not installed, so only the difference was checked\n'
fi
printf '\n'

printf 'Checking how it answers when it is called wrongly\n'
check_cli_error "no arguments at all" "usage:"
check_cli_error "a file that does not exist" "does not exist" --output-dir "$scratch/out" no_such_file.py
check_cli_error "a directory" "is a directory" --output-dir "$scratch/out" "$scratch"

# A file that exists and cannot be read. Skipped for root, who may open it anyway; the
# permissions go back however this exits, so a failure leaves nothing unreadable behind.
unreadable="$scratch/unreadable.py"
printf '"""a file nobody may read"""\n' > "$unreadable"
chmod 000 "$unreadable"
if [ "$(id -u)" -ne 0 ] && [ ! -r "$unreadable" ]; then
    check_cli_error "a file it cannot open" "Failed to open file" --output-dir "$scratch/out" "$unreadable"
else
    printf 'note: skipping the unreadable-file check, this user can read it anyway\n'
fi
chmod u+rw "$unreadable"
printf '\n'

if [ "$compiler" = "GNU" ]; then
    printf 'Reading the counters back with gcov\n\n'
    find "$BUILD_DIR" -name '*.gcda' -print0 > "$scratch/gcda.list"
    if [ ! -s "$scratch/gcda.list" ]; then
        printf 'No .gcda files were written. Did the binary run at all?\n' >&2
        exit 1
    fi
    # gcov -j -t prints one json document per object; the aggregation is per source
    # file, and only fastidious's own sources are interesting - not /usr/include
    # kept beside the build rather than in a temp directory, so the report can be
    # read again later and the raw counts can be re-examined without another run
    xargs -0 -n1 gcov --json-format --stdout < "$scratch/gcda.list" \
        2>/dev/null > "$BUILD_DIR/coverage.json" || true
    python3 tools/coverage_report.py "$BUILD_DIR/coverage.json" "$PWD" | tee "$BUILD_DIR/coverage.txt"
    printf '\nreport saved to %s\nraw gcov data in %s\n' \
        "$BUILD_DIR/coverage.txt" "$BUILD_DIR/coverage.json"
else
    printf 'Merging raw profiles with llvm-profdata and reporting with llvm-cov\n\n'
    profdata=$(command -v llvm-profdata || command -v llvm-profdata-21 || true)
    cov=$(command -v llvm-cov || command -v llvm-cov-21 || true)
    if [ -z "$profdata" ] || [ -z "$cov" ]; then
        printf 'llvm-profdata and llvm-cov are needed to report a clang build\n' >&2
        exit 1
    fi
    if ! compgen -G "$scratch/*.profraw" >/dev/null; then
        printf 'No .profraw files were written. Was the binary built with -fprofile-instr-generate?\n' >&2
        exit 1
    fi
    "$profdata" merge -sparse "$scratch"/*.profraw -o "$scratch/fastidious.profdata"
    "$cov" report "$BUILD_DIR/fastidious" \
        -instr-profile="$scratch/fastidious.profdata" \
        -ignore-filename-regex='(/usr/|'"$BUILD_DIR"'/)' \
        src include | tee "$BUILD_DIR/coverage.txt"
    printf '\nreport saved to %s\n' "$BUILD_DIR/coverage.txt"
fi
