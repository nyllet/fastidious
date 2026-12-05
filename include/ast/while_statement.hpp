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

#include "ast/expression_node.hpp"
#include "ast/statement_list.hpp"
#include "ast/statement_node.hpp"

class ExpressionNode;

namespace ir {

   class WhileStatement : public StatementNode {
   public:
      WhileStatement(std::unique_ptr<ExpressionNode> expression, std::unique_ptr<StatementList> statements);
      void accept(CodeGeneratingVisitor*) const override;
      const ExpressionNode* getExpression() const;
      std::set<std::string> getSourceIncludes() const override;
      bool isUsingCommandLineArguments() const override;
      const StatementList* getStatements() const;
      bool needsStatementTerminator() const override;

   private:
      std::unique_ptr<ExpressionNode> myExpression;
      std::unique_ptr<StatementList> myStatements;
   };
}

class WhileStatement : public StatementNode {
public:
   WhileStatement(const yy::location&, std::unique_ptr<ExpressionNode>, std::unique_ptr<StatementList>);
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::StatementNode> cloneAsIr() const override;
   const ExpressionNode* getExpression() const;

   const StatementList* getStatements() const;

private:
   std::unique_ptr<ExpressionNode> myExpression;
   std::unique_ptr<StatementList> myStatements;
};
