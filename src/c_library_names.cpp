/*
 * fastidious - a transpiler from a subset of python to modern c++
 * Copyright (C) 2026 Martin Nylin
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "c_library_names.hpp"
#include <algorithm>
#include <array>
#include <string_view>

namespace {

   //the functions of the ISO C library, which a c++ implementation may declare at
   //global scope as well as in std - and the common ones do
   constexpr auto cLibraryFunctions = std::to_array<std::string_view>({
      "abort",       "abs",           "acos",          "acosf",      "acosh",      "acoshf",     "acoshl",
      "acosl",       "aligned_alloc", "asctime",       "asin",       "asinf",      "asinh",      "asinhf",
      "asinhl",      "asinl",         "at_quick_exit", "atan",       "atan2",      "atan2f",     "atan2l",
      "atanf",       "atanh",         "atanhf",        "atanhl",     "atanl",      "atexit",     "atof",
      "atoi",        "atol",          "atoll",         "bsearch",    "calloc",     "cbrt",       "cbrtf",
      "cbrtl",       "ceil",          "ceilf",         "ceill",      "clearerr",   "clock",      "copysign",
      "copysignf",   "copysignl",     "cos",           "cosf",       "cosh",       "coshf",      "coshl",
      "cosl",        "ctime",         "difftime",      "div",        "erf",        "erfc",       "erfcf",
      "erfcl",       "erff",          "erfl",          "exit",       "exp",        "exp2",       "exp2f",
      "exp2l",       "expf",          "expl",          "expm1",      "expm1f",     "expm1l",     "fabs",
      "fabsf",       "fabsl",         "fclose",        "fdim",       "fdimf",      "fdiml",      "feof",
      "ferror",      "fflush",        "fgetc",         "fgetpos",    "fgets",      "floor",      "floorf",
      "floorl",      "fma",           "fmaf",          "fmal",       "fmax",       "fmaxf",      "fmaxl",
      "fmin",        "fminf",         "fminl",         "fmod",       "fmodf",      "fmodl",      "fopen",
      "fprintf",     "fputc",         "fputs",         "fread",      "free",       "freopen",    "frexp",
      "frexpf",      "frexpl",        "fscanf",        "fseek",      "fsetpos",    "ftell",      "fwrite",
      "getc",        "getchar",       "getenv",        "gmtime",     "hypot",      "hypotf",     "hypotl",
      "ilogb",       "ilogbf",        "ilogbl",        "isalnum",    "isalpha",    "isblank",    "iscntrl",
      "isdigit",     "isgraph",       "islower",       "isprint",    "ispunct",    "isspace",    "isupper",
      "isxdigit",    "labs",          "ldexp",         "ldexpf",     "ldexpl",     "ldiv",       "lgamma",
      "lgammaf",     "lgammal",       "llabs",         "lldiv",      "llrint",     "llrintf",    "llrintl",
      "llround",     "llroundf",      "llroundl",      "localeconv", "localtime",  "log",        "log10",
      "log10f",      "log10l",        "log1p",         "log1pf",     "log1pl",     "log2",       "log2f",
      "log2l",       "logb",          "logbf",         "logbl",      "logf",       "logl",       "lrint",
      "lrintf",      "lrintl",        "lround",        "lroundf",    "lroundl",    "malloc",     "mblen",
      "mbstowcs",    "mbtowc",        "memchr",        "memcmp",     "memcpy",     "memmove",    "memset",
      "mktime",      "modf",          "modff",         "modfl",      "nan",        "nanf",       "nanl",
      "nearbyint",   "nearbyintf",    "nearbyintl",    "nextafter",  "nextafterf", "nextafterl", "nexttoward",
      "nexttowardf", "nexttowardl",   "perror",        "pow",        "powf",       "powl",       "printf",
      "putc",        "putchar",       "puts",          "qsort",      "quick_exit", "raise",      "rand",
      "realloc",     "remainder",     "remainderf",    "remainderl", "remove",     "remquo",     "remquof",
      "remquol",     "rename",        "rewind",        "rint",       "rintf",      "rintl",      "round",
      "roundf",      "roundl",        "scalbln",       "scalblnf",   "scalblnl",   "scalbn",     "scalbnf",
      "scalbnl",     "scanf",         "setbuf",        "setlocale",  "setvbuf",    "signal",     "sin",
      "sinf",        "sinh",          "sinhf",         "sinhl",      "sinl",       "snprintf",   "sprintf",
      "sqrt",        "sqrtf",         "sqrtl",         "srand",      "sscanf",     "strcat",     "strchr",
      "strcmp",      "strcoll",       "strcpy",        "strcspn",    "strerror",   "strftime",   "strlen",
      "strncat",     "strncmp",       "strncpy",       "strpbrk",    "strrchr",    "strspn",     "strstr",
      "strtod",      "strtof",        "strtok",        "strtol",     "strtold",    "strtoll",    "strtoul",
      "strtoull",    "strxfrm",       "system",        "tan",        "tanf",       "tanh",       "tanhf",
      "tanhl",       "tanl",          "tgamma",        "tgammaf",    "tgammal",    "time",       "timespec_get",
      "tmpfile",     "tmpnam",        "tolower",       "toupper",    "trunc",      "truncf",     "truncl",
      "ungetc",      "vfprintf",      "vfscanf",       "vprintf",    "vscanf",     "vsnprintf",  "vsprintf",
      "vsscanf",     "wcstombs",      "wctomb",
   });

   static_assert(std::ranges::is_sorted(cLibraryFunctions), "the names are searched, so they have to be sorted");

}

bool isCLibraryFunction(std::string_view name) {
   return std::ranges::binary_search(cLibraryFunctions, name);
}
