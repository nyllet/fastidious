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

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

/**
 * @brief The str methods python has and c++ has no member for.
 * Anything c++ spells itself -
 * startswith is starts_with, and in is contains - is generated as that member instead
 * and never comes through here.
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

}
