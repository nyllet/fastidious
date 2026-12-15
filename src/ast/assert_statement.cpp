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

#include "ast/assert_statement.hpp"
#include "ast/binary_expr.hpp"
#include "ast/bool_expr.hpp"
#include "ast/expression_node.hpp"
#include "ast/name_expr.hpp"
#include "ast/number_expr.hpp"
#include "ast/string_expr.hpp"
#include "ast/unary_expr.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "symbol.hpp"
#include "type_inference_visitor.hpp"
#include <memory>
#include <set>
#include <string>
#include <utility>

namespace {

   /** Whether c++ can work this operation out while compiling, given operands it can. */
   bool foldsWhileCompiling(const BinaryExpr& binary) {
      switch (binary.getOperation()) {
         case BinaryOperation::And:
         case BinaryOperation::Or:
         case BinaryOperation::EqEqual:
         case BinaryOperation::NotEqual:
         case BinaryOperation::Less:
         case BinaryOperation::LessEqual:
         case BinaryOperation::Greater:
         case BinaryOperation::GreaterEqual:
         case BinaryOperation::Minus:
         case BinaryOperation::Star:
            return true;
         case BinaryOperation::Plus:
            //two strs added make a std::string
            return !binary.getType().is(BuiltinType::Str);
         default:
            //a repetition, a power, 'in' and 'is' are lowered to calls, and '/' to a
            //conversion first
            return false;
      }
   }

   /**
    * @brief Whether the value is known while the program compiles.
    *
    * Made only of what is written out and of names declared constexpr, which is the
    * one thing a static_assert may read.
    */
   bool knownWhileCompiling(const ExpressionNode* value) {
      if (dynamic_cast<const NumberExpr*>(value) != nullptr || dynamic_cast<const BoolExpr*>(value) != nullptr
          || dynamic_cast<const StringExpr*>(value) != nullptr) {
         return true;
      }
      if (const auto* const name = dynamic_cast<const NameExpr*>(value); name != nullptr) {
         return name->getSubscript() == nullptr && name->getSymbol() != nullptr
             && name->getSymbol()->isCompileTimeConstant();
      }
      if (const auto* const unary = dynamic_cast<const UnaryExpr*>(value); unary != nullptr) {
         return knownWhileCompiling(unary->getExpression());
      }
      if (const auto* const binary = dynamic_cast<const BinaryExpr*>(value); binary != nullptr) {
         return !binary->isRepetition() && foldsWhileCompiling(*binary)
             && knownWhileCompiling(binary->getLeftExpression()) && knownWhileCompiling(binary->getRightExpression());
      }
      return false;
   }

}

AssertStatement::AssertStatement(const yy::location& loc, std::unique_ptr<ExpressionNode> condition,
                                 std::unique_ptr<ExpressionNode> message)
   : StatementNode(loc), myCondition(std::move(condition)), myMessage(std::move(message)) {
}

void AssertStatement::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void AssertStatement::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

std::unique_ptr<ir::StatementNode> AssertStatement::cloneAsIr() const {
   return std::make_unique<ir::AssertStatement>(cloneAsIrCondition(*myCondition),
                                                myMessage == nullptr ? nullptr : myMessage->cloneAsIr(), isStatic());
}

const ExpressionNode* AssertStatement::getCondition() const {
   return myCondition.get();
}

const ExpressionNode* AssertStatement::getMessage() const {
   return myMessage.get();
}

bool AssertStatement::isStatic() const {
   return knownWhileCompiling(myCondition.get());
}

namespace ir {
   AssertStatement::AssertStatement(std::unique_ptr<ExpressionNode> condition, std::unique_ptr<ExpressionNode> message,
                                    bool isStatic)
      : myCondition(std::move(condition)), myMessage(std::move(message)), myIsStatic(isStatic) {
   }

   void AssertStatement::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }

   const ExpressionNode* AssertStatement::getCondition() const {
      return myCondition.get();
   }

   const ExpressionNode* AssertStatement::getMessage() const {
      return myMessage.get();
   }

   bool AssertStatement::isStatic() const {
      return myIsStatic;
   }

   std::set<std::string> AssertStatement::getSourceIncludes() const {
      std::set<std::string> retval = myCondition->getSourceIncludes();
      if (!myIsStatic) {
         retval.insert("<cassert>");
      }
      return retval;
   }

   bool AssertStatement::isUsingCommandLineArguments() const {
      return myCondition->isUsingCommandLineArguments();
   }
}
