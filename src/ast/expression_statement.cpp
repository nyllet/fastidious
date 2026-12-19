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

#include <memory>
#include <string>
#include "ast/call_expr.hpp"
#include "ast/expression_node.hpp"
#include "ast/expression_statement.hpp"
#include "ast/joined_string_expr.hpp"
#include "ast/keyword_argument.hpp"
#include "ast/name_expr.hpp"
#include "ast/positional_argument.hpp"
#include "ast/print_statement_node.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"
#include <set>
#include <utility>
#include <vector>

ExpressionStatement::ExpressionStatement(const yy::location& loc, std::unique_ptr<ExpressionNode> en)
   : StatementNode(loc), myExpression(std::move(en)) {
}

namespace ir {
   ExpressionStatement::ExpressionStatement(std::unique_ptr<ExpressionNode> expression)
      : myExpression(std::move(expression)) {
   }
}

namespace ir {
   void ExpressionStatement::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void ExpressionStatement::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void ExpressionStatement::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

namespace {

   /** print()'s end or sep, or nullptr where python's default stands. */
   std::unique_ptr<ir::ExpressionNode> loweredPrintKeyword(const KeywordArgument& keyword) {
      const ExpressionNode& value = *keyword.getExpression();
      return value.getType().is(BuiltinType::None) ? nullptr : value.cloneAsIr();
   }

   /** A call to print() as a statement, or nullptr when this is not one. */
   std::unique_ptr<ir::PrintStatement> loweredPrint(const ExpressionNode* expression) {
      const auto* const call = dynamic_cast<const CallExpr*>(expression);
      if (call == nullptr) {
         return nullptr;
      }
      const auto* const callee = dynamic_cast<const NameExpr*>(call->getExpression());
      if (callee == nullptr || callee->getName() != "print") {
         return nullptr;
      }
      std::vector<std::unique_ptr<ir::ExpressionNode>> printed;
      std::unique_ptr<ir::ExpressionNode> separator;
      std::unique_ptr<ir::ExpressionNode> end;
      if (call->getArguments() != nullptr) {
         for (const auto& argument : call->getArguments()->getArguments()) {
            if (const auto* const keyword = dynamic_cast<const KeywordArgument*>(argument.get())) {
               (keyword->getKeyword() == "sep" ? separator : end) = loweredPrintKeyword(*keyword);
               continue;
            }
            //the positional wrapper carries nothing once the call is gone
            const auto* const positional = dynamic_cast<const PositionalArgument*>(argument.get());
            const ExpressionNode& one = positional == nullptr ? *argument : *positional->getArgument();
            std::unique_ptr<ir::ExpressionNode> message = loweredAsMessage(one, false);
            if (const auto* const joined = dynamic_cast<const JoinedStringExpr*>(&one);
                message == nullptr && joined != nullptr) {
               message = joined->cloneAsIrStreamed();
            }
            printed.push_back(message != nullptr ? std::move(message) : one.cloneAsIr());
         }
      }
      return std::make_unique<ir::PrintStatement>(std::move(printed), std::move(separator), std::move(end));
   }

}

std::unique_ptr<ir::StatementNode> ExpressionStatement::cloneAsIr() const {
   if (std::unique_ptr<ir::PrintStatement> print = loweredPrint(myExpression.get())) {
      return print;
   }
   return std::make_unique<ir::ExpressionStatement>(myExpression->cloneAsIr());
}

namespace ir {
   const ExpressionNode* ExpressionStatement::getExpression() const {
      return myExpression.get();
   }
}

const ExpressionNode* ExpressionStatement::getExpression() const {
   return myExpression.get();
}

namespace ir {
   std::set<std::string> ExpressionStatement::getSourceIncludes() const {
      if (myExpression == nullptr) {
         return {};
      }
      return myExpression->getSourceIncludes();
   }

   bool ExpressionStatement::isUsingCommandLineArguments() const {
      return myExpression != nullptr && myExpression->isUsingCommandLineArguments();
   }
}
