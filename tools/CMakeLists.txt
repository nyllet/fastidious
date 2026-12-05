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

# Development tools. Nothing here is part of what fastidious ships: the project
# builds fastidious, and these exist only to check it while it is being written.
# The parent decides whether to descend here at all - see BUILD_TOKENIZER.

# A standalone lexer dump. Its whole purpose is to print the token stream that
# src/fastidious.ll produces, so that tools/pre-commit.sh can diff it against
# CPython's own tokenizer via tools/tokenizer.py. It reuses the front end through
# fastidious_common rather than building any of it again.
add_executable(
    tokenizer
    tokenizer.cpp
)

target_link_libraries(tokenizer PRIVATE fastidious_common)

# Written beside fastidious rather than into build/tools/, which is where
# add_subdirectory would put it by default. tools/pre-commit.sh looks for
# "$BUILD_DIR/tokenizer", and so does anyone who has built this before.
set_target_properties(
    tokenizer
    PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)
