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

#include <iterator>   //for std::advance
#include <random>
#include <ranges>   //for std::ranges::range_value_t
#include <stdexcept>   //for std::out_of_range

/**
 * @brief python's random module, as much of it as fastidious generates.
 *
 * python seeds its random module once per process and hands every caller the same
 * generator. c++ has no such thing, so the generator lives here instead - one per
 * thread, seeded once - and `random.choice(...)` lowers to a call on it.
 */
namespace fastidious {

   /**
    * @brief The generator every fastidious::Random call draws from.
    *
    * One per thread, seeded once from std::random_device. Thread local rather than
    * global because std::mt19937 is not safe to share, and a generated program that
    * grows a second thread should not start producing undefined behaviour; one per
    * process would also mean two threads taking turns from a single sequence, which
    * is not what either language promises.
    */
   class RandomGenerator {
   public:
      /** @brief The calling thread's generator, created on first use. */
      static std::mt19937& getGenerator() {
         static thread_local std::mt19937 generator {std::random_device {}()};
         return generator;
      }
   };

   /** @brief python's random.choice(), the one function fastidious generates so far. */
   class Random {
   public:
      /**
       * @brief One element of a container, chosen uniformly - python's random.choice().
       *
       * Raises on an empty container, as python does: it answers IndexError there,
       * and an empty range has no element to return, so there is nothing sensible to
       * hand back. The return type follows the container's own, so choosing from a
       * list of str gives a str.
       *
       * Any container with begin(), end(), empty() and size() will do; the iterator is
       * walked with std::advance, so a set costs a pass where a vector does not.
       *
       * **The element comes back by value**, which is what python means - it hands back
       * the object, and for the immutable values fastidious has, a copy cannot be told
       * apart. Answering `decltype(*begin())` instead would hand back whatever the
       * container's iterator yields, and for a `std::vector<bool>` that is a proxy
       * holding a pointer into the container on libc++ - so `picked = random.choice(...)`
       * would read a dead temporary on FreeBSD and macOS while working on linux, where
       * the same type is a plain bool.
       */
      template <typename Container> static std::ranges::range_value_t<Container> choice(const Container& the_list) {
         if (the_list.empty()) {
            throw std::out_of_range("Cannot choose from an empty container.");
         }
         std::mt19937& generator = RandomGenerator::getGenerator();
         std::uniform_int_distribution<int> distribution(0, the_list.size() - 1);
         auto it = the_list.begin();
         std::advance(it, distribution(generator));
         return *it;
      }
   };

}  // namespace fastidious
