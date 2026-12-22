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

#include "fastidious/hash.hpp"

#include <algorithm>
#include <concepts>
#include <format>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <ostream>
#include <ranges>
#include <sstream>
#include <string>
#include <tuple>
#include <type_traits>
#include <unordered_set>
#include <vector>

/**
 * @brief Formatting of the values where python and c++ disagree.
 * A number is written with std::format, which gives the shortest text that reads back
 * as the same value - the way python prints one - so what is genuinely left here is
 * the containers, which c++ will not stream at all.
 *
 * A bool is deliberately NOT printed python's way. Generated code is meant to read
 * as c++ rather than as translated python, and in c++ a bool prints as 1 or 0 - so
 * that is what it does here too, including inside a container. A scalar bool never
 * reaches this header at all: 'std::cout << flag' already does the right thing, so
 * code generation leaves it alone.
 */
namespace fastidious {

   //declared ahead of their definitions so that each may call the others: a vector
   //of vectors reaches to_string(vector) through detail::join, whichever order the
   //definitions happen to sit in below
   template <typename T>
      requires std::is_arithmetic_v<T> && (!std::is_floating_point_v<T>)
   std::string to_string(const T& value);
   template <typename T>
      requires std::is_floating_point_v<T>
   std::string to_string(const T& value);
   inline std::string to_string(bool value);
   inline std::string to_string(const std::string& value);
   template <typename T> std::string to_string(const std::vector<T>& values);
   template <typename T, typename Hash> std::string to_string(const std::unordered_set<T, Hash>& values);
   template <typename... Ts> std::string to_string(const std::tuple<Ts...>& values);

   /**
    * @brief Refuses `to_string({})`, which would otherwise compile and print the wrong
    * thing.
    *
    * An empty braced-init-list converts to `bool` as an identity conversion, so
    * `to_string({})` would quietly choose the overload below and answer "0". Generated code
    * reached it by writing an empty container as a bare `{}` - right in a declaration,
    * where the declared type supplies the element type, and wrong anywhere else. That
    * is refused in the transpiler now, and this makes a slip fail to compile rather
    * than print `0` where python prints `set()`.
    *
    * It has to be a plain overload rather than a template: `T` cannot be deduced from
    * `{}`, so `template <typename T> to_string(std::initializer_list<T>) = delete` is
    * never a candidate and changes nothing. Measured, both ways.
    */
   std::string to_string(std::initializer_list<int>) = delete;

   /**
    * @brief A bool inside a container, as c++ writes it: 1 or 0, not True/False.
    *
    * Deliberately not python's spelling - see the note on the namespace. A bool being
    * printed on its own never arrives here at all, code generation leaving
    * `std::cout << flag` alone.
    */
   inline std::string to_string(bool value) {
      return value ? "1" : "0";
   }

   /** @brief A str prints as itself. to_repr() is what quotes it inside a container. */
   inline std::string to_string(const std::string& value) {
      return value;
   }

   /**
    * @brief A number, through std::format.
    *
    * '{}' gives the shortest text that reads back as the same value, which is what
    * python prints, so nothing here has to spell out a precision.
    *
    * NOT std::to_string: c++ specifies that it answers the same way, but libc++ has
    * not implemented that yet and still formats a floating point value as sprintf's
    * "%f" would, which would print 7.5 inside a container as 7.500000. std::format
    * has behaved the same way in both standard libraries.
    *
    * The constraint is what keeps a bool out of here. A vector of bool packs its
    * elements, so walking one hands back a proxy object rather than a bool, and a
    * standard library may use that proxy as the element type of a const vector too.
    * An unconstrained template is an exact match for such a proxy, where the bool
    * overload above needs a conversion - so the proxy would reach std::format, which
    * writes a bool as 'true' and would make the same program print 'true' inside a
    * container and '1' outside one, 'std::cout << flag' having no other spelling.
    * Naming what this overload is for is what sends everything else to the overload
    * written for it.
    */
   template <typename T>
      requires std::is_arithmetic_v<T> && (!std::is_floating_point_v<T>)
   std::string to_string(const T& value) {
      return std::format("{}", value);
   }

   /**
    * @brief A floating point number, written the way python writes one.
    *
    * Everything the overload above says applies here too, and python asks for one
    * thing more: a value that happens to be whole still has to look like a float.
    * 2.0 is "2" to std::format and "2.0" to python, and a program printing "2" would
    * be saying it held an int.
    *
    * So the point is put back wherever the shortest text came out reading as a whole
    * number. Text holding a point already, an exponent, "inf" or "nan" is left
    * exactly as it is - python writes those the same way.
    */
   template <typename T>
      requires std::is_floating_point_v<T>
   std::string to_string(const T& value) {
      std::string text = std::format("{}", value);
      if (text.find_first_not_of("+-0123456789") == std::string::npos) {
         text += ".0";
      }
      return text;
   }

