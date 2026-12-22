/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 Martin Nylin
 *
 * This header is part of the fastidious runtime, and is licensed far more
 * permissively than the transpiler itself. fastidious is GPLv3; this file is
 * MIT, because it is copied into the c++ that fastidious writes for you, and
 * that code is yours. Nothing here places any obligation on it beyond keeping
 * this notice.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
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

#include <cstddef>   //for std::size_t
#include <functional>   //for std::hash
#include <tuple>
#include <type_traits>   //for std::conditional_t

namespace fastidious {

   /**
    * @brief A hash of a tuple from its elements, as python hashes one, and std::hash of anything else.
    *
    * The standard library has no std::hash for a std::tuple, and a program may not add
    * one, so a set of tuples is spelled with this hash instead.
    */
   struct hash {
      /** What std::hash makes of anything but a tuple. */
      template <typename Value> std::size_t operator()(const Value& value) const {
         return std::hash<Value> {}(value);
      }

      /** Each element's hash folded into the next, so that the order of the elements counts. */
      template <typename... Elements> std::size_t operator()(const std::tuple<Elements...>& values) const {
         std::size_t seed = 0;
         std::apply([&](const Elements&... element) {
            ((seed ^= (*this)(element) + 0x9e3779b9 + (seed << 6) + (seed >> 2)), ...);
         }, values);
         return seed;
      }
   };

   namespace detail {
      template <typename> struct isTuple : std::false_type {};
      template <typename... Elements> struct isTuple<std::tuple<Elements...>> : std::true_type {};
   }

   /** The hash a set of this element is spelled with: std::hash wherever the standard library has one. */
   template <typename Value> using hash_for = std::conditional_t<detail::isTuple<Value>::value, hash, std::hash<Value>>;

}
