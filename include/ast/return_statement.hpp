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
#include "ast/statement_node.hpp"

class ExpressionNode;

namespace ir {

   class ReturnStatement : public StatementNode {
   public:
      explicit ReturnStatement(std::unique_ptr<ExpressionNode> expression);
      void accept(CodeGeneratingVisitor*) const override;
      const ExpressionNode* getExpression() const;
      std::set<std::string> getSourceIncludes() const override;
      bool isUsingCommandLineArguments() const override;

   private:
      std::unique_ptr<ExpressionNode> myExpression;
   };

   class YieldStatement : public StatementNode {
   public:
      explicit YieldStatement(std::unique_ptr<ExpressionNode> expression);
      void accept(CodeGeneratingVisitor*) const override;
      const ExpressionNode* getExpression() const;
      std::set<std::string> getSourceIncludes() const override;
      bool isUsingCommandLineArguments() const override;

   private:
      std::unique_ptr<ExpressionNode> myExpression;
   };

}

class ReturnStatement : public StatementNode {
public:
   ReturnStatement(const yy::location&, std::unique_ptr<ExpressionNode>);
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::StatementNode> cloneAsIr() const override;
   const ExpressionNode* getExpression() const;

private:
   std::unique_ptr<ExpressionNode> myExpression;
};

/** python's 'yield', which hands one value to whoever walks the generator and waits for the next request. */
class YieldStatement : public StatementNode {
public:
   YieldStatement(const yy::location&, std::unique_ptr<ExpressionNode>);
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::StatementNode> cloneAsIr() const override;
   const ExpressionNode* getExpression() const;

private:
   std::unique_ptr<ExpressionNode> myExpression;
};
