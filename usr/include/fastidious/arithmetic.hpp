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
#include <array>
#include <charconv>
#include <cmath>
#include <concepts>
#include <cstdlib>
#include <limits>
#include <numeric>
#include <ranges>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace fastidious {

   /**
    * @brief A whole number raised to a power that is not negative, as a whole number.
    *
    * c++ has std::pow for floats only. One multiplication per step, where squaring
    * would square the base once more than the answer needs and overflow on the way.
    * A bool is raised as the int python takes it for.
    */
   template <std::integral Base, std::integral Exponent> constexpr auto power(Base base, Exponent exponent) {
      std::conditional_t<std::same_as<Base, bool>, int, Base> answer = 1;
      for (Exponent step = 0; step < exponent; ++step) {
         answer *= base;
      }
      return answer;
   }

   /** @brief Helpers that are not part of what generated code may call. */
   namespace detail {
      /**
       * python's float divmod: the quotient floored and the remainder taking the sign of
       * the divisor, worked out from fmod as python does, since std::floor(a / b) rounds
       * the quotient before flooring it - 1 // 0.1 is 9.0, where that answers 10.
       */
      inline std::pair<double, double> floatDivmod(double dividend, double divisor) {
         if (divisor == 0.0) {
            throw std::domain_error("division by zero");
         }
         double remainder = std::fmod(dividend, divisor);
         double quotient = (dividend - remainder) / divisor;
         if (remainder != 0.0) {
            if ((divisor < 0.0) != (remainder < 0.0)) {
               remainder += divisor;
               quotient -= 1.0;
            }
         } else {
            remainder = std::copysign(0.0, divisor);
         }
         if (quotient == 0.0) {
            return {std::copysign(0.0, dividend / divisor), remainder};
         }
         double floored = std::floor(quotient);
         if (quotient - floored > 0.5) {
            floored += 1.0;
         }
         return {floored, remainder};
      }
   }

   /**
    * @brief python's `a // b` of two whole numbers: the quotient rounded down, where c++'s
    * `/` rounds toward zero. -7 // 2 is -4 to python and -3 to c++.
    *
    * A zero divisor throws where c++ has undefined behaviour and python raises
    * ZeroDivisionError.
    */
   template <std::integral Dividend, std::integral Divisor>
   constexpr auto floor_divide(Dividend dividend, Divisor divisor) {
      //a bool is divided as the int python takes it for
      using Answer = decltype(dividend / divisor);
      const Answer a = dividend;
      const Answer b = divisor;
      if (b == 0) {
         throw std::domain_error("division by zero");
      }
      Answer quotient = a / b;
      if (a % b != 0 && (a < 0) != (b < 0)) {
         --quotient;
      }
      return quotient;
   }

   /**
    * @brief python's `a % b` of two whole numbers, which takes the sign of the divisor where
    * c++'s takes the sign of the dividend. -7 % 3 is 2 to python and -1 to c++.
    */
   template <std::integral Dividend, std::integral Divisor> constexpr auto modulo(Dividend dividend, Divisor divisor) {
      using Answer = decltype(dividend % divisor);
      const Answer a = dividend;
      const Answer b = divisor;
      if (b == 0) {
         throw std::domain_error("division by zero");
      }
      //the smallest number % -1 is 0, but its quotient does not fit, which traps on x86
      if constexpr (std::is_signed_v<Answer>) {
         if (b == -1) {
            return Answer {0};
         }
      }
      Answer remainder = a % b;
      if (remainder != 0 && (remainder < 0) != (b < 0)) {
         remainder += b;
      }
      return remainder;
   }

   /**
    * @brief python's `a << n`, for a count only a run knows.
    *
    * A count as wide as the number or wider is undefined behaviour in c++. python keeps
    * every bit and c++ cannot, so what is answered is what fits - none of them, the
    * same wrapping c++20 gives a shift that loses its top bits. A negative count throws
    * what python raises, which is a ValueError.
    */
   template <std::integral Value, std::integral Count> constexpr auto shift_left(Value value, Count count) {
      using Answer = decltype(value << count);
      if (std::cmp_less(count, 0)) {
         throw std::invalid_argument("negative shift count");
      }
      if (std::cmp_greater_equal(count, std::numeric_limits<std::make_unsigned_t<Answer>>::digits)) {
         return Answer {0};
      }
      return static_cast<Answer>(static_cast<std::make_unsigned_t<Answer>>(value) << count);
   }

   /**
    * @brief python's `a >> n`, for a count only a run knows: every bit shifted out leaves
    * 0, or -1 for a negative number, as python answers.
    */
   template <std::integral Value, std::integral Count> constexpr auto shift_right(Value value, Count count) {
      using Answer = decltype(value >> count);
      if (std::cmp_less(count, 0)) {
         throw std::invalid_argument("negative shift count");
      }
      const Answer shifted = value;
      if (std::cmp_greater_equal(count, std::numeric_limits<Answer>::digits)) {
         if constexpr (std::is_signed_v<Answer>) {
            return shifted < 0 ? Answer {-1} : Answer {0};
         } else {
            return Answer {0};
         }
      }
      return static_cast<Answer>(shifted >> count);
   }

   /** @brief python's `a // b` where either is a float: a float, floored. */
   template <typename Dividend, typename Divisor>
      requires std::floating_point<Dividend> || std::floating_point<Divisor>
   double floor_divide(Dividend dividend, Divisor divisor) {
      return detail::floatDivmod(static_cast<double>(dividend), static_cast<double>(divisor)).first;
   }

   /** @brief python's `a % b` where either is a float, with the sign of the divisor. */
   template <typename Dividend, typename Divisor>
      requires std::floating_point<Dividend> || std::floating_point<Divisor>
   double modulo(Dividend dividend, Divisor divisor) {
      return detail::floatDivmod(static_cast<double>(dividend), static_cast<double>(divisor)).second;
   }

   /**
    * @brief python's sum(): the elements added to the start, a bool counting as the int
    * python takes it for.
    *
    * Floats are added with Neumaier's compensation, as python's sum() adds them, so that
    * the error of each addition is carried to the end rather than lost on the way.
    */
   template <std::ranges::input_range Values, typename Start = int> auto sum(Values&& values, Start start = 0) {
      using Answer = decltype(start + std::ranges::range_value_t<Values> {});
      Answer total = start;
      if constexpr (std::floating_point<Answer>) {
         Answer compensation = 0;
         for (const auto& value : values) {
            const auto added = static_cast<Answer>(value);
            const Answer next = total + added;
            compensation += std::abs(total) >= std::abs(added) ? (total - next) + added : (added - next) + total;
            total = next;
         }
         return compensation != 0 && std::isfinite(compensation) ? total + compensation : total;
      } else {
         return std::accumulate(std::ranges::begin(values), std::ranges::end(values), total);
      }
   }

   /**
    * @brief python's round(x, ndigits): x to that many decimal places, a tie going to the
    * even one.
    *
    * Multiplying by a power of ten and rounding would round the product's error with it,
    * so the decimal digits are written out, which c++ rounds correctly, and read back.
    * Rounding to the left of the point has no such spelling, and divides instead.
    */
   inline double round(double value, int ndigits) {
      constexpr int widest = std::numeric_limits<double>::max_exponent10 + std::numeric_limits<double>::max_digits10;
      if (!std::isfinite(value) || ndigits > widest) {
         return value;
      }
      if (ndigits < 0) {
         if (ndigits < -std::numeric_limits<double>::max_exponent10) {
            return std::copysign(0.0, value);
         }
         const double unit = std::pow(10.0, -ndigits);
         return std::nearbyint(value / unit) * unit;
      }
      //every digit to the left of the point, those asked for to the right, a sign, a point and an end
      std::array<char, 2 * widest + 4> written {};
      const auto end
         = std::to_chars(written.data(), written.data() + written.size() - 1, value, std::chars_format::fixed, ndigits)
              .ptr;
      *end = '\0';
      return std::strtod(written.data(), nullptr);
   }

   /**
    * @brief python's range(start, stop) as a view: the numbers from start up to stop.
    *
    * std::views::iota is undefined when its bound comes before its start, where python's
    * range is empty, so the bound is never let fall below the start.
    */
   template <std::integral Start, std::integral Stop> auto range(Start start, Stop stop) {
      using Counter = std::common_type_t<Start, Stop>;
      const auto first = static_cast<Counter>(start);
      return std::views::iota(first, std::max(first, static_cast<Counter>(stop)));
   }

   /** python's range(stop), which counts from 0. */
   template <std::integral Stop> auto range(Stop stop) {
      return range(Stop {0}, stop);
   }

}
