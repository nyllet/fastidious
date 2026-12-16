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
#include "ast/call_expr.hpp"
#include "ast/expression_node.hpp"
#include "ast/expression_statement.hpp"
#include "ast/joined_string_expr.hpp"
#include "ast/name_expr.hpp"
#include "ast/positional_argument.hpp"
#include "ast/print_statement_node.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"
#include <optional>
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

   /**
    * The arguments of a call to print(), or nullopt when this is not a print.
    */
   std::optional<std::vector<std::unique_ptr<ir::ExpressionNode>>> loweredPrintArguments(
      const ExpressionNode* expression) {
      const auto* const call = dynamic_cast<const CallExpr*>(expression);
      if (call == nullptr || !call->getMethodName().empty()) {
         return std::nullopt;
      }
      const auto* const callee = dynamic_cast<const NameExpr*>(call->getExpression());
      if (callee == nullptr || callee->getName() != "print") {
         return std::nullopt;
      }
      std::vector<std::unique_ptr<ir::ExpressionNode>> retval;
      if (call->getArguments() != nullptr) {
         for (const auto& argument : call->getArguments()->getArguments()) {
            //the positional wrapper carries nothing once the call is gone
            const auto* const positional = dynamic_cast<const PositionalArgument*>(argument.get());
            const ExpressionNode& printed = positional == nullptr ? *argument : *positional->getArgument();
            std::unique_ptr<ir::ExpressionNode> message = loweredAsMessage(printed, false);
            if (const auto* const joined = dynamic_cast<const JoinedStringExpr*>(&printed);
                message == nullptr && joined != nullptr) {
               message = joined->cloneAsIrStreamed();
            }
            retval.push_back(message != nullptr ? std::move(message) : printed.cloneAsIr());
         }
      }
      return retval;
   }

}

std::unique_ptr<ir::StatementNode> ExpressionStatement::cloneAsIr() const {
   std::optional<std::vector<std::unique_ptr<ir::ExpressionNode>>> printArguments
      = loweredPrintArguments(myExpression.get());
   if (printArguments.has_value()) {
      return std::make_unique<ir::PrintStatement>(std::move(printArguments).value());
   }
   if (std::unique_ptr<ir::ExpressionNode> dropped = loweredDiscardedPop(myExpression.get()); dropped != nullptr) {
      return std::make_unique<ir::ExpressionStatement>(std::move(dropped));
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
