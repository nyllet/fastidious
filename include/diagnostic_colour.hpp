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

#include <unistd.h>

namespace diagnostic {

   /**
    * @brief Whether a diagnostic should carry its colour escapes.
    *
    * Only when stderr is a terminal. Printing them unconditionally would put a
    * literal ^[[31m around every message in anything that redirects stderr - a CI log,
    * tools/pre-commit.sh, a tests/negative expected-error file - which is noise to a
    * reader and an obstacle to comparing a diagnostic against what it should say.
    *
    * Answered once. stderr does not become a terminal part way through a run.
    */
   inline bool isColoured() {
      static const bool retval = isatty(STDERR_FILENO) != 0;
      return retval;
   }

   /** @brief Starts a red diagnostic, or nothing when stderr is not a terminal. */
   inline const char* red() {
      return isColoured() ? "\033[31m" : "";
   }

   /** @brief Ends it, or nothing when stderr is not a terminal. */
   inline const char* plain() {
      return isColoured() ? "\033[0m" : "";
   }

}
