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

#include "driver.hpp"
#include "parser.patched.hpp"
#include "symbol_table.hpp"

void yyset_debug(int  _bdebug );
extern FILE* yyin;

int main(int argc, char** argv) {
   if (argc != 2) {
      std::cerr << "usage: " << argv[0] << " " << " <file.py>\n";
      return 1;
   }

   FILE* input = std::fopen(argv[1], "r");

   if (!input) {
      std::cerr << "Failed to open file: " << argv[1] << std::endl;
      return 1;
   }
   yyin = input;
   yyset_debug(0);
   SymbolTable main_symbol_table(argv[1]);
   Driver driver(0, &main_symbol_table, argv[1]);
   //this tool exists to be diffed against CPython's tokenize, which reports a newline
   //inside brackets as NL. The parser skips those; see LexerState.
   driver.lexer_state.reportNonLogicalNewlines = true;

   while (true) {
      auto token = yylex(driver);

      if (token.kind() == yy::parser::symbol_kind::S_YYEOF) {
         break;
      }

      std::cout  << token.name()  << '\n';
   }

   std::fclose(input);

   return 0;
}
