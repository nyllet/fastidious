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
#include <string_view>

/**
 * @brief Python's own exceptions that fastidious understands, as the standard library spells them.
 *
 * Each is one of <stdexcept>'s, chosen so that what c++ throws by itself lands where
 * python's would: at() throws std::out_of_range, which is python's IndexError, and the
 * runtime header's floor division throws std::domain_error, its ZeroDivisionError.
 * Exception itself is two things: what a class derives from to carry a message, which
 * std::runtime_error is, and what an 'except Exception' catches, which is anything a
 * program throws - std::exception.
 */
namespace python_exceptions {

   /** Whether this is one of python's exceptions that fastidious understands. */
   inline bool isUnderstood(std::string_view name) {
      return name == "Exception" || name == "ValueError" || name == "IndexError" || name == "ZeroDivisionError";
   }

   /** The class a raise of it, or a class derived from it, is in c++. */
   inline std::string thrownAs(std::string_view name) {
      if (name == "ValueError") {
         return "std::invalid_argument";
      }
      if (name == "IndexError") {
         return "std::out_of_range";
      }
      if (name == "ZeroDivisionError") {
         return "std::domain_error";
      }
      return "std::runtime_error";
   }

   /** The class a handler of it catches in c++. */
   inline std::string caughtAs(std::string_view name) {
      return name == "Exception" ? "std::exception" : thrownAs(name);
   }

   /** Whether 'ancestor' is a base of the python exception 'name', or the same one. */
   inline bool derivesFrom(std::string_view name, std::string_view ancestor) {
      return name == ancestor || (ancestor == "Exception" && isUnderstood(name));
   }

}
