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

#include <cassert>
#include "ast/binary_expr.hpp"
#include "ast/expression_node.hpp"
#include "ast/if_statement.hpp"
#include "ast/member_access_expr.hpp"
#include "ast/name_expr.hpp"
#include "ast/string_expr.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"
#include <memory>
#include <set>
#include <string>
#include <utility>

IfStatement::IfStatement(const yy::location& loc, std::unique_ptr<ExpressionNode> en, std::unique_ptr<StatementList> th)
   : StatementNode(loc), myExpression(std::move(en)), thenStatements(std::move(th)), elseStatements(nullptr) {
   assert(myExpression != nullptr && "IfStatement created without condition");
   assert(thenStatements != nullptr && "IfStatement created without then statements");
}

IfStatement::IfStatement(const yy::location& loc, std::unique_ptr<ExpressionNode> en, std::unique_ptr<StatementList> th,
                         std::unique_ptr<StatementList> el)
   : StatementNode(loc), myExpression(std::move(en)), thenStatements(std::move(th)), elseStatements(std::move(el)) {
   assert(myExpression != nullptr && "IfStatement created without condition");
   assert(thenStatements != nullptr && "IfStatement created without then statements");
}

IfStatement::IfStatement(const yy::location& loc, std::unique_ptr<ExpressionNode> en, std::unique_ptr<StatementList> th,
                         std::unique_ptr<IfStatement> elif)
   : StatementNode(loc), myExpression(std::move(en)), thenStatements(std::move(th)), elseStatements(nullptr),
     myElseIf(std::move(elif)) {
   assert(myExpression != nullptr && "IfStatement created without condition");
   assert(thenStatements != nullptr && "IfStatement created without then statements");
   assert(myElseIf != nullptr && "IfStatement created with an empty elif");
}

namespace ir {
   IfStatement::IfStatement(std::unique_ptr<ExpressionNode> expression, std::unique_ptr<StatementList> th)
      : myExpression(std::move(expression)), thenStatements(std::move(th)), elseStatements(nullptr) {
   }

   IfStatement::IfStatement(std::unique_ptr<ExpressionNode> expression, std::unique_ptr<StatementList> th,
                            std::unique_ptr<IfStatement> elif)
      : myExpression(std::move(expression)), thenStatements(std::move(th)), elseStatements(nullptr),
        myElseIf(std::move(elif)) {
   }

   IfStatement::IfStatement(std::unique_ptr<ExpressionNode> expression, std::unique_ptr<StatementList> th,
                            std::unique_ptr<StatementList> el)
      : myExpression(std::move(expression)), thenStatements(std::move(th)), elseStatements(std::move(el)) {
   }
}

