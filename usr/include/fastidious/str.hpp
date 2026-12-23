/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 Martin Nylin
 *
 * This header is part of the fastidious runtime, and is licensed far more
 * permissively than the transpiler itself. fastidious is GPLv3; this file is MIT,
 * because it is copied into the c++ that fastidious writes for you, and that code is
 * yours. Nothing here places any obligation on it beyond keeping this notice.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#pragma once

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <cstdlib>
#include <iterator>
#include <limits>
#include <numeric>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

/**
 * @brief The str methods python has and c++ has no member for.
 * Anything c++ spells itself -
 * startswith is starts_with, and in is contains - is generated as that member instead
 * and never comes through here.
 *
 * A std::string holds bytes, so the questions about letters and digits are answered for
 * ASCII, and the case of a letter outside it is left alone where python would change
 * it. A position or a count is in bytes, as len() is.
 */
namespace fastidious {

   /** @brief Helpers that are not part of what generated code may call. */
   namespace detail {
      /**
       * @brief What python's str.strip() treats as whitespace.
       *
       * For ASCII that is what std::isspace answers yes to, and the four separators
       * 0x1C to 0x1F, which python counts as whitespace and std::isspace does not.
       * python also strips the unicode whitespace characters, which this does not - a
       * difference that only shows up in text fastidious cannot read into a std::string
       * as one character each anyway.
       */
      inline bool isSpace(char c) {
         return c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' || c == '\r'
             || (c >= '\x1c' && c <= '\x1f');
      }

      /** An ASCII capital letter. */
      inline bool isUpper(char c) {
         return c >= 'A' && c <= 'Z';
      }

      /** An ASCII small letter. */
      inline bool isLower(char c) {
         return c >= 'a' && c <= 'z';
      }

      /** An ASCII digit. */
      inline bool isDigit(char c) {
         return c >= '0' && c <= '9';
      }

      /** An ASCII letter of either case. */
      inline bool isAlpha(char c) {
         return isUpper(c) || isLower(c);
      }

      /** The text without the whitespace python's int() and float() read past. */
      inline std::string_view trimmed(std::string_view text) {
         while (!text.empty() && isSpace(text.front())) {
            text.remove_prefix(1);
         }
         while (!text.empty() && isSpace(text.back())) {
            text.remove_suffix(1);
         }
         return text;
      }

      /**
       * The number written out without the underscores python allows between two digits,
       * or nothing where one stands anywhere else.
       */
      inline std::optional<std::string> withoutUnderscores(std::string_view number) {
         std::string retval;
         for (std::size_t i = 0; i < number.size(); ++i) {
            if (number[i] != '_') {
               retval.push_back(number[i]);
            } else if (i == 0 || i + 1 == number.size() || !isDigit(number[i - 1]) || !isDigit(number[i + 1])) {
               return std::nullopt;
            }
         }
         return retval;
      }

      /** Whether the text spells the word, in either case, as python reads inf and nan. */
      inline bool spells(std::string_view text, std::string_view word) {
         return std::ranges::equal(text, word, [](char a, char b) { return (isUpper(a) ? a - 'A' + 'a' : a) == b; });
      }

      /** python's answer for every is*() method: something there, and all of it passing. */
      template <typename Test> bool isEveryCharacter(std::string_view text, Test test) {
         return !text.empty() && std::ranges::all_of(text, test);
      }
   }

   /** @brief python's str.upper(): a copy with every ASCII letter in upper case. */
   inline std::string upper(std::string_view text) {
      std::string retval(text);
      std::ranges::transform(retval, retval.begin(),
                             [](char c) { return detail::isLower(c) ? static_cast<char>(c - 'a' + 'A') : c; });
      return retval;
   }

   /** @brief python's str.lower(): a copy with every ASCII letter in lower case. */
   inline std::string lower(std::string_view text) {
      std::string retval(text);
      std::ranges::transform(retval, retval.begin(),
                             [](char c) { return detail::isUpper(c) ? static_cast<char>(c - 'A' + 'a') : c; });
      return retval;
   }

