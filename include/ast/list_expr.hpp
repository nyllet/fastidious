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
#include "builtin_types.hpp"
#include "ast/expression_list.hpp"
#include "ast/expression_node.hpp"

namespace ir {

   class ListExpr : public ExpressionNode {
   public:
      //the element type is decided while lowering and carried, not worked out again
      //from the lowered elements: a declaration may ask for a list of float where every
      //element is written as a whole number, and nothing here could ask what was declared
      ListExpr(std::unique_ptr<ir::ExpressionList>, Type elementType);
      void accept(CodeGeneratingVisitor*) const override;
      ExpressionList* getElements() const;
      Type getElementType() const;
      std::set<std::string> getSourceIncludes() const override;
      bool isUsingCommandLineArguments() const override;
      Type getType() const override;
      /** Written as the braces of an initializer list alone, as std::min({a, b}) takes. */
      void writeAsAnInitializerList();
      bool isAnInitializerList() const;

   private:
      std::unique_ptr<ir::ExpressionList> elements_;
      Type elementType_;
      bool initializerList_ {false};
   };
}

class ListExpr : public ExpressionNode {
public:
   ListExpr() = delete;
   explicit ListExpr(const yy::location& loc) : ExpressionNode(loc), elements_ {std::make_unique<ExpressionList>()} {
   }
   ListExpr(const yy::location& loc, std::unique_ptr<ExpressionList> elements)
      : ExpressionNode(loc), elements_ {std::move(elements)} {
   }
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::ExpressionNode> cloneAsIr() const override;
   ExpressionList* getElements() const;
   Type getElementType() const;
   /** What a declaration says this holds. @see noteDeclaredContainer */
   void noteDeclaredType(const Type& declared) const;

   Type getType() const override;

private:
   std::unique_ptr<ExpressionList> elements_;
   //What a declaration asked this literal to hold, where one asked. Written by the
   //pass that compares a value against the type it was declared to have, which is the
   //only place both are known, and read by cloneAsIr alone - getType() still answers
   //what the ELEMENTS say, or the check that compares the two would compare a type
   //against itself.
   mutable Type declaredType_;
};
