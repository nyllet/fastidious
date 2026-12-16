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

#include "ast/set_expr.hpp"
#include "ast/expression_list.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"
#include <memory>
#include <set>
#include <string>
#include <utility>

namespace ir {
   SetExpr::SetExpr(std::unique_ptr<ir::ExpressionList> elements, Type elementType)
      : elements_(std::move(elements)), elementType_(std::move(elementType)) {
   }
}

namespace {

   /**
    * The type of the first element that has one. An empty container, or one whose
    * elements are not understood, says nothing about what it holds.
    */
}

namespace ir {
   void SetExpr::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void SetExpr::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void SetExpr::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

namespace ir {
   /** What the set SPELLS it holds. @see ir::ListExpr::getElementType */
   Type SetExpr::getElementType() const {
      return elementTypeOf(getType());
   }
}

namespace ir {
   ExpressionList* SetExpr::getElements() const {
      return elements_.get();
   }
}

namespace ir {
   std::set<std::string> SetExpr::getSourceIncludes() const {
      //the spelled type is what the elements are stored AS: a list of str literals
      //is a std::vector<std::string>, and nothing else in such a program names one
      std::set<std::string> retval = getType().getSourceIncludes();
      if (elements_ != nullptr) {
         const std::set<std::string> tmp = elements_->getSourceIncludes();
         retval.insert(tmp.begin(), tmp.end());
      }
      return retval;
   }

   bool SetExpr::isUsingCommandLineArguments() const {
      return elements_ != nullptr && elements_->isUsingCommandLineArguments();
   }
}

ExpressionList* SetExpr::getElements() const {
   return elements_.get();
}

std::unique_ptr<ir::ExpressionNode> SetExpr::cloneAsIr() const {
   //a declaration outranks the elements, as it does for a list
   const Type asked = declaredType_.is(BuiltinType::Set) ? elementTypeOf(declaredType_) : Type();
   const Type held = asked.is(BuiltinType::Unknown) ? elementTypeOf(elements_.get()) : asked;
   return std::make_unique<ir::SetExpr>(elements_->cloneAsIr(held), held);
}

void SetExpr::noteDeclaredType(const Type& declared) const {
   declaredType_ = declared;
}

Type SetExpr::getType() const {
   return Type::setOf(elementTypeOf(elements_.get()));
}

namespace ir {
   Type SetExpr::getType() const {
      return Type::setOf(elementType_);
   }
}
