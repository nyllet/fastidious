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

#include "ast/subscript_expr.hpp"
#include "ast/expression_node.hpp"
#include "ast/member_access_expr.hpp"
#include "ast/name_expr.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"
#include <memory>
#include <set>
#include <string>
#include <utility>

namespace ir {

   SubscriptExpr::SubscriptExpr(std::unique_ptr<ExpressionNode> container, std::unique_ptr<ExpressionNode> index,
                                Type type)
      : myContainer(std::move(container)), myIndex(std::move(index)), myType(std::move(type)) {
   }

   void SubscriptExpr::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }

   const ExpressionNode* SubscriptExpr::getContainer() const {
      return myContainer.get();
   }

   const ExpressionNode* SubscriptExpr::getIndex() const {
      return myIndex.get();
   }

   std::set<std::string> SubscriptExpr::getSourceIncludes() const {
      std::set<std::string> retval = myContainer->getSourceIncludes();
      retval.merge(myIndex->getSourceIncludes());
      return retval;
   }

   Type SubscriptExpr::getType() const {
      return myType;
   }

   void SubscriptExpr::setSubscriptCreates() {
      myCreates = true;
   }

   bool SubscriptExpr::subscriptCreates() const {
      return myCreates;
   }

   bool SubscriptExpr::isUsingCommandLineArguments() const {
      return myContainer->isUsingCommandLineArguments() || myIndex->isUsingCommandLineArguments();
   }

}

SubscriptExpr::SubscriptExpr(const yy::location& loc, std::unique_ptr<ExpressionNode> container,
                             std::unique_ptr<ExpressionNode> index)
   : ExpressionNode(loc), myContainer(std::move(container)), myIndex(std::move(index)) {
}

void SubscriptExpr::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void SubscriptExpr::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

const ExpressionNode* SubscriptExpr::getContainer() const {
   return myContainer.get();
}

const ExpressionNode* SubscriptExpr::getIndex() const {
   return myIndex.get();
}

Type SubscriptExpr::getType() const {
   return elementTypeOf(myContainer->getType(), myIndex.get());
}

std::unique_ptr<ir::ExpressionNode> SubscriptExpr::cloneAsIr() const {
   const Type container = myContainer->getType();
   //a str literal is a char array and a character a char, neither of which has an at()
   const auto lowerContainer = [this, &container]() -> std::unique_ptr<ir::ExpressionNode> {
      return container.is(BuiltinType::Str) ? loweredAsAString(*myContainer) : myContainer->cloneAsIr();
   };
   std::unique_ptr<ir::ExpressionNode> special = loweredReadByPosition(container, *myIndex, getType(), lowerContainer);
   if (special != nullptr) {
      return special;
   }
   return std::make_unique<ir::SubscriptExpr>(lowerContainer(), loweredAsAnOwnedString(*myIndex), getType());
}

const ExpressionNode* SubscriptExpr::namedContainer() const {
   if (const auto* const inner = dynamic_cast<const SubscriptExpr*>(myContainer.get()); inner != nullptr) {
      return inner->namedContainer();
   }
   if (dynamic_cast<const NameExpr*>(myContainer.get()) != nullptr
       || dynamic_cast<const MemberAccessExpr*>(myContainer.get()) != nullptr) {
      return myContainer.get();
   }
   return nullptr;
}
