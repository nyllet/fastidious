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

#include <iterator>
#include <algorithm>
#include "ast/tuple_expr.hpp"
#include "ast/expression_list.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace ir {
   TupleExpr::TupleExpr(std::unique_ptr<ir::ExpressionList> elements) : elements_(std::move(elements)) {
   }
}

namespace {

   /**
    * A tuple is as wide as it is long: every element contributes its own type.
    */
   template <typename List> std::vector<Type> elementTypes(List* elements) {
      std::vector<Type> retval;
      if (elements != nullptr) {
         std::ranges::transform(*elements, std::back_inserter(retval), [](const auto& i) { return i->getType(); });
      }
      return retval;
   }

}

namespace ir {
   void TupleExpr::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void TupleExpr::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void TupleExpr::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

namespace ir {
   ExpressionList* TupleExpr::getElements() const {
      return elements_.get();
   }
}

namespace ir {
   std::set<std::string> TupleExpr::getSourceIncludes() const {
      //the spelled type is what the elements are stored AS: a list of str literals
      //is a std::vector<std::string>, and nothing else in such a program names one
      std::set<std::string> retval = getType().getSourceIncludes();
      if (elements_ != nullptr) {
         const std::set<std::string> tmp = elements_->getSourceIncludes();
         retval.insert(tmp.begin(), tmp.end());
      }
      return retval;
   }

   bool TupleExpr::isUsingCommandLineArguments() const {
      return elements_ != nullptr && elements_->isUsingCommandLineArguments();
   }
}

ExpressionList* TupleExpr::getElements() const {
   return elements_.get();
}

std::unique_ptr<ir::ExpressionNode> TupleExpr::cloneAsIr() const {
   //a tuple holds a type per position, so there is no one type its elements are
   //stored as - and it takes a constructor rather than an initializer_list, which
   //converts a number instead of refusing it
   return std::make_unique<ir::TupleExpr>(elements_->cloneAsIr({}));
}

Type TupleExpr::getType() const {
   return Type::tupleOf(elementTypes(elements_.get()));
}

namespace ir {
   Type TupleExpr::getType() const {
      return Type::tupleOf(elementTypes(elements_.get()));
   }
}
