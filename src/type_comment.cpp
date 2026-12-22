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

#include <algorithm>
#include "builtin_types.hpp"
#include "type_comment.hpp"
#include <array>
#include <string>
#include <string_view>
#include <utility>

namespace {

   /**
    * The c++ arithmetic types a hint may ask for, and what kind each one is.
    *
    * **A hint is spelled exactly as c++ spells the type.** There is no translation
    * here: the whole point of the comment is to name the c++ type wanted, so asking
    * for it in any other words would be a second vocabulary to learn. 'unsigned int'
    * is a type and is accepted; 'unsigned integer' is not one and is not.
    *
    * python has one int and one float where c++ has all of these, and only the
    * author knows which one a value needs. The kind is what every other pass sees,
    * so a 'long double' is a Float throughout and only the declaration changes.
    */
   constexpr std::array<std::pair<std::string_view, BuiltinType>, 15> arithmeticTypes {{
      {"char", BuiltinType::Int},
      {"double", BuiltinType::Float},
      {"float", BuiltinType::Float},
      {"int", BuiltinType::Int},
      {"long", BuiltinType::Int},
      {"long double", BuiltinType::Float},
      {"long long", BuiltinType::Int},
      {"short", BuiltinType::Int},
      {"signed char", BuiltinType::Int},
      {"unsigned", BuiltinType::Int},
      {"unsigned char", BuiltinType::Int},
      {"unsigned int", BuiltinType::Int},
      {"unsigned long", BuiltinType::Int},
      {"unsigned long long", BuiltinType::Int},
      {"unsigned short", BuiltinType::Int},
   }};

   std::string trimmed(const std::string& text) {
      const auto first = text.find_first_not_of(" \t");
      if (first == std::string::npos) {
         return "";
      }
      return text.substr(first, text.find_last_not_of(" \t") - first + 1);
   }

}

namespace type_comment {

   bool isDeprecated(const std::string& comment) {
      return comment.starts_with("type:");
   }

   std::string deprecatedType(const std::string& comment) {
      constexpr std::string_view prefix("type:");
      if (!comment.starts_with(prefix)) {
         return "";
      }
      return trimmed(comment.substr(prefix.size()));
   }

   std::string hintOf(const std::string& comment) {
      constexpr std::string_view prefix("fastidious_type:");
      if (!comment.starts_with(prefix)) {
         return "";
      }
      return trimmed(comment.substr(prefix.size()));
   }

   Type typeForHint(const std::string& hint) {
      const auto* const found
         = std::ranges::find_if(arithmeticTypes, [&hint](const auto& i) { return i.first == hint; });
      if (found == arithmeticTypes.end()) {
         return {};
      }
      return Type::named(found->second, std::string(found->first));
   }

   std::string supportedHints() {
      std::string retval;
      for (const auto& i : arithmeticTypes) {
         if (!retval.empty()) {
            retval += ", ";
         }
         retval += i.first;
      }
      return retval;
   }

}
