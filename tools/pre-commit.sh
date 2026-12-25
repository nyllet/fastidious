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

# Run from the top of the working tree, so this behaves the same however it is
# invoked - as .git/hooks/pre-commit, or by hand from a subdirectory. Outside a
# repository there is nothing to ask, so the current directory stands.
if repo_root=$(git rev-parse --show-toplevel 2>/dev/null); then
    cd "$repo_root"
fi
# shellcheck source=tools/jobs.sh
. tools/jobs.sh

# How many things to do at once, in the two steps here that can use more than one
# core - the build, and the clang-tidy sweeps at the end. Every core by default,
# which is what most machines want.
#
# A machine that cannot take that sets FASTIDIOUS_JOBS once, in a profile, rather
# than remembering a flag on every run - and '-j' beats both, for the run in hand.
JOBS=${FASTIDIOUS_JOBS:-$(cores)}

while [ "$#" -gt 0 ]; do
    case "$1" in
        -j)
            JOBS=${2-}
            shift
            if [ "$#" -gt 0 ]; then
                shift
            fi
            ;;
        -j*)
            JOBS=${1#-j}
            shift
            ;;
        *)
            printf 'usage: %s [-j <jobs>]   (or set FASTIDIOUS_JOBS)\n' "$0" >&2
            exit 1
            ;;
    esac
done

case "$JOBS" in
    '' | 0 | *[!0-9]*)
        printf "%s: the number of jobs to run at once has to be a whole number, and is '%s'\n" "$0" "$JOBS" >&2
        exit 1
        ;;
esac

# The build directory is found rather than assumed. Any directory holding a
# fastidious counts as one; the newest wins when there are several.
#
# Debug builds are preferred over any other kind, even a newer one: a Release build
# defines NDEBUG, which compiles out every assert() - and this suite leans on those
# firing. tools/pre-push.sh leaves a build_release behind, so without this rule a
# commit right after a push check would quietly test a binary with its assertions
# removed.
BUILD_DIR=""
BUILD_IS_DEBUG=0

if ! command -v clang-format &> /dev/null; then
    echo "Error: clang-format is not installed. Please install it and try again. On a debian based system it's as easy as just apt install clang-format" >&2
    exit 1
fi

