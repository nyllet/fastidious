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

#include "ast/joined_string_expr.hpp"
#include "ast/expression_node.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"
#include <memory>
#include <set>
#include <string>
#include <utility>

JoinedStringExpr::JoinedStringExpr(const yy::location& loc, std::unique_ptr<FstringMiddleList> fml)
   : ExpressionNode(loc), myMiddleList(std::move(fml)) {
}

namespace ir {
   void JoinedStringExpr::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void JoinedStringExpr::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void JoinedStringExpr::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

namespace ir {

   void JoinedStringExpr::append(std::unique_ptr<FstringMiddleNode> fmn) {
      myMiddleList->append(std::move(fmn));
   }

}

std::unique_ptr<ir::ExpressionNode> JoinedStringExpr::cloneAsIrStreamed() const {
   std::unique_ptr<ir::JoinedStringExpr> res = std::make_unique<ir::JoinedStringExpr>();
   for (const auto& i : *myMiddleList) {
      res->append(i->cloneAsIr(true));
   }
   return res;
}

std::unique_ptr<ir::ExpressionNode> JoinedStringExpr::cloneAsIr() const {
   std::unique_ptr<ir::JoinedStringExpr> res = std::make_unique<ir::JoinedStringExpr>();
   for (const auto& i : *myMiddleList) {
      res->append(i->cloneAsIr());
   }
   return res;
}

namespace ir {
   const FstringMiddleList* JoinedStringExpr::getMiddleList() const {
      return myMiddleList.get();
   }
}

const FstringMiddleList* JoinedStringExpr::getMiddleList() const {
   return myMiddleList.get();
}

namespace ir {
   std::set<std::string> JoinedStringExpr::getSourceIncludes() const {
      return myMiddleList->getSourceIncludes();
   }

   bool JoinedStringExpr::isUsingCommandLineArguments() const {
      return myMiddleList != nullptr && myMiddleList->isUsingCommandLineArguments();
   }
}

namespace ir {
   Type JoinedStringExpr::getType() const {
      return BuiltinType::Str;
   }
}

Type JoinedStringExpr::getType() const {
   return BuiltinType::Str;
}
