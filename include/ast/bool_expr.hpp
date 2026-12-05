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

namespace ir {

   class BoolExpr final : public ir::ExpressionNode {
   public:
      explicit BoolExpr(bool);
      void accept(CodeGeneratingVisitor*) const override;
      Type getType() const override;
      bool getValue() const noexcept;

   private:
      bool value_;
   };
}

class BoolExpr final : public ExpressionNode {
public:
   BoolExpr(const yy::location& loc, bool value) : ExpressionNode(loc), value_ {value} {
   }

   [[nodiscard]] bool getValue() const noexcept {
      return value_;
   }

   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::ExpressionNode> cloneAsIr() const override;
   Type getType() const override;

private:
   bool value_;
};
