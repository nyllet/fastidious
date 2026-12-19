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

#include <memory>
#include "ast/expression_node.hpp"

/**
 * No Plus: python's unary '+' is the identity for a number, and fastidious has no
 * __pos__ for it to mean anything else on a class - so the grammar drops it and hands
 * back the operand. An enumerator for it existed, with a case in three switches, and
 * nothing could ever construct one.
 */
enum class UnaryOperation {
   Invert,
   Minus,
   Not
};

namespace ir {

   class UnaryExpr : public ExpressionNode {
   public:
      UnaryExpr() = delete;
      UnaryExpr(UnaryOperation op, std::unique_ptr<ExpressionNode> expr);
      void accept(CodeGeneratingVisitor*) const override;
      const ExpressionNode* getExpression() const;
      UnaryOperation getOperation() const;
      std::set<std::string> getSourceIncludes() const override;
      Type getType() const override;
      bool isUsingCommandLineArguments() const override;

   private:
      std::unique_ptr<ExpressionNode> myExpression;
      UnaryOperation myOperation;
   };
}

class UnaryExpr : public ExpressionNode {
public:
   UnaryExpr(const yy::location&, UnaryOperation, std::unique_ptr<ExpressionNode>);
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::ExpressionNode> cloneAsIr() const override;
   const ExpressionNode* getExpression() const;
   UnaryOperation getOperation() const;
   Type getType() const override;

private:
   std::unique_ptr<ExpressionNode> myExpression;
   UnaryOperation myOperation;
};
