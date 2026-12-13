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

   /**
    * @brief A string literal, which needs no header of its own.
    *
    * It is written between bare quotes, so the generated code holds a const char* and
    * `<string>` is not required. getSourceIncludes() is deliberately not overridden -
    * the base already answers an empty set. If a literal ever became a std::string or
    * a std::string_view, this is where that would change.
    */
   class StringExpr : public ExpressionNode {
   public:
      explicit StringExpr(std::string str);
      void accept(CodeGeneratingVisitor*) const override;
      const std::string& getString() const;
      Type getType() const override;
      /** Whether this is written as a char literal, between single quotes. */
      bool isACharacter() const;
      void setIsACharacter();

   private:
      std::string myString;
      bool myIsACharacter {false};
   };

}

class StringExpr : public ExpressionNode {
public:
   StringExpr(const yy::location&, const std::string&);
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::ExpressionNode> cloneAsIr() const override;
   const std::string& getString() const;
   Type getType() const override;

private:
   std::string myString;
};
