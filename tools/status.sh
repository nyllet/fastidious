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

# Where the test suite stands, across every category.
#
#   tests/regression  must transpile, build, and print what python3 prints
#   tests/deviations  the same, but their token stream differs from CPython on purpose
#   tests/extensions  the same, but python cannot express them, so the expected
#                     output is checked in as <name>.expected
#   tests/backlog     meant to work eventually; failing is expected, PASSING is news
#   tests/backlog/negative   meant to be refused and is not yet; being ACCEPTED is the
#                     expected state, and being REFUSED is the news
#   tests/negative    must be rejected by fastidious
#
# Unlike tools/pre-commit.sh this runs no linters and no valgrind, so it is quick
# enough to use while working. It exits non-zero if anything is in the wrong
# category - a regression that fails, a negative that is accepted, a backlog entry
# that now passes, or a backlog negative that has started being refused.

set -u
cd "$(dirname "$0")/.." || exit 1

if [ ! -x build_debug/fastidious ]; then
    printf 'build_debug/fastidious not found. Build it first.\n' >&2
    exit 1
fi

# a linux-only directory holds what needs a standard library only linux has yet:
# std::generator is in libstdc++ and not yet in the libc++ of FreeBSD and macOS
linux_only=()
if [ "$(uname -s)" != Linux ]; then
    linux_only=(-path '*/linux-only' -prune -o)
fi

SCRATCH=$(mktemp -d)
trap 'rm -rf "$SCRATCH"' EXIT
problems=0

FASTIDIOUS=./build_debug/fastidious
# shellcheck source=tools/categories.sh
. tools/categories.sh

report_positive() { # $1 = directory, $2 = what a failure means
    local dir=$1 meaning=$2 pass=0 fail=0 f
    printf '\n%s\n' "$dir"
    for f in $(find "$dir" "${linux_only[@]}" -type f -name '*.py' -print | sort); do
        if category_check_positive "$f"; then
            pass=$((pass + 1))
        else
            fail=$((fail + 1))
            printf '  FAIL  %s  (%s)\n' "$f" "$meaning"
            problems=$((problems + 1))
        fi
    done
    printf '  %d passing, %d failing\n' "$pass" "$fail"
}

printf '=== fastidious test status ===\n'
report_positive tests/regression "a regression"
report_positive tests/deviations "a regression"
report_positive tests/extensions "a regression"

category_report_backlog
category_report_backlog_negative
problems=$((problems + category_problems))

# every c++ compiler on PATH, once each however many names it goes by
probe_compilers() {
    local name path
    local -A seen=()
    for name in g++ clang++ c++ $(compgen -c | grep -E '^(g|clang)\+\+-[0-9]+$' | sort -uV); do
        path=$(command -v "$name") || continue
        path=$(readlink -f "$path")
        if [ -z "${seen[$path]+set}" ]; then
            seen[$path]=1
            printf '%s\n' "$name"
        fi
    done
}

# the async backlog waits for a standard library with std::execution, so building
# its probe is the news, with any compiler and with libc++ as well as the default
std_execution_probe=tests/backlog/async/std_execution_probe.cpp
printf '\n%s\n' "$std_execution_probe"
tried=0
for compiler in $(probe_compilers); do
    variants=("")
    if printf '#include <version>\n' | "$compiler" -stdlib=libc++ -std=c++26 -fsyntax-only -x c++ - 2>/dev/null; then
        variants+=(-stdlib=libc++)
    fi
    for variant in "${variants[@]}"; do
        tried=$((tried + 1))
        # shellcheck disable=SC2086 # an empty variant is no argument at all
        if "$compiler" $variant -std=c++26 -fsyntax-only "$std_execution_probe" 2>/dev/null; then
            printf '  BUILDS  %s  (std::execution has arrived: tests/backlog/async can resume)\n' \
                "$compiler${variant:+ $variant}"
            problems=$((problems + 1))
        fi
    done
done
printf '  tried with %d compiler and library pair(s)\n' "$tried"

printf '\ntests/negative\n'
rejected=0
accepted=0
for f in $(find tests/negative "${linux_only[@]}" -type f -name '*.py' -print | sort); do
    if category_transpile "$SCRATCH/neg" "$f"; then
        accepted=$((accepted + 1))
        printf '  ACCEPTED  %s  (should have been rejected)\n' "$f"
        problems=$((problems + 1))
    else
        rejected=$((rejected + 1))
    fi
done
printf '  %d rejected, %d wrongly accepted\n' "$rejected" "$accepted"

printf '\n'
if [ "$problems" -eq 0 ]; then
    printf 'Everything is in the category it claims to be in.\n'
    exit 0
fi
printf '%d file(s) are not in the category they claim to be in, listed above.\n' "$problems"
exit 1
