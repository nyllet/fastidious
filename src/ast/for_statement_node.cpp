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
#include "ast/argument_list_node.hpp"
#include "ast/call_expr.hpp"
#include "ast/for_statement_node.hpp"
#include "ast/member_access_expr.hpp"
#include "ast/name_expr.hpp"
#include "ast/number_expr.hpp"
#include "ast/positional_argument.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "symbol.hpp"
#include "symbol_table.hpp"
#include "type_inference_visitor.hpp"
#include <algorithm>
#include <cstddef>
#include <vector>
#include <memory>
#include <set>
#include <string>
#include <utility>

ForStatementNode::ForStatementNode(const yy::location& loc, const std::string& nm, std::unique_ptr<ExpressionNode> en,
                                   std::unique_ptr<StatementList> sl)
   : StatementNode(loc), myLoopVariable(nm), myExpression(std::move(en)), myStatements(std::move(sl)) {
   SymbolTable* st = myStatements->getSymbolTable();
   st->insert(loc, myLoopVariable);
}

ForStatementNode::ForStatementNode(const yy::location& loc, std::vector<std::string> unpackedVariables,
                                   std::unique_ptr<ExpressionNode> en, std::unique_ptr<StatementList> sl)
   : StatementNode(loc), myLoopVariable(unpackedVariables.front()), myUnpackedVariables(std::move(unpackedVariables)),
     myExpression(std::move(en)), myStatements(std::move(sl)) {
   SymbolTable* st = myStatements->getSymbolTable();
   for (const std::string& name : myUnpackedVariables) {
      st->insert(loc, name);
   }
}

const std::vector<std::string>& ForStatementNode::getUnpackedVariables() const {
   return myUnpackedVariables;
}

/**
 * @brief Whether this is 'for key, value in d.items()', where d is a dict.
 *
 * It becomes a structured binding over the dict's entries.
 */
bool ForStatementNode::isIteratingDictItems() const {
   const auto* const call = dynamic_cast<const CallExpr*>(myExpression.get());
   if (call == nullptr) {
      return false;
   }
   const auto* const method = dynamic_cast<const MemberAccessExpr*>(call->getExpression());
   if (method == nullptr || !method->getLeftExpression()->getType().is(BuiltinType::Dict)) {
      return false;
   }
   const auto* const name = dynamic_cast<const NameExpr*>(method->getRightExpression());
   return name != nullptr && name->getName() == "items";
}

Type ForStatementNode::getElementType() const {
   const Type iterated = heldByAnOptional(myExpression->getType());
   if (iterated.is(BuiltinType::File) || iterated.is(BuiltinType::Str)) {
      return BuiltinType::Str; //a line of a file, or a character of a string
   }
   return iterated.getParameters().empty() ? Type() : iterated.getParameters().front();
}

bool ForStatementNode::isUnpackingTuples() const {
   if (myUnpackedVariables.empty() || isIteratingDictItems()) {
      return false;
   }
   const Type element = getElementType();
   return element.is(BuiltinType::Tuple) && element.getParameters().size() == myUnpackedVariables.size();
}

Type ForStatementNode::getUnpackedVariableType(std::size_t place) const {
   if (isUnpackingTuples()) {
      return getElementType().getParameters().at(place);
   }
   if (!isIteratingDictItems() || myUnpackedVariables.size() != 2) {
      return {};
   }
   const auto* const call = dynamic_cast<const CallExpr*>(myExpression.get());
   const auto* const method = dynamic_cast<const MemberAccessExpr*>(call->getExpression());
   const Type dict = method->getLeftExpression()->getType();
   return dict.getParameters().size() == 2 ? dict.getParameters().at(place) : Type();
}

namespace ir {
   void ForStatementNode::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void ForStatementNode::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void ForStatementNode::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

namespace {

