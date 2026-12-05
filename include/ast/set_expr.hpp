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
#include <vector>
#include "ast/expression_list.hpp"
#include "ast/expression_node.hpp"

namespace ir {

   class SetExpr : public ExpressionNode {
   public:
      //the element type is carried rather than worked out again from the lowered
      //elements, for the reason ir::ListExpr gives
      SetExpr(std::unique_ptr<ir::ExpressionList> elements, Type elementType);
      void accept(CodeGeneratingVisitor*) const override;
      Type getElementType() const;
      ExpressionList* getElements() const;
      std::set<std::string> getSourceIncludes() const override;
      bool isUsingCommandLineArguments() const override;
      Type getType() const override;

   private:
      std::unique_ptr<ir::ExpressionList> elements_;
      Type elementType_;
   };

}

class SetExpr : public ExpressionNode {
public:
   SetExpr() = delete;
   explicit SetExpr(const yy::location& loc) : ExpressionNode(loc), elements_ {std::make_unique<ExpressionList>()} {};

   SetExpr(const yy::location& loc, std::unique_ptr<ExpressionList> elements)
      : ExpressionNode(loc), elements_ {std::move(elements)} {
   }
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::ExpressionNode> cloneAsIr() const override;
   ExpressionList* getElements() const;
   /** What a declaration says this holds. @see noteDeclaredContainer */
   void noteDeclaredType(const Type& declared) const;
   Type getType() const override;

private:
   std::unique_ptr<ExpressionList> elements_;
   //see ListExpr: written by the pass that knows what was declared, read by cloneAsIr
   mutable Type declaredType_;
};
