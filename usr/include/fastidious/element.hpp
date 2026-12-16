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
#include <iterator>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace fastidious {

   /**
    * @brief The element python's `c[i]` names, counting from the end when i is negative.
    *
    * c++ has no idea of counting backwards, and `at()` converts a negative index to an
    * enormous unsigned one - so the index arrives signed, which is the whole reason this
    * exists. An index still out of range after counting back throws, as python raises for.
    */
   template <typename Container> decltype(auto) at(const Container& container, std::ptrdiff_t index) {
      const std::ptrdiff_t wanted = index < 0 ? std::ssize(container) + index : index;
      return container.at(static_cast<std::size_t>(wanted));
   }

   /**
    * @brief The first element python's `c.pop(0)` takes off the front, handed back as it goes.
    *
    * A vector has no `pop_front()` - taking from the front is linear, so the standard
    * library leaves the author to write it - and `erase()` answers the element after the
    * one it removed rather than the one removed. python answers the element and raises
    * IndexError on an empty list, so neither half of the c++ says the whole of it.
    *
    * The container is taken by forwarding reference for the reason `pop()` takes one: a
    * list written out on the spot lives to the end of the statement, and the element is
    * moved out of it before then.
    */
   template <typename Container> auto pop_front(Container&& container) {
      using Element = typename std::remove_reference_t<Container>::value_type;

      if (container.empty()) {
         throw std::out_of_range("pop from empty list");
      }
      Element answer = std::move(container.front());
      container.erase(container.begin());
      return answer;
   }

   /**
    * @brief The last element python's `c.pop()` takes off the end, handed back as it goes.
    *
    * c++ keeps the two halves apart - back() reads and pop_back() removes - so neither
    * alone is what the python means, and pop_back() on an empty container is undefined
    * behaviour where python raises IndexError. This throws instead of answering whatever
    * the memory happened to hold.
    *
    * The container is taken by forwarding reference so that a list written out on the spot
    * can be popped too: it lives to the end of the statement, and the element is moved out
    * of it before then, so what comes back owns itself.
    */
   template <typename Container> auto pop(Container&& container) {
      using Element = typename std::remove_reference_t<Container>::value_type;

      if (container.empty()) {
         throw std::out_of_range("pop from empty list");
      }
      Element answer = std::move(container.back());
      container.pop_back();
      return answer;
   }

}   // namespace fastidious
