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

#include "ast/string_expr.hpp"
#include "ast/expression_node.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"
#include <memory>
#include <string>
#include <utility>

StringExpr::StringExpr(const yy::location& loc, const std::string& str) : ExpressionNode(loc), myString(str) {
}

namespace ir {
   StringExpr::StringExpr(std::string str) : myString(std::move(str)) {
   }
}

namespace ir {
   void StringExpr::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void StringExpr::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void StringExpr::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

namespace ir {
   const std::string& StringExpr::getString() const {
      return myString;
   }

   bool StringExpr::isACharacter() const {
      return myIsACharacter;
   }

   void StringExpr::setIsACharacter() {
      myIsACharacter = true;
   }
}

const std::string& StringExpr::getString() const {
   return myString;
}

std::unique_ptr<ir::ExpressionNode> StringExpr::cloneAsIr() const {
   return std::make_unique<ir::StringExpr>(myString);
}

Type StringExpr::getType() const {
   return BuiltinType::Str;
}

namespace ir {
   Type StringExpr::getType() const {
      return BuiltinType::Str;
   }
}