namespace ir {
   void IfStatement::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void IfStatement::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void IfStatement::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

std::unique_ptr<ir::StatementNode> IfStatement::cloneAsIr() const {
   if (myElseIf != nullptr) {
      //an elif is another if where the else would be, all the way down the chain
      std::unique_ptr<ir::StatementNode> lowered = myElseIf->cloneAsIr();
      //an elif is a child of this if rather than a member of a statement list, so the
      //generic comment copying in StatementList::cloneAsIr never reaches it
      lowered->setComment(myElseIf->getComment());
      std::unique_ptr<ir::IfStatement> elif (dynamic_cast<ir::IfStatement*>(lowered.release()));
      return std::make_unique<ir::IfStatement>(cloneAsIrCondition(*myExpression), thenStatements->cloneAsIr(),
                                               std::move(elif));
   }
   if (elseStatements != nullptr) {
      return std::make_unique<ir::IfStatement>(cloneAsIrCondition(*myExpression), thenStatements->cloneAsIr(),
                                               elseStatements->cloneAsIr());
   }
   return std::make_unique<ir::IfStatement>(cloneAsIrCondition(*myExpression), thenStatements->cloneAsIr());
}

namespace ir {
   const IfStatement* IfStatement::getElseIf() const {
      return myElseIf.get();
   }
}

const IfStatement* IfStatement::getElseIf() const {
   return myElseIf.get();
}

namespace ir {
   const StatementList* IfStatement::getElseStatements() const {
      return elseStatements.get();
   }
}

const StatementList* IfStatement::getElseStatements() const {
   return elseStatements.get();
}

namespace ir {
   const ExpressionNode* IfStatement::getExpression() const {
      return myExpression.get();
   }
}

const ExpressionNode* IfStatement::getExpression() const {
   return myExpression.get();
}

namespace ir {
   std::set<std::string> IfStatement::getSourceIncludes() const {
      std::set<std::string> set0 = myExpression->getSourceIncludes();
      //the main guard is main's body, where a 'sys.exit' is a bare return - the same
      //reason the function of that name drops the header
      std::set<std::string> set1
         = isMain() ? withoutTheExitHeader(thenStatements->getSourceIncludes()) : thenStatements->getSourceIncludes();
      set0.insert(set1.begin(), set1.end());
      if (elseStatements) {
         std::set<std::string> set2 = elseStatements->getSourceIncludes();
         set0.insert(set2.begin(), set2.end());
      }
      if (myElseIf) {
         std::set<std::string> set3 = myElseIf->getSourceIncludes();
         set0.insert(set3.begin(), set3.end());
      }
      return set0;
   }
}

namespace ir {
   const StatementList* IfStatement::getThenStatements() const {
      return thenStatements.get();
   }
}

const StatementList* IfStatement::getThenStatements() const {
   return thenStatements.get();
}

namespace ir {
   bool IfStatement::isMain() const {
      if (dynamic_cast<const BinaryExpr*>(myExpression.get()) != nullptr) {
         const BinaryExpr* myCondition = dynamic_cast<const BinaryExpr*>(myExpression.get());
         if (myCondition->getOperation() != BinaryOperation::EqEqual) {
            return false;
         }
         if (dynamic_cast<const NameExpr*>(myCondition->getLeftExpression()) != nullptr
             && dynamic_cast<const StringExpr*>(myCondition->getRightExpression()) != nullptr) {
            return dynamic_cast<const NameExpr*>(myCondition->getLeftExpression())->getName() == "__name__"
                && dynamic_cast<const StringExpr*>(myCondition->getRightExpression())->getString() == "__main__";
         }
         if (dynamic_cast<const NameExpr*>(myCondition->getRightExpression()) != nullptr
             && dynamic_cast<const StringExpr*>(myCondition->getLeftExpression()) != nullptr) {
            return dynamic_cast<const NameExpr*>(myCondition->getRightExpression())->getName() == "__name__"
                && dynamic_cast<const StringExpr*>(myCondition->getLeftExpression())->getString() == "__main__";
         }
      }
      return false;
   }
}

bool IfStatement::isMain() const {
   if (dynamic_cast<const BinaryExpr*>(myExpression.get()) != nullptr) {
      const BinaryExpr* myCondition = dynamic_cast<const BinaryExpr*>(myExpression.get());
      if (myCondition->getOperation() != BinaryOperation::EqEqual) {
         return false;
      }
      if (dynamic_cast<const NameExpr*>(myCondition->getLeftExpression()) != nullptr
          && dynamic_cast<const StringExpr*>(myCondition->getRightExpression()) != nullptr) {
         return dynamic_cast<const NameExpr*>(myCondition->getLeftExpression())->getName() == "__name__"
             && dynamic_cast<const StringExpr*>(myCondition->getRightExpression())->getString() == "__main__";
      }
      if (dynamic_cast<const NameExpr*>(myCondition->getRightExpression()) != nullptr
          && dynamic_cast<const StringExpr*>(myCondition->getLeftExpression()) != nullptr) {
         return dynamic_cast<const NameExpr*>(myCondition->getRightExpression())->getName() == "__name__"
             && dynamic_cast<const StringExpr*>(myCondition->getLeftExpression())->getString() == "__main__";
      }
   }
   return false;
}

namespace ir {
   bool IfStatement::isUsingCommandLineArguments() const {
      return myExpression->isUsingCommandLineArguments() || thenStatements->isUsingCommandLineArguments()
          || (elseStatements != nullptr && elseStatements->isUsingCommandLineArguments())
          || (myElseIf != nullptr && myElseIf->isUsingCommandLineArguments());
   }
}

namespace ir {
   bool IfStatement::needsStatementTerminator() const {
      return false;
   }
}
