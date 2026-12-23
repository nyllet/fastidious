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

/**
 * What an f-string's format spec asks for.
 *
 * python's spec and c++'s were drawn from the same grammar and agree on
 * `[[fill]align][sign][#][0][width][.precision][type]` - but not on what each part
 * may be asked of. The spec reaches std::format as a literal it checks while
 * compiling, so one c++ cannot read is an error in the generated project rather than
 * here, about a line the author never wrote.
 */
namespace format_spec {

   /**
    * @brief The widest width or precision both standard libraries' std::format accept.
    *
    * libstdc++ keeps them in sixteen bits. python takes far more, and pads to it.
    */
   inline constexpr unsigned long widest = 65535;

   /** @brief A spec taken apart, as both languages write it. */
   struct Parts {
      /** @brief Whether the whole spec was read. python's ',' grouping and '=' alignment are not. */
      bool understood {false};
      /** @brief The character padding is made of, empty where none was written. */
      std::string fill;
      /** @brief '<', '>' or '^', empty where none was written. */
      std::string align;
      /** @brief '+', '-' or a space, or '\0' for none. */
      char sign {'\0'};
      /** @brief Whether '#' asked for the alternate form. */
      bool alternateForm {false};
      /** @brief Whether a '0' stands in front of the width. */
      bool zeroFlag {false};
      /** @brief How wide to pad to, 0 for a spec that does not say, and past widest no further. */
      unsigned long width {0};
      /** @brief The digits after the '.', empty where none was written. */
      std::string precision;
      /** @brief The type letter, or '\0' for a spec that names none. */
      char letter {'\0'};
   };

   Parts partsOf(const std::string& spec);
   std::string asWrittenForAStr(const Parts& parts);
   std::string asWrittenForANumber(const Parts& parts);
   std::string asWrittenWithoutPadding(const Parts& parts);

}
