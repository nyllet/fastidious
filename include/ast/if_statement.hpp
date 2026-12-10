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

#include "ast/statement_list.hpp"
#include "ast/statement_node.hpp"

class ExpressionNode;

namespace ir {

   class ExpressionNode;

   class IfStatement : public StatementNode {
   public:
      IfStatement(std::unique_ptr<ExpressionNode> expression, std::unique_ptr<StatementList> thenStatements);
      IfStatement(std::unique_ptr<ExpressionNode> expression, std::unique_ptr<StatementList> thenStatements,
                  std::unique_ptr<StatementList> elseStatements);
      IfStatement(std::unique_ptr<ExpressionNode> expression, std::unique_ptr<StatementList> thenStatements,
                  std::unique_ptr<IfStatement> elseIf);
      void accept(CodeGeneratingVisitor*) const override;
      /** The 'elif' branch, which is another if standing where the else would be. */
      const IfStatement* getElseIf() const;
      const StatementList* getElseStatements() const;
      const ExpressionNode* getExpression() const;
      std::set<std::string> getSourceIncludes() const override;
      const StatementList* getThenStatements() const;
      /** Whether this is the main guard, which the python side recognised. */
      bool isMain() const;
      void markAsMain();
      bool isUsingCommandLineArguments() const override;
      bool needsStatementTerminator() const override;

   private:
      bool myIsMain {false};
      std::unique_ptr<ExpressionNode> myExpression;
      std::unique_ptr<StatementList> thenStatements;
      std::unique_ptr<StatementList> elseStatements;
      std::unique_ptr<IfStatement> myElseIf;
   };

}

class IfStatement : public StatementNode {
public:
   IfStatement(const yy::location&, std::unique_ptr<ExpressionNode>, std::unique_ptr<StatementList>); //if then
   IfStatement(const yy::location&, std::unique_ptr<ExpressionNode>, std::unique_ptr<StatementList>,
               std::unique_ptr<StatementList>); //if then else
   IfStatement(const yy::location&, std::unique_ptr<ExpressionNode>, std::unique_ptr<StatementList>,
               std::unique_ptr<IfStatement>); //if then elif
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::StatementNode> cloneAsIr() const override;
   /** The 'elif' branch, which is another if standing where the else would be. */
   const IfStatement* getElseIf() const;
   const StatementList* getElseStatements() const;
   const ExpressionNode* getExpression() const;
   const StatementList* getThenStatements() const;
   bool isMain() const;

private:
   /** The lowered if, told whether it is the main guard - which only this side can tell. */
   std::unique_ptr<ir::IfStatement> markedIfMain(std::unique_ptr<ir::IfStatement> lowered) const;

   std::unique_ptr<ExpressionNode> myExpression;
   std::unique_ptr<StatementList> thenStatements;
   std::unique_ptr<StatementList> elseStatements;
   std::unique_ptr<IfStatement> myElseIf;
};
