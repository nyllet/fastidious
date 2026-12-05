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

#include "ast/expression_list.hpp"
#include "ast/argument_list_node.hpp"
#include "ast/call_expr.hpp"
#include "ast/expression_node.hpp"
#include "ast/name_expr.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"
#include <algorithm>
#include <cstddef>
#include <memory>
#include <set>
#include <string>
#include <utility>

void ExpressionList::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void ExpressionList::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

namespace ir {
   void ExpressionList::append(std::unique_ptr<ir::ExpressionNode> en) {
      expressions_.push_back(std::move(en));
   }

   /**
    * @brief What the elements need included, merged into one set.
    *
    * The container's own header is not the whole answer: `[text.strip()]` needs
    * `<vector>` for the list and fastidious/str.hpp for the element, and nothing else
    * in such a program asks for the second. An element is an arbitrary expression, so
    * the only way to know is to ask it.
    */
   std::set<std::string> ExpressionList::getSourceIncludes() const {
      std::set<std::string> retval;
      for (const auto& element : expressions_) {
         const std::set<std::string> tmp = element->getSourceIncludes();
         retval.insert(tmp.begin(), tmp.end());
      }
      return retval;
   }

   std::size_t ExpressionList::size() const {
      return expressions_.size();
   }

   bool ExpressionList::isUsingCommandLineArguments() const {
      return std::ranges::any_of(expressions_,
                                 [](const auto& element) { return element->isUsingCommandLineArguments(); });
   }
}

void ExpressionList::append(std::unique_ptr<ExpressionNode> en) {
   expressions_.push_back(std::move(en));
}

namespace {

   /**
    * @brief An element lowered as the type the container stores it as.
    *
    * `[count, 1.5]` is a list of float to python and a `std::vector<double>` here, so
    * an int element stands where a double is asked for exactly - and a braced literal
    * refuses that narrowing. What c++ does allow is a narrowing conversion whose value
    * it can see fits, so a number written out is left as the author wrote it and only
    * one a run supplies is cast.
    */
   std::unique_ptr<ir::ExpressionNode> loweredAsTheElement(const ExpressionNode& element, const Type& elementType) {
      const Type held = element.getType();
      if (!elementType.is(BuiltinType::Float) || !held.is(BuiltinType::Int) || isCompileTimeConstant(held, &element)) {
         //a list, set or tuple stores its elements, and a view stores nothing
         return loweredAsAnOwnedString(element);
      }
      const std::string& named = elementType.getCppName();
      std::unique_ptr<ir::ArgumentListNode> widened = std::make_unique<ir::ArgumentListNode>();
      widened->append(element.cloneAsIr());
      return std::make_unique<ir::CallExpr>(
         "",
         std::make_unique<ir::NameExpr>("static_cast<" + (named.empty() ? std::string("double") : named) + ">",
                                        elementType),
         std::move(widened));
   }

}

std::unique_ptr<ir::ExpressionList> ExpressionList::cloneAsIr(const Type& elementType) const {
   std::unique_ptr<ir::ExpressionList> res = std::make_unique<ir::ExpressionList>();
   for (const auto& elem : expressions_) {
      res->append(loweredAsTheElement(*elem, elementType));
   }
   return res;
}
