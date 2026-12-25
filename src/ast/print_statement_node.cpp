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

#include "ast/argument_list_node.hpp"
#include "ast/binary_expr.hpp"
#include "ast/call_expr.hpp"
#include "ast/name_expr.hpp"
#include "ast/print_statement_node.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include <algorithm>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace ir {

   PrintStatement::PrintStatement(std::vector<std::unique_ptr<ExpressionNode>> expressions,
                                  std::unique_ptr<ExpressionNode> separator, std::unique_ptr<ExpressionNode> end)
      : myExpressions(std::move(expressions)), mySeparator(std::move(separator)), myEnd(std::move(end)) {
   }

   void PrintStatement::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }

   const std::vector<std::unique_ptr<ExpressionNode>>& PrintStatement::getExpressions() const {
      return myExpressions;
   }

   const ExpressionNode* PrintStatement::getSeparator() const {
      return mySeparator.get();
   }

   const ExpressionNode* PrintStatement::getEnd() const {
      return myEnd.get();
   }

   /**
    * What a printed expression needs, following the same descent writeExpression makes:
    * a str wrapped so it could be stored is streamed as it stands, so the std::string
    * it would have been copied into is never written and its header never needed.
    */
   std::set<std::string> streamedIncludesOf(const ir::ExpressionNode* expression) {
      const auto* const binary = dynamic_cast<const ir::BinaryExpr*>(expression);
      if (binary != nullptr && binary->getOperation() == BinaryOperation::Plus
          && binary->getType().is(BuiltinType::Str)) {
         std::set<std::string> retval = streamedIncludesOf(binary->getLeftExpression());
         const std::set<std::string> right = streamedIncludesOf(binary->getRightExpression());
         retval.insert(right.begin(), right.end());
         return retval;
      }
      const auto* const owning = dynamic_cast<const ir::CallExpr*>(expression);
      if (owning != nullptr && owning->ownsACopy() && owning->getArguments() != nullptr
          && !owning->getArguments()->getArguments().empty()) {
         return streamedIncludesOf(owning->getArguments()->getArguments().back().get());
      }
      return expression->getSourceIncludes();
   }

   std::set<std::string> PrintStatement::getSourceIncludes() const {
      std::set<std::string> retval {"<iostream>"};
      for (const auto& i : myExpressions) {
         const std::set<std::string> tmp = streamedIncludesOf(i.get());
         retval.insert(tmp.begin(), tmp.end());
         const Type printed = i->getType();
         const Type type = printed.is(BuiltinType::Optional) ? printed.getValueType() : printed;
         //an element read out of a dict arrives typed as the dict, a subscript
         //answering the container's type - so what is printed is really whatever the
         //dict holds, and format.hpp is what prints that. tests/backlog/README.md
         //carries the typing itself
         const auto* const subscripted = dynamic_cast<const ir::NameExpr*>(i.get());
         const bool isAnElement = subscripted != nullptr && subscripted->getSubscript() != nullptr;
         if (needsTheFormatHeader(type) || (type.is(BuiltinType::Dict) && isAnElement)) {
            retval.insert("\"fastidious/format.hpp\"");
         } else if (type.is(BuiltinType::Dict)) {
            //its to_string is the dict's own, which an attribute's header only reaches
            retval.insert("\"fastidious/dict.hpp\"");
         } else if (type.is(BuiltinType::Float)) {
            retval.insert("<format>"); //a float the author named keeps c++'s spelling
         }
      }
      for (const ExpressionNode* const around : {mySeparator.get(), myEnd.get()}) {
         if (around != nullptr) {
            const std::set<std::string> tmp = streamedIncludesOf(around);
            retval.insert(tmp.begin(), tmp.end());
         }
      }
      return retval;
   }

   //len(sys.argv) is lowered to the bare name 'argc', and main() only declares it when
   //something in its body asks for it - so every statement between that name and the
   //function signature has to pass the question up. A statement node that forgets is
   //not wrong until someone writes len(sys.argv) inside it, which is how such an
   //omission stays invisible - assume any new statement node needs this override.
   bool PrintStatement::isUsingCommandLineArguments() const {
      const auto uses = [](const ExpressionNode* expression) {
         return expression != nullptr && expression->isUsingCommandLineArguments();
      };
      return std::ranges::any_of(myExpressions, [&uses](const auto& expression) { return uses(expression.get()); })
          || uses(mySeparator.get()) || uses(myEnd.get());
   }
}