   /**
    * @brief python's int(text): the whole number written out, past any whitespace.
    *
    * std::stoi stops at the first character it cannot read, so it would take "4.5" for 4
    * where python raises ValueError.
    */
   inline int to_int(std::string_view text) {
      const std::string_view written = detail::trimmed(text);
      const bool plus = written.starts_with('+');
      const std::optional<std::string> digits = detail::withoutUnderscores(plus ? written.substr(1) : written);
      if (digits.has_value() && !(plus && digits->starts_with('-'))) {
         int retval = 0;
         const auto [end, error] = std::from_chars(digits->data(), digits->data() + digits->size(), retval);
         if (error == std::errc::result_out_of_range) {
            throw std::overflow_error("Python int too large to convert to C int");
         }
         if (error == std::errc {} && end == digits->data() + digits->size()) {
            return retval;
         }
      }
      throw std::invalid_argument("invalid literal for int() with base 10: '" + std::string(text) + "'");
   }

   /**
    * @brief python's float(text): the number written out, past any whitespace, inf and
    * nan included.
    *
    * std::strtod reads hexadecimal as well, which python refuses, so only the characters
    * of a decimal number are let through to it.
    */
   inline double to_float(std::string_view text) {
      const std::string_view written = detail::trimmed(text);
      const bool negative = written.starts_with('-');
      const std::string_view magnitude = negative || written.starts_with('+') ? written.substr(1) : written;
      if (detail::spells(magnitude, "inf") || detail::spells(magnitude, "infinity")) {
         return negative ? -std::numeric_limits<double>::infinity() : std::numeric_limits<double>::infinity();
      }
      if (detail::spells(magnitude, "nan")) {
         return std::numeric_limits<double>::quiet_NaN();
      }
      const std::optional<std::string> number = detail::withoutUnderscores(written);
      const bool decimal = number.has_value() && std::ranges::all_of(*number, [](char c) {
         return detail::isDigit(c) || c == '.' || c == 'e' || c == 'E' || c == '+' || c == '-';
      });
      char* end = nullptr;
      const double retval = decimal ? std::strtod(number->c_str(), &end) : 0.0;
      if (!decimal || number->empty() || end != number->c_str() + number->size()) {
         throw std::invalid_argument("could not convert string to float: '" + std::string(text) + "'");
      }
      return retval;
   }

   /**
    * @brief python's chr(): the character of that code point, written out as UTF-8 the way
    * python prints it. A code point unicode does not have raises ValueError.
    */
   inline std::string chr(int codePoint) {
      if (codePoint < 0 || codePoint > 0x10FFFF) {
         throw std::invalid_argument("chr() arg not in range(0x110000)");
      }
      const auto point = static_cast<unsigned>(codePoint);
      const auto byte = [](unsigned bits) { return static_cast<char>(bits); };
      if (point < 0x80) {
         return {byte(point)};
      }
      if (point < 0x800) {
         return {byte(0xC0 | (point >> 6)), byte(0x80 | (point & 0x3F))};
      }
      if (point < 0x10000) {
         return {byte(0xE0 | (point >> 12)), byte(0x80 | ((point >> 6) & 0x3F)), byte(0x80 | (point & 0x3F))};
      }
      return {byte(0xF0 | (point >> 18)), byte(0x80 | ((point >> 12) & 0x3F)), byte(0x80 | ((point >> 6) & 0x3F)),
              byte(0x80 | (point & 0x3F))};
   }

   /**
    * @brief python's ord() of one character of a str: a char in c++, which is a byte, as a
    * position in a str is.
    */
   inline int ord(char character) {
      return static_cast<unsigned char>(character);
   }

   /**
    * @brief python's ord() of a str: the code point of the one character it holds, read
    * back from UTF-8 as chr() writes it. A str of any other length raises where python
    * raises TypeError, which fastidious has no c++ class for.
    */
   inline int ord(std::string_view text) {
      const auto characters
         = std::ranges::count_if(text, [](char c) { return (static_cast<unsigned char>(c) & 0xC0) != 0x80; });
      const std::size_t width = text.empty()                                       ? 0
                              : (static_cast<unsigned char>(text.front()) < 0x80)  ? 1
                              : (static_cast<unsigned char>(text.front()) >= 0xF0) ? 4
                              : (static_cast<unsigned char>(text.front()) >= 0xE0) ? 3
                                                                                   : 2;
      if (characters != 1 || width != text.size()) {
         throw std::runtime_error("ord() expected a character, but string of length " + std::to_string(characters)
                                  + " found");
      }
      const unsigned lead = static_cast<unsigned char>(text.front()) & (width == 1 ? 0x7Fu : 0x3Fu >> (width - 1));
      const auto continued = [](unsigned point, char continuation) {
         return (point << 6) | (static_cast<unsigned char>(continuation) & 0x3Fu);
      };
      return static_cast<int>(std::accumulate(std::next(text.begin()), text.end(), lead, continued));
   }

