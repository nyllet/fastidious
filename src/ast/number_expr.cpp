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

#include "ast/number_expr.hpp"
#include "ast/expression_node.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>

NumberExpr::NumberExpr(const yy::location& loc, std::variant<double, int, long long> num, std::string spelling)
   : ExpressionNode(loc), myNumber(num), mySpelling(std::move(spelling)) {
}

namespace ir {
   NumberExpr::NumberExpr(std::variant<double, int, long long> num, std::string spelling)
      : myNumber(num), mySpelling(std::move(spelling)) {
   }

   const std::string& NumberExpr::getSpelling() const {
      return mySpelling;
   }
}

namespace ir {
   void NumberExpr::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void NumberExpr::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void NumberExpr::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

namespace ir {
   std::variant<double, int, long long> NumberExpr::getNumber() const {
      return myNumber;
   }
}

std::variant<double, int, long long> NumberExpr::getNumber() const {
   return myNumber;
}

const std::string& NumberExpr::getSpelling() const {
   return mySpelling;
}

std::unique_ptr<ir::ExpressionNode> NumberExpr::cloneAsIr() const {
   return std::make_unique<ir::NumberExpr>(myNumber, mySpelling);
}

std::optional<long long> NumberExpr::wholeNumber() const {
   if (std::holds_alternative<int>(myNumber)) {
      return std::get<int>(myNumber);
   }
   if (std::holds_alternative<long long>(myNumber)) {
      return std::get<long long>(myNumber);
   }
   return std::nullopt;
}

Type NumberExpr::getType() const {
   if (std::holds_alternative<double>(myNumber)) {
      return BuiltinType::Float;
   } else if (std::holds_alternative<int>(myNumber)) {
      return BuiltinType::Int;
   } else if (std::holds_alternative<long long>(myNumber)) {
      //the lexer reaches for this one only where an int will not hold the value, and
      //the spelling has to travel with it: narrowing it back declares another number
      return Type::named(BuiltinType::Int, "long long");
   }
   throw std::logic_error("not yet implemented");
}

namespace ir {
   std::optional<long long> NumberExpr::wholeNumber() const {
      if (std::holds_alternative<int>(myNumber)) {
         return std::get<int>(myNumber);
      }
      if (std::holds_alternative<long long>(myNumber)) {
         return std::get<long long>(myNumber);
      }
      return std::nullopt;
   }

   Type NumberExpr::getType() const {
      if (std::holds_alternative<double>(myNumber)) {
         return BuiltinType::Float;
      } else if (std::holds_alternative<int>(myNumber)) {
         return BuiltinType::Int;
      } else if (std::holds_alternative<long long>(myNumber)) {
         return Type::named(BuiltinType::Int, "long long");
      }
      throw std::logic_error("not yet implemented");
   }
}
