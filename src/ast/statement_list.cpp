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
#include <cassert>
#include "ast/assign_statement_node.hpp"
#include "ast/break_statement.hpp"
#include "ast/call_expr.hpp"
#include "ast/expression_statement.hpp"
#include "ast/function_def_node.hpp"
#include "ast/if_statement.hpp"
#include "ast/member_access_expr.hpp"
#include "ast/name_expr.hpp"
#include "ast/nonlocal_statement.hpp"
#include "ast/return_statement.hpp"
#include "ast/statement_list.hpp"
#include "ast/try_statement.hpp"
#include "ast/with_statement.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "symbol.hpp"
#include "symbol_table.hpp"
#include "semantic_validator.hpp"
#include "type_comment.hpp"
#include "type_inference_visitor.hpp"
#include <cstddef>
#include <iterator>
#include <memory>
#include <ranges>
#include <set>
#include <utility>
#include <vector>

StatementList::StatementList() : mySymbolTable(nullptr) {
}

StatementList::StatementList(const yy::location& loc, std::unique_ptr<StatementNode> sn) : mySymbolTable(nullptr) {
   myLocation = loc;
   if (sn) {
      myStatements.push_back(std::move(sn));
   }
}

namespace ir {
   void StatementList::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void StatementList::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void StatementList::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

namespace ir {
   void StatementList::append(std::unique_ptr<StatementNode> sn) {
      if (sn) {
         myStatements.push_back(std::move(sn));
      }
   }

   void StatementList::append(StatementList&& others) {
      std::ranges::move(others.myStatements, std::back_inserter(myStatements));
      others.myStatements.clear();
   }
}

void StatementList::append(std::unique_ptr<StatementNode> sn) {
   if (sn) {
      myStatements.push_back(std::move(sn));
   }
}

namespace {
   //An open mode is read into the stream's TYPE and written nowhere, so a name that
   //carried one and was read for nothing else is a declaration the generated c++ has
   //no reader for. It is dropped rather than marked: a variable that exists only to
   //be ignored is not what a person would write. A module keeps its constants, which
   //'inline' already keeps quiet, and are worth reading even where nothing uses them.
   bool lowersToNothing(const StatementNode& statement, const SymbolTable* scope) {
      if (scope == nullptr || scope->getParent() == nullptr) {
         return false;
      }
      if (dynamic_cast<const NonlocalStatement*>(&statement) != nullptr) {
         return statement.getComment().empty();
      }
      const auto* const assignment = dynamic_cast<const AssignStatementNode*>(&statement);
      const auto* const named
         = assignment == nullptr ? nullptr : dynamic_cast<const NameExpr*>(assignment->getLeftExpression());
      if (named == nullptr || named->getSubscript() != nullptr) {
         return false;
      }
      const Symbol* const symbol = named->getSymbol();
      return symbol != nullptr && symbol->everyReadWasConsumed();
   }
}

std::unique_ptr<ir::StatementList> StatementList::cloneAsIr(std::size_t from) const {
   std::unique_ptr<ir::StatementList> res = std::make_unique<ir::StatementList>();
   //the ir nodes point into the same symbol table tree that was built while parsing
   res->setSymbolTable(mySymbolTable);
   for (const auto& i : myStatements | std::views::drop(from)) {
      if (lowersToNothing(*i, mySymbolTable)) {
         continue;
      }
      std::unique_ptr<ir::StatementNode> lowered = i->cloneAsIr();
      if (type_comment::hintOf(i->getComment()).empty()) {
         lowered->setComment(i->getComment());
      }
      res->append(std::move(lowered));
   }
   return res;
}

namespace ir {
   std::set<std::string> StatementList::getSourceIncludes() const {
      std::set<std::string> retVal;
      for (const auto& i : myStatements) {
         std::set<std::string> stat_set = i->getSourceIncludes();
         retVal.insert(stat_set.begin(), stat_set.end());
      }
      return retVal;
   }
}

namespace ir {
   const std::vector<std::unique_ptr<StatementNode>>& StatementList::getStatements() const {
      return myStatements;
   }
}

const std::vector<std::unique_ptr<StatementNode>>& StatementList::getStatements() const {
   return myStatements;
}

namespace ir {
   SymbolTable* StatementList::getSymbolTable() const {
      assert(mySymbolTable != nullptr);
      return mySymbolTable;
   }
}

SymbolTable* StatementList::getSymbolTable() const {
   assert(mySymbolTable != nullptr);
   return mySymbolTable;
}

namespace ir {
   bool StatementList::hasMainFunction() const {
      return std::ranges::any_of(myStatements, [](const auto& i) {
         const auto* const function = dynamic_cast<const FunctionDefNode*>(i.get());
         return function != nullptr && function->isMain();
      });
   }
}

namespace ir {
   bool StatementList::hasMainIf() const {
      return std::ranges::any_of(myStatements, [](const auto& i) {
         const auto* const branch = dynamic_cast<const IfStatement*>(i.get());
         return branch != nullptr && branch->isMain();
      });
   }
}

namespace ir {
   bool StatementList::isLastStatementReturn() const {
      assert(!myStatements.empty()
             && "StatementList::isLastStatementReturn() reports an empty statement list. Not supposed to happen");
      if (dynamic_cast<const ReturnStatement*>(myStatements.back().get()) != nullptr) {
         return true;
      }
      if (dynamic_cast<const ExpressionStatement*>(myStatements.back().get()) == nullptr) {
         return false;
      }
      const ExpressionStatement* es = dynamic_cast<const ExpressionStatement*>(myStatements.back().get());
      if (dynamic_cast<const CallExpr*>(es->getExpression()) == nullptr) {
         return false;
      }
      const CallExpr* ce = dynamic_cast<const CallExpr*>(es->getExpression());
      if (dynamic_cast<const MemberAccessExpr*>(ce->getExpression()) == nullptr) {
         return false;
      }
      const MemberAccessExpr* mae = dynamic_cast<const MemberAccessExpr*>(ce->getExpression());
      if (dynamic_cast<const NameExpr*>(mae->getLeftExpression()) != nullptr
          && dynamic_cast<const NameExpr*>(mae->getRightExpression()) != nullptr) {
         const std::string firstName(dynamic_cast<const NameExpr*>(mae->getLeftExpression())->getName());
         const std::string lastName(dynamic_cast<const NameExpr*>(mae->getRightExpression())->getName());
         return firstName == "sys" && lastName == "exit";
      }
      return false;
   }
}

namespace ir {
   bool StatementList::isUsingCommandLineArguments() const {
      return std::ranges::any_of(myStatements, [](const auto& i) { return i->isUsingCommandLineArguments(); });
   }
}

namespace ir {
   void StatementList::setSymbolTable(SymbolTable* st) {
      mySymbolTable = st;
   }
}

namespace ir {
   Block::Block(std::unique_ptr<StatementList> statements) : myStatements(std::move(statements)) {
   }