   /**
    * @brief A floating point number to so many significant digits, the way python's
    * format() writes one given a precision and no type.
    */
   template <typename T>
      requires std::is_floating_point_v<T>
   std::string to_string(const T& value, int precision) {
      std::string text = std::format("{:.{}}", value, precision);
      if (text.find_first_not_of("+-0123456789") == std::string::npos) {
         text += ".0";
      }
      return text;
   }

   /**
    * @brief How an element is written when it is inside a container.
    *
    * python writes the elements of a container with repr(), so a string inside a
    * list is quoted even though the same string prints bare on its own.
    */
   template <typename T> std::string to_repr(const T& value) {
      return to_string(value);
   }

   /** @brief An object as text, written by its class's operator<<, which is its __str__. */
   template <typename T>
      requires std::is_class_v<T> && requires(std::ostream& out, const T& value) { out << value; }
   std::string to_string(const T& value) {
      std::ostringstream text;
      text << value;
      return text.str();
   }

   /** @brief A class whose __repr__ is a method of its own, its operator<< being its __str__. */
   template <typename T>
   concept HasRepr = requires(const T& value) {
      { value.repr() } -> std::convertible_to<std::string>;
   };

   /** @brief An object inside a container, written by its __repr__. */
   template <HasRepr T> std::string to_repr(const T& value) {
      return value.repr();
   }

   /** @brief An object inside a container, written by its class's operator<<, which is its __repr__. */
   template <typename T>
      requires std::is_class_v<T> && (!HasRepr<T>) && requires(std::ostream& out, const T& value) { out << value; }
   std::string to_repr(const T& value) {
      std::ostringstream text;
      text << value;
      return text.str();
   }

   /**
    * @brief A floating point element of a container, which keeps c++'s spelling.
    *
    * Deliberately NOT the overload that puts the point back. python's list holds
    * whichever of int and float was written for each element and prints each one as
    * what it is; a container here holds one type for all of them, so by the time an
    * element is written there is nothing left saying which of the two it was. Putting
    * a point on every element would make a list written as 3, 1, 0.2 print as
    * 3.0, 1.0, 0.2 where python still has the integers it was given.
    */
   template <typename T>
      requires std::is_floating_point_v<T>
   std::string to_repr(const T& value) {
      return std::format("{}", value);
   }

   /**
    * @brief A str inside a container, quoted and escaped the way python shows one.
    *
    * python writes out the characters a reader could not otherwise see. A backslash
    * doubles; tab, newline and carriage return take their short forms; the rest of
    * the control range becomes a hex escape. Without this a string holding a bell
    * prints as a bell - the terminal beeps and the text looks unchanged, which is a
    * difference nobody can see in the output they are comparing.
    *
    * **Only ASCII is decided here.** python asks whether a character is printable,
    * and above 0x7f that is a question about unicode tables; this holds bytes rather
    * than characters, the same gap len() already has, so a byte that is not ASCII is
    * passed through as it stands. A printable one is what python would have written
    * anyway, and a non-printable one is written as itself rather than as an escape.
    *
    * **The quote is chosen the way python chooses it.** A single one normally; a
    * double one where the text holds a single quote and no double, so that nothing
    * has to be escaped; and where it holds both, a single one with the singles
    * escaped. Writing one kind always would put an unescaped quote inside its own
    * quotes, which is neither what python shows nor anything a reader can parse.
    */
   inline std::string to_repr(const std::string& value) {
      const bool holdsASingle = value.find('\'') != std::string::npos;
      const bool holdsADouble = value.find('"') != std::string::npos;
      const char quote = holdsASingle && !holdsADouble ? '"' : '\'';
      std::string text(1, quote);
      for (const unsigned char each : value) {
         if (each == static_cast<unsigned char>(quote)) {
            text += '\\';
            text += quote;
            continue;
         }
         switch (each) {
            case '\\':
               text += "\\\\";
               break;
            case '\t':
               text += "\\t";
               break;
            case '\n':
               text += "\\n";
               break;
            case '\r':
               text += "\\r";
               break;
            default:
               if (each < 0x20 || each == 0x7f) {
                  text += std::format("\\x{:02x}", each);
               } else {
                  text += static_cast<char>(each);
               }
         }
      }
      return text + quote;
   }

   /** @brief Helpers that are not part of what generated code may call. */
   namespace detail {
      /**
       * @brief The elements between the given brackets, comma separated, each through
       * to_repr().
       *
       * Shared by the vector and set formatters, which differ only in their brackets
       * and in what they do when empty.
       */
      template <typename Container> std::string join(const Container& values, const char* open, const char* close) {
         std::string retval(open);
         bool isFirst = true;
         for (const auto& value : values) {
            if (!isFirst) {
               retval += ", ";
            }
            isFirst = false;
            retval += to_repr(value);
         }
         return retval + close;
      }
   }

   /** @brief python writes a list in square brackets, its elements through repr(). */
   template <typename T> std::string to_string(const std::vector<T>& values) {
      return detail::join(values, "[", "]");
   }

