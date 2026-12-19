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

#include "ast/list_expr.hpp"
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

   ListExpr::ListExpr(std::unique_ptr<ir::ExpressionList> list_, Type elementType)
      : elements_(std::move(list_)), elementType_(std::move(elementType)) {
   }
}

namespace ir {
   void ListExpr::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void ListExpr::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void ListExpr::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

std::unique_ptr<ir::ExpressionNode> ListExpr::cloneAsIr() const {
   //a declaration outranks the elements: 'values: list[float] = [1, 2]' is a list of
   //float to python and to mypy, where the literal on its own says int - and the two
   //spellings are different c++ types, so the declaration would not take the value
   const Type asked = declaredType_.is(BuiltinType::List) ? elementTypeOf(declaredType_) : Type();
   const Type held = asked.is(BuiltinType::Unknown) ? getElementType() : asked;
   return std::make_unique<ir::ListExpr>(elements_->cloneAsIr(held), held);
}

void ListExpr::noteDeclaredType(const Type& declared) const {
   declaredType_ = declared;
}

namespace ir {
   ExpressionList* ListExpr::getElements() const {
      return elements_.get();
   }
}

ExpressionList* ListExpr::getElements() const {
   return elements_.get();
}

namespace ir {
   /**
    * What the list SPELLS it holds, which is not always what the element type said.
    *
    * `Type::listOf` strips the std::string_view spelling off a str, a container
    * storing characters where a view stores nothing - so asking the list's own type
    * is what keeps the element and the container from being spelled differently.
    */
   Type ListExpr::getElementType() const {
      return elementTypeOf(getType());
   }
}

Type ListExpr::getElementType() const {
   return elementTypeOf(elements_.get());
}

namespace ir {
   std::set<std::string> ListExpr::getSourceIncludes() const {
      //the spelled type is what the elements are stored AS: a list of str literals
      //is a std::vector<std::string>, and nothing else in such a program names one
      std::set<std::string> retval
         = initializerList_ ? elementType_.getSourceIncludes() : getType().getSourceIncludes();
      if (elements_ != nullptr) {
         const std::set<std::string> tmp = elements_->getSourceIncludes();
         retval.insert(tmp.begin(), tmp.end());
      }
      return retval;
   }

   bool ListExpr::isUsingCommandLineArguments() const {
      return elements_ != nullptr && elements_->isUsingCommandLineArguments();
   }
}

namespace ir {
   Type ListExpr::getType() const {
      return Type::listOf(elementType_);
   }
}

Type ListExpr::getType() const {
   return Type::listOf(getElementType());
}

namespace ir {
   void ListExpr::writeAsAnInitializerList() {
      initializerList_ = true;
   }

   bool ListExpr::isAnInitializerList() const {
      return initializerList_;
   }
}