   /** @brief python's str.isdigit(). */
   inline bool isdigit(std::string_view text) {
      return detail::isEveryCharacter(text, detail::isDigit);
   }

   /** @brief python's str.isalpha(). */
   inline bool isalpha(std::string_view text) {
      return detail::isEveryCharacter(text, detail::isAlpha);
   }

   /** @brief python's str.isalnum(). */
   inline bool isalnum(std::string_view text) {
      return detail::isEveryCharacter(text, [](char c) { return detail::isAlpha(c) || detail::isDigit(c); });
   }

   /** @brief python's str.isspace(). */
   inline bool isspace(std::string_view text) {
      return detail::isEveryCharacter(text, detail::isSpace);
   }

   /** @brief python's str.isupper(): a letter there, and none of them in lower case. */
   inline bool isupper(std::string_view text) {
      return std::ranges::any_of(text, detail::isUpper) && std::ranges::none_of(text, detail::isLower);
   }

   /** @brief python's str.islower(): a letter there, and none of them in upper case. */
   inline bool islower(std::string_view text) {
      return std::ranges::any_of(text, detail::isLower) && std::ranges::none_of(text, detail::isUpper);
   }

   /**
    * @brief python's str.find(): where the text first holds what is sought, or -1.
    *
    * c++'s find() answers npos for absent, which compares and prints as an enormous
    * number rather than as python's -1, so it is not handed on as it stands.
    */
   inline std::ptrdiff_t find(std::string_view text, std::string_view sought) {
      const std::size_t where = text.find(sought);
      return where == std::string_view::npos ? -1 : static_cast<std::ptrdiff_t>(where);
   }

   /** @brief python's str.index(): find(), raising ValueError where python does. */
   inline std::ptrdiff_t index(std::string_view text, std::string_view sought) {
      const std::size_t where = text.find(sought);
      if (where == std::string_view::npos) {
         throw std::invalid_argument("substring not found");
      }
      return static_cast<std::ptrdiff_t>(where);
   }

   /**
    * @brief python's str.count(): how many times the text holds what is sought, none of
    * them overlapping. An empty one is found between every two characters and at
    * either end, as python finds it.
    */
   inline std::ptrdiff_t count(std::string_view text, std::string_view sought) {
      if (sought.empty()) {
         return std::ssize(text) + 1;
      }
      std::ptrdiff_t found = 0;
      for (std::size_t at = text.find(sought); at != std::string_view::npos;
           at = text.find(sought, at + sought.size())) {
         ++found;
      }
      return found;
   }

   /**
    * @brief python's str.replace(): a copy with what was there written over, the first
    * `times` of them or, where it is negative, all of them. An empty one is found
    * before every character and after the last, as python finds it.
    */
   inline std::string replace(std::string_view text, std::string_view old, std::string_view replacement,
                              std::ptrdiff_t times = -1) {
      std::string retval;
      std::size_t from = 0;
      for (std::ptrdiff_t replaced = 0; times < 0 || replaced < times; ++replaced) {
         if (old.empty()) {
            retval.append(replacement);
            if (from == text.size()) {
               return retval;
            }
            retval.push_back(text[from++]);
            continue;
         }
         const std::size_t at = text.find(old, from);
         if (at == std::string_view::npos) {
            break;
         }
         retval.append(text.substr(from, at - from)).append(replacement);
         from = at + old.size();
      }
      return retval.append(text.substr(from));
   }

   /**
    * @brief python's str.split(separator): the pieces between each separator, the empty
    * ones included. An empty separator is python's ValueError.
    */
   inline std::vector<std::string> split(std::string_view text, std::string_view separator) {
      if (separator.empty()) {
         throw std::invalid_argument("empty separator");
      }
      std::vector<std::string> pieces;
      std::size_t from = 0;
      for (std::size_t at = text.find(separator); at != std::string_view::npos; at = text.find(separator, from)) {
         pieces.emplace_back(text.substr(from, at - from));
         from = at + separator.size();
      }
      pieces.emplace_back(text.substr(from));
      return pieces;
   }

