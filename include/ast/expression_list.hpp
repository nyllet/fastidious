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
#include <set>
#include <string>
#include <vector>
#include "ast/expression_node.hpp"

namespace ir {

   /**
    * @brief The elements of a list, set or tuple literal, in order.
    *
    * **Deliberately not a CppAbstractSyntaxNode.** Being one would mean an accept()
    * that nothing calls: codegen walks the elements straight out of
    * visit(ir::ListExpr) and its siblings, because what they are wrapped in decides
    * how they are written - `std::vector<int>{...}` against `std::tuple<int, str>{...}`
    * - and a list of expressions on its own has no c++ spelling. The python-facing
    * ExpressionList *is* visited, by both of the passes that walk it.
    */
   class ExpressionList {
   public:
      ExpressionList() = default;
      void append(std::unique_ptr<ir::ExpressionNode>);
      /** What the elements between the brackets need included, merged. */
      std::set<std::string> getSourceIncludes() const;
      /** Whether any element asks main for its argv. */
      bool isUsingCommandLineArguments() const;
      /** How many elements it holds. */
      std::size_t size() const;
      auto begin() noexcept {
         return expressions_.begin();
      }
      auto begin() const noexcept {
         return expressions_.begin();
      }
      auto end() noexcept {
         return expressions_.end();
      }
      auto end() const noexcept {
         return expressions_.end();
      }

   private:
      std::vector<std::unique_ptr<ExpressionNode>> expressions_;
   };

}

class ExpressionList : public FastidiousAbstractSyntaxNode {
public:
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   void append(std::unique_ptr<ExpressionNode>);
   auto begin() noexcept {
      return expressions_.begin();
   }
   auto begin() const noexcept {
      return expressions_.begin();
   }
   /**
    * The elements lowered, each stored as the `elementType` the container holds.
    *
    * A tuple keeps a type per position and passes nothing, which is what says the
    * question has no single answer there.
    */
   std::unique_ptr<ir::ExpressionList> cloneAsIr(const Type& elementType) const;
   auto end() noexcept {
      return expressions_.end();
   }
   auto end() const noexcept {
      return expressions_.end();
   }

private:
   std::vector<std::unique_ptr<ExpressionNode>> expressions_;
};

/**
 * @brief What the elements of a container literal hold in common.
 *
 * **python widens where the kinds allow it**: `[3, 1, 0.2]` is a list of float to it
 *  and prints its whole numbers as `3` and `1` - which is what c++ does
 * for a `std::vector<double>` as well. Answering the first element's type instead
 * declares a `std::vector<int>`, and the 0.2 is then a narrowing conversion the
 * generated project refuses to compile.
 *
 * Both the python-facing containers and their ir twins ask this, which is why it is
 * written once rather than in each of them.
 */
template <typename List> Type elementTypeOf(List* elements) {
   if (elements == nullptr) {
      return {};
   }
   Type answered;
   for (const auto& element : *elements) {
      const Type held = element->getType();
      if (held.is(BuiltinType::Unknown)) {
         continue;
      }
      if (answered.is(BuiltinType::Unknown) || (answered.is(BuiltinType::Int) && held.is(BuiltinType::Float))) {
         answered = held;
      }
   }
   return answered;
}
