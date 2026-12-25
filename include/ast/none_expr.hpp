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

#include "ast/expression_node.hpp"
#include <set>
#include <string>

namespace ir {

   class NoneExpr final : public ExpressionNode {
   public:
      NoneExpr() = default;
      void accept(CodeGeneratingVisitor*) const override;
      /** It is written as std::nullopt, everywhere else a None has been refused or dropped. */
      std::set<std::string> getSourceIncludes() const override;
      Type getType() const override;
   };

}

class NoneExpr final : public ExpressionNode {
public:
   explicit NoneExpr(const yy::location& loc) : ExpressionNode(loc) {
   }
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::ExpressionNode> cloneAsIr() const override;
   Type getType() const override;
};
