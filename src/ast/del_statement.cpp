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

#include "ast/del_statement.hpp"
#include "ast/argument_list_node.hpp"
#include "ast/call_expr.hpp"
#include "ast/expression_node.hpp"
#include "ast/expression_statement.hpp"
#include "ast/member_access_expr.hpp"
#include "ast/name_expr.hpp"
#include "ast/slice_expr.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "symbol.hpp"
#include "type_inference_visitor.hpp"
#include <memory>
#include <set>
#include <string>
#include <utility>

namespace ir {

   DelStatement::DelStatement(std::unique_ptr<ir::ExpressionNode> container, std::unique_ptr<ir::ExpressionNode> key)
      : myContainer(std::move(container)), myKey(std::move(key)) {
   }

   void DelStatement::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }

   const ExpressionNode* DelStatement::getContainer() const {
      return myContainer.get();
   }

   const ExpressionNode* DelStatement::getKey() const {
      return myKey.get();
   }

   std::set<std::string> DelStatement::getSourceIncludes() const {
      std::set<std::string> retval = myContainer->getSourceIncludes();
      const std::set<std::string> fromKey = myKey->getSourceIncludes();
      retval.insert(fromKey.begin(), fromKey.end());
      return retval;
   }

   bool DelStatement::isUsingCommandLineArguments() const {
      return myContainer->isUsingCommandLineArguments() || myKey->isUsingCommandLineArguments();
   }

}

DelStatement::DelStatement(const yy::location& loc, std::unique_ptr<ExpressionNode> target)
   : StatementNode(loc), myTarget(std::move(target)) {
}

void DelStatement::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void DelStatement::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

const ExpressionNode* DelStatement::getTarget() const {
   return myTarget.get();
}

std::unique_ptr<ir::StatementNode> DelStatement::cloneAsIr() const {
   if (const auto* const sliced = dynamic_cast<const SliceExpr*>(myTarget.get()); sliced != nullptr) {
      return std::make_unique<ir::ExpressionStatement>(sliced->loweredChange("fastidious::erase_slice", nullptr));
   }
   //'del d[key]' is parsed as a NameExpr carrying a subscript and 'del self.d[key]' as
   //a member access whose field carries one. Both become the two halves the generated
   //erase(key) needs, and the subscript is dropped from the name so that what is left
   //is the container. TypeInferenceVisitor has already refused anything that is not a
   //dict subscript, so both halves are known to be there
   const auto* const access = dynamic_cast<const MemberAccessExpr*>(myTarget.get());
   const auto* const name = access == nullptr ? dynamic_cast<const NameExpr*>(myTarget.get())
                                              : dynamic_cast<const NameExpr*>(access->getRightExpression());
   const Symbol* const holder = name->getSymbol();
   const Type held = access != nullptr ? access->getAttributeType() : holder == nullptr ? Type() : holder->getType();
   std::unique_ptr<ir::ExpressionNode> container = std::make_unique<ir::NameExpr>(name->getName(), name->getType());
   if (access != nullptr) {
      container = std::make_unique<ir::MemberAccessExpr>(access->getLeftExpression()->cloneAsIr(), std::move(container),
                                                         access->getAttributeType());
   }
   if (held.is(BuiltinType::List)) {
      //erase() past the end is undefined behaviour where python raises IndexError, so the
      //position is asked about first
      std::unique_ptr<ir::NameExpr> erase = std::make_unique<ir::NameExpr>("fastidious::erase_at", Type());
      erase->setRuntimeHeader("fastidious/element.hpp");
      std::unique_ptr<ir::ArgumentListNode> arguments = std::make_unique<ir::ArgumentListNode>();
      arguments->append(std::move(container));
      arguments->append(name->getSubscript()->cloneAsIr());
      return std::make_unique<ir::ExpressionStatement>(
         std::make_unique<ir::CallExpr>(std::move(erase), std::move(arguments)));
   }
   return std::make_unique<ir::DelStatement>(std::move(container), name->getSubscript()->cloneAsIr());
}