   /**
    * @brief A set in braces, and an empty one as set() - because {} is a dict.
    *
    * The elements come out in whatever order the hash table holds them, which is
    * **not** specified - exactly as in python, where the order is its own hash order
    * and is randomised per process for strings. Printing a set is therefore not
    * reproducible in either language; `sorted()` is how a program asks for an order
    * it can rely on, in python and here alike.
    */
   template <typename T, typename Hash> std::string to_string(const std::unordered_set<T, Hash>& values) {
      return values.empty() ? "set()" : detail::join(values, "{", "}");
   }

   /**
    * @brief A tuple in parentheses, with the trailing comma python gives a single one.
    *
    * `(42,)` rather than `(42)`, which would read as a number in brackets. The empty
    * one is `()`.
    *
    * A tuple is heterogeneous, so unlike a vector or a set it cannot be walked with a
    * range-for; std::apply unpacks it into a parameter pack instead, and the fold
    * expression visits each element once, in order.
    */
   template <typename... Ts> std::string to_string(const std::tuple<Ts...>& values) {
      if constexpr (sizeof...(Ts) == 0) {
         return "()";
      } else {
         std::string retval("(");
         bool isFirst = true;
         std::apply([&retval, &isFirst](const Ts&... elements) {
            ((retval += (isFirst ? "" : ", ") + to_repr(elements), isFirst = false), ...);
         }, values);
         if constexpr (sizeof...(Ts) == 1) {
            retval += ",";   //(42,) - without it python would read (42) as a number
         }
         return retval + ")";
      }
   }

   /** @brief python's str as a value, as a key is: to_string is a set of overloads, which c++ cannot pass. */
   inline constexpr auto str = [](const auto& value) { return to_string(value); };

   /**
    * @brief python's sorted(): the elements of any container, in a new vector, in order.
    *
    * A set has no order to walk and c++ cannot sort one in place, so a copy is the
    * only way - which is what python does too, sorted() always returning a new list.
    */
   template <typename Container> std::vector<std::ranges::range_value_t<Container>> sorted(const Container& values) {
      std::vector<std::ranges::range_value_t<Container>> retval(values.begin(), values.end());
      std::ranges::sort(retval);
      return retval;
   }

   /**
    * @brief sorted() of a str, whose elements python calls strings of one character.
    *
    * Walking a std::string yields char, and a vector of those prints as `[a, b, c]`
    * where python prints `['a', 'b', 'c']` - a str has no character type in python,
    * only shorter strs. Each character is made one here so the two agree.
    */
   inline std::vector<std::string> sorted(const std::string& value) {
      std::vector<std::string> retval;
      retval.reserve(value.size());
      std::ranges::transform(value, std::back_inserter(retval),
                             [](const char letter) { return std::string(1, letter); });
      std::ranges::sort(retval);
      return retval;
   }

   /**
    * @brief sorted() with a key, a reversed order, or both.
    *
    * python's key is what c++ calls a projection, and python's sort is stable - reversed
    * too, equal elements keeping the order they came in - which stable_sort is as well.
    */
   template <typename Container, typename Key, typename Comparison = std::ranges::less>
   std::vector<std::ranges::range_value_t<Container>> sorted(const Container& values, Key key,
                                                             Comparison comparison = {}) {
      std::vector<std::ranges::range_value_t<Container>> retval(values.begin(), values.end());
      std::ranges::stable_sort(retval, comparison, key);
      return retval;
   }

   /** The same of a str, whose elements are strings of one character, as above. */
   template <typename Key, typename Comparison = std::ranges::less>
   std::vector<std::string> sorted(const std::string& value, Key key, Comparison comparison = {}) {
      std::vector<std::string> retval;
      retval.reserve(value.size());
      std::ranges::transform(value, std::back_inserter(retval),
                             [](const char letter) { return std::string(1, letter); });
      std::ranges::stable_sort(retval, comparison, key);
      return retval;
   }

   /**
    * @brief python's set(): the elements of a container, each held once.
    *
    * A plain `std::unordered_set(c.begin(), c.end())` is what a name is built into.
    * This is for what cannot take that form: a value computed on the spot, where the
    * two calls would hand the constructor iterators into two different temporaries.
    */
   template <typename Container> auto to_set(const Container& values) {
      using Element = std::ranges::range_value_t<Container>;
      return std::unordered_set<Element, hash_for<Element>>(values.begin(), values.end());
   }

   /**
    * @brief set() of a str, whose elements python calls strings of one character.
    *
    * Walking a std::string yields char, exactly as sorted() finds, and python has no
    * character type - `set('hello')` holds four strs rather than four chars.
    */
   inline std::unordered_set<std::string> to_set(const std::string& value) {
      std::unordered_set<std::string> retval;
      std::ranges::transform(value, std::inserter(retval, retval.end()),
                             [](const char letter) { return std::string(1, letter); });
      return retval;
   }

}