   /**
    * The arguments of a call to range(), or nothing when this is not one. python
    * counts from 0 in steps of 1 unless told otherwise.
    */
   const ArgumentListNode* rangeArgumentsOf(const ExpressionNode* iterable) {
      const auto* const call = dynamic_cast<const CallExpr*>(iterable);
      if (call == nullptr) {
         return nullptr;
      }
      const auto* const callee = dynamic_cast<const NameExpr*>(call->getExpression());
      if (callee == nullptr || callee->getName() != "range") {
         return nullptr;
      }
      return call->getArguments();
   }

   /** The nth argument of a call, or nothing when it has fewer than that. */
   const ExpressionNode* argumentAt(const ArgumentListNode* arguments, std::size_t index) {
      if (arguments == nullptr || arguments->getArguments().size() <= index) {
         return nullptr;
      }
      const auto* const positional = dynamic_cast<const PositionalArgument*>(arguments->getArguments().at(index).get());
      return positional == nullptr ? nullptr : positional->getArgument();
   }

   std::unique_ptr<ir::ExpressionNode> loweredOrNumber(const ExpressionNode* expression, int fallback) {
      return expression == nullptr ? std::make_unique<ir::NumberExpr>(fallback) : expression->cloneAsIr();
   }

   /**
    * The type to count a range with: the narrowest that holds every bound it is given.
    *
    * python counts without a width and c++ has to name one, so an int that any argument
    * outgrows would wrap round rather than counting further - and the loop runs away
    * instead of failing. The counter stays signed whatever the bounds are, python's
    * numbers being signed and a step being allowed to go backwards.
    */
   Type counterTypeFor(const ArgumentListNode* range) {
      for (std::size_t position = 0; position < 3; ++position) {
         const ExpressionNode* const argument = argumentAt(range, position);
         if (argument != nullptr && widerThanAnInt(argument->getType())) {
            return Type::named(BuiltinType::Int, "long long");
         }
      }
      return {BuiltinType::Int};
   }

}

std::unique_ptr<ir::StatementNode> ForStatementNode::cloneAsIr() const {
   const ArgumentListNode* range = rangeArgumentsOf(myExpression.get());
   if (range != nullptr) {
      //range(stop), range(start, stop) or range(start, stop, step): counting, not
      //walking something, so it becomes an ordinary counted loop
      const bool hasStart = range->getArguments().size() > 1;
      return std::make_unique<ir::CountedForStatement>(
         myLoopVariable, counterTypeFor(range), loweredOrNumber(hasStart ? argumentAt(range, 0) : nullptr, 0),
         loweredOrNumber(argumentAt(range, hasStart ? 1 : 0), 0), loweredOrNumber(argumentAt(range, 2), 1),
         myStatements->cloneAsIr());
   }
   if (myExpression->getType().is(BuiltinType::File)) {
      //a stream has no line iterator, so this is the std::getline idiom rather than a
      //range-for - see ir::LineForStatement
      return std::make_unique<ir::LineForStatement>(myLoopVariable, myExpression->cloneAsIr(),
                                                    myStatements->cloneAsIr());
   }
   if (isIteratingDictItems()) {
      //python walks (key, value) pairs; fastidious::dict calls that view entries(),
      //and codegen writes a structured binding over it
      const auto* const call = dynamic_cast<const CallExpr*>(myExpression.get());
      const auto* const method = dynamic_cast<const MemberAccessExpr*>(call->getExpression());
      std::unique_ptr<ir::ExpressionNode> entries = std::make_unique<ir::MemberAccessExpr>(
         method->getLeftExpression()->cloneAsIr(), std::make_unique<ir::NameExpr>("entries", Type()), Type());
      return markedReadOnlyByAsserts(std::make_unique<ir::ForStatementNode>(
         myUnpackedVariables,
         std::make_unique<ir::CallExpr>(std::move(entries), std::make_unique<ir::ArgumentListNode>()),
         myStatements->cloneAsIr()));
   }
   //a std::optional is a range of its own, of no element or one, so the loop has to be
   //over what it holds or it walks the optional
   std::unique_ptr<ir::ExpressionNode> walked
      = myExpression->getType().is(BuiltinType::Optional) ? cloneAsIrValueOf(*myExpression) : myExpression->cloneAsIr();
   if (isUnpackingTuples()) {
      return markedReadOnlyByAsserts(
         std::make_unique<ir::ForStatementNode>(myUnpackedVariables, std::move(walked), myStatements->cloneAsIr()));
   }
   return markedReadOnlyByAsserts(
      std::make_unique<ir::ForStatementNode>(myLoopVariable, std::move(walked), myStatements->cloneAsIr()));
}

/**
 * @brief The loop, told whether an assert() is all that reads its variables.
 *
 * Unpacked names are declared together, so they may go unused only when none is read elsewhere.
 */
std::unique_ptr<ir::ForStatementNode> ForStatementNode::markedReadOnlyByAsserts(
   std::unique_ptr<ir::ForStatementNode> lowered) const {
   const SymbolTable* const scope = myStatements->getSymbolTable();
   const auto onlyAnAssertReads = [scope](const std::string& name) {
      const Symbol* const symbol = name.empty() || scope == nullptr ? nullptr : scope->lookupInThisScope(name);
      return symbol != nullptr && symbol->isReadOnlyByAsserts();
   };
   const auto unreadOrAsserted
      = [&](const std::string& name) { return name.starts_with('_') || onlyAnAssertReads(name); };
   const std::vector<std::string> names
      = myUnpackedVariables.empty() ? std::vector<std::string> {myLoopVariable} : myUnpackedVariables;
   if (std::ranges::any_of(names, onlyAnAssertReads) && std::ranges::all_of(names, unreadOrAsserted)) {
      lowered->setVariablesReadOnlyByAsserts();
   }
   return lowered;
}

Type ForStatementNode::getLoopVariableType() const {
   const ArgumentListNode* const range = rangeArgumentsOf(myExpression.get());
   if (range != nullptr) {
      return counterTypeFor(range);
   }
   if (isIteratingDictItems()) {
      const auto* const call = dynamic_cast<const CallExpr*>(myExpression.get());
      const auto* const method = dynamic_cast<const MemberAccessExpr*>(call->getExpression());
      const Type dict = method->getLeftExpression()->getType();
      return dict.getParameters().size() == 2 ? dict.getParameters().front() : Type();
   }
   if (!myUnpackedVariables.empty()) {
      return getUnpackedVariableType(0);
   }
   return getElementType();
}

const ExpressionNode* ForStatementNode::getExpression() const {
   return myExpression.get();
}

const std::string& ForStatementNode::getLoopVariableName() const {
   return myLoopVariable;
}

const StatementList* ForStatementNode::getStatements() const {
   return myStatements.get();
}

namespace ir {

