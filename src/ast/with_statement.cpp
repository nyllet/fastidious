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
#include "ast/with_statement.hpp"
#include "ast/argument_list_node.hpp"
#include "ast/binary_expr.hpp"
#include "ast/call_expr.hpp"
#include "ast/expression_node.hpp"
#include "ast/name_expr.hpp"
#include "ast/positional_argument.hpp"
#include "ast/statement_list.hpp"
#include "ast/string_expr.hpp"
#include "symbol.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "symbol_table.hpp"
#include "type_inference_visitor.hpp"
#include <cctype>
#include <cstddef>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>

WithStatement::WithStatement(const yy::location& loc, std::unique_ptr<ExpressionNode> en, const std::string& nm,
                             std::unique_ptr<StatementList> sl)
   : StatementNode(loc), myExpression(std::move(en)), myStatements(std::move(sl)), myVariable(nm) {
   if (!myVariable.empty()) {
      myStatements->getSymbolTable()->insert(loc, myVariable);
   }
}

namespace {

   /** The nth positional argument of a call, or nothing when it has fewer than that. */
   const ExpressionNode* positionalArgumentAt(const CallExpr* call, std::size_t index) {
      if (call == nullptr) {
         return nullptr;
      }
      std::size_t position = 0;
      for (const auto& argument : call->getArguments()->getArguments()) {
         const auto* const positional = dynamic_cast<const PositionalArgument*>(argument.get());
         if (positional == nullptr) {
            continue;   //a keyword argument stands outside the positional numbering
         }
         if (position == index) {
            return positional->getArgument();
         }
         ++position;
      }
      return nullptr;
   }

}

const CallExpr* WithStatement::getCall() const {
   return dynamic_cast<const CallExpr*>(myExpression.get());
}

const CallExpr* WithStatement::getOpenCall() const {
   const CallExpr* const call = getCall();
   if (call == nullptr) {
      return nullptr;
   }
   const auto* const callee = dynamic_cast<const NameExpr*>(call->getExpression());
   return callee != nullptr && callee->getName() == "open" ? call : nullptr;
}

/**
 * The class this with constructs a manager of, or nothing when it opens a file or
 * is not a call at all. 'with Guard(x) as g' is a Guard, the same way 'g = Guard(x)'
 * is - CallExpr::getType() answers that already.
 */
std::string WithStatement::getManagerClassName() const {
   const CallExpr* const call = getCall();
   if (call == nullptr || getOpenCall() != nullptr) {
      return {};
   }
   const Type type = call->getType();
   return type.is(BuiltinType::Instance) ? type.getClassName() : std::string();
}

const ExpressionNode* WithStatement::getFileNameArgument() const {
   return positionalArgumentAt(getOpenCall(), 0);
}

const ExpressionNode* WithStatement::getModeArgument() const {
   return positionalArgumentAt(getOpenCall(), 1);
}

std::optional<std::string> WithStatement::writtenMode() const {
   const ExpressionNode* const argument = getModeArgument();
   if (argument == nullptr) {
      return "r";   //python's own default
   }
   if (const auto* const literal = dynamic_cast<const StringExpr*>(argument); literal != nullptr) {
      return literal->getString();
   }
   const auto* const name = dynamic_cast<const NameExpr*>(argument);
   //a subscript is an element of the name rather than the name, and what it picks out
   //is the run's to decide even where the container is written out here
   if (name == nullptr || name->getSubscript() != nullptr) {
      return std::nullopt;
   }
   const Symbol* const symbol = name->getSymbol();
   return symbol == nullptr ? std::nullopt : symbol->getBoundText();
}

std::string WithStatement::getMode() const {
   //the one that cannot be known is refused before anything asks, so the default here
   //is only ever reached by a with that was given no mode at all
   return writtenMode().value_or("r");
}

std::size_t WithStatement::getPositionalArgumentCount() const {
   const CallExpr* const call = getOpenCall();
   if (call == nullptr) {
      return 0;
   }
   const auto positional = std::ranges::count_if(call->getArguments()->getArguments(), [](const auto& argument) {
      return dynamic_cast<const PositionalArgument*>(argument.get()) != nullptr;
   });
   //count_if answers a signed difference type, and a count of arguments is never negative
   return static_cast<std::size_t>(positional);
}

namespace ir {
   void WithStatement::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void WithStatement::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void WithStatement::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

namespace {

