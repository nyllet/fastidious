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

# Sourced by the scripts beside it, which build with as many jobs as there are cores.

# getconf spells it with a leading underscore on most systems and without one on
# OpenIndiana
cores() {
    getconf _NPROCESSORS_ONLN 2>/dev/null || getconf NPROCESSORS_ONLN 2>/dev/null || echo 1
}

# Whether the make program accepts -j in the form cmake hands it over, attached to the
# count. Sun's dmake, which is /usr/bin/make on OpenIndiana, does not; ninja reads no
# makefile, so it is not asked.
takes_jobs() { # $1 = make program
    case "${1##*/}" in
        ninja*) return 0 ;;
    esac
    local scratch answer
    scratch=$(mktemp -d) || return 1
    printf 'all:\n\t@true\n' > "$scratch/Makefile"
    (cd "$scratch" && "$1" -j1 > /dev/null 2>&1)
    answer=$?
    rm -rf "$scratch"
    return "$answer"
}

# cmake --build with that many jobs, where the make program can be asked for them
build_with_jobs() { # $1 = build directory, $2 = jobs, then anything for cmake --build
    local directory=$1 jobs=$2 program
    shift 2
    program=$(sed -n 's/^CMAKE_MAKE_PROGRAM:[A-Z]*=//p' "$directory/CMakeCache.txt" 2>/dev/null || true)
    if [ -n "$program" ] && ! takes_jobs "$program"; then
        cmake --build "$directory" "$@"
    else
        cmake --build "$directory" --parallel "$jobs" "$@"
    fi
}