   ForStatementNode::ForStatementNode(std::vector<std::string> unpackedVariables,
                                      std::unique_ptr<ExpressionNode> iterable,
                                      std::unique_ptr<StatementList> statements)
      : myLoopVariable(unpackedVariables.front()), myUnpackedVariables(std::move(unpackedVariables)),
        myIterable(std::move(iterable)), myStatements(std::move(statements)) {
   }

   const std::vector<std::string>& ForStatementNode::getUnpackedVariables() const {
      return myUnpackedVariables;
   }

   ForStatementNode::ForStatementNode(std::string loopVariable, std::unique_ptr<ExpressionNode> iterable,
                                      std::unique_ptr<StatementList> statements)
      : myLoopVariable(std::move(loopVariable)), myIterable(std::move(iterable)), myStatements(std::move(statements)) {
   }

   const ExpressionNode* ForStatementNode::getIterable() const {
      return myIterable.get();
   }

   const std::string& ForStatementNode::getLoopVariableName() const {
      return myLoopVariable;
   }

   std::set<std::string> ForStatementNode::getSourceIncludes() const {
      std::set<std::string> retval(myIterable->getSourceIncludes());
      const std::set<std::string> fromBody(myStatements->getSourceIncludes());
      retval.insert(fromBody.begin(), fromBody.end());
      return retval;
   }

