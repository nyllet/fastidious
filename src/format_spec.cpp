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

#include "format_spec.hpp"
#include <cctype>
#include <cstddef>
#include <string>

namespace format_spec {

   namespace {

      /** Whether this character is one of the three alignments both languages spell alike. */
      bool isAlignment(char candidate) {
         return candidate == '<' || candidate == '>' || candidate == '^';
      }

   }

   /**
    * @brief A spec taken apart, or one saying it was not understood.
    *
    * Not understood means c++ has no way to say it: python's ',' and '_' grouping, its
    * '=' alignment, its 'n' and its '%', and a '.' with no number after it. Those are
    * refused rather than written out for std::format to reject.
    */
   Parts partsOf(const std::string& spec) {
      Parts parts;
      std::size_t at = 0;
      if (spec.size() > 1 && isAlignment(spec[1])) {
         parts.fill = spec.substr(0, 1);
         parts.align = spec.substr(1, 1);
         at = 2;
      } else if (!spec.empty() && isAlignment(spec[0])) {
         parts.align = spec.substr(0, 1);
         at = 1;
      }
      if (at < spec.size() && (spec[at] == '+' || spec[at] == '-' || spec[at] == ' ')) {
         parts.sign = spec[at];
         ++at;
      }
      if (at < spec.size() && spec[at] == '#') {
         parts.alternateForm = true;
         ++at;
      }
      if (at < spec.size() && spec[at] == '0') {
         parts.zeroFlag = true;
         ++at;
      }
      while (at < spec.size() && std::isdigit(static_cast<unsigned char>(spec[at])) != 0) {
         //stopping once past what is accepted keeps a long run of digits from wrapping
         if (parts.width <= widest) {
            parts.width = parts.width * 10 + static_cast<unsigned long>(spec[at] - '0');
         }
         ++at;
      }
      if (at < spec.size() && spec[at] == '.') {
         ++at;
         const std::size_t firstDigit = at;
         while (at < spec.size() && std::isdigit(static_cast<unsigned char>(spec[at])) != 0) {
            ++at;
         }
         if (at == firstDigit) {
            return parts;   //'.' with no number after it, as in python's '.,f'
         }
         parts.precision = spec.substr(firstDigit, at - firstDigit);
      }
      if (at == spec.size()) {
         parts.understood = true;
         return parts;
      }
      //the type letters c++ has. python's 'n' is not among them, and neither is its '%'
      const std::string known = "aAbBcdeEfFgGosxX";
      if (at + 1 == spec.size() && known.find(spec[at]) != std::string::npos) {
         parts.letter = spec[at];
         parts.understood = true;
      }
      return parts;
   }

   /**
    * @brief The spec with the padding that cannot pad taken out.
    *
    * python reads a width of nought as no padding at all, and c++ cannot say it: the
    * width of a std::format spec is checked while compiling and may not be zero. With
    * nothing to pad to, a fill, an alignment and the '0' flag each mean nothing, so
    * what is left is what the spec really asked for.
    */
   std::string asWrittenWithoutPadding(const Parts& parts) {
      std::string retval;
      if (parts.sign != '\0') {
         retval += parts.sign;
      }
      if (parts.alternateForm) {
         retval += '#';
      }
      if (!parts.precision.empty()) {
         retval += "." + parts.precision;
      }
      if (parts.letter != '\0') {
         retval += parts.letter;
      }
      return retval;
   }

   /**
    * @brief The spec as c++ reads it for a number.
    *
    * python lets a width start with a zero after the '0' flag, as in '001'; c++ reads a
    * width as a number with no leading zero, so it is written out from its value.
    */
   std::string asWrittenForANumber(const Parts& parts) {
      std::string retval = parts.fill + parts.align;
      if (parts.sign != '\0') {
         retval += parts.sign;
      }
      if (parts.alternateForm) {
         retval += '#';
      }
      if (parts.zeroFlag) {
         retval += '0';
      }
      retval += std::to_string(parts.width);
      if (!parts.precision.empty()) {
         retval += "." + parts.precision;
      }
      if (parts.letter != '\0') {
         retval += parts.letter;
      }
      return retval;
   }

   /**
    * @brief The spec as c++ reads it for a str, where python's '0' stands differently.
    *
    * python pads a str with zeros for a '0' in front of the width, keeping whatever
    * alignment applies; c++ has that flag for numbers alone and refuses it here while
    * compiling. Written as the fill character it already means, the two print the same
    * text - and a flag with no width after it asks for no padding at all.
    */
   std::string asWrittenForAStr(const Parts& parts) {
      std::string retval;
      if (parts.width != 0) {
         //an explicit fill is the author's and stands; the flag only asks for one
         retval += parts.fill.empty() && parts.zeroFlag ? "0" : parts.fill;
         retval += parts.align.empty() && !retval.empty() ? "<" : parts.align;
         retval += std::to_string(parts.width);
      }
      if (!parts.precision.empty()) {
         retval += "." + parts.precision;
      }
      if (parts.letter != '\0') {
         retval += parts.letter;
      }
      return retval;
   }

}
