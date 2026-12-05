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

#include "ast/expression_node.hpp"
#include "ast/while_statement.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"
#include <memory>
#include <set>
#include <string>
#include <utility>

WhileStatement::WhileStatement(const yy::location& loc, std::unique_ptr<ExpressionNode> en,
                               std::unique_ptr<StatementList> sl)
   : StatementNode(loc), myExpression(std::move(en)), myStatements(std::move(sl)) {
}

namespace ir {
   WhileStatement::WhileStatement(std::unique_ptr<ExpressionNode> expression, std::unique_ptr<StatementList> statements)
      : myExpression(std::move(expression)), myStatements(std::move(statements)) {
   }
}

namespace ir {
   void WhileStatement::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void WhileStatement::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void WhileStatement::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

std::unique_ptr<ir::StatementNode> WhileStatement::cloneAsIr() const {
   return std::make_unique<ir::WhileStatement>(cloneAsIrCondition(*myExpression), myStatements->cloneAsIr());
}

namespace ir {
   const ExpressionNode* WhileStatement::getExpression() const {
      return myExpression.get();
   }
}

const ExpressionNode* WhileStatement::getExpression() const {
   return myExpression.get();
}

namespace ir {
   std::set<std::string> WhileStatement::getSourceIncludes() const {
      std::set<std::string> set0 = myExpression->getSourceIncludes();
      std::set<std::string> set1 = myStatements->getSourceIncludes();
      set0.insert(set1.begin(), set1.end());
      return set0;
   }
}

namespace ir {
   const StatementList* WhileStatement::getStatements() const {
      return myStatements.get();
   }
}

const StatementList* WhileStatement::getStatements() const {
   return myStatements.get();
}

namespace ir {
   bool WhileStatement::needsStatementTerminator() const {
      return false;
   }

   bool WhileStatement::isUsingCommandLineArguments() const {
      return (myExpression != nullptr && myExpression->isUsingCommandLineArguments())
          || (myStatements != nullptr && myStatements->isUsingCommandLineArguments());
   }
}
