# shellcheck shell=bash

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

# Whether a test is in the category it claims to be in, sourced by tools/status.sh and
# tools/pre-commit.sh so that both mean the same thing by it. The caller sets
# FASTIDIOUS to the binary and SCRATCH to a directory of its own, and reads
# category_problems, which every report adds to.

category_problems=0

# A needs-<feature> directory holds tests of something fastidious accepts only where
# the standard library it was built with has __cpp_lib_<feature>, and refuses
# elsewhere. Sets category_prune to the find arguments that leave out each directory
# whose feature the compiler of the given build directory lacks.
category_prune_missing_features() { # $1 = the build directory fastidious is built in
    local cache=$1/CMakeCache.txt compiler flags feature
    compiler=$(sed -n 's/^CMAKE_CXX_COMPILER:[A-Z]*=//p' "$cache")
    flags=$(sed -n 's/^CMAKE_CXX_FLAGS:[A-Z]*=//p' "$cache")
    category_prune=()
    for feature in generator function_ref; do
        # shellcheck disable=SC2086 # the flags are as many words as the build has
        if ! printf '#include <version>\n#ifndef __cpp_lib_%s\n#error\n#endif\n' "$feature" |
            "$compiler" $flags -std=c++26 -fsyntax-only -x c++ - 2>/dev/null; then
            category_prune+=(-path "*/needs-${feature//_/-}" -prune -o)
            printf 'Leaving out tests/*/needs-%s: %s has no __cpp_lib_%s\n' \
                "${feature//_/-}" "$compiler" "$feature"
        fi
    done
}

# Run fastidious quietly. A file that makes it abort is a failure like any other,
# but bash announces a child killed by a signal on its own stderr, so the run goes
# through a subshell whose stderr is discarded to keep the report readable.
category_transpile() { # $1 = output dir, $2 = source file
    bash -c "timeout 120 '$FASTIDIOUS' --output-dir '$1' '$2' >/dev/null 2>&1" 2>/dev/null
}

# The same, with the diagnostic kept rather than thrown away. A file under
# tests/backlog/negative may pin the message it draws today, which is how one that is
# already refused - and for a reason that is not what it is about - says so.
category_transpile_capturing() { # $1 = output dir, $2 = source file, $3 = where stderr goes
    bash -c "timeout 120 '$FASTIDIOUS' --output-dir '$1' '$2' >/dev/null 2>'$3'" 2>/dev/null
}

# Transpile, build and diff one file against python3. Prints nothing; returns
# 0 when the whole chain works and the output matches.
category_check_positive() {
    local file=$1
    local name out
    name=$(basename "$file" .py)
    out=$SCRATCH/category/$name
    rm -rf "$out"
    mkdir -p "$SCRATCH/category"
    category_transpile "$out" "$file" || return 1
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

# The backlog is expected to fail. One that passes is good news, and wants moving.
# Its negative half is the other way round and is reported separately below, so it is
# pruned here: every file there is accepted today, which this loop would read as ready
# for promotion on every run.
category_report_backlog() {
    local promote=0 still=0 f
    printf '\ntests/backlog\n'
    for f in $(find tests/backlog -path tests/backlog/negative -prune -o -type f -name '*.py' -print | sort); do
        if category_check_positive "$f"; then
            promote=$((promote + 1))
            printf '  NOW PASSES  %s  -> promote it to tests/regression\n' "$f"
            category_problems=$((category_problems + 1))
        else
            still=$((still + 1))
        fi
    done
    printf '  %d still waiting, %d ready to promote\n' "$still" "$promote"
}

# tests/backlog/negative is the mirror of the directory above: a program fastidious
# accepts and should refuse. A refusal is the news - unless the file pins the message it
# draws today, which says it is refused already and not for its own reason, and then the
# news is that message changing. See its README.md.
category_report_backlog_negative() {
    local sharpened=0 open_items=0 f wrong
    printf '\ntests/backlog/negative\n'
    mkdir -p "$SCRATCH/category"
    for f in $(find tests/backlog/negative -type f -name '*.py' | sort); do
        wrong=${f%.py}.expected-wrong-error
        rm -rf "$SCRATCH/category/backneg"
        if category_transpile_capturing "$SCRATCH/category/backneg" "$f" "$SCRATCH/category/backneg.stderr"; then
            open_items=$((open_items + 1))
        elif [ -f "$wrong" ] && diff -q "$wrong" "$SCRATCH/category/backneg.stderr" >/dev/null 2>&1; then
            # refused, and by exactly the message pinned as the wrong reason
            open_items=$((open_items + 1))
        else
            sharpened=$((sharpened + 1))
            printf '  NOW REFUSED  %s  -> promote it to tests/negative\n' "$f"
            category_problems=$((category_problems + 1))
        fi
    done
    printf '  %d not refused for their own reason yet, %d ready to promote\n' "$open_items" "$sharpened"
}
