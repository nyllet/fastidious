/*
 * fastidious - a transpiler from a subset of python to modern c++
 * Copyright (C) 2026 Martin Nylin
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#pragma once

#include <string_view>

/**
 * @brief Whether the source is one fastidious declines to read, reported when it is.
 *
 * It holds a byte python itself would refuse, or a line longer than fastidious reads.
 * Both questions are asked before anything is parsed, so neither answer depends on
 * whether the file also happens to hold a syntax error - and an overlong line is
 * worth naming even in a file that will not parse.
 *
 * @param name what the diagnostics call the file
 * @param source the whole file, as read in binary
 */
bool isUnreadable(std::string_view name, std::string_view source);
