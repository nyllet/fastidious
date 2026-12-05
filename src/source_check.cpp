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

#include "source_check.hpp"
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <string_view>
#include "diagnostic_colour.hpp"

namespace {

   /**
    * @brief The longest line fastidious will read.
    *
    * Not a c++ limit: `.clang-format` carries its own ColumnLimit for the generated
    * code and for fastidious's own sources, and the two are deliberately separate so
    * that either may move without dragging the other. They happen to agree today.
    */
   constexpr std::size_t maximumLineLength = 120;

   /**
    * @brief Refuses any physical line longer than maximumLineLength.
    *
    * Done on the file's bytes rather than in the lexer, and **physical lines are the
    * point**: a docstring spanning five lines is five lines to pylint and one token to
    * flex, so a rule written in the lexer would measure something else.
    *
    * Every offending line is reported, not just the first - the parser stops at its
    * first syntax error, but there is no reason a length check should.
    */
   bool hasOverlongLines(std::string_view name, std::string_view source) {
      //A carriage return is refused by the lexer, which says so and names dos2unix.
      //This is NOT tolerating one: it is declining to answer a different question
      //first. The return counts towards the length, so a windows file whose longest
      //line is exactly the limit would otherwise be told it is one character over -
      //true of the bytes, and useless to whoever has to act on it.
      //
      //Tested for anywhere in the file rather than at the end of a line, because a
      //file with old mac endings has no newline at all: it is then one line, which
      //would fail the length check for the same wrong reason.
      if (source.find('\r') != std::string_view::npos) {
         return false;
      }
      bool retval = false;
      std::size_t number = 1;
      for (std::size_t start = 0; start < source.size(); ++number) {
         std::size_t end = source.find('\n', start);
         if (end == std::string_view::npos) {
            end = source.size();
         }
         const std::size_t length = end - start;
         if (length > maximumLineLength) {
            std::cerr << name << ':' << number << '.' << maximumLineLength + 1 << " [ERROR] " << diagnostic::red()
                      << "this line is " << length << " characters long, and fastidious reads at most "
                      << maximumLineLength << diagnostic::plain() << '\n';
            retval = true;
         }
         start = end + 1;
      }
      return retval;
   }

   /** How many bytes a utf-8 sequence led by this one has, or 0 when it leads none. */
   std::size_t utf8SequenceLength(unsigned char lead) {
      if (lead < 0x80) {
         return 1;
      }
      //0xC0 and 0xC1 could only ever spell an ASCII character the long way round, and
      //anything above 0xF4 is past the last code point there is
      if (lead >= 0xC2 && lead <= 0xDF) {
         return 2;
      }
      if (lead >= 0xE0 && lead <= 0xEF) {
         return 3;
      }
      if (lead >= 0xF0 && lead <= 0xF4) {
         return 4;
      }
      return 0;
   }

   /**
    * @brief Whether these bytes really are the sequence their lead byte promises.
    *
    * Every byte after the first has to be a continuation, and four lead bytes narrow
    * what the second one may be - which is what rules out spelling a character the long
    * way round, and the surrogate halves that are not characters at all.
    */
   bool isWellFormedUtf8(std::string_view bytes) {
      if (bytes.size() < 2) {
         return bytes.size() == 1;
      }
      const auto lead = static_cast<unsigned char>(bytes[0]);
      const auto second = static_cast<unsigned char>(bytes[1]);
      const unsigned char lowest = lead == 0xE0 ? 0xA0 : (lead == 0xF0 ? 0x90 : 0x80);
      const unsigned char highest = lead == 0xED ? 0x9F : (lead == 0xF4 ? 0x8F : 0xBF);
      if (second < lowest || second > highest) {
         return false;
      }
      return std::ranges::all_of(bytes.substr(2),
                                 [](char byte) { return (static_cast<unsigned char>(byte) & 0xC0) == 0x80; });
   }

   /**
    * @brief Whether the file holds a byte python itself would refuse to read.
    *
    * python 3 reads source as utf-8 and rejects both of these outright - 'source code
    * cannot contain null bytes', and 'Non-UTF-8 code ... but no encoding declared'. So
    * this is the floor rather than fastidious being strict.
    *
    * Neither byte survives the journey into c++ either, which is why it has to be said
    * here rather than left to happen: a NUL ends a 'const char[]' where python goes on
    * counting, so a string quietly becomes a shorter one, and a byte that is not utf-8
    * reaches the generated source as whatever it was and prints as nonsense. Both are
    * silent wrong answers, which are worse than a file that will not compile.
    */
   bool hasBytesPythonWouldRefuse(std::string_view name, std::string_view bytes) {
      std::size_t line = 1;
      std::size_t lineStart = 0;
      for (std::size_t at = 0; at < bytes.size();) {
         //counted in bytes, which is what every column in this project counts in - the
         //lexer advances its own by the length of the text it matched
         const std::size_t column = at - lineStart + 1;
         const auto lead = static_cast<unsigned char>(bytes[at]);
         if (lead == 0) {
            std::cerr << name << ':' << line << '.' << column << " [ERROR] " << diagnostic::red()
                      << "this file holds a null byte" << diagnostic::plain() << '\n';
            return true;
         }
         const std::size_t length = utf8SequenceLength(lead);
         if (length == 0 || at + length > bytes.size() || !isWellFormedUtf8(bytes.substr(at, length))) {
            std::cerr << name << ':' << line << '.' << column << " [ERROR] " << diagnostic::red()
                      << "this byte is not utf-8: fastidious reads source as utf-8, so save the file that way"
                      << diagnostic::plain() << '\n';
            return true;
         }
         if (lead == '\n') {
            ++line;
            lineStart = at + 1;
         }
         at += length;
      }
      return false;
   }

   /**
    * @brief Whether the module's first statement is written away from the left margin.
    *
    * A module is not inside anything, so nothing is indented relative to it - python
    * calls a module that opens that way an `unexpected indent` and reads no further.
    *
    * A blank line has no indentation to speak of and a comment's is ignored by python,
    * so both are stepped over to find the line that counts. Asked of the file's bytes
    * for the reason the length check is: a docstring is one token to flex and as many
    * physical lines as it is written across.
    */
   bool startsIndented(std::string_view name, std::string_view source) {
      std::size_t at = 0;
      for (std::size_t line = 1; at < source.size(); ++line) {
         const std::size_t end = std::min(source.find('\n', at), source.size());
         const std::string_view text = source.substr(at, end - at);
         const std::size_t content = text.find_first_not_of(" \t");
         const bool blank = content == std::string_view::npos;
         const bool comment = !blank && text[content] == '#';
         if (!blank && !comment) {
            if (content == 0) {
               return false;
            }
            std::cerr << name << ':' << line << '.' << content + 1 << " [ERROR] " << diagnostic::red()
                      << "unexpected indent: a module is not inside anything, so its first statement "
                         "begins at the left margin"
                      << diagnostic::plain() << '\n';
            return true;
         }
         at = end + 1;
      }
      return false;
   }

}  // namespace

bool isUnreadable(std::string_view name, std::string_view source) {
   return hasBytesPythonWouldRefuse(name, source) || hasOverlongLines(name, source) || startsIndented(name, source);
}
