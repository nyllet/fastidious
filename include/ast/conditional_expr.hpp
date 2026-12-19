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
#include <optional>
#include <set>
#include <string>
#include "ast/expression_node.hpp"
#include "builtin_types.hpp"
#include "location.hh"

namespace ir {

   /**
    * @brief `condition ? whenTrue : whenFalse`.
    *
    * An 'and' or an 'or' whose answer is used as a value lowers to it as well, python
    * answering one of the operands where '||' answers a bool.
    */
   class ConditionalExpr : public ExpressionNode {
   public:
      ConditionalExpr(std::unique_ptr<ExpressionNode> condition, std::unique_ptr<ExpressionNode> whenTrue,
                      std::unique_ptr<ExpressionNode> whenFalse, Type answer);
      void accept(CodeGeneratingVisitor*) const override;
      const ExpressionNode* getCondition() const;
      const ExpressionNode* getWhenTrue() const;
      const ExpressionNode* getWhenFalse() const;
      std::set<std::string> getSourceIncludes() const override;
      Type getType() const override;
      bool isUsingCommandLineArguments() const override;

   private:
      std::unique_ptr<ExpressionNode> myCondition;
      std::unique_ptr<ExpressionNode> myWhenTrue;
      std::unique_ptr<ExpressionNode> myWhenFalse;
      Type myType;
   };
}

/** `whenTrue if condition else whenFalse`. */
class ConditionalExpr : public ExpressionNode {
public:
   ConditionalExpr(const yy::location&, std::unique_ptr<ExpressionNode> whenTrue,
                   std::unique_ptr<ExpressionNode> condition, std::unique_ptr<ExpressionNode> whenFalse);
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::ExpressionNode> cloneAsIr() const override;
   const ExpressionNode* getCondition() const;
   const ExpressionNode* getWhenTrue() const;
   const ExpressionNode* getWhenFalse() const;
   Type getType() const override;

private:
   std::unique_ptr<ExpressionNode> myCondition;
   std::unique_ptr<ExpressionNode> myWhenTrue;
   std::unique_ptr<ExpressionNode> myWhenFalse;
};

/**
 * @brief The one type c++ gives what either of two branches answers, or nothing where
 * python's answer would be one of two.
 *
 * An int and a float are two: python keeps the int an int, where '?:' would convert it.
 * An optional and what it holds answer what it holds, the optional having to be proven
 * present.
 */
std::optional<Type> typeOfConditional(const Type& whenTrue, const Type& whenFalse);
