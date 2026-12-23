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

#include <optional>
#include <string>
#include <variant>
#include "ast/expression_node.hpp"

/**
 * @brief A number as the lexer read it: its value, and its c++ spelling where the
 * value alone would not give the one the author wrote, as with 0xFF.
 */
struct NumberLiteral {
   std::variant<double, int, long long> value;
   std::string spelling;
};

namespace ir {

   /**
    * @brief A number literal, which needs no header of its own.
    *
    * getSourceIncludes() is deliberately NOT overridden: the base already answers an
    * empty set, and an override repeating it is the uselessOverride cppcheck reports.
    * A **complex** literal would be the first number needing one, `<complex>` - see
    * tests/backlog/data_types/complex.py, which is what would bring it back.
    */
   class NumberExpr : public ExpressionNode {
   public:
      explicit NumberExpr(std::variant<double, int, long long> num, std::string spelling = {});
      void accept(CodeGeneratingVisitor*) const override;
      std::variant<double, int, long long> getNumber() const;
      /// The value as a whole number, or nothing when the literal is a float.
      std::optional<long long> wholeNumber() const;
      Type getType() const override;

      /// How the literal is written in c++, or empty for the value's own shortest text.
      const std::string& getSpelling() const;

   private:
      std::variant<double, int, long long> myNumber;
      std::string mySpelling;
   };

}

class NumberExpr : public ExpressionNode {
public:
   NumberExpr(const yy::location&, std::variant<double, int, long long>, std::string spelling = {});
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::ExpressionNode> cloneAsIr() const override;
   std::variant<double, int, long long> getNumber() const;
   const std::string& getSpelling() const;
   /// The value as a whole number, or nothing when the literal is a float.
   std::optional<long long> wholeNumber() const;
   Type getType() const override;

private:
   std::variant<double, int, long long> myNumber;
   std::string mySpelling;
};