   /**
    * @brief python's str.split() with nothing given: the words between runs of
    * whitespace, with none at either end and no empty ones.
    */
   inline std::vector<std::string> split(std::string_view text) {
      std::vector<std::string> words;
      for (std::size_t at = 0; at < text.size();) {
         if (detail::isSpace(text[at])) {
            ++at;
            continue;
         }
         const std::size_t start = at;
         while (at < text.size() && !detail::isSpace(text[at])) {
            ++at;
         }
         words.emplace_back(text.substr(start, at - start));
      }
      return words;
   }

   /** @brief python's separator.join(values): the values with the separator between each two. */
   template <std::ranges::input_range Values> std::string join(std::string_view separator, Values&& values) {
      std::string retval;
      for (bool first = true; const auto& value : values) {
         if (!first) {
            retval.append(separator);
         }
         retval.append(value);
         first = false;
      }
      return retval;
   }

   /** @brief python's str.lstrip(): a copy without the leading whitespace. */
   inline std::string lstrip(std::string_view text) {
      std::size_t first = 0;
      while (first < text.size() && detail::isSpace(text[first])) {
         ++first;
      }
      return std::string(text.substr(first));
   }

   /** @brief python's str.rstrip(): a copy without the trailing whitespace. */
   inline std::string rstrip(std::string_view text) {
      std::size_t last = text.size();
      while (last > 0 && detail::isSpace(text[last - 1])) {
         --last;
      }
      return std::string(text.substr(0, last));
   }

   /**
    * @brief python's str.strip(): a copy without the whitespace at either end.
    *
    * A copy is what python returns too - a str is immutable there, so this is the
    * faithful shape rather than a compromise.
    */
   inline std::string strip(std::string_view text) {
      std::size_t first = 0;
      while (first < text.size() && detail::isSpace(text[first])) {
         ++first;
      }
      std::size_t last = text.size();
      while (last > first && detail::isSpace(text[last - 1])) {
         --last;
      }
      return std::string(text.substr(first, last - first));
   }

   /**
    * @brief python's str.lstrip(characters): a copy without the leading run of any of
    * those characters. They are a set, not a prefix to remove as a unit.
    */
   inline std::string lstrip(std::string_view text, std::string_view characters) {
      const std::size_t first = text.find_first_not_of(characters);
      return first == std::string_view::npos ? std::string() : std::string(text.substr(first));
   }

   /** @brief python's str.rstrip(characters): the same at the end. */
   inline std::string rstrip(std::string_view text, std::string_view characters) {
      const std::size_t last = text.find_last_not_of(characters);
      return last == std::string_view::npos ? std::string() : std::string(text.substr(0, last + 1));
   }

   /** @brief python's str.strip(characters): the same at either end. */
   inline std::string strip(std::string_view text, std::string_view characters) {
      const std::size_t first = text.find_first_not_of(characters);
      if (first == std::string_view::npos) {
         return std::string();
      }
      const std::size_t last = text.find_last_not_of(characters);
      return std::string(text.substr(first, last - first + 1));
   }

   /**
    * @brief python's `text * n`: the text written out n times, in one new str.
    *
    * c++ has no `operator*` for a string at all, so this is the only spelling. The
    * count may be zero or negative, which python answers with an empty str rather
    * than by raising - so that is what this answers too.
    */
   inline std::string repeat(std::string_view text, long long times) {
      std::string retval;
      if (times <= 0) {
         return retval;
      }
      retval.reserve(text.size() * static_cast<std::size_t>(times));
      for (long long written = 0; written < times; ++written) {
         retval.append(text);
      }
      return retval;
   }

   /**
    * @brief python's `values * n`: the elements written out n times, in one new list.
    *
    * The same question of a container, and the same answer for a count that is not
    * positive.
    */
   template <typename T> std::vector<T> repeat(const std::vector<T>& values, long long times) {
      std::vector<T> retval;
      if (times <= 0) {
         return retval;
      }
      retval.reserve(values.size() * static_cast<std::size_t>(times));
      for (long long written = 0; written < times; ++written) {
         retval.insert(retval.end(), values.begin(), values.end());
      }
      return retval;
   }

   /**
    * @brief python's `left + right` of two lists: the elements of both, in one new list.
    *
    * A copy of the left with the right appended, so `values + values` reads what it
    * appends from a list it is not writing into.
    */
   template <typename T> std::vector<T> concat(const std::vector<T>& left, const std::vector<T>& right) {
      std::vector<T> retval;
      retval.reserve(left.size() + right.size());
      retval.insert(retval.end(), left.begin(), left.end());
      retval.insert(retval.end(), right.begin(), right.end());
      return retval;
   }

}
