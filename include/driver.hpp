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

#pragma once

#include <queue>
#include <stack>
#include <string>
#include <string_view>
#include "parser.patched.hpp"
#include "symbol_table.hpp"

struct LexerState {
   std::stack<int> indent_stack;
   std::queue<yy::parser::symbol_type> pending_tokens;
   int brace_depth = 0;
   int bracket_depth = 0;
   int paren_depth = 0;
   bool isOpeningClassSymbolTable = false;
   /** The base the class being opened derives from, which its scope has to know before its body. */
   std::string baseOfClassBeingOpened;
   //Whether a newline inside brackets is handed over as a token.
   //
   //python calls this implicit line joining: inside (), [] or {} a newline does not
   //end the statement. CPython's tokenizer still *reports* one, as an NL, and its
   //parser ignores it - so this lexer reports it too and the two token streams match,
   //while the parser here skips it the same way. Only tools/tokenizer.cpp, which
   //exists to be compared against CPython, asks for them.
   bool reportNonLogicalNewlines = false;

   /** @brief Whether the lexer is inside brackets, where a newline joins lines. */
   bool insideBrackets() const {
      return brace_depth > 0 || bracket_depth > 0 || paren_depth > 0;
   }
   //the line the last comment was on, so that a bare '#' can tell whether it is a
   //paragraph break inside a comment block or a stray one left behind on its own
   int lastCommentLine = -1;
};

class Driver {
public:
   Driver(int debug_level_, SymbolTable*, std::string fileName);
   SymbolTable* getCurrentSymbolTable() const;
   const FastModuleNode* get_program_ast() const;
   bool has_errors() const;
   yy::parser::symbol_type yylex();
   void report_error(std::string_view msg);
   int parse();
   void setCurrentSymbolTable(SymbolTable*);
   void set_has_errors();
   void set_program_ast(std::unique_ptr<FastModuleNode>);
   yy::location location;
   LexerState lexer_state;

private:
   //what a diagnostic names the file as. A location holds a pointer to it rather than
   //a copy, and copies of the location travel into the ast, so it is owned here
   std::string myFileName;
   std::unique_ptr<FastModuleNode> my_fast_module_node;
   SymbolTable* current_symbol_table;
   SymbolTable* root_symbol_table;
   int debug_level;
   bool haserrors;
};