# the headers too: every node class is declared in include/ and defined in src/, so
# formatting only one half would let the two drift apart.
#
# usr/include/fastidious is in the list because those headers are copied verbatim into
# every generated project - they are the one part of fastidious a user actually reads,
# so they should not be the one part that drifts out of house style.
#
# A clang-format that cannot read the config must not end the run: the rest of the
# suite is still worth having. clang-format names the key it stopped on itself.
SKIP_FORMATTING=()
if ! clang-format -i --style=file src/*.cpp src/ast/*.cpp include/*.hpp include/ast/*.hpp \
        usr/include/fastidious/*.hpp; then
    printf '\nclang-format could not read .clang-format, so the formatting is not checked\n' >&2
    printf 'by this run. A clang-format too old for the file is the usual cause; this is\n' >&2
    printf '    %s\n' "$(clang-format --version 2>&1)" >&2
    printf 'Carrying on without it.\n\n' >&2
    # fastidious formats each project it writes, so it has to be told as well
    SKIP_FORMATTING=(--skip-clang-format)
fi

# GNU stat and BSD stat spell this differently, and FreeBSD and macOS ship the BSD
# one. Asking GNU first and falling back covers both without probing for a uname.
# A GNU-only call would fail quietly here, because the caller guards it with
# '|| continue': every candidate would be skipped, no build would be chosen, and the
# preference for a Debug build would stop being applied at all
mtime_of() {
    stat -c %Y "$1" 2>/dev/null || stat -f %m "$1" 2>/dev/null
}

find_build_dir() {
    local best="" best_time=0 best_is_debug=0
    local binary dir stamp is_debug
    while IFS= read -r binary; do
        dir=$(dirname "$binary")
        stamp=$(mtime_of "$binary") || continue
        # an instrumented build is no use here: it is slower under valgrind, and
        # running the suite against it would overwrite the coverage data that
        # tools/coverage.sh just gathered
        if grep -qs '^ENABLE_COVERAGE:BOOL=ON$' "$dir/CMakeCache.txt"; then
            continue
        fi
        is_debug=0
        if grep -qs '^CMAKE_BUILD_TYPE:STRING=Debug$' "$dir/CMakeCache.txt"; then
            is_debug=1
        fi
        # a debug build beats a non-debug one outright; otherwise the newest wins
        if [ "$is_debug" -gt "$best_is_debug" ] ||
           { [ "$is_debug" -eq "$best_is_debug" ] && [ "$stamp" -gt "$best_time" ]; }; then
            best=$dir
            best_time=$stamp
            best_is_debug=$is_debug
        fi
    # '-type f' is load-bearing: usr/include/fastidious is a DIRECTORY of the same name
    # as the executable, so without it every search would answer the runtime headers.
    #'< <(...)' keeps the loop in this shell, unlike a pipe, so these stick
    done < <(find . -type f -name fastidious -perm -u+x 2>/dev/null)
    BUILD_DIR=$best
    BUILD_IS_DEBUG=$best_is_debug
}

find_build_dir

if [ -z "$BUILD_DIR" ]; then
    printf 'No fastidious found under %s, so configuring a debug build in build_debug\n' "$PWD"
    cmake -B build_debug -DCMAKE_BUILD_TYPE=Debug .
    BUILD_DIR=build_debug
    BUILD_IS_DEBUG=1
elif [ "$BUILD_IS_DEBUG" -eq 0 ]; then
    printf 'Warning: %s is not a Debug build, so assert() is compiled out of it.\n' "$BUILD_DIR" >&2
    printf '         Create a debug build to have those checked: cmake -B build_debug -DCMAKE_BUILD_TYPE=Debug .\n' >&2
fi
printf 'Using the build in %s\n' "$BUILD_DIR"

# Bring it up to date before testing anything with it. This is what makes the script
# trustworthy as a commit hook: a binary built before the changes being committed
# would let the whole suite pass without having looked at them. An incremental build
# costs nothing when there is nothing to do.
build_with_jobs "$BUILD_DIR" "$JOBS"

for artefact in fastidious tokenizer compile_commands.json; do
    if [ ! -e "$BUILD_DIR/$artefact" ]; then
        echo "Error: $BUILD_DIR/$artefact is missing, so that is not a complete build of fastidious" >&2
        exit 1
    fi
done

if ! command -v clang-tidy &> /dev/null; then
    echo "Error: clang-tidy is not installed. Please install it and try again. On a debian based system it's as easy as just apt install clang-tidy" >&2
    exit 1
fi

if ! command -v cppcheck &> /dev/null; then
    echo "Error: cppcheck is not installed. Please install it and try again. On a debian based system it's as easy as just apt install cppcheck" >&2
    exit 1
fi

if ! command -v mypy &> /dev/null; then
    echo "Error: mypy is not installed. Please install it and try again. On a debian based system it's as easy as just apt install mypy" >&2
    exit 1
fi

# Debian calls the command pyflakes3; pip and Homebrew install it as pyflakes. Like
# valgrind below, it is used when it is there and skipped when it is not, and it is
# the one linter here that can be: pylint reports the same unused import, undefined
# name and unused variable that pyflakes does, so a run without it still asks every
# question of every file - where refusing to start would leave a machine that cannot
# install it with no gate at all. An empty PYFLAKES is what the call sites test.
if command -v pyflakes3 &> /dev/null; then
    PYFLAKES=pyflakes3
elif command -v pyflakes &> /dev/null; then
    PYFLAKES=pyflakes
else
    PYFLAKES=
    echo "Warning: pyflakes is not installed, so the python files are checked by mypy and pylint alone. On a debian based system it's as easy as just apt install pyflakes3" >&2
fi

if ! command -v pylint &> /dev/null; then
    echo "Error: pylint is not installed. Please install it and try again. On a debian based system it's as easy as just apt install pylint" >&2
    exit 1
fi

# valgrind is used when it is there and skipped when it is not: it does not run on
# current macOS at all, and the rest of the suite is still worth having there. The
# transpiler runs under whatever this array holds, so an empty one runs it bare.
transpile_under=()
if command -v valgrind &> /dev/null; then
    transpile_under=(valgrind --exit-on-first-error=yes --error-exitcode=1)
else
    echo "Warning: valgrind is not installed, so fastidious will not be checked for memory errors. On a debian based system it's as easy as just apt install valgrind" >&2
fi

FASTIDIOUS=$BUILD_DIR/fastidious
# shellcheck source=tools/categories.sh
. tools/categories.sh
category_prune_missing_features "$BUILD_DIR"

# vulture reads the test programs for code nothing reaches - a function never called, a
# name never read. Only the three directories that must pass are given to it: a negative
# test is full of names nothing uses, on purpose, and a backlog entry is a program that
# does not work yet, so neither says anything by being dead.
#
# Used when it is there and skipped when it is not, like valgrind and mdl, and the file
# list is what gets passed so that the count printed is the set actually read.
if command -v vulture &> /dev/null; then
    mapfile -t vulture_files < <(find tests/deviations tests/extensions tests/regression "${category_prune[@]}" -type f -name '*.py' -print | sort)
    if [ "${#vulture_files[@]}" -eq 0 ]; then
        printf 'No test programs found to give vulture, which cannot be right\n' >&2
        exit 1
    fi
    if ! vulture "${vulture_files[@]}"; then
        echo "vulture found issues in the tests" >&2
        exit 1
    fi
    printf 'all %d test programs pass vulture\n\n' "${#vulture_files[@]}"
else
    echo "Warning: vulture is not installed, so the tests are not checked for code nothing reaches. On a debian based system it's as easy as just apt install vulture" >&2
fi

# Everything this run writes goes in a directory of its own, so two runs at once -
# from two working trees, say - cannot overwrite each other's output. The trap
# removes it however the script ends; the subshell the loop below runs in does not
# inherit the trap, so it cannot remove the directory out from under the rest.
SCRATCH=$(mktemp -d)
trap 'rm -rf "$SCRATCH"' EXIT

# A backlog entry that has started passing, or a backlog negative that has started
# being refused, is in the wrong category. Checked first, being minutes rather than the
# hour the loop below takes.
category_report_backlog
category_report_backlog_negative
if [ "$category_problems" -ne 0 ]; then
    printf '%d file(s) in tests/backlog are not in the category they claim to be in, listed above. bailing out\n' \
        "$category_problems" >&2
    exit 1
fi
printf '\n'


# Find all Python test files except those under tests/negative/ and tests/backlog/,
# sort them by file size (smallest first), and run mypy on each.
# tests/backlog holds programs that are meant to work but do not yet, so they would
# fail here by definition; whether one has started passing is checked above.
find tests \
    -path 'tests/negative' -prune -o \
    -path 'tests/backlog' -prune -o \
    "${category_prune[@]}" \
    -type f -name '*.py' \
    -print |
# the size is measured here rather than by find, which spells -printf only in its GNU
# build. wc pads its count on some platforms, which sort -n ignores and nothing reads
while IFS= read -r path; do printf '%s\t%s\n' "$(wc -c < "$path")" "$path"; done |
sort -n |
while IFS=$'\t' read -r _ file; do
    printf 'Checking %s\n' "$file"

    # tests/extensions holds constructs python cannot express, so the python linters
    # have nothing useful to say about them: mypy reports no-redef for an overload
    # and always will. Everything else below still runs. See its README.md.
    case "$file" in
    tests/extensions/*)
        printf 'skipping mypy%s and pylint for %s, see tests/extensions/README.md\n' "${PYFLAKES:+, $PYFLAKES,}" "$file"
        ;;
    *)
        if ! mypy --strict "$file"; then
            printf 'Regression failed mypy on %s\n' "$file" >&2
            exit 1
        fi

        if [ -n "$PYFLAKES" ] && ! "$PYFLAKES" "$file"; then
            printf 'Regression failed %s on %s\n' "$PYFLAKES" "$file" >&2
            exit 1
        fi

        if ! pylint --min-public-methods 0 --max-line-length 120 --max-locals 32 "$file"; then
            printf 'Regression failed pylint on %s\n' "$file" >&2
            exit 1
        fi
        ;;
    esac

    # tests/deviations holds programs whose token stream is meant to differ from
    # CPython's. They are transpiled, built and run like everything else, but
    # comparing their tokens against python would fail by design.
    case "$file" in
    tests/deviations/*)
        printf 'skipping the token stream comparison for %s, see its docstring\n' "$file"
        ;;
    *)
        if ! "$BUILD_DIR"/tokenizer "$file" > "$SCRATCH"/fastidious.tokens; then
            printf 'fastidious tokenizer failed on %s\n' "$file" >&2
            exit 1
        fi

        if ! python3 tools/tokenizer.py "$file" | awk '{ print $1 }' > "$SCRATCH"/python.tokens; then
            printf 'python tokenizer failed on %s\n' "$file" >&2
            exit 1
        fi

        if ! diff "$SCRATCH"/python.tokens "$SCRATCH"/fastidious.tokens; then
            printf 'the tokenizers differ for %s\n' "$file" >&2
            exit 1
        fi
        ;;
    esac

    # A test may exit non-zero on purpose - main_with_sys_exit.py exists to check
    # exactly that - so python's exit code is recorded and compared against the
    # generated program's further down, rather than being required to be zero.
    #
    # An extension has no python reference at all: running function_overloading.py
    # under python does not print something different, it raises TypeError, because
    # the second def shadowed the first. Its expected output is checked in instead,
    # and it is expected to exit 0.
    python_status=0
    case "$file" in
    tests/extensions/*)
        expected_output="${file%.py}.expected"
        if [ ! -f "$expected_output" ]; then
            printf '%s has no %s beside it, and an extension cannot be run under python to make one\n' \
                "$file" "$expected_output" >&2
            exit 1
        fi
        cp "$expected_output" "$SCRATCH"/python_output.log
        ;;
    *)
        python3 "$file" > "$SCRATCH"/python_output.log || python_status=$?
        ;;
    esac

    rm -rf "$SCRATCH"/out
    if ! "${transpile_under[@]}" "$BUILD_DIR"/fastidious "${SKIP_FORMATTING[@]}" \
            --output-dir "$SCRATCH"/out "$file"; then
        printf 'fastidious failed to transpile %s\n' "$file" >&2
        exit 1
    fi

    if ! mkdir "$SCRATCH"/out/build; then
        echo "failed to create build directory"
        exit 1
    fi

    if ! cd "$SCRATCH"/out/build; then
        echo "failed to change directory to build directory"
        exit 1
    fi

    if ! cmake -DCMAKE_EXPORT_COMPILE_COMMANDS=ON ..; then
        echo "failed to run cmake"
        exit 1
    fi

    if ! make; then
        echo "failed to run make"
        exit 1
    fi

    filename_with_suffix="${file##*/}"
    name_without_suffix="${filename_with_suffix%.*}"
    cppcheck_suppress=()
    if [ -f "$SCRATCH/out/build/$name_without_suffix" ]; then
        echo "File '$name_without_suffix' exists in $SCRATCH/out/build."
        cpp_status=0
        "$SCRATCH/out/build/$name_without_suffix" > "$SCRATCH"/out/cpp_output.log || cpp_status=$?
        if [ "$cpp_status" -ne "$python_status" ]; then
            printf 'the generated program exits %d where python exits %d for %s\n' "$cpp_status" "$python_status" "$file" >&2
            exit 1
        else
            if ! diff "$SCRATCH"/out/cpp_output.log "$SCRATCH"/python_output.log; then
                printf 'different output from fastidious compared to python for %s\n' "$file" >&2
                exit 1
            fi
        fi
    else
        echo "File '$name_without_suffix' does not exist in $SCRATCH/out/build. This is probably a library then"
        cppcheck_suppress=(--suppress=unusedFunction)
    fi

    # A coroutine takes its parameters by value, because a reference would dangle once
    # the call that made it has returned - which cppcheck does not know
    if grep -rqs 'co_yield' ../src; then
        cppcheck_suppress+=(--suppress=passedByValue)
    fi
    # NDEBUG takes an assert() away with whatever it calls, which python -O does too
    if grep -rqsE '(^|[^_])assert\(' ../src; then
        cppcheck_suppress+=(--suppress=assertWithSideEffect)
    fi

    if [ -d "../include" ]; then
        cppcheck_include=(-I ../include)
    else
        cppcheck_include=()
    fi

    # Two suppressions, both about what fastidious deliberately generates:
    #
    # unusedFunction - the runtime headers are a small shipped library, and a program
    # that uses only some of what they offer is normal. It still applies to the
    # generated sources themselves.
    #
    # throwInEntryPoint - anything reachable from main that can throw draws this, and
    # cppcheck follows calls, so one 'del d[key]' taints the whole program. Wrapping
    # every generated main in a try/catch silences it but reads badly for the hello
    # world that cannot throw at all; emitting the handler only where something can
    # throw is the real answer, and is in tests/backlog/README.md.
    # found rather than globbed: a class's methods are written to src/classes/, so
    # '../src/*.cpp' would quietly stop covering them the day a test declared a class
    mapfile -t generated_sources < <(find ../src -name '*.cpp' | sort)
    if [ ${#generated_sources[@]} -eq 0 ]; then
        printf 'no generated sources found for %s\n' "$file" >&2
        exit 1
    fi
    if ! cppcheck "${cppcheck_include[@]}" --error-exitcode=1 --enable=all --suppress=missingIncludeSystem --suppress=checkersReport --suppress=unmatchedSuppression --suppress='unusedFunction:*fastidious/*' --suppress=throwInEntryPoint "${cppcheck_suppress[@]}" --std=c++26 "${generated_sources[@]}"; then
        printf 'cppcheck found issues with the transpiled %s\n' "$file" >&2
        exit 1
    fi

    # A missing include compiles here, where libstdc++ supplies it transitively, and
    # fails under libc++ - so the generated project is where that costs a user a build
    # they cannot fix. fastidious's own sources are held to this below; nothing held
    # the code they write.
    #
    # Both halves are enforced: a header the generated source does not use is one a
    # reader has to account for, and nothing writes one that is not needed. The header
    # filter aims this at the generated sources - the runtime headers are copied in
    # verbatim and are version controlled, not generated.
    #
    # A copy of something only ever read is another thing checked here: a person
    # writing the c++ by hand would have bound a const reference instead. So is a
    # member a constructor assigns in its body, which a person would have initialised.
    #
    # The message says only what this script knows and clang-tidy cannot: which python
    # file the c++ was transpiled from. What was wrong with it is named by clang-tidy's
    # own output directly above, so naming a kind of problem here would be a second
    # place to keep in step with the checks - and was already wrong for anything but an
    # include.
    if ! clang-tidy -p . --quiet --header-filter='$^' \
            --checks='-*,misc-include-cleaner,performance-unnecessary-copy-initialization,cppcoreguidelines-prefer-member-initializer' \
            --warnings-as-errors='misc-include-cleaner,performance-unnecessary-copy-initialization,cppcoreguidelines-prefer-member-initializer' \
            "${generated_sources[@]}"; then
        printf 'clang-tidy rejected the c++ transpiled from %s\n' "$file" >&2
        exit 1
    fi

    cd -

    # A regression test asks whether the program behaves as python does, which cannot
    # see the SHAPE of the generated c++: a '# fastidious_type: unsigned long'
    # declaration and an 'int' one print the same text. A test about the shape may
    # therefore check in what fastidious wrote, as <name>.expected-cpp beside the .py,
    # and this diffs it. Optional, exactly like .expected-error - most tests have
    # nothing to say about the output beyond what it prints.
    #
    # The pin holds the UNFORMATTED output, so it does not depend on which
    # clang-format is installed; tools/generated_code.py explains why, and --regenerate
    # rewrites one. Read the diff it makes rather than regenerating out of habit: a pin
    # refreshed without being read has stopped testing anything.
    expected_cpp="${file%.py}.expected-cpp"
    if [ -f "$expected_cpp" ]; then
        if ! python3 tools/generated_code.py --fastidious "$BUILD_DIR/fastidious" "$file" \
            | diff - "$expected_cpp"; then
            printf 'fastidious generated something other than %s says for %s\n' "$expected_cpp" "$file" >&2
            exit 1
        fi
    fi

done

# The build and development scripts get the same linting the tests do. They are not
# transpiled, so they cannot go through the loop above - that one builds and runs
# every file it sees. Without a pass of their own nothing would check them at all,
# and a build script can drift a long way below 10.00 before anyone notices.
printf '\nChecking the build and development scripts\n'
script_count=0
while IFS= read -r script; do
    printf 'Checking %s\n' "$script"
    if ! mypy --strict "$script"; then
        printf 'Regression failed mypy on %s\n' "$script" >&2
        exit 1
    fi
    if [ -n "$PYFLAKES" ] && ! "$PYFLAKES" "$script"; then
        printf 'Regression failed %s on %s\n' "$PYFLAKES" "$script" >&2
        exit 1
    fi
    if ! pylint --min-public-methods 0 --max-line-length 120 --max-locals 32 "$script"; then
        printf 'Regression failed pylint on %s\n' "$script" >&2
        exit 1
    fi
    script_count=$((script_count + 1))
done < <(find cmake tools -type f -name '*.py' | sort)

if [ "$script_count" -eq 0 ]; then
    printf 'No python scripts found under cmake/ or tools/, which cannot be right\n' >&2
    exit 1
fi
printf 'all %d build and development scripts pass mypy%s and pylint\n\n' "$script_count" "${PYFLAKES:+, $PYFLAKES,}"

# The shell scripts get a pass of their own, as the python ones above do. `bash -n`
# parses without running, and it is the check that matters most here: this file is one
# of the four it reads, and a syntax error in a script that is already running is a
# gate that dies halfway rather than one that fails. All of them are named *.sh, which
# is what the search looks for.
#
# Beyond parsing, shellcheck reads for an unquoted expansion, a `$?` tested instead of
# the command that set it, a variable read but never used. It is optional in valgrind's
# shape, not being anything a c++ toolchain brings. Note a comment line may not START
# with its name: that spelling is how a shellcheck directive is written, and one it
# cannot parse is itself an error.
printf 'Checking the shell scripts\n'
mapfile -t shell_scripts < <(find . -path ./.git -prune -o -path './build*' -prune -o -name '*.sh' -print | sort)
if [ "${#shell_scripts[@]}" -eq 0 ]; then
    printf 'No shell scripts found under the working tree, which cannot be right\n' >&2
    exit 1
fi
for script in "${shell_scripts[@]}"; do
    if ! bash -n "$script"; then
        printf 'Regression failed bash -n on %s\n' "$script" >&2
        exit 1
    fi
done
if command -v shellcheck &> /dev/null; then
    if ! shellcheck "${shell_scripts[@]}"; then
        printf 'shellcheck reported problems in the shell scripts. bailing out\n' >&2
        exit 1
    fi
    printf 'all %d shell scripts pass bash -n and shellcheck\n\n' "${#shell_scripts[@]}"
else
    echo "Warning: shellcheck is not installed, so the shell scripts are parsed but not analysed. On a debian based system it's as easy as just apt install shellcheck" >&2
    printf 'all %d shell scripts pass bash -n\n\n' "${#shell_scripts[@]}"
fi

# Every markdown file in the project goes through mdl. Like valgrind and pyflakes above
# it is used when it is there and skipped when it is not: mdl is a ruby gem rather than
# anything a c++ toolchain brings, so a machine without it still runs the whole of the
# rest of this.
#
# The style it is held to is .mdl_style.rb, named by .mdlrc at the top of the tree, so
# running `mdl <file>` by hand from the repository root asks exactly what this asks -
# the two cannot answer differently. The build directories are pruned for the same
# reason .gitignore lists them: nothing generated is ours to lint.
if command -v mdl &> /dev/null; then
    mapfile -t markdown_files < <(find . -path ./.git -prune -o -path './build*' -prune -o -name '*.md' -print | sort)
    if [ "${#markdown_files[@]}" -eq 0 ]; then
        printf 'No markdown files found under the working tree, which cannot be right\n' >&2
        exit 1
    fi
    if ! mdl "${markdown_files[@]}"; then
        printf 'mdl reported problems in the markdown. bailing out\n' >&2
        exit 1
    fi
    printf 'all %d markdown files pass mdl\n\n' "${#markdown_files[@]}"
else
    echo "Warning: mdl is not installed, so the markdown is not checked. On a debian based system it's as easy as just apt install markdownlint" >&2
fi

# tests/negative holds inputs fastidious must refuse. The loop above prunes that
# directory, so this is the only thing that checks them: without it a rule could be
# dropped, or a diagnostic lost, without a single test noticing.
#
# Dying on a signal is not an acceptable way to refuse a file: the user gets a
# SIGABRT instead of an explanation. main() catches the std::logic_error that an
# unimplemented construct throws and reports it, so nothing should crash - and this
# fails if anything does, to keep it that way.
#
# A non-zero exit on its own says only that the file was refused, not that it was
# refused for the reason it was written to document - so a test may check in the
# diagnostic it expects, as <name>.expected-error beside the .py, and this compares
# fastidious's stderr against it. It is deliberately OPTIONAL: requiring one for all
# of them at once would be a large mechanical change, and a message that nothing
# asserts is still better covered here than not run at all. Prefer one for any test
# whose point is the wording.
#
# fastidious colours a diagnostic only when stderr is a terminal (see
# include/diagnostic_colour.hpp), so the file holds the plain text rather than escape
# sequences.
printf '\nChecking that fastidious rejects everything in tests/negative\n'
rm -rf "$SCRATCH"/negative
negative_checked=0
negative_verified=0
negative_crashed=0
while IFS= read -r file; do
    negative_status=0
    # run through a subshell whose stderr is dropped: bash announces a child killed
    # by a signal on its own stderr, and that noise would bury the real report
    bash -c '"$1" --output-dir "$2" "$3" >/dev/null 2>"$4"' _ \
        "$BUILD_DIR/fastidious" "$SCRATCH"/negative "$file" "$SCRATCH"/negative.stderr \
        2>/dev/null || negative_status=$?

    if [ "$negative_status" -eq 0 ]; then
        printf 'fastidious accepted %s, but everything in tests/negative must be rejected\n' "$file" >&2
        exit 1
    fi
    if [ "$negative_status" -ge 128 ]; then
        printf 'fastidious died on signal %d for %s instead of reporting an error\n' \
            "$((negative_status - 128))" "$file" >&2
        negative_crashed=$((negative_crashed + 1))
        exit 1
    fi

    expected_error="${file%.py}.expected-error"
    if [ -f "$expected_error" ]; then
        if ! diff -u "$expected_error" "$SCRATCH"/negative.stderr; then
            printf 'the diagnostic for %s is not what %s says it should be\n' "$file" "$expected_error" >&2
            exit 1
        fi
        negative_verified=$((negative_verified + 1))
    fi
    negative_checked=$((negative_checked + 1))
done < <(find tests/negative "${category_prune[@]}" -type f -name '*.py' -print | sort)

if [ "$negative_checked" -eq 0 ]; then
    printf 'No files found under tests/negative, which cannot be right\n' >&2
    exit 1
fi
printf 'all %d files in tests/negative were rejected, none of them by crashing' "$negative_checked"
printf ' (%d of them checked against the diagnostic they expect)\n\n' "$negative_verified"

# clang-tidy can only analyse a file the build knows how to compile. A source that
# is in no CMake target has no entry in compile_commands.json, and clang-tidy fails
# on it rather than skipping it, so the glob below is filtered through the database.
#
# That matters for an orphan: a source left behind by a refactor, in no target and
# referenced by nothing, will not compile once the declarations it names are gone.
# Filtering here keeps such a file from failing the run, and leaves the decision to
# delete it to a person.
sources_known_to_the_build() {
    local file
    for file in "$@"; do
        if grep -qF "\"$PWD/$file\"" "$BUILD_DIR/compile_commands.json"; then
            printf '%s\n' "$file"
        else
            printf 'skipping %s: no compile command for it, so it is in no CMake target\n' "$file" >&2
        fi
    done
}

mapfile -t tidy_sources < <(sources_known_to_the_build src/*.cpp src/ast/*.cpp)
if [ "${#tidy_sources[@]}" -eq 0 ]; then
    echo "Error: none of the sources are in $BUILD_DIR/compile_commands.json" >&2
    exit 1
fi

# --inline-suppr honours the 'cppcheck-suppress' comments in src/ast/. Each one sits
# above a constructor that initialises every member, and names the cppcheck bug it is
# working around - a file declaring two classes of the same name, which is this
# project's ir:: and python-facing pair. Without the flag the comments are ignored and
# the false positives come back.
#
# Two runs, because 'style' is held to a different standard either side of the line.
# fastidious's own sources carry none of it; the generated parser and lexer are full of
# it - 73 duplicateBreak and 16 cstyleCast at the last count - and that is bison's and
# flex's output to answer for, not ours. They are still checked for warnings and
# performance, where a finding would be a real defect rather than a matter of taste.
if ! cppcheck -I "$BUILD_DIR" -I include --error-exitcode=1 --enable=warning,performance,style \
        --inline-suppr --std=c++26 --suppress='*:*parser.patched.hpp' src/*.cpp src/ast/*.cpp; then
    echo "cppcheck reported errors in fastidious's own sources. bailing out" >&2
    exit 1
fi

if ! cppcheck -I "$BUILD_DIR" -I include --error-exitcode=1 --enable=warning,performance \
        --inline-suppr --std=c++26 --suppress='*:parser.patched.hpp' \
        "$BUILD_DIR"/parser.patched.cpp "$BUILD_DIR"/lexer.patched.cpp "$BUILD_DIR"/builtins.cpp; then
    echo "cppcheck reported errors in the generated parser, lexer or builtins. bailing out" >&2
    exit 1
fi


# clang-tidy has no -j. LLVM's run-clang-tidy wrapper has one and cannot be used
# here: it APPENDS its arguments to the command line compile_commands.json holds for
# a file, where the sweeps below REPLACE that command line with what follows '--'.
# So the files are split across processes instead, each given the same command it
# was given when they went one at a time.
#
# Each file's findings are written to a file of their own and read back in the order
# they were asked for. A worker answers several kilobytes for one source, which is
# past the size a single write lands whole, so letting the workers write to the log
# directly would interleave two findings into a line belonging to neither - and the
# log is the only thing a failing run leaves behind. --quiet is what keeps that log
# the length it was: the stats a single process wrote once are written per file here.
tidy_one_file() {
    local destination="$TIDY_OUTPUT_DIR/${1#/}"
    local status=0

    mkdir -p "$(dirname "$destination")"
    clang-tidy --quiet -p "$TIDY_BUILD_DIR" "$1" "$TIDY_ENFORCED" "$TIDY_CHECKS" \
        -- -x c++ --std=c++26 -I "$TIDY_BUILD_DIR" -I include > "$destination" 2>&1 || status=$?

    return "$status"
}
export -f tidy_one_file
export TIDY_BUILD_DIR="$BUILD_DIR"

tidy_every_file() {
    local status=0
    local file

    TIDY_OUTPUT_DIR=$(mktemp -d)
    export TIDY_OUTPUT_DIR

    printf '%s\0' "$@" |
        xargs -0 -P "$JOBS" -I TIDY_FILE bash -c 'tidy_one_file "$@"' tidy_one_file TIDY_FILE \
        || status=$?

    for file in "$@"; do
        if [ -f "$TIDY_OUTPUT_DIR/${file#/}" ]; then
            cat "$TIDY_OUTPUT_DIR/${file#/}" >&2
        fi
    done
    rm -rf "$TIDY_OUTPUT_DIR"

    return "$status"
}

# misc-include-cleaner, portability- and readability-function-cognitive-complexity are
# WHAT IS ENABLED IS WHAT IS ENFORCED, and the two lists are written to be read
# together. clang-tidy exits 0 on a warning, so a check that is enabled and not in
# --warnings-as-errors names a problem on every run and fails on none of them - which
# is how a finding accumulates unnoticed, and is what kept misc-include-cleaner quiet
# while it had hundreds of them to report. Turning the rest on without obeying it is
# the same mistake wearing a larger number.
#
# Growing this list is deliberate work, in the order that one was added: measure what
# a check says across the tree, answer or dismiss each finding, and only then enable
# and enforce it.
#
# The complexity check is the one about this code rather than about where it runs, and
# it earns its place from history: recognising which python construct a CallExpr is had
# reached 50 before the lowering pass was introduced to take it, and four functions had
# drifted over the threshold of 25 again by the time this was added. A tangled function
# here is not a matter of taste - it is where a rule gets written in the wrong pass, or
# a branch stops being reachable without anyone noticing.
#
# A missing include builds fine under libstdc++, which supplies it transitively, and
# fails under libc++ - the standard library on macOS and FreeBSD. portability- is
# clean, and a clean check is the one worth enforcing: what it catches is whatever
# arrives next.
#
# cppcoreguidelines-prefer-member-initializer is the one fastidious also asks of the
# constructors it writes, so its own are held to it too.
#
# portability-avoid-pragma-once is excluded because every header here uses
# '#pragma once', which is a decision rather than an oversight. Whether a header's
# diagnostics are reported at all is the clang-tidy default, and that default is not
# the same everywhere - so the family has to be asked for with this one named out, or
# the check passes on the machine it was written on and fails on somebody else's.
export TIDY_ENFORCED='--warnings-as-errors=misc-include-cleaner,portability-*,readability-function-cognitive-complexity,cppcoreguidelines-prefer-member-initializer'
export TIDY_CHECKS='--checks=-*,misc-include-cleaner,portability-*,-portability-avoid-pragma-once,readability-function-cognitive-complexity,cppcoreguidelines-prefer-member-initializer'
if ! tidy_every_file "${tidy_sources[@]}" "$BUILD_DIR"/builtins.cpp; then
    echo "clang-tidy reported errors. bailing out" >&2
    exit 1
fi

# The generated parser and lexer are swept once, and it is ENFORCED for the same
# reason misc-include-cleaner is above: clang-tidy exits 0 on a warning, so without
# --warnings-as-errors a run reports everything and fails nothing.
#
# The check set is deliberately narrow, this code being bison's and flex's rather
# than ours. clang-analyzer reasons about paths rather than style, so what it says is
# worth acting on - it is what asks whether the goto table can be indexed out of
# bounds. portability- earns its place because the project is built with libc++ on
# FreeBSD as well as libstdc++ on linux, and a check that is clean today is the one
# worth enforcing, since what it catches is whatever arrives next.
#
# Turning the rest of clang-tidy loose here answers in the hundreds, and every one is
# an opinion about a style neither bison nor flex is going to change. misc-include-
# cleaner is the same again: bison names a grammar's semantic types without including
# what declares them, reaching those headers through parser.patched.hpp instead.
#
# portability-avoid-pragma-once is excluded by name, as it is over this project's own
# sources: every header here opens with '#pragma once', which is a decision rather than
# an oversight, and the generated parser reaches most of them. Whether a header's
# diagnostics are reported at all is the clang-tidy default, and the default is not the
# same everywhere - so asking for the family without naming this one is a check that
# passes on the machine it was written on and fails on somebody else's.
export TIDY_ENFORCED='--warnings-as-errors=*'
export TIDY_CHECKS='--checks=-*,clang-analyzer-*,portability-*,-portability-avoid-pragma-once'
if ! tidy_every_file "$BUILD_DIR"/parser.patched.cpp "$BUILD_DIR"/lexer.patched.cpp; then
    echo "clang-tidy reported problems in the generated parser or lexer. bailing out" >&2
    exit 1
fi



printf 'All regression tests passed.\n'
