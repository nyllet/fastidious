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

#include <algorithm>
#include "ast/expression_node.hpp"
#include "ast/try_statement.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "symbol_table.hpp"
#include "type_inference_visitor.hpp"
#include <iterator>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

RaiseStatement::RaiseStatement(const yy::location& loc, std::unique_ptr<ExpressionNode> raised)
   : StatementNode(loc), myRaised(std::move(raised)) {
}

void RaiseStatement::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void RaiseStatement::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

std::unique_ptr<ir::StatementNode> RaiseStatement::cloneAsIr() const {
   return std::make_unique<ir::RaiseStatement>(myRaised->cloneAsIr());
}

const ExpressionNode* RaiseStatement::getRaised() const {
   return myRaised.get();
}

namespace ir {
   RaiseStatement::RaiseStatement(std::unique_ptr<ExpressionNode> raised) : myRaised(std::move(raised)) {
   }

   void RaiseStatement::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }

   const ExpressionNode* RaiseStatement::getRaised() const {
      return myRaised.get();
   }

   std::set<std::string> RaiseStatement::getSourceIncludes() const {
      return myRaised->getSourceIncludes();
   }

   bool RaiseStatement::isUsingCommandLineArguments() const {
      return myRaised->isUsingCommandLineArguments();
   }
}

ExceptClause::ExceptClause(const yy::location& loc, std::string className, std::string variable,
                           std::unique_ptr<StatementList> statements)
   : myLocation(loc), myClassName(std::move(className)), myVariable(std::move(variable)),
     myStatements(std::move(statements)) {
   //the object caught belongs to the handler alone, as a loop variable belongs to its body
   myStatements->getSymbolTable()->insert(loc, myVariable);
}

const std::string& ExceptClause::getClassName() const {
   return myClassName;
}

const std::string& ExceptClause::getComment() const {
   return myComment;
}

const yy::location& ExceptClause::getLocation() const {
   return myLocation;
}

const StatementList* ExceptClause::getStatements() const {
   return myStatements.get();
}

const std::string& ExceptClause::getVariable() const {
   return myVariable;
}

void ExceptClause::setComment(std::string comment) {
   myComment = std::move(comment);
}

TryStatement::TryStatement(const yy::location& loc, std::unique_ptr<StatementList> statements,
                           std::vector<std::unique_ptr<ExceptClause>> handlers)
   : StatementNode(loc), myStatements(std::move(statements)), myHandlers(std::move(handlers)) {
}

void TryStatement::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void TryStatement::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

std::unique_ptr<ir::StatementNode> TryStatement::cloneAsIr() const {
   std::vector<ir::ExceptClause> handlers;
   std::ranges::transform(myHandlers, std::back_inserter(handlers), [](const auto& i) {
      return ir::ExceptClause {
         .className = i->getClassName(),
         .variable = SymbolTable::generatedNameFor(i->getVariable(), i->getStatements()->getSymbolTable()),
         .statements = i->getStatements()->cloneAsIr(),
         .comment = i->getComment()};
   });
   return std::make_unique<ir::TryStatement>(myStatements->cloneAsIr(), std::move(handlers));
}

const std::vector<std::unique_ptr<ExceptClause>>& TryStatement::getHandlers() const {
   return myHandlers;
}

const StatementList* TryStatement::getStatements() const {
   return myStatements.get();
}

namespace ir {
   TryStatement::TryStatement(std::unique_ptr<StatementList> statements, std::vector<ExceptClause> handlers)
      : myStatements(std::move(statements)), myHandlers(std::move(handlers)) {
   }

   void TryStatement::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }

   const std::vector<ExceptClause>& TryStatement::getHandlers() const {
      return myHandlers;
   }

   std::set<std::string> TryStatement::getSourceIncludes() const {
      std::set<std::string> retval = myStatements->getSourceIncludes();
      for (const auto& i : myHandlers) {
         const std::set<std::string> caught = Type::instanceOf(i.className).getSourceIncludes();
         retval.insert(caught.begin(), caught.end());
         const std::set<std::string> handled = i.statements->getSourceIncludes();
         retval.insert(handled.begin(), handled.end());
      }
      return retval;
   }

   const StatementList* TryStatement::getStatements() const {
      return myStatements.get();
   }

   bool TryStatement::isUsingCommandLineArguments() const {
      return myStatements->isUsingCommandLineArguments() || std::ranges::any_of(myHandlers, [](const ExceptClause& i) {
         return i.statements->isUsingCommandLineArguments();
      });
   }

   bool TryStatement::needsStatementTerminator() const {
      return false;
   }
}