   const StatementList* ForStatementNode::getStatements() const {
      return myStatements.get();
   }

   bool ForStatementNode::areVariablesReadOnlyByAsserts() const {
      return myVariablesAreReadOnlyByAsserts;
   }

   void ForStatementNode::setVariablesReadOnlyByAsserts() {
      myVariablesAreReadOnlyByAsserts = true;
   }

   bool ForStatementNode::needsStatementTerminator() const {
      return false;
   }

   CountedForStatement::CountedForStatement(std::string loopVariable, Type counter,
                                            std::unique_ptr<ExpressionNode> start, std::unique_ptr<ExpressionNode> stop,
                                            std::unique_ptr<ExpressionNode> step,
                                            std::unique_ptr<StatementList> statements)
      : myLoopVariable(std::move(loopVariable)), myCounterType(std::move(counter)), myStart(std::move(start)),
        myStop(std::move(stop)), myStep(std::move(step)), myStatements(std::move(statements)) {
   }

   const Type& CountedForStatement::getCounterType() const {
      return myCounterType;
   }

   void CountedForStatement::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }

   const std::string& CountedForStatement::getLoopVariableName() const {
      return myLoopVariable;
   }

   std::set<std::string> CountedForStatement::getSourceIncludes() const {
      std::set<std::string> retval(myStatements->getSourceIncludes());
      for (const auto* const i : {myStart.get(), myStop.get(), myStep.get()}) {
         const std::set<std::string> tmp = i->getSourceIncludes();
         retval.insert(tmp.begin(), tmp.end());
      }
      return retval;
   }

   const ExpressionNode* CountedForStatement::getStart() const {
      return myStart.get();
   }

   const StatementList* CountedForStatement::getStatements() const {
      return myStatements.get();
   }

   const ExpressionNode* CountedForStatement::getStep() const {
      return myStep.get();
   }

   const ExpressionNode* CountedForStatement::getStop() const {
      return myStop.get();
   }

   bool CountedForStatement::needsStatementTerminator() const {
      return false;
   }

   bool ForStatementNode::isUsingCommandLineArguments() const {
      return (myIterable != nullptr && myIterable->isUsingCommandLineArguments())
          || (myStatements != nullptr && myStatements->isUsingCommandLineArguments());
   }

   LineForStatement::LineForStatement(std::string loopVariable, std::unique_ptr<ExpressionNode> file,
                                      std::unique_ptr<StatementList> statements)
      : myLoopVariable(std::move(loopVariable)), myFile(std::move(file)), myStatements(std::move(statements)) {
   }

   void LineForStatement::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }

   const ExpressionNode* LineForStatement::getFile() const {
      return myFile.get();
   }

   const std::string& LineForStatement::getLoopVariableName() const {
      return myLoopVariable;
   }

   std::set<std::string> LineForStatement::getSourceIncludes() const {
      std::set<std::string> retval(myStatements->getSourceIncludes());
      retval.insert("<string>");   //the line being read into
      const std::set<std::string> fromFile(myFile->getSourceIncludes());
      retval.insert(fromFile.begin(), fromFile.end());
      return retval;
   }

   const StatementList* LineForStatement::getStatements() const {
      return myStatements.get();
   }

   bool LineForStatement::isUsingCommandLineArguments() const {
      return myFile->isUsingCommandLineArguments() || myStatements->isUsingCommandLineArguments();
   }

   bool LineForStatement::needsStatementTerminator() const {
      return false;
   }

   bool CountedForStatement::isUsingCommandLineArguments() const {
      return (myStart != nullptr && myStart->isUsingCommandLineArguments())
          || (myStop != nullptr && myStop->isUsingCommandLineArguments())
          || (myStep != nullptr && myStep->isUsingCommandLineArguments())
          || (myStatements != nullptr && myStatements->isUsingCommandLineArguments());
   }
}
