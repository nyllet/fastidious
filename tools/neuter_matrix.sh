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

# Whether the argv tests can fail, which is a different question from whether they pass.
#
# `len(sys.argv)` lowers to the bare name `argc`, and main() declares its parameters
# only when something in its body asks - so every node between that name and the
# signature carries the question up through isUsingCommandLineArguments(). A node that
# forgets generates c++ that does not compile, and nothing says so until someone writes
# that shape.
#
# The trap this script exists for: main() carries ONE answer for its whole body, so in a
# program that mentions sys.argv twice the first mention declares argc for the second.
# A test holding several positions therefore passes with an override missing, and
# tests/regression/main_function/argv_from_anywhere_in_main.py did exactly that for as
# long as it existed. Each argv_* file beside it holds one position for that reason, and
# this script is what shows the design works: take an override away, and the file for
# that position must stop compiling.
#
# It reports two things worth acting on - a test no node breaks, which guards nothing,
# and a node no test breaks, which is a position with no test.
#
# usage: tools/neuter_matrix.sh [build-dir] [--all]        (default build_debug)
#
# By default the tests are the argv_* files, which is the set whose design this checks.
# `--all` takes every test that mentions sys.argv instead - three times as many, and
# three times as long. The difference matters for the second report: a node "no test
# breaks" means no test IN THE SET, so only the wide pass can say a node has no test at
# all.
#
# It edits src/ and rebuilds, so nothing else may read those files while it runs. The
# sources are restored however it exits, and the hash it prints at the end is there to
# be compared against the one it printed at the start.

set -uo pipefail

cd "$(dirname "$0")/.." || exit 1

BUILD_DIR="${1:-build_debug}"
if [ ! -x "$BUILD_DIR/fastidious" ]; then
    printf 'no fastidious in %s - say which build directory to use\n' "$BUILD_DIR" >&2
    exit 1
fi

WORK=$(mktemp -d)
BACKUP="$WORK/backup"
mkdir -p "$BACKUP"

restore_sources() {
    local saved
    for saved in "$BACKUP"/*; do
        [ -e "$saved" ] || continue
        cp "$saved" "src/ast/$(basename "$saved")"
    done
    rm -rf "$WORK"
}
trap restore_sources EXIT

sources_hash() {
    cat src/*.cpp src/ast/*.cpp include/*.hpp include/ast/*.hpp | md5sum | cut -d' ' -f1
}

# Every file whose single mention of sys.argv is the position it is named for, plus the
# collecting one, which is in the list precisely so its inability to fail stays visible.
# With --all, anything that mentions sys.argv at all, wherever it lives.
if [ "${2:-}" = "--all" ]; then
    mapfile -t TESTS < <(grep -rl 'sys\.argv' tests/regression tests/extensions tests/deviations \
        --include='*.py' | sort)
else
    mapfile -t TESTS < <(find tests/regression/main_function -name 'argv_*.py' | sort)
fi
if [ "${#TESTS[@]}" -eq 0 ]; then
    printf 'no argv_*.py tests found, which cannot be right\n' >&2
    exit 1
fi

# The chain is read out of the sources rather than listed here, so a node added later is
# in the matrix without anyone remembering to add it. Three leading spaces means the
# definition sits inside `namespace ir`, which is the only hierarchy that answers this.
mapfile -t DEFINITIONS < <(grep -rn '^   bool [A-Za-z_]*::isUsingCommandLineArguments() const {' \
    src/*.cpp src/ast/*.cpp | sed 's/:[0-9]*:   bool /:/; s/::isUsingCommandLineArguments.*//' | sort -u)
if [ "${#DEFINITIONS[@]}" -eq 0 ]; then
    printf 'found no isUsingCommandLineArguments definitions to take away\n' >&2
    exit 1
fi

# A compile is the whole question - the failure being looked for is 'argc was not
# declared' - so the generated project is checked for syntax rather than built and run.
# That is the same compiler reading the same c++, and it is seconds rather than minutes
# across a matrix this size.
broken_tests() {
    local test name out failed=""
    for test in "${TESTS[@]}"; do
        name=$(basename "$test" .py)
        out="$WORK/out/$name"
        rm -rf "$out"
        if ! ./"$BUILD_DIR"/fastidious --output-dir "$out" --skip-clang-format "$test" > /dev/null 2>&1; then
            failed="$failed $name(refused)"
            continue
        fi
        if ! g++ -std=c++26 -fsyntax-only -I "$out/include" "$out"/src/*.cpp > /dev/null 2>&1; then
            failed="$failed $name"
        fi
    done
    printf '%s' "$failed"
}

printf 'sources before: %s\n' "$(sources_hash)"
printf 'tests: %d   nodes on the chain: %d\n\n' "${#TESTS[@]}" "${#DEFINITIONS[@]}"

baseline=$(broken_tests)
if [ -n "$baseline" ]; then
    printf 'the baseline is not clean, so nothing below would mean anything:%s\n' "$baseline" >&2
    exit 1
fi
printf 'baseline clean: every test compiles with the chain intact\n\n'

guarded=""
unguarded=""
for definition in "${DEFINITIONS[@]}"; do
    file="${definition%%:*}"
    node="${definition##*:}"
    cp "$file" "$BACKUP/$(basename "$file")"

    if ! python3 -I -c '
import sys
from pathlib import Path
path, node = sys.argv[1], sys.argv[2]
source = Path(path)
text = source.read_text()
opening = "   bool %s::isUsingCommandLineArguments() const {" % node
if text.count(opening) != 1:
    raise SystemExit("%d matches for %s in %s" % (text.count(opening), node, path))
source.write_text(text.replace(opening, opening + "\n      return false;   //NEUTERED"))
' "$file" "$node"; then
        printf '%-24s could not be taken away\n' "$node"
        cp "$BACKUP/$(basename "$file")" "$file"
        continue
    fi

    # Only the binary, never the whole build: generating the documentation is what makes
    # a full rebuild slow, and nothing here reads it.
    if ! cmake --build "$BUILD_DIR" --target fastidious --parallel 3 > "$WORK/build.txt" 2>&1; then
        printf '%-24s fastidious did not build without it\n' "$node"
        grep -m1 'error' "$WORK/build.txt" >&2
    else
        broken=$(broken_tests)
        if [ -n "$broken" ]; then
            printf '%-24s breaks:%s\n' "$node" "$broken"
            guarded="$guarded$broken "
        else
            printf '%-24s breaks nothing\n' "$node"
            unguarded="$unguarded $node"
        fi
    fi
    cp "$BACKUP/$(basename "$file")" "$file"
done

cmake --build "$BUILD_DIR" --target fastidious --parallel 3 > /dev/null 2>&1

printf '\nnodes no test breaks:%s\n' "${unguarded:- none}"
printf '\ntests no node breaks:'
for test in "${TESTS[@]}"; do
    name=$(basename "$test" .py)
    case " $guarded " in
        *" $name "*) ;;
        *) printf ' %s' "$name" ;;
    esac
done
printf '\n\nsources after: %s\n' "$(sources_hash)"
