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

#include <cstdlib>
#include <optional>
#include <string>

/**
 * @brief The environment, answered the way python answers it.
 *
 * c++ hands back a null pointer for a variable that is not set, and python hands back
 * None - so the faithful translation is a std::optional, which is what fastidious
 * spells 'str | None'. Streaming the raw pointer instead is undefined behaviour the
 * moment the variable is missing, and a missing variable is ordinary: USER is a
 * BSD convention and LOGNAME a System V one, so a machine may set either, both or
 * neither, and a container or a cron job often sets none of them.
 */
namespace fastidious {

   /**
    * @brief os.getenv(name): the value, or nothing when the variable is not set.
    *
    * The name is taken as a std::string rather than a `const char*` because python
    * puts one there as readily as a literal - `getenv(key)` is ordinary - and a
    * literal converts to one on the way in.
    */
   inline std::optional<std::string> getenv(const std::string& name) {
      const char* const value = std::getenv(name.c_str());
      if (value == nullptr) {
         return std::nullopt;
      }
      return std::string(value);
   }

   /** os.getenv(name, fallback): the value, or the fallback when it is not set. */
   inline std::string getenv(const std::string& name, const std::string& fallback) {
      return fastidious::getenv(name).value_or(fallback);
   }

}
