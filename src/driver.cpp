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
#include "ast/fast_module_node.hpp"
#include "diagnostic_colour.hpp"
#include "parser.patched.hpp"
#include "symbol_table.hpp"
#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

extern int yylex_destroy();

Driver::Driver(int debug_level_, SymbolTable* symtab, std::string fileName)
   : myFileName(std::move(fileName)), current_symbol_table(symtab), root_symbol_table(symtab),
     debug_level(debug_level_), haserrors(false) {
   location.initialize(&myFileName);
}

SymbolTable* Driver::getCurrentSymbolTable() const {
   return current_symbol_table;
}

const FastModuleNode* Driver::get_program_ast() const {
   return my_fast_module_node.get();
}

bool Driver::has_errors() const {
   return haserrors || SymbolTable::has_errors();
}

int Driver::parse() {
   yy::parser parser(*this);
//ENABLE_BISON_DEBUG_LOGGING is only defined when the cmake option is on, so it has to
//be tested with defined() rather than by value - -Wundef catches the difference
#if YYDEBUG && defined(ENABLE_BISON_DEBUG_LOGGING)
   parser.set_debug_level(debug_level);
#endif
   const int retval = parser.parse();
   if (yylex_destroy() != 0) {
      std::cerr << "Lexer internal error: failed to free memory" << '\n';
   }
   return retval;
}

void Driver::report_error(std::string_view msg) {
   std::cerr << location << " [ERROR] " << diagnostic::red() << msg << diagnostic::plain() << '\n';
   haserrors = true;
}

void Driver::setCurrentSymbolTable(SymbolTable* st) {
   current_symbol_table = st;
}

void Driver::set_has_errors() {
   haserrors = true;
}

void Driver::set_program_ast(std::unique_ptr<FastModuleNode> fmn) {
   my_fast_module_node = std::move(fmn);
}
