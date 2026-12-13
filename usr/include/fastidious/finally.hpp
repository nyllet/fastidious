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

#include <utility>

namespace fastidious {

   /**
    * @brief Runs an action when it goes out of scope, however the scope is left.
    *
    * It is what python's finally block becomes: the C++ Core Guidelines' final_action
    * (E.19). An exception thrown out of the action ends the program, as one thrown out
    * of any destructor does while another is on its way.
    */
   template <class F> class final_action {
   public:
      /** @brief Holds the action until the scope is left. */
      explicit final_action(F action) noexcept : myAction(std::move(action)) {
      }
      final_action(const final_action&) = delete;
      final_action& operator=(const final_action&) = delete;
      final_action(final_action&&) = delete;
      final_action& operator=(final_action&&) = delete;
      /** @brief Runs the action. */
      ~final_action() {
         myAction();
      }

   private:
      F myAction;
   };

   /** @brief A final_action that runs action when the scope it is declared in is left. */
   template <class F> [[nodiscard]] final_action<F> finally(F action) noexcept {
      return final_action<F>(std::move(action));
   }
}
