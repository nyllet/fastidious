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

#include "ast/bool_expr.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"
#include <memory>

namespace ir {

   //cppcheck 2.22 reports uninitMemberVar here although the initialiser list below is
   //complete. It is a false positive from this file declaring **two classes of the same
   //name** - the ir:: one and the python-facing one, which is this project's design -
   //and it confuses cppcheck's symbol database. 2.21 did not report it and the sources
   //had not changed; reproduced in 25 lines of code owing nothing to fastidious, two
   //same-named classes in different namespaces with both constructors complete.
   //
   //**The suppression is broader than the bug.** cppcheck 2.22 ignores symbolName= for
   //this check - measured - so there is no way to silence the false positive without
   //also silencing a member this constructor really did forget. What still covers that
   //is valgrind, which tools/pre-commit.sh runs over every transpile: an indeterminate
   //read is undefined behaviour and memcheck reports it. Remove this when cppcheck is
   //fixed, and check the warning really has gone rather than assuming.
   // cppcheck-suppress uninitMemberVar
   BoolExpr::BoolExpr(bool value) : value_(value) {
   }

}

namespace ir {
   void BoolExpr::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void BoolExpr::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void BoolExpr::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

std::unique_ptr<ir::ExpressionNode> BoolExpr::cloneAsIr() const {
   return std::make_unique<ir::BoolExpr>(value_);
}

namespace ir {
   Type BoolExpr::getType() const {
      return BuiltinType::Bool;
   }
}

Type BoolExpr::getType() const {
   return BuiltinType::Bool;
}

namespace ir {
   bool BoolExpr::getValue() const noexcept {
      return value_;
   }
}