   /** 'TimedBlock' as 'timed_block', and 'HTTPServer' as 'http_server'. */
   std::string snakeCased(std::string_view pascal) {
      const auto upper = [](char c) { return std::isupper(static_cast<unsigned char>(c)) != 0; };
      const auto lower = [](char c) { return std::islower(static_cast<unsigned char>(c)) != 0; };
      pascal.remove_prefix(std::min(pascal.find_first_not_of('_'), pascal.size()));
      std::string snake;
      for (std::size_t i = 0; i < pascal.size(); ++i) {
         const char c = pascal[i];
         const bool wordStarts
            = i > 0 && upper(c) && (!upper(pascal[i - 1]) || (i + 1 < pascal.size() && lower(pascal[i + 1])));
         if (wordStarts) {
            snake += '_';
         }
         snake += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
      }
      return snake;
   }

}

/**
 * @brief The variable the block declares, invented where the with names none.
 *
 * c++ has to call it something all the same: a temporary would be destroyed at the end
 * of its full expression rather than at the end of the block. The name is declared in
 * the block's scope once chosen, so that a with nested inside it chooses another.
 */
std::string WithStatement::loweredVariableName() const {
   if (!myVariable.empty()) {
      return myVariable;
   }
   if (myInventedVariable.empty()) {
      const std::string className = getManagerClassName();
      SymbolTable* const block = myStatements->getSymbolTable();
      myInventedVariable = block->nameFreeHere(className.empty() ? "file" : snakeCased(className));
      block->insert(getLocation(), myInventedVariable);
   }
   return myInventedVariable;
}

std::unique_ptr<ir::StatementNode> WithStatement::cloneAsIr() const {
   const std::string variable = loweredVariableName();
   if (!getManagerClassName().empty()) {
      //a context manager of the author's own: the object IS the resource, so the
      //block declares one and its destructor is the __exit__. Nothing can fail to
      //open, so there is no check and nothing to throw
      return std::make_unique<ir::WithStatement>(variable, myExpression->getType(), false,
                                                 getCall()->getArguments()->cloneAsIr(), nullptr,
                                                 myStatements->cloneAsIr());
   }
   const ExpressionNode* fileName = getFileNameArgument();
   //everything else was refused by SemanticValidator, so by here this is open(name)
   //
   //A stream is given a path and the message is built by joining one, so both are
   //positions that store the characters: a name bound to a str constant is spelled
   //as a view, and a view converts to neither by itself
   std::unique_ptr<ir::ExpressionNode> resource = loweredAsAnOwnedString(*fileName);
   //python raises FileNotFoundError; a stream only sets failbit, so the throw has to be
   //generated. The message reads better as one literal when the name is one, which it
   //nearly always is
   const auto* const literal = dynamic_cast<const StringExpr*>(fileName);
   std::unique_ptr<ir::ExpressionNode> message
      = literal != nullptr ? std::make_unique<ir::StringExpr>("cannot open " + literal->getString())
                           : std::unique_ptr<ir::ExpressionNode>(std::make_unique<ir::BinaryExpr>(
                                std::make_unique<ir::StringExpr>("cannot open "), BinaryOperation::Plus,
                                loweredAsAnOwnedString(*fileName)));
   const std::string mode = getMode();
   std::unique_ptr<ir::ArgumentListNode> arguments = std::make_unique<ir::ArgumentListNode>();
   arguments->append(std::move(resource));
   return std::make_unique<ir::WithStatement>(variable, Type::fileOpenedFor(mode), mode == "a", std::move(arguments),
                                              std::move(message), myStatements->cloneAsIr());
}

const ExpressionNode* WithStatement::getExpression() const {
   return myExpression.get();
}

const StatementList* WithStatement::getStatements() const {
   return myStatements.get();
}

const std::string& WithStatement::getVariableName() const {
   return myVariable;
}

namespace ir {

   WithStatement::WithStatement(std::string variable, Type type, bool appends,
                                std::unique_ptr<ArgumentListNode> arguments,
                                std::unique_ptr<ExpressionNode> errorMessage, std::unique_ptr<StatementList> statements)
      : myVariable(std::move(variable)), myType(std::move(type)), myAppends(appends), myArguments(std::move(arguments)),
        myErrorMessage(std::move(errorMessage)), myStatements(std::move(statements)) {
   }

   bool WithStatement::appends() const {
      return myAppends;
   }

   const ExpressionNode* WithStatement::getErrorMessage() const {
      return myErrorMessage.get();
   }

   const ArgumentListNode* WithStatement::getArguments() const {
      return myArguments.get();
   }

   std::set<std::string> WithStatement::getSourceIncludes() const {
      std::set<std::string> retval(myType.getSourceIncludes());
      if (myErrorMessage != nullptr) {
         retval.insert("<stdexcept>");   //the throw when the file will not open
         const std::set<std::string> fromMessage(myErrorMessage->getSourceIncludes());
         retval.insert(fromMessage.begin(), fromMessage.end());
      }
      for (const auto& i : {myArguments->getSourceIncludes(), myStatements->getSourceIncludes()}) {
         retval.insert(i.begin(), i.end());
      }
      return retval;
   }

   const StatementList* WithStatement::getStatements() const {
      return myStatements.get();
   }

   const Type& WithStatement::getType() const {
      return myType;
   }

   const std::string& WithStatement::getVariableName() const {
      return myVariable;
   }

   bool WithStatement::isUsingCommandLineArguments() const {
      return myArguments->isUsingCommandLineArguments() || myStatements->isUsingCommandLineArguments();
   }

   bool WithStatement::needsStatementTerminator() const {
      return false;
   }

}
