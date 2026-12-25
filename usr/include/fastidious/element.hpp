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
#include <concepts>
#include <cstddef>
#include <functional>
#include <iterator>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace fastidious {

   /** @brief Helpers that are not part of what generated code may call. */
   namespace detail {
      /** Where python's position i is, counting from the end when it is negative. */
      template <typename Container> auto elementAt(Container& container, std::ptrdiff_t index, const char* missing) {
         const std::ptrdiff_t wanted = index < 0 ? std::ssize(container) + index : index;
         if (wanted < 0 || wanted >= std::ssize(container)) {
            throw std::out_of_range(missing);
         }
         return std::ranges::next(container.begin(), wanted);
      }
   }

   /**
    * @brief The element python's `c[i]` names, counting from the end when i is negative.
    *
    * c++ has no idea of counting backwards, and `at()` converts a negative index to an
    * enormous unsigned one - so the index arrives signed, which is the whole reason this
    * exists. An index still out of range after counting back throws, as python raises for.
    */
   template <typename Container> decltype(auto) at(Container&& container, std::ptrdiff_t index) {
      const std::ptrdiff_t wanted = index < 0 ? std::ssize(container) + index : index;
      return container.at(static_cast<std::size_t>(wanted));
   }

   namespace detail {
      /**
       * Where python's `c[start:stop]` begins and ends. Each position counts from the end
       * when it is negative and is clamped to the ends, and an absent one is the end it
       * stands for, as python's None is. The end is never before the beginning.
       */
      inline std::pair<std::ptrdiff_t, std::ptrdiff_t> sliceBounds(std::ptrdiff_t size,
                                                                   std::optional<std::ptrdiff_t> start,
                                                                   std::optional<std::ptrdiff_t> stop) {
         const auto within
            = [size](std::ptrdiff_t at) { return std::clamp(at < 0 ? at + size : at, std::ptrdiff_t {0}, size); };
         const std::ptrdiff_t from = within(start.value_or(0));
         return {from, std::max(within(stop.value_or(size)), from)};
      }

      /**
       * The positions python's `c[start:stop:step]` names, in the order it names them.
       *
       * A negative step walks backwards, and there the ends an absent position stands for
       * swap: start is the last element and stop is one before the first. A step of zero
       * throws where python raises ValueError.
       */
      inline std::vector<std::ptrdiff_t> slicePositions(std::ptrdiff_t size, std::optional<std::ptrdiff_t> start,
                                                        std::optional<std::ptrdiff_t> stop, std::ptrdiff_t by) {
         if (by == 0) {
            throw std::invalid_argument("slice step cannot be zero");
         }
         std::vector<std::ptrdiff_t> positions;
         if (by > 0) {
            const auto [from, to] = sliceBounds(size, start, stop);
            for (std::ptrdiff_t at = from; at < to; at += by) {
               positions.push_back(at);
            }
            return positions;
         }
         //walking backwards, -1 is one before the first element rather than the last one
         const auto within
            = [size](std::ptrdiff_t at) { return std::clamp(at < 0 ? at + size : at, std::ptrdiff_t {-1}, size - 1); };
         const std::ptrdiff_t to = stop.has_value() ? within(*stop) : -1;
         for (std::ptrdiff_t at = within(start.value_or(size - 1)); at > to; at += by) {
            positions.push_back(at);
         }
         return positions;
      }

      /** A copy of some elements, as a std::string where they are chars, which is a str's slice. */
      template <typename Element, std::ranges::input_range Picked> auto collected(Picked&& picked) {
         if constexpr (std::same_as<Element, char>) {
            return std::ranges::to<std::string>(std::forward<Picked>(picked));
         } else {
            return std::ranges::to<std::vector<Element>>(std::forward<Picked>(picked));
         }
      }
   }

   /**
    * @brief python's `c[start:stop]`: a copy of the elements between two positions.
    *
    * Each position is clamped as python clamps it, where `drop()` and `take()` would be
    * undefined behaviour for a negative count. A slice of a str is a std::string,
    * whatever it was taken of.
    */
   template <std::ranges::random_access_range Container> auto slice(const Container& container,
                                                                    std::optional<std::ptrdiff_t> start,
                                                                    std::optional<std::ptrdiff_t> stop = std::nullopt) {
      const auto [from, to] = detail::sliceBounds(std::ssize(container), start, stop);
      return detail::collected<std::ranges::range_value_t<Container>>(container | std::views::drop(from)
                                                                      | std::views::take(to - from));
   }

   /** @brief python's `c[start:stop:step]`: every step-th element from start towards stop. */
   template <std::ranges::random_access_range Container>
   auto slice(const Container& container, std::optional<std::ptrdiff_t> start, std::optional<std::ptrdiff_t> stop,
              std::optional<std::ptrdiff_t> step) {
      const std::vector<std::ptrdiff_t> positions
         = detail::slicePositions(std::ssize(container), start, stop, step.value_or(1));
      return detail::collected<std::ranges::range_value_t<Container>>(
         positions | std::views::transform([&container](std::ptrdiff_t at) -> decltype(auto) {
         return std::ranges::begin(container)[at];
      }));
   }

   /** @brief python's `del c[start:stop:step]`: every step-th element from start towards stop taken out. */
   template <typename Container> void erase_slice(Container& container, std::optional<std::ptrdiff_t> start,
                                                  std::optional<std::ptrdiff_t> stop,
                                                  std::optional<std::ptrdiff_t> step) {
      const std::ptrdiff_t size = std::ssize(container);
      std::vector<bool> doomed(static_cast<std::size_t>(size));
      for (const std::ptrdiff_t at : detail::slicePositions(size, start, stop, step.value_or(1))) {
         doomed[static_cast<std::size_t>(at)] = true;
      }
      std::remove_cvref_t<Container> kept;
      for (std::size_t at = 0; at < doomed.size(); ++at) {
         if (!doomed[at]) {
            kept.push_back(std::move(container[at]));
         }
      }
      container = std::move(kept);
   }

   /**
    * @brief python's `del c[start:stop]`: the elements between two positions taken out.
    *
    * `erase()` moves the elements after them down by assigning, which an object of a
    * class that ends cannot be, so the list is built again around them instead.
    */
   template <typename Container> void erase_slice(Container& container, std::optional<std::ptrdiff_t> start,
                                                  std::optional<std::ptrdiff_t> stop = std::nullopt) {
      if constexpr (std::is_move_assignable_v<std::ranges::range_value_t<Container>>) {
         const auto [from, to] = detail::sliceBounds(std::ssize(container), start, stop);
         container.erase(std::ranges::next(container.begin(), from), std::ranges::next(container.begin(), to));
      } else {
         erase_slice(container, start, stop, 1);
      }
   }

   /**
    * @brief python's `c[start:stop] = values`: the elements between two positions
    * replaced by the values, however many there are of each.
    *
    * The values are copied first, as python copies them: they may be the container itself.
    */
   template <typename Container, std::ranges::input_range Values = std::remove_cvref_t<Container>>
   void assign_slice(Container& container, std::optional<std::ptrdiff_t> start, std::optional<std::ptrdiff_t> stop,
                     const Values& values) {
      const auto copied = std::ranges::to<std::remove_cvref_t<Container>>(values);
      const auto [from, to] = detail::sliceBounds(std::ssize(container), start, stop);
      const auto replaced
         = container.erase(std::ranges::next(container.begin(), from), std::ranges::next(container.begin(), to));
      container.insert(replaced, copied.begin(), copied.end());
   }

   /**
    * @brief python's `c[start:stop:step] = values`: every step-th element from start
    * towards stop given a value in turn.
    *
    * A step of one is the slice without one, as it is in python. Any other has to be
    * given exactly as many values as it names, and throws python's words where it is not.
    */
   template <typename Container, std::ranges::input_range Values = std::remove_cvref_t<Container>>
   void assign_slice(Container& container, std::optional<std::ptrdiff_t> start, std::optional<std::ptrdiff_t> stop,
                     std::optional<std::ptrdiff_t> step, const Values& values) {
      if (step.value_or(1) == 1) {
         assign_slice(container, start, stop, values);
         return;
      }
      const auto copied = std::ranges::to<std::remove_cvref_t<Container>>(values);
      const std::vector<std::ptrdiff_t> positions = detail::slicePositions(std::ssize(container), start, stop, *step);
      if (positions.size() != copied.size()) {
         throw std::invalid_argument("attempt to assign sequence of size " + std::to_string(copied.size())
                                     + " to extended slice of size " + std::to_string(positions.size()));
      }
      for (const auto& [at, value] : std::views::zip(positions, copied)) {
         container[static_cast<std::size_t>(at)] = value;
      }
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

   /**
    * @brief The element python's `c.pop(i)` takes from anywhere, handed back as it goes.
    *
    * The position counts from the end when it is negative, as `at()` above does, and one
    * that names no element throws where `erase()` would be undefined behaviour.
    */
   template <typename Container> auto pop(Container&& container, std::ptrdiff_t index) {
      using Element = typename std::remove_reference_t<Container>::value_type;

      const auto where
         = detail::elementAt(container, index, container.empty() ? "pop from empty list" : "pop index out of range");
      Element answer = std::move(*where);
      container.erase(where);
      return answer;
   }

   /**
    * @brief python's `del c[i]`: the element removed, from anywhere, counting from the end
    * when i is negative. It throws where python raises IndexError, in python's words.
    */
   template <typename Container> void erase_at(Container& container, std::ptrdiff_t index) {
      container.erase(detail::elementAt(container, index, "list assignment index out of range"));
   }

   namespace detail {
      /** @brief python's truth of one element: a container or a str when it is not empty. */
      template <typename Element> bool isTrue(const Element& element) {
         if constexpr (requires { element.empty(); }) {
            return !element.empty();
         } else {
            return static_cast<bool>(element);
         }
      }
   }

   /** @brief python's any(): whether one of the elements is true. */
   template <std::ranges::input_range Values> bool any(const Values& values) {
      return std::ranges::any_of(values, [](const auto& value) { return detail::isTrue(value); });
   }

   /** @brief python's all(): whether none of the elements is false, which an empty one is not. */
   template <std::ranges::input_range Values> bool all(const Values& values) {
      return std::ranges::all_of(values, [](const auto& value) { return detail::isTrue(value); });
   }

   /**
    * @brief python's `c.insert(i, value)`: the value put before position i, which counts
    * from the end when it is negative. A position past either end is clamped to it, as
    * python clamps it, where `insert()` would be undefined behaviour.
    */
   template <typename Container>
   void insert(Container& container, std::ptrdiff_t index, std::ranges::range_value_t<Container> value) {
      const std::ptrdiff_t size = std::ssize(container);
      const std::ptrdiff_t at = std::clamp(index < 0 ? index + size : index, std::ptrdiff_t {0}, size);
      container.insert(std::ranges::next(container.begin(), at), std::move(value));
   }

   /**
    * @brief python's `c.count(value)`. The value is taken as the element type, so that a
    * str literal compares with a std::string, which std::ranges::count will not do with
    * a char array.
    */
   template <typename Container>
   std::ptrdiff_t count(const Container& container, const std::ranges::range_value_t<Container>& value) {
      return std::ranges::count(container, value);
   }

   /** @brief python's `c.index(value)`: where the value first is, raising ValueError where python does. */
   template <typename Container>
   std::ptrdiff_t index(const Container& container, const std::ranges::range_value_t<Container>& value) {
      const auto found = std::ranges::find(container, value);
      if (found == container.end()) {
         throw std::invalid_argument("list.index(x): x not in list");
      }
      return std::ranges::distance(container.begin(), found);
   }

   /** @brief python's `c.remove(value)`: the first one taken out, raising ValueError where python does. */
   template <typename Container> void remove(Container& container, const std::ranges::range_value_t<Container>& value) {
      const auto found = std::ranges::find(container, value);
      if (found == container.end()) {
         throw std::invalid_argument("list.remove(x): x not in list");
      }
      container.erase(found);
   }

   namespace detail {
      /** The first element no later one is better than. */
      template <typename Values, typename Key, typename Better>
      std::ranges::range_value_t<Values> firstBest(Values& values, Key& key, Better better, const char* empty) {
         if constexpr (std::ranges::forward_range<Values>) {
            if (std::ranges::empty(values)) {
               throw std::invalid_argument(empty);
            }
            return *std::ranges::min_element(values, better, key);
         } else {
            //each element can be read only once, so the best is kept as a copy
            auto at = std::ranges::begin(values);
            const auto end = std::ranges::end(values);
            if (at == end) {
               throw std::invalid_argument(empty);
            }
            std::ranges::range_value_t<Values> best = *at;
            for (++at; at != end; ++at) {
               std::ranges::range_value_t<Values> value = *at;
               if (better(std::invoke(key, value), std::invoke(key, best))) {
                  best = std::move(value);
               }
            }
            return best;
         }
      }
   }

   /**
    * @brief python's min() of a container: its smallest element, the first of equals.
    *
    * std::ranges::min of an empty range is undefined behaviour where python raises
    * ValueError, so this throws what an `except ValueError` catches instead. A filter
    * view is walked only where it is not const, so the range is taken as it is given.
    */
   template <std::ranges::input_range Container, typename Key = std::identity>
      requires(!std::same_as<std::remove_cvref_t<Container>, std::string>)
   std::ranges::range_value_t<Container> min(Container&& values, Key key = {}) {
      return detail::firstBest(values, key, std::ranges::less {}, "min() iterable argument is empty");
   }

   /** The same of python's max(), which answers the first of equals as well. */
   template <std::ranges::input_range Container, typename Key = std::identity>
      requires(!std::same_as<std::remove_cvref_t<Container>, std::string>)
   std::ranges::range_value_t<Container> max(Container&& values, Key key = {}) {
      return detail::firstBest(values, key, std::ranges::greater {}, "max() iterable argument is empty");
   }

   /** min() of a str, whose elements python calls strings of one character. */
   template <typename Key = std::identity> std::string min(const std::string& value, Key key = {}) {
      std::vector<std::string> letters;
      std::ranges::transform(value, std::back_inserter(letters),
                             [](const char letter) { return std::string(1, letter); });
      return min(letters, key);
   }

   /** max() of a str, the same way. */
   template <typename Key = std::identity> std::string max(const std::string& value, Key key = {}) {
      std::vector<std::string> letters;
      std::ranges::transform(value, std::back_inserter(letters),
                             [](const char letter) { return std::string(1, letter); });
      return max(letters, key);
   }

}   // namespace fastidious
