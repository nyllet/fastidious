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

#include <filesystem>
#include <stdexcept>
#include <string>

/**
 * @brief The file operations python keeps in its os module.
 *
 * Where python raises and the plain c++ call does not, these wrappers raise: a
 * deletion that quietly did nothing costs a program its error rather than its data.
 */
namespace fastidious {

   /**
    * @brief os.remove(path): delete a file.
    *
    * Raises for a missing file and for a directory, as python's FileNotFoundError and
    * IsADirectoryError do.
    */
   inline void remove(const std::string& path) {
      const std::filesystem::path target(path);
      if (std::filesystem::is_directory(target)) {
         throw std::runtime_error("cannot remove '" + path + "': it is a directory");
      }
      if (!std::filesystem::remove(target)) {
         throw std::runtime_error("cannot remove '" + path + "': no such file");
      }
   }

}  // namespace fastidious
