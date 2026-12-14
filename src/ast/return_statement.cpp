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

#include "ast/call_expr.hpp"
#include "ast/expression_node.hpp"
#include "ast/expression_statement.hpp"
#include "ast/return_statement.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"
#include <memory>
#include <set>
#include <string>
#include <utility>

ReturnStatement::ReturnStatement(const yy::location& loc, std::unique_ptr<ExpressionNode> en)
   : StatementNode(loc), myExpression(std::move(en)) {
}

namespace ir {
   ReturnStatement::ReturnStatement(std::unique_ptr<ExpressionNode> expression) : myExpression(std::move(expression)) {
   }
}

namespace ir {
   void ReturnStatement::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void ReturnStatement::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void ReturnStatement::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

std::unique_ptr<ir::StatementNode> ReturnStatement::cloneAsIr() const {
   //sys.exit never comes back, so the 'return' in front of it has nothing to carry.
   //Lowered as the statement it is, it takes the path that already spells one: a
   //bare return inside main, where main's answer IS the exit code, and std::exit
   //anywhere else
   if (callsSysExit(myExpression.get())) {
      return std::make_unique<ir::ExpressionStatement>(myExpression->cloneAsIr());
   }
   if (myExpression == nullptr) {
      return std::make_unique<ir::ReturnStatement>(nullptr);
   }
   return std::make_unique<ir::ReturnStatement>(isACharacter(*myExpression) ? loweredAsAString(*myExpression)
                                                                            : myExpression->cloneAsIr());
}

namespace ir {
   /**
    * The returned expression's headers. Without this a 'return line.strip()' lost
    * fastidious/str.hpp entirely - the statement held the expression and answered
    * nothing about it, so nothing downstream could see what it needed.
    */
   std::set<std::string> ReturnStatement::getSourceIncludes() const {
      return myExpression == nullptr ? std::set<std::string>() : myExpression->getSourceIncludes();
   }

   bool ReturnStatement::isUsingCommandLineArguments() const {
      return myExpression != nullptr && myExpression->isUsingCommandLineArguments();
   }

   const ExpressionNode* ReturnStatement::getExpression() const {
      return myExpression.get();
   }
}

const ExpressionNode* ReturnStatement::getExpression() const {
   return myExpression.get();
}

YieldStatement::YieldStatement(const yy::location& loc, std::unique_ptr<ExpressionNode> en)
   : StatementNode(loc), myExpression(std::move(en)) {
}

void YieldStatement::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void YieldStatement::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

std::unique_ptr<ir::StatementNode> YieldStatement::cloneAsIr() const {
   return std::make_unique<ir::YieldStatement>(isACharacter(*myExpression) ? loweredAsAString(*myExpression)
                                                                           : myExpression->cloneAsIr());
}

const ExpressionNode* YieldStatement::getExpression() const {
   return myExpression.get();
}

namespace ir {
   YieldStatement::YieldStatement(std::unique_ptr<ExpressionNode> expression) : myExpression(std::move(expression)) {
   }

   void YieldStatement::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }

   std::set<std::string> YieldStatement::getSourceIncludes() const {
      return myExpression->getSourceIncludes();
   }

   bool YieldStatement::isUsingCommandLineArguments() const {
      return myExpression->isUsingCommandLineArguments();
   }

   const ExpressionNode* YieldStatement::getExpression() const {
      return myExpression.get();
   }
}
