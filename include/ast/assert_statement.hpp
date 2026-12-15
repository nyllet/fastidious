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

#include <memory>
#include <set>
#include <string>
#include "ast/expression_node.hpp"
#include "ast/statement_node.hpp"

namespace ir {

   /** A static_assert where the condition is known while compiling, and an assert from <cassert> otherwise. */
   class AssertStatement : public StatementNode {
   public:
      AssertStatement(std::unique_ptr<ExpressionNode> condition, std::unique_ptr<ExpressionNode> message,
                      bool isStatic);
      void accept(CodeGeneratingVisitor*) const override;
      const ExpressionNode* getCondition() const;
      const ExpressionNode* getMessage() const;
      bool isStatic() const;
      std::set<std::string> getSourceIncludes() const override;
      bool isUsingCommandLineArguments() const override;

   private:
      std::unique_ptr<ExpressionNode> myCondition;
      std::unique_ptr<ExpressionNode> myMessage;
      bool myIsStatic;
   };

}

class AssertStatement : public StatementNode {
public:
   AssertStatement(const yy::location&, std::unique_ptr<ExpressionNode> condition,
                   std::unique_ptr<ExpressionNode> message);
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::StatementNode> cloneAsIr() const override;
   const ExpressionNode* getCondition() const;
   /** The message given after the comma, or nullptr. */
   const ExpressionNode* getMessage() const;
   /** Whether the condition can be checked while the program compiles. */
   bool isStatic() const;

private:
   std::unique_ptr<ExpressionNode> myCondition;
   std::unique_ptr<ExpressionNode> myMessage;
};
