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

# Run fastidious quietly. A file that makes it abort is a failure like any other,
# but bash announces a child killed by a signal on its own stderr, so the run goes
# through a subshell whose stderr is discarded to keep the report readable.
transpile() { # $1 = output dir, $2 = source file
    bash -c "timeout 120 ./build_debug/fastidious --output-dir '$1' '$2' >/dev/null 2>&1" 2>/dev/null
}

# The same, with the diagnostic kept rather than thrown away. A file under
# tests/backlog/negative may pin the message it draws today, which is how one that is
# already refused - and for a reason that is not what it is about - says so.
transpile_capturing() { # $1 = output dir, $2 = source file, $3 = where stderr goes
    bash -c "timeout 120 ./build_debug/fastidious --output-dir '$1' '$2' >/dev/null 2>'$3'" 2>/dev/null
}

# Transpile, build and diff one file against python3. Prints nothing; returns
# 0 when the whole chain works and the output matches.
check_positive() {
    local file=$1
    local name out
    name=$(basename "$file" .py)
    out=$SCRATCH/$name
    rm -rf "$out"
    transpile "$out" "$file" || return 1
    cmake -S "$out" -B "$out/build" >/dev/null 2>&1 || return 1
    cmake --build "$out/build" >/dev/null 2>&1 || return 1
    # a module with no main() builds a library and has nothing to run
    [ -x "$out/build/$name" ] || return 0
    # the exit code is part of the behaviour, not just stdout: a program may exit
    # non-zero on purpose, and the generated one has to agree with python about it
    local py_status=0 cpp_status=0
    case "$file" in
    tests/extensions/*)
        # python cannot run an extension at all, so the reference is checked in
        [ -f "${file%.py}.expected" ] || return 1
        cp "${file%.py}.expected" "$out/py.txt"
        ;;
    *)
        timeout 120 python3 "$file" >"$out/py.txt" 2>/dev/null || py_status=$?
        ;;
    esac
    timeout 120 "$out/build/$name" >"$out/cpp.txt" 2>&1 || cpp_status=$?
    [ "$py_status" -eq "$cpp_status" ] || return 1
    diff -q "$out/py.txt" "$out/cpp.txt" >/dev/null 2>&1
}

report_positive() { # $1 = directory, $2 = what a failure means
    local dir=$1 meaning=$2 pass=0 fail=0 f
    printf '\n%s\n' "$dir"
    for f in $(find "$dir" "${linux_only[@]}" -type f -name '*.py' -print | sort); do
        if check_positive "$f"; then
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

# The backlog is expected to fail. One that passes is good news, and wants moving.
# Its negative half is the other way round and is reported separately below, so it is
# pruned here: every file there is accepted today, which this loop would read as ready
# for promotion on every run.
printf '\ntests/backlog\n'
promote=0
still=0
for f in $(find tests/backlog -path tests/backlog/negative -prune -o -type f -name '*.py' -print | sort); do
    if check_positive "$f"; then
        promote=$((promote + 1))
        printf '  NOW PASSES  %s  -> promote it to tests/regression\n' "$f"
        problems=$((problems + 1))
    else
        still=$((still + 1))
    fi
done
printf '  %d still waiting, %d ready to promote\n' "$still" "$promote"

# tests/backlog/negative is the mirror of the directory above: a program fastidious
# accepts and should refuse. A refusal is the news - unless the file pins the message it
# draws today, which says it is refused already and not for its own reason, and then the
# news is that message changing. See its README.md.
printf '\ntests/backlog/negative\n'
sharpened=0
open_items=0
for f in $(find tests/backlog/negative -type f -name '*.py' | sort); do
    wrong=${f%.py}.expected-wrong-error
    rm -rf "$SCRATCH/backneg"
    if transpile_capturing "$SCRATCH/backneg" "$f" "$SCRATCH/backneg.stderr"; then
        open_items=$((open_items + 1))
    elif [ -f "$wrong" ] && diff -q "$wrong" "$SCRATCH/backneg.stderr" >/dev/null 2>&1; then
        # refused, and by exactly the message pinned as the wrong reason
        open_items=$((open_items + 1))
    else
        sharpened=$((sharpened + 1))
        printf '  NOW REFUSED  %s  -> promote it to tests/negative\n' "$f"
        problems=$((problems + 1))
    fi
done
printf '  %d not refused for their own reason yet, %d ready to promote\n' "$open_items" "$sharpened"

printf '\ntests/negative\n'
rejected=0
accepted=0
for f in $(find tests/negative "${linux_only[@]}" -type f -name '*.py' -print | sort); do
    if transpile "$SCRATCH/neg" "$f"; then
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
