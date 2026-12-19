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

#include "ast/conditional_expr.hpp"
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include "ast/expression_node.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"

namespace ir {
   ConditionalExpr::ConditionalExpr(std::unique_ptr<ExpressionNode> condition, std::unique_ptr<ExpressionNode> whenTrue,
                                    std::unique_ptr<ExpressionNode> whenFalse, Type answer)
      : myCondition(std::move(condition)), myWhenTrue(std::move(whenTrue)), myWhenFalse(std::move(whenFalse)),
        myType(std::move(answer)) {
   }

   void ConditionalExpr::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }

   const ExpressionNode* ConditionalExpr::getCondition() const {
      return myCondition.get();
   }

   const ExpressionNode* ConditionalExpr::getWhenTrue() const {
      return myWhenTrue.get();
   }

   const ExpressionNode* ConditionalExpr::getWhenFalse() const {
      return myWhenFalse.get();
   }

   std::set<std::string> ConditionalExpr::getSourceIncludes() const {
      std::set<std::string> all = myCondition->getSourceIncludes();
      for (const ExpressionNode* branch : {myWhenTrue.get(), myWhenFalse.get()}) {
         const std::set<std::string> more = branch->getSourceIncludes();
         all.insert(more.begin(), more.end());
      }
      return all;
   }

   Type ConditionalExpr::getType() const {
      return myType;
   }

   bool ConditionalExpr::isUsingCommandLineArguments() const {
      return myCondition->isUsingCommandLineArguments() || myWhenTrue->isUsingCommandLineArguments()
          || myWhenFalse->isUsingCommandLineArguments();
   }
}

ConditionalExpr::ConditionalExpr(const yy::location& loc, std::unique_ptr<ExpressionNode> whenTrue,
                                 std::unique_ptr<ExpressionNode> condition, std::unique_ptr<ExpressionNode> whenFalse)
   : ExpressionNode(loc), myCondition(std::move(condition)), myWhenTrue(std::move(whenTrue)),
     myWhenFalse(std::move(whenFalse)) {
}

void ConditionalExpr::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void ConditionalExpr::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

std::unique_ptr<ir::ExpressionNode> ConditionalExpr::cloneAsIr() const {
   const Type answer = getType();
   return std::make_unique<ir::ConditionalExpr>(cloneAsIrCondition(*myCondition),
                                                loweredAsTheAnswer(*myWhenTrue, answer),
                                                loweredAsTheAnswer(*myWhenFalse, answer), answer);
}

const ExpressionNode* ConditionalExpr::getCondition() const {
   return myCondition.get();
}

const ExpressionNode* ConditionalExpr::getWhenTrue() const {
   return myWhenTrue.get();
}

const ExpressionNode* ConditionalExpr::getWhenFalse() const {
   return myWhenFalse.get();
}

Type ConditionalExpr::getType() const {
   return typeOfConditional(myWhenTrue->getType(), myWhenFalse->getType()).value_or(Type(BuiltinType::Unknown));
}

namespace {
   Type asPythonSeesIt(const Type& type) {
      return type.isAStringView() ? Type(BuiltinType::Str) : type;
   }

   /** Whether the first is an optional holding the second. */
   bool holds(const Type& optional, const Type& held) {
      return optional.is(BuiltinType::Optional) && asPythonSeesIt(optional.getValueType()) == held;
   }
}

std::optional<Type> typeOfConditional(const Type& whenTrue, const Type& whenFalse) {
   const Type one = asPythonSeesIt(whenTrue);
   const Type other = asPythonSeesIt(whenFalse);
   if (one == other) {
      return one;
   }
   if (holds(one, other)) {
      return other;
   }
   if (holds(other, one)) {
      return one;
   }
   return std::nullopt;
}
