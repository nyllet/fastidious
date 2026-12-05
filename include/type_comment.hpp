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

#include <string>
#include "builtin_types.hpp"

/**
 * Trailing comments that say something about a type.
 *
 * Python's own '# type: int' is the deprecated style and is rejected; an annotation
 * says the same thing. Where the exact c++ type cannot be worked out from the python
 * code, '# fastidious_type: unsigned long' supplies it.
 */
namespace type_comment {

   /** Whether this is one of python's deprecated '# type:' comments. */
   bool isDeprecated(const std::string& comment);

   /** The type a deprecated '# type:' comment names, for suggesting an annotation. */
   std::string deprecatedType(const std::string& comment);

   /** The text after '# fastidious_type:', empty when the comment is not one. */
   std::string hintOf(const std::string& comment);

   /** The type a hint names. An Unknown type means the hint names nothing we know. */
   Type typeForHint(const std::string& hint);

   /** Every hint that can be written, for telling the user what is on offer. */
   std::string supportedHints();

}