   void Block::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }

   std::set<std::string> Block::getSourceIncludes() const {
      return myStatements->getSourceIncludes();
   }

   const StatementList* Block::getStatements() const {
      return myStatements.get();
   }

   bool Block::isUsingCommandLineArguments() const {
      return myStatements->isUsingCommandLineArguments();
   }

   bool Block::needsStatementTerminator() const {
      return false;
   }
}

void StatementList::setSymbolTable(SymbolTable* st) {
   mySymbolTable = st;
}

namespace {

   /** Whether this one statement can break out of the loop it is written in. */
   bool statementHoldsABreak(const StatementNode* statement) {
      if (dynamic_cast<const BreakStatement*>(statement) != nullptr) {
         return true;
      }
      //a break inside a nested loop belongs to that one, so those are not walked
      if (const auto* const conditional = dynamic_cast<const IfStatement*>(statement); conditional != nullptr) {
         return holdsABreak(conditional->getThenStatements()) || holdsABreak(conditional->getElseStatements())
             || (conditional->getElseIf() != nullptr && statementHoldsABreak(conditional->getElseIf()));
      }
      if (const auto* const attempt = dynamic_cast<const TryStatement*>(statement); attempt != nullptr) {
         return std::ranges::any_of(attempt->getBlocks(), holdsABreak);
      }
      const auto* const block = dynamic_cast<const WithStatement*>(statement);
      return block != nullptr && holdsABreak(block->getStatements());
   }

}

bool holdsABreak(const StatementList* statements) {
   if (statements == nullptr) {
      return false;
   }
   return std::ranges::any_of(statements->getStatements(),
                              [](const auto& statement) { return statementHoldsABreak(statement.get()); });
}
