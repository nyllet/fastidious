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

#include <cstddef>
#include <memory>
#include <set>
#include <vector>
#include "ast/fastidious_abstract_syntax_node.hpp"
#include "ast/statement_node.hpp"

class IfStatement;
class SymbolTable;

namespace ir {

   class StatementList : public CppAbstractSyntaxNode {
   public:
      void accept(CodeGeneratingVisitor*) const override;
      void append(std::unique_ptr<StatementNode>);
      /** Every statement of another list moved onto the end of this one. */
      void append(StatementList&& others);
      std::set<std::string> getSourceIncludes() const override;
      const std::vector<std::unique_ptr<StatementNode>>& getStatements() const;
      SymbolTable* getSymbolTable() const;
      bool hasMainFunction() const;
      bool hasMainIf() const;
      bool isLastStatementReturn() const;
      bool isUsingCommandLineArguments() const;
      void setSymbolTable(SymbolTable*);

   private:
      std::vector<std::unique_ptr<StatementNode>> myStatements;
      SymbolTable* mySymbolTable {nullptr};
   };

   /** Statements written inside a pair of braces of their own, with no python statement as their twin. */
   class Block : public StatementNode {
   public:
      explicit Block(std::unique_ptr<StatementList> statements);
      void accept(CodeGeneratingVisitor*) const override;
      std::set<std::string> getSourceIncludes() const override;
      const StatementList* getStatements() const;
      bool isUsingCommandLineArguments() const override;
      bool needsStatementTerminator() const override;

   private:
      std::unique_ptr<StatementList> myStatements;
   };
}

class StatementList : public FastidiousAbstractSyntaxNode {
public:
   StatementList();
   StatementList(const yy::location&, std::unique_ptr<StatementNode>);
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   void append(std::unique_ptr<StatementNode>);
   /** The statements lowered, leaving out the first few, which something else has written. */
   std::unique_ptr<ir::StatementList> cloneAsIr(std::size_t from = 0) const;
   const std::vector<std::unique_ptr<StatementNode>>& getStatements() const;
   SymbolTable* getSymbolTable() const;
   void setSymbolTable(SymbolTable*);

private:
   std::vector<std::unique_ptr<StatementNode>> myStatements;
   SymbolTable* mySymbolTable;
};

/**
 * @brief Whether anything in this block can break out of the loop it is written in.
 *
 * A break inside a NESTED loop belongs to that one and is not counted. Asked by the
 * grammar, to tell an else that answers a break from one that cannot, and by the rule
 * that decides whether a 'while True' is ever left.
 */
bool holdsABreak(const StatementList* statements);
