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
#include "ast/argument_list_node.hpp"
#include "ast/call_expr.hpp"
#include "ast/name_expr.hpp"
#include "ast/positional_argument.hpp"
#include "ast/try_statement.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "python_exceptions.hpp"
#include "semantic_validator.hpp"
#include "symbol_table.hpp"
#include "type_inference_visitor.hpp"
#include <iterator>
#include <memory>
#include <optional>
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
   if (myRaised == nullptr) {
      return std::make_unique<ir::RaiseStatement>(nullptr);
   }
   //one of python's own exceptions is one of the standard library's
   const auto* const built = dynamic_cast<const CallExpr*>(myRaised.get());
   const auto* const named = built == nullptr ? nullptr : dynamic_cast<const NameExpr*>(built->getExpression());
   if (named != nullptr && python_exceptions::isUnderstood(named->getName())
       && named->getSymbolTable()->findClass(named->getName()) == nullptr) {
      std::unique_ptr<ir::NameExpr> thrown
         = std::make_unique<ir::NameExpr>(python_exceptions::thrownAs(named->getName()), BuiltinType::Unknown);
      thrown->setRuntimeHeader("<stdexcept>");
      std::unique_ptr<ir::ArgumentListNode> message = std::make_unique<ir::ArgumentListNode>();
      if (built->getArguments() != nullptr) {
         for (const auto& i : built->getArguments()->getArguments()) {
            const auto* const positional = dynamic_cast<const PositionalArgument*>(i.get());
            message->append(loweredAsAnOwnedString(positional == nullptr ? *i : *positional->getArgument()));
         }
      }
      return std::make_unique<ir::RaiseStatement>(
         std::make_unique<ir::CallExpr>("", std::move(thrown), std::move(message)));
   }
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
      return myRaised == nullptr ? std::set<std::string>() : myRaised->getSourceIncludes();
   }

   bool RaiseStatement::isUsingCommandLineArguments() const {
      return myRaised != nullptr && myRaised->isUsingCommandLineArguments();
   }
}

ExceptClause::ExceptClause(const yy::location& loc, std::string className, std::string variable,
                           std::unique_ptr<StatementList> statements)
   : myLocation(loc), myClassName(std::move(className)), myVariable(std::move(variable)),
     myStatements(std::move(statements)) {
   //the object caught belongs to the handler alone, as a loop variable belongs to its body
   if (!myVariable.empty()) {
      myStatements->getSymbolTable()->insert(loc, myVariable);
   }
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

FinallyClause::FinallyClause(const yy::location& loc, std::unique_ptr<StatementList> statements)
   : myLocation(loc), myStatements(std::move(statements)) {
}

const std::string& FinallyClause::getComment() const {
   return myComment;
}

const yy::location& FinallyClause::getLocation() const {
   return myLocation;
}

const StatementList* FinallyClause::getStatements() const {
   return myStatements.get();
}

void FinallyClause::setComment(std::string comment) {
   myComment = std::move(comment);
}

TryStatement::TryStatement(const yy::location& loc, std::unique_ptr<StatementList> statements,
                           std::vector<std::unique_ptr<ExceptClause>> handlers, std::unique_ptr<FinallyClause> cleanup)
   : StatementNode(loc), myStatements(std::move(statements)), myHandlers(std::move(handlers)),
     myFinally(std::move(cleanup)) {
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
      const bool pythonsOwn = python_exceptions::isUnderstood(i->getClassName())
                           && i->getStatements()->getSymbolTable()->findClass(i->getClassName()) == nullptr;
      return ir::ExceptClause {
         .className = pythonsOwn ? python_exceptions::caughtAs(i->getClassName()) : i->getClassName(),
         .header = pythonsOwn ? (i->getClassName() == "Exception" ? "<exception>" : "<stdexcept>")
                              : '"' + i->getClassName() + ".hpp\"",
         .variable = SymbolTable::generatedNameFor(i->getVariable(), i->getStatements()->getSymbolTable()),
         .statements = i->getStatements()->cloneAsIr(),
         .comment = i->getComment()};
   });
   std::optional<ir::FinallyClause> cleanup;
   if (myFinally != nullptr) {
      cleanup = ir::FinallyClause {.statements = myFinally->getStatements()->cloneAsIr(),
                                   .comment = myFinally->getComment()};
   }
   return std::make_unique<ir::TryStatement>(myStatements->cloneAsIr(), std::move(handlers), std::move(cleanup));
}

std::vector<const StatementList*> TryStatement::getBlocks() const {
   std::vector<const StatementList*> retval {myStatements.get()};
   std::ranges::transform(myHandlers, std::back_inserter(retval), [](const auto& i) { return i->getStatements(); });
   if (myFinally != nullptr) {
      retval.push_back(myFinally->getStatements());
   }
   return retval;
}

const FinallyClause* TryStatement::getFinally() const {
   return myFinally.get();
}

const std::vector<std::unique_ptr<ExceptClause>>& TryStatement::getHandlers() const {
   return myHandlers;
}

const StatementList* TryStatement::getStatements() const {
   return myStatements.get();
}

namespace ir {
   TryStatement::TryStatement(std::unique_ptr<StatementList> statements, std::vector<ExceptClause> handlers,
                              std::optional<FinallyClause> cleanup)
      : myStatements(std::move(statements)), myHandlers(std::move(handlers)), myFinally(std::move(cleanup)) {
   }

   const std::optional<FinallyClause>& TryStatement::getFinally() const {
      return myFinally;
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
         retval.insert(i.header);
         const std::set<std::string> handled = i.statements->getSourceIncludes();
         retval.insert(handled.begin(), handled.end());
      }
      if (myFinally.has_value()) {
         retval.insert("\"fastidious/finally.hpp\"");
         const std::set<std::string> cleanup = myFinally->statements->getSourceIncludes();
         retval.insert(cleanup.begin(), cleanup.end());
      }
      return retval;
   }

   const StatementList* TryStatement::getStatements() const {
      return myStatements.get();
   }

   bool TryStatement::isUsingCommandLineArguments() const {
      return myStatements->isUsingCommandLineArguments() || std::ranges::any_of(myHandlers, [](const ExceptClause& i) {
         return i.statements->isUsingCommandLineArguments();
      }) || (myFinally.has_value() && myFinally->statements->isUsingCommandLineArguments());
   }

   bool TryStatement::needsStatementTerminator() const {
      return false;
   }
}
