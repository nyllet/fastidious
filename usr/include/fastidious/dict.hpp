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
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <ranges>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "fastidious/format.hpp"
#include <boost/multi_index_container.hpp>
#include <boost/multi_index/hashed_index.hpp>
#include <boost/multi_index/indexed_by.hpp>
#include <boost/multi_index/member.hpp>
#include <boost/multi_index/sequenced_index.hpp>

/**
 * @brief A dictionary with python's semantics.
 *
 * python guarantees that a dict is walked in **insertion order** (since 3.7) and that
 * a lookup is O(1). No standard c++ container offers both: std::map is sorted,
 * std::unordered_map and absl::flat_hash_map are unordered - the latter deliberately
 * so, and its own documentation warns against relying on the order at all.
 *
 * Boost.MultiIndex does offer both, by keeping two views of one set of entries: a
 * sequenced index in insertion order, and a hashed index on the key. It is header
 * only, so nothing has to be linked; it does cost about a second of compile time,
 * which is why this header is included only by files that actually use a dict.
 *
 * The boost spelling is kept in here rather than in the generated code, which says
 * fastidious::dict<K, V> and reads like c++ rather than like a template puzzle.
 */
namespace fastidious {

   /**
    * @brief python's dict: insertion ordered, with O(1) lookup by key.
    *
    * The member names are python's where python has one - at(), keys(), values(),
    * contains() - so that generated code reads as the python it came from, and the
    * Boost.MultiIndex container underneath never appears in it.
    *
    * @tparam K the key type, which is what the hashed index is built on
    * @tparam V the value type
    */
   template <typename K, typename V> class dict {
   public:
      /**
       * @brief One key and value, as stored.
       *
       * The value is `mutable` so that it can be changed through the const reference
       * Boost.MultiIndex hands out. That protection exists to stop an element being
       * edited behind an index's back, and it is the **key** that is indexed here -
       * so changing the value is safe, and this is the documented way to say so.
       */
      struct entry {
         K first {};         ///< the key, which the hashed index is built on
         mutable V second {};   ///< the value, mutable for the reason above
      };

      /** @brief An empty dict, which is what `{}` in python means with a dict annotation. */
      dict() = default;

      /**
       * @brief A dict from a literal, in the order written.
       *
       * Goes through operator[], so a key written twice keeps the **position** of its
       * first appearance and the value of its last - which is what python does with
       * `{'a': 1, 'a': 2}`.
       */
      dict(std::initializer_list<std::pair<K, V>> entries) {
         for (const auto& given : entries) {
            (*this)[given.first] = given.second;
         }
      }

      /**
       * @brief A dict of the pairs a range hands over, as c++23 builds a container from a range.
       *
       * The same way as from a literal, so that a key met twice by a dict comprehension
       * keeps its first position and its last value, as python's does.
       */
      template <std::ranges::input_range Entries> dict(std::from_range_t, Entries&& entries) {
         for (auto&& [key, value] : entries) {
            (*this)[key] = value;
         }
      }

      /** @brief Reads or creates, as c++ does. python raises KeyError instead; see at(). */
      V& operator[](const K& key) {
         const auto& byKey = myEntries.template get<1>();
         const auto found = byKey.find(key);
         if (found != byKey.end()) {
            return found->second;
         }
         return myEntries.push_back(entry {key, V {}}).first->second;
      }

      /** @brief Reads, raising if the key is absent - what python's d[key] does. */
      const V& at(const K& key) const {
         return valueAt(key);
      }

      /** @brief The value to write into, as in python's d[key][i] = x, raising if the key is absent. */
      V& at(const K& key) {
         return valueAt(key);
      }

      /**
       * @brief Removes an entry, raising when the key is absent - python's `del d[k]`.
       *
       * The sequenced index keeps the order of everything that remains, and erasing
       * through it is O(1), which is the clearest thing Boost.MultiIndex buys here.
       */
      void erase(const K& key) {
         auto& byKey = myEntries.template get<1>();
         const auto found = byKey.find(key);
         if (found == byKey.end()) {
            throw std::out_of_range("no such key in dict");
         }
         byKey.erase(found);
      }

      /** @brief Removes every entry - python's `d.clear()`. */
      void clear() noexcept {
         myEntries.clear();
      }

      /** @brief Whether the key is present - python's `k in d`, and O(1) here too. */
      bool contains(const K& key) const {
         const auto& byKey = myEntries.template get<1>();
         return byKey.find(key) != byKey.end();
      }

      /**
       * @brief Whether two dicts hold the same keys with equal values - python's ==.
       *
       * The order the entries were inserted in does not matter, as it does not in
       * python. The other dict may hold another type of value, an int where this one
       * holds a float, and the values compare as numbers.
       */
      template <typename K2, typename V2> bool operator==(const dict<K2, V2>& other) const {
         return size() == other.size() && std::ranges::all_of(entries(), [&other](const entry& given) {
            return other.contains(given.first) && other.at(given.first) == given.second;
         });
      }

      /** @brief Whether there are no entries. python spells it `not d`. */
      [[nodiscard]] bool empty() const {
         return myEntries.empty();
      }

      /** @brief How many entries there are - python's len(d). */
      [[nodiscard]] std::size_t size() const {
         return myEntries.size();
      }

      /**
       * @brief python's .keys(): every key, in insertion order.
       *
       *
       * A **copy**, where python 3 returns a lazy view. The contents and the order are
       * the same, which is what a program can observe; the difference is one pass over
       * the dict per call. A view would need its own type and iterator for very little,
       * and a vector composes with everything already here - sorted(), len(), in, and
       * a range-for all work on it with no further help.
       */
      std::vector<K> keys() const {
         std::vector<K> retval;
         retval.reserve(size());
         std::ranges::transform(entries(), std::back_inserter(retval), [](const entry& given) { return given.first; });
         return retval;
      }

      /** @brief python's .values(): every value, in insertion order. A copy, as keys() is. */
      std::vector<V> values() const {
         std::vector<V> retval;
         retval.reserve(size());
         std::ranges::transform(entries(), std::back_inserter(retval), [](const entry& given) { return given.second; });
         return retval;
      }

      /** @brief The entries in insertion order - what to_string and .items() walk. */
      const auto& entries() const {
         return myEntries.template get<0>();
      }

      /**
       * @brief Walks the keys, so that a range-for over a dict means what python means.
       *
       * `for (const auto& key : d)` reads the same as `for key in d`. Without this the
       * range-for would yield entries, and generated code would have to say `.first`
       * everywhere - python in c++ clothing rather than c++.
       */
      class key_iterator {
      public:
         /** @brief The sequenced index's own iterator, which this one wraps. */
         using Inner = typename boost::multi_index::multi_index_container<
            entry, boost::multi_index::indexed_by<
                      boost::multi_index::sequenced<>,
                      boost::multi_index::hashed_unique< boost::multi_index::member<entry, K, &entry::first>>>>::
            template nth_index<0>::type::const_iterator;
         //a walk over the keys is a walk like any other, so it says so: without these
         //the class is an iterator by shape and not by concept, and every standard
         //algorithm and deduction guide asks by concept
         /** @brief How far apart two positions are. */
         using difference_type = std::ptrdiff_t;
         /** @brief What the walk hands back, which is a key. */
         using value_type = K;
         /** @brief A pointer to a key, which is never written through. */
         using pointer = const K*;
         /** @brief A reference to a key, which is never written through. */
         using reference = const K&;
         /** @brief The walk goes forwards, and may be made more than once. */
         using iterator_category = std::forward_iterator_tag;

         /** @brief Stands nowhere, which a forward iterator has to be able to do. */
         key_iterator() = default;
         /** @brief Wraps a position in the sequenced index. */
         explicit key_iterator(Inner position) : myPosition(position) {
         }
         /** @brief The key at this position. */
         const K& operator*() const {
            return myPosition->first;
         }
         /** @brief Moves to the next entry in insertion order. */
         key_iterator& operator++() {
            ++myPosition;
            return *this;
         }
         /** @brief Moves on, answering where it stood. */
         key_iterator operator++(int) {
            key_iterator before = *this;
            ++myPosition;
            return before;
         }
         /** @brief Whether two iterators stand at the same entry. */
         bool operator==(const key_iterator& other) const {
            return myPosition == other.myPosition;
         }

      private:
         Inner myPosition;
      };

      /** @brief The first key in insertion order. */
      key_iterator begin() const {
         return key_iterator(entries().begin());
      }
      /** @brief One past the last key. */
      key_iterator end() const {
         return key_iterator(entries().end());
      }

   private:
      boost::multi_index::multi_index_container<
         entry, boost::multi_index::indexed_by<
                   boost::multi_index::sequenced<>,
                   boost::multi_index::hashed_unique< boost::multi_index::member<entry, K, &entry::first>>>>
         myEntries;

      /** @brief The value under a key, raising if there is none. The value is mutable, see entry. */
      V& valueAt(const K& key) const {
         const auto& byKey = myEntries.template get<1>();
         const auto found = byKey.find(key);
         if (found == byKey.end()) {
            throw std::out_of_range("no such key in dict");
         }
         return found->second;
      }
   };

   /**
    * @brief A dict as python writes it, `{'a': 1, 'b': 2}`.
    *
    * Both key and value go through repr, and an empty dict is `{}` - unlike an empty
    * set, which is `set()`.
    */
   template <typename K, typename V> std::string to_string(const dict<K, V>& values) {
      if (values.empty()) {
         return "{}";
      }
      std::string retval("{");
      bool isFirst = true;
      for (const auto& given : values.entries()) {
         if (!isFirst) {
            retval += ", ";
         }
         isFirst = false;
         retval += to_repr(given.first) + ": " + to_repr(given.second);
      }
      return retval + "}";
   }

}
