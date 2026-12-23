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

namespace ir {

   /**
    * @brief The includes of a main body, with what only a real exit call needs removed.
    *
    * 'sys.exit' is a bare return inside main and a call to std::exit anywhere else, so
    * the header it asks for next door is one a main body has no use of. The two nodes
    * that make it a return are the two that call this.
    */
   std::set<std::string> withoutTheExitHeader(std::set<std::string> includes);

   class MemberAccessExpr : public ir::ExpressionNode {
   public:
      MemberAccessExpr(std::unique_ptr<ExpressionNode>, std::unique_ptr<ExpressionNode>, Type type);
      void accept(CodeGeneratingVisitor*) const override;
      const ir::ExpressionNode* getLeftExpression() const;
      const ir::ExpressionNode* getRightExpression() const;
      std::set<std::string> getSourceIncludes() const override;
      Type getType() const override;
      bool isThroughClassName() const;
      bool isUsingCommandLineArguments() const override;
      void setSubscriptCreates();
      void setThroughClassName();

   private:
      std::unique_ptr<ExpressionNode> leftExpression;
      std::unique_ptr<ExpressionNode> rightExpression;
      Type myType;
      /** Whether the left side is a class rather than an object, as in 'Circle.ratio'. */
      bool throughClassName {false};
   };
}

class MemberAccessExpr : public ExpressionNode {
public:
   MemberAccessExpr(const yy::location&, std::unique_ptr<ExpressionNode>, std::unique_ptr<ExpressionNode>);
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::ExpressionNode> cloneAsIr() const override;
   const ExpressionNode* getLeftExpression() const;
   const ExpressionNode* getRightExpression() const;
   /** The attribute, which holds a subscript written after the access: `self.items[0]`. */
   NameExpr* nameAwaitingASubscript() override;
   /** What the attribute holds: the container where the field carries a subscript, which getType() reads out of. */
   Type getAttributeType() const;
   Type getType() const override;

private:
   std::unique_ptr<ExpressionNode> leftExpression;
   std::unique_ptr<ExpressionNode> rightExpression;
};
