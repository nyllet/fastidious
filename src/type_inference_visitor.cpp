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

#include "python_exceptions.hpp"
#include "type_inference_visitor.hpp"
#include "ast/assert_statement.hpp"
#include "ast/assign_statement_node.hpp"
#include "builtins.hpp"
#include "ast/binary_expr.hpp"
#include "ast/bool_expr.hpp"
#include "ast/call_expr.hpp"
#include "ast/class_def.hpp"
#include "ast/conditional_expr.hpp"
#include "ast/expression_node.hpp"
#include "ast/expression_statement.hpp"
#include "dict_entry.hpp"
#include "ast/del_statement.hpp"
#include "ast/dict_expr.hpp"
#include "ast/fast_module_node.hpp"
#include "ast/for_statement_node.hpp"
#include "ast/function_def_node.hpp"
#include "ast/if_statement.hpp"
#include "ast/statement_list.hpp"
#include "ast/joined_string_expr.hpp"
#include "ast/member_access_expr.hpp"
#include "ast/name_expr.hpp"
#include "ast/keyword_argument.hpp"
#include "ast/lambda_expr.hpp"
#include "ast/list_expr.hpp"
#include "ast/none_expr.hpp"
#include "ast/nonlocal_statement.hpp"
#include "ast/number_expr.hpp"
#include "ast/parameter_list.hpp"
#include "ast/parameter_node.hpp"
#include "ast/positional_argument.hpp"

#include "ast/return_statement.hpp"
#include "ast/set_expr.hpp"
#include "ast/slice_expr.hpp"
#include "ast/string_expr.hpp"
#include "ast/tuple_expr.hpp"
#include "ast/subscript_expr.hpp"
#include "ast/unary_expr.hpp"
#include "ast/unpacking_assignment.hpp"
#include "ast/generator_expr.hpp"
#include "ast/try_statement.hpp"
#include "ast/while_statement.hpp"
#include "ast/with_statement.hpp"
#include "builtin_types.hpp"
#include "format_spec.hpp"
#include "diagnostic_colour.hpp"
#include "known_names.hpp"
#include "location.hh"
#include "symbol.hpp"
#include <optional>
#include <ranges>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <format>
#include <iterator>
#include <iostream>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

TypeInferenceVisitor::TypeInferenceVisitor(SymbolTable* st)
   : current_symbol_table(st), hasErrors(false), hasProperMainFunction(false), isInsideMain(false) {
}

bool TypeInferenceVisitor::has_errors() const {
   return hasErrors;
}

void TypeInferenceVisitor::report_error(const yy::location& loc, const std::string& msg) {
   std::cerr << loc << " [ERROR] " << diagnostic::red() << msg << diagnostic::plain() << '\n';
   hasErrors = true;
}

void TypeInferenceVisitor::visit(const ArgumentListNode* aln) {
   for (const auto& item : aln->getArguments()) {
      item->accept(this);
   }
}

namespace {

   /**
    * Whether the value is a whole number with more in it than the declaration can hold.
    *
    * 'long long' is the one spelling fastidious reaches for by itself, where a literal will
    * not fit an int, so a bare 'int' is the only declaration that can be too narrow without
    * the author having asked for it. Narrowing it would store a different number.
    */
   bool tooWideForTheDeclaration(const Type& wanted, const Type& given) {
      return wanted.is(BuiltinType::Int) && wanted.getCppName().empty() && given.is(BuiltinType::Int)
          && given.getCppName() == "long long";
   }

   /**
    * @brief Whether a value of `given` may stand where `wanted` was declared.
    *
    * Unknown on either side means nothing is known yet, which is not a mistake to report
    * - an unannotated local has no type until this pass gives it one.
    *
    * An int where a float was asked for is a promotion python makes too. None fits any
    * optional, and so does a value of the type the optional holds: c++ writes both as a
    * plain assignment, std::optional converting from either.
    *
    * Shared by an annotated assignment and a return, because both ask the same question
    * of different things: may this value stand where that type was declared. One answer
    * keeps them from drifting apart. Not deep, only the kinds are compared.
    */
   bool fitsDeclaredType(const Type& wanted, const Type& given, bool deep = true) {
      if (wanted.is(BuiltinType::Unknown) || given.is(BuiltinType::Unknown)) {
         return true;
      }
      if (wanted.is(BuiltinType::Optional)
          && (given.is(BuiltinType::None) || given.getKind() == wanted.getValueType().getKind())) {
         return true;
      }
      if (wanted.is(BuiltinType::Float) && given.is(BuiltinType::Int)) {
         return true;
      }
      if (wanted.getKind() != given.getKind()) {
         return false;
      }
      //a std::vector<double> is not a std::vector<int>, at any depth
      if (!deep || (!wanted.is(BuiltinType::List) && !wanted.is(BuiltinType::Set) && !wanted.is(BuiltinType::Dict))) {
         return true;
      }
      const std::vector<Type>& held = given.getParameters();
      return wanted.getParameters().size() != held.size()
          || std::ranges::equal(wanted.getParameters(), held,
                                [](const Type& one, const Type& other) { return fitsDeclaredType(one, other); });
   }

   /**
    * The expression an argument stands for, looking through the wrapper the grammar
    * built.
    *
    * An argument is a PositionalArgument or a KeywordArgument around the expression,
    * and both forward every question to it - so anything asked OF the expression has
    * to be reached through them. A cast straight to what is wanted matches nothing
    * and says so by answering null, which reads as 'not that shape'.
    */
   const ExpressionNode* expressionInside(const ExpressionNode& argument) {
      const auto* const positional = dynamic_cast<const PositionalArgument*>(&argument);
      if (positional != nullptr) {
         return positional->getArgument();
      }
      const auto* const keyword = dynamic_cast<const KeywordArgument*>(&argument);
      if (keyword != nullptr) {
         return keyword->getExpression();
      }
      return &argument;
   }

   /**
    * What a check that an optional holds a value is remembered by: a name, or an
    * attribute reached through one, as in 'board.skipped'. Empty for anything else.
    */
   std::string provenKey(const ExpressionNode& expression) {
      if (const auto* const name = dynamic_cast<const NameExpr*>(&expression); name != nullptr) {
         return name->getName();
      }
      const auto* const access = dynamic_cast<const MemberAccessExpr*>(&expression);
      const auto* const owner
         = access == nullptr ? nullptr : dynamic_cast<const NameExpr*>(access->getLeftExpression());
      const auto* const field
         = access == nullptr ? nullptr : dynamic_cast<const NameExpr*>(access->getRightExpression());
      if (owner == nullptr || field == nullptr || owner->getSubscript() != nullptr
          || field->getSubscript() != nullptr) {
         return {};
      }
      return owner->getName() + "." + field->getName();
   }

   /** Whether a proof keyed so is undone by giving a value to the name assigned. */
   bool undoneBy(const std::string& key, const std::string& assigned) {
      return key == assigned || key.starts_with(assigned + ".");
   }

   /**
    * @brief Tells a container literal what a declaration said it holds.
    *
    * `values: list[float] = [1, 2]` is a list of float to python and to mypy, where the
    * literal on its own says int - and a `std::vector<int>` is not a
    * `std::vector<double>`, so the generated declaration would not take the value. A
    * literal cannot see where it stands and lowering has no declaration to ask, so the
    * pass that compares the two is what records it.
    *
    * Recursive, because a declaration reaches as far down as the literals nested inside
    * it, and a dict is taken apart by hand: `elementTypeOf` answers a dict's KEY, which
    * is what walking one hands back and not what an entry's value was declared to be.
    */
   void noteDeclaredContainer(const ExpressionNode& argument, const Type& declared) {
      const ExpressionNode* const held = expressionInside(argument);
      if (declared.is(BuiltinType::Unknown) || held == nullptr) {
         return;
      }
      const ExpressionNode& value = *held;
      if (const auto* const list = dynamic_cast<const ListExpr*>(&value); list != nullptr) {
         list->noteDeclaredType(declared);
         for (const auto& element : *list->getElements()) {
            noteDeclaredContainer(*element, elementTypeOf(declared));
         }
         return;
      }
      if (const auto* const set = dynamic_cast<const SetExpr*>(&value); set != nullptr) {
         set->noteDeclaredType(declared);
         for (const auto& element : *set->getElements()) {
            noteDeclaredContainer(*element, elementTypeOf(declared));
         }
         return;
      }
      if (const auto* const comprehension = dynamic_cast<const GeneratorExpr*>(&value)) {
         comprehension->noteDeclaredType(declared);
         return;
      }
      const auto* const dict = dynamic_cast<const DictExpr*>(&value);
      if (dict == nullptr) {
         return;
      }
      dict->noteDeclaredType(declared);
      const std::vector<Type>& sides = declared.getParameters();
      if (sides.size() != 2 || dict->getElements() == nullptr) {
         return;
      }
      for (const auto& entry : *dict->getElements()) {
         if (entry->getKey() != nullptr) {
            noteDeclaredContainer(*entry->getKey(), sides.front());
         }
         if (entry->getValue() != nullptr) {
            noteDeclaredContainer(*entry->getValue(), sides.back());
         }
      }
   }

   /**
    * The optionals this condition proves hold a value, in the branch asked about.
    *
    * `a is not None` and a bare `a` prove it where the condition holds; `a is None`
    * and `not a` prove it where it does not. 'and' holds only where both of its
    * operands do, so either one's proof stands there; 'or' fails only where both fail.
    * The other two halves prove what both operands prove.
    */
   std::set<std::string> optionalsProven(const ExpressionNode& condition, bool whereTheConditionHolds) {
      const auto* const comparison = dynamic_cast<const BinaryExpr*>(&condition);
      if (comparison != nullptr && isBooleanOperation(comparison->getOperation())) {
         const std::set<std::string> left = optionalsProven(*comparison->getLeftExpression(), whereTheConditionHolds);
         const std::set<std::string> right = optionalsProven(*comparison->getRightExpression(), whereTheConditionHolds);
         const bool eitherProves = (comparison->getOperation() == BinaryOperation::And) == whereTheConditionHolds;
         std::set<std::string> proven;
         if (eitherProves) {
            std::ranges::set_union(left, right, std::inserter(proven, proven.end()));
         } else {
            std::ranges::set_intersection(left, right, std::inserter(proven, proven.end()));
         }
         return proven;
      }
      const ExpressionNode* const asked = comparison == nullptr ? nullptr : comparison->optionalComparedWithNone();
      if (asked != nullptr) {
         const bool provenWhenTrue = comparison->getOperation() == BinaryOperation::IsNot;
         std::string tested = provenKey(*asked);
         if (!tested.empty() && provenWhenTrue == whereTheConditionHolds) {
            return {std::move(tested)};
         }
         return {};
      }
      const auto* const negation = dynamic_cast<const UnaryExpr*>(&condition);
      if (negation != nullptr && negation->getOperation() == UnaryOperation::Not) {
         return optionalsProven(*negation->getExpression(), !whereTheConditionHolds);
      }
      std::string bare = provenKey(condition);
      if (!bare.empty() && condition.getType().is(BuiltinType::Optional) && whereTheConditionHolds) {
         return {std::move(bare)};
      }
      return {};
   }

   void collectAssignedNames(const StatementList* statements, std::set<std::string>& found);

   void collectAssignedNames(const IfStatement* conditional, std::set<std::string>& found) {
      if (conditional == nullptr) {
         return;
      }
      collectAssignedNames(conditional->getThenStatements(), found);
      collectAssignedNames(conditional->getElseIf(), found);
      collectAssignedNames(conditional->getElseStatements(), found);
   }

   /** Every name a block gives a value to, in it or in any block inside it. */
   void collectAssignedNames(const StatementList* statements, std::set<std::string>& found) {
      if (statements == nullptr) {
         return;
      }
      for (const auto& statement : statements->getStatements()) {
         if (const auto* const assignment = dynamic_cast<const AssignStatementNode*>(statement.get());
             assignment != nullptr) {
            const auto* const target = dynamic_cast<const NameExpr*>(assignment->getLeftExpression());
            if (target == nullptr || target->getSubscript() == nullptr) {
               if (std::string key = provenKey(*assignment->getLeftExpression()); !key.empty()) {
                  found.insert(std::move(key));
               }
            }
         } else if (const auto* const conditional = dynamic_cast<const IfStatement*>(statement.get());
                    conditional != nullptr) {
            collectAssignedNames(conditional, found);
         } else if (const auto* const loop = dynamic_cast<const WhileStatement*>(statement.get()); loop != nullptr) {
            collectAssignedNames(loop->getStatements(), found);
         } else if (const auto* const walk = dynamic_cast<const ForStatementNode*>(statement.get()); walk != nullptr) {
            collectAssignedNames(walk->getStatements(), found);
         } else if (const auto* const managed = dynamic_cast<const WithStatement*>(statement.get());
                    managed != nullptr) {
            collectAssignedNames(managed->getStatements(), found);
         } else if (const auto* const attempt = dynamic_cast<const TryStatement*>(statement.get());
                    attempt != nullptr) {
            for (const StatementList* const block : attempt->getBlocks()) {
               collectAssignedNames(block, found);
            }
         }
      }
   }

   /**
    * @brief What a loop body may start a turn assuming: what was proven before the
    * loop, less every name the body gives a value to.
    *
    * The body is walked once, but every turn after the first begins where the last
    * one ended - so a proof from outside the loop that a later statement undoes is
    * no proof at the top of the next turn. A loop condition proves its names again on
    * every turn, which is its caller's to add back.
    */
   void forgetWhatALoopReassigns(const StatementList* body, std::set<std::string>& proven) {
      std::set<std::string> assigned;
      collectAssignedNames(body, assigned);
      std::erase_if(proven, [&assigned](const std::string& key) {
         return std::ranges::any_of(assigned, [&key](const std::string& name) { return undoneBy(key, name); });
      });
   }

   /**
    * The name an argument stands for, looking through the wrapper the grammar built.
    */
   const NameExpr* nameInside(const ExpressionNode& argument) {
      const ExpressionNode* const held = expressionInside(argument);
      return held == nullptr ? nullptr : dynamic_cast<const NameExpr*>(held);
   }

   /**
    * @brief Writes onto a function's symbol which of its parameters its body changes.
    *
    * The parameters are counted as the declaration writes them, 'self' included, which is
    * the same numbering a call is checked against.
    */
   void recordChangedParameters(const FunctionDefNode& function) {
      const SymbolTable* const own = function.getCurrentSymbolTable();
      const ParameterList* const parameters = function.getParameters();
      if (own == nullptr || own->getParent() == nullptr || parameters == nullptr) {
         return;
      }
      Symbol* const declared = own->getParent()->lookupInThisScope(function.getName());
      if (declared == nullptr) {
         return;
      }
      std::set<std::size_t> changed;
      std::set<std::size_t> read;
      std::size_t position = 0;
      for (const auto& parameter : parameters->getParameters()) {
         const Symbol* const symbol = own->lookupInThisScope(parameter->getName());
         if (symbol != nullptr && symbol->isChangedInPlace()) {
            changed.insert(position);
            if (symbol->isReadBesidesChanging()) {
               read.insert(position);
            }
         }
         ++position;
      }
      declared->setParametersChangedInPlace(std::move(changed));
      declared->setParametersRead(std::move(read));
   }

   /**
    * Whether this is one of the instance's own attributes.
    *
    * 'self.items' is a member and so is somewhere a function can write; 'sys.argv' is
    * built on the spot and reads the same way, so the question has to be about which
    * object is reached through rather than about the shape.
    */
   bool isAnAttributeOfSelf(const ExpressionNode* expression) {
      const auto* const access = dynamic_cast<const MemberAccessExpr*>(expression);
      if (access == nullptr) {
         return false;
      }
      const auto* const receiver = dynamic_cast<const NameExpr*>(access->getLeftExpression());
      return receiver != nullptr && receiver->getName() == "self";
   }

   /**
    * The attribute whose container a subscripted member access changes, or nothing.
    *
    * 'self.scores[key] = v' changes what the attribute holds, where 'self.scores = d'
    * replaces the attribute itself - and the subscript is the only thing telling the
    * two apart. A rule about one of them has to say which it means.
    */
   const MemberAccessExpr* subscriptedAttribute(const ExpressionNode* expression) {
      const auto* const access = dynamic_cast<const MemberAccessExpr*>(expression);
      const auto* const field
         = access == nullptr ? nullptr : dynamic_cast<const NameExpr*>(access->getRightExpression());
      return field != nullptr && field->getSubscript() != nullptr ? access : nullptr;
   }

   /**
    * The class body a member access reaches into, or nothing where it reaches none.
    *
    * Both spellings answer the same body: python reads a shared attribute through an
    * instance as readily as through the class, so a rule about one has to ask about the
    * other in the same breath.
    */
   const SymbolTable* classBodyReachedBy(const ExpressionNode* receiver, const SymbolTable* const scope) {
      const auto* const named = dynamic_cast<const NameExpr*>(receiver);
      if (named == nullptr || scope == nullptr) {
         return nullptr;
      }
      const Type held = named->getType();
      if (held.is(BuiltinType::Instance)) {
         return scope->findClass(held.getClassName());
      }
      //a method reaches its own class through 'self', which carries the instance type
      //above - this is the class written out by name, from anywhere
      return scope->findClass(named->getName());
   }

   /** The expression an argument carries, the wrapper the grammar builds removed. */
   const ExpressionNode* argumentInside(const ExpressionNode& argument) {
      const auto* const positional = dynamic_cast<const PositionalArgument*>(&argument);
      if (positional != nullptr) {
         return positional->getArgument();
      }
      const auto* const keyword = dynamic_cast<const KeywordArgument*>(&argument);
      if (keyword != nullptr) {
         return keyword->getExpression();
      }
      return &argument;
   }

   /** Whether this type letter formats its argument as a float, as python's 'f' does. */
   bool isAFloatLetter(char letter) {
      return letter == 'a' || letter == 'A' || letter == 'e' || letter == 'E' || letter == 'f' || letter == 'F'
          || letter == 'g' || letter == 'G';
   }

   /** The optional a container holds, at any depth, or an Unknown Type for none. */
   Type optionalHeldBy(const Type& type) {
      for (const Type& parameter : type.getParameters()) {
         if (parameter.is(BuiltinType::Optional)) {
            return parameter;
         }
         const Type deeper = optionalHeldBy(parameter);
         if (deeper.is(BuiltinType::Optional)) {
            return deeper;
         }
      }
      return {};
   }

   /**
    * Whether this branch cannot fall through to what follows the if.
    *
    * Only a plain return counts. sys.exit does not, fastidious not knowing it never
    * comes back - the same gap the no-return rule has.
    */
   bool certainlyLeaves(const StatementList* branch) {
      if (branch == nullptr || branch->getStatements().empty()) {
         return false;
      }
      return dynamic_cast<const ReturnStatement*>(branch->getStatements().back().get()) != nullptr;
   }

}

/**
 * @brief Checks 'scores["b"] = value' against what the container holds.
 *
 * The container's parameters are what the value and the index have to fit, rather than
 * the container itself. **mypy rejects every shape refused here**, so none of it is
 * fastidious being stricter than its linters - and python runs three of them, quietly
 * putting a str into a dict of int.
 */
namespace {

   /**
    * @brief Whether this value is an object built here, rather than one that exists already.
    *
    * A class that ends is moved rather than copied, and only something built on the
    * spot can be moved from: a call answers one, and a literal is one. A name, an
    * attribute or an element is an object something else still holds.
    */
   bool builtHere(const ExpressionNode& value) {
      return dynamic_cast<const CallExpr*>(&value) != nullptr || dynamic_cast<const DictExpr*>(&value) != nullptr
          || dynamic_cast<const ListExpr*>(&value) != nullptr || dynamic_cast<const SetExpr*>(&value) != nullptr;
   }

   /** The list literal this assignment gives a name to, where it gives one a name. */
   const ListExpr* listBeingDeclared(const AssignStatementNode& assignment) {
      if (!assignment.declaresTarget()) {
         return nullptr;
      }
      return dynamic_cast<const ListExpr*>(assignment.getRightExpression());
   }

}

/**
 * @brief Refuses a second name for an object of a class that ends.
 *
 * python would let both names mean the one object and run __del__ once; c++ copies,
 * and a class that ends has no copies to give. So the two disagree about what the
 * program means as well as the generated c++ failing to compile.
 *
 * A const reference is the translation that would agree, and it agrees for a name and
 * for a container alike - but not for an element, which a list moves when it grows.
 * Hence two messages: one that says not yet, and one that says no.
 */
void TypeInferenceVisitor::refuseSecondNameForWhatEnds(const AssignStatementNode& assignment, const NameExpr& target) {
   const ExpressionNode* const value = assignment.getRightExpression();
   //a slice of them is refused where it is written, whatever it is given to
   if (builtHere(*value) || dynamic_cast<const SliceExpr*>(value) != nullptr) {
      return;
   }
   const std::string ends = current_symbol_table->classThatEndsIn(value->getType());
   if (ends.empty()) {
      return;
   }
   const auto* const subscripted = dynamic_cast<const NameExpr*>(value);
   if (subscripted != nullptr && subscripted->getSubscript() != nullptr) {
      //a list keeps its elements in one block and moves them where it grows, so a
      //name for one would stop meaning that object - where a name for the list, or
      //for an object of its own, would go on meaning it
      report_error(assignment.getLocation(), "'" + target.getName()
                                                + "' would be a second name for an element of a list, and a list "
                                                  "moves what it holds when it grows. Read it where it is");
      return;
   }
   const Type assigned = value->getType();
   const std::string what
      = assigned.is(BuiltinType::Instance) ? "a '" + ends + "'" : describeWithArticle(assigned) + " of '" + ends + "'";
   report_error(assignment.getLocation(), "'" + target.getName() + "' would be a second name for " + what
                                             + ", which is not supported yet. Read it where it is");
}

/**
 * @brief Refuses an element a list or a set cannot hold, given to one of its methods.
 *
 * python lets a list hold anything, and mypy refuses what its declaration does not
 * allow. c++ either has no push_back for it or converts it, which turns 3.5 into 3.
 */
void TypeInferenceVisitor::refuseElementThatDoesNotFit(const MemberAccessExpr& method,
                                                       const ArgumentListNode* arguments) {
   const auto* const name = dynamic_cast<const NameExpr*>(method.getRightExpression());
   const Type container = heldByAnOptional(method.getLeftExpression()->getType());
   if (name == nullptr || arguments == nullptr || arguments->getArguments().empty()
       || container.getParameters().empty()) {
      return;
   }
   const std::string& called = name->getName();
   const bool takesAnElement
      = (container.is(BuiltinType::List)
         && (called == "append" || called == "insert" || called == "remove" || called == "index" || called == "count"))
     || (container.is(BuiltinType::Set) && (called == "add" || called == "discard" || called == "remove"));
   if (!takesAnElement) {
      return;
   }
   const std::size_t position = called == "insert" ? 1 : 0;
   if (arguments->getArguments().size() <= position) {
      return;
   }
   const Type& element = container.getParameters().front();
   const Type given = expressionInside(*arguments->getArguments()[position])->getType();
   if (!element.is(BuiltinType::Unknown) && !given.is(BuiltinType::Unknown) && !fitsDeclaredType(element, given)) {
      report_error(method.getLocation(), "Argument " + std::to_string(position + 1) + " to '" + called + "' of '"
                                            + describe(container) + "' has incompatible type '" + describe(given)
                                            + "'; expected '" + describe(element) + "'");
   }
}

/** The append whose argument a list did not build. @see refuseGivingAwayWhatEnds */
void TypeInferenceVisitor::refuseAppendingWhatEnds(const MemberAccessExpr& method, const ArgumentListNode* arguments) {
   const auto* const name = dynamic_cast<const NameExpr*>(method.getRightExpression());
   if (name == nullptr || name->getName() != "append" || arguments == nullptr) {
      return;
   }
   const std::vector<Type> holds = method.getLeftExpression()->getType().getParameters();
   for (const auto& argument : arguments->getArguments()) {
      refuseGivingAwayWhatEnds(*expressionInside(*argument), method.getLocation());
      if (!holds.empty()) {
         refuseSlicing(holds.front(), *expressionInside(*argument), method.getLocation());
      }
   }
}

/**
 * @brief Refuses a value of a class that ends being handed to a list that did not build it.
 *
 * python puts the very object into the list, so the name and the list mean one object
 * and __del__ runs once. c++ would copy, which such a class has no way to do.
 */
void TypeInferenceVisitor::refuseGivingAwayWhatEnds(const ExpressionNode& given, const yy::location& loc) {
   if (builtHere(given)) {
      return;
   }
   const std::string ends = current_symbol_table->classThatEndsIn(given.getType());
   if (ends.empty()) {
      return;
   }
   report_error(loc, "a list cannot be given a '" + ends
                        + "' that already has a name: the class ends with a destructor, so the generated c++ has no "
                          "copy to put in. Build the object where the list is");
}

/**
 * @brief Refuses the two ways a list of a class that ends cannot be written out.
 *
 * Such a list is built one object at a time, which only the statement declaring it has
 * room for: a braced literal copies its elements out of an initializer_list. And every
 * object in it has to be built there, python putting an object that already has a name
 * into the list itself where c++ would need a copy the class does not have.
 */
void TypeInferenceVisitor::validateListOfWhatEnds(const ListExpr& literal) {
   if (current_symbol_table->classThatEndsIn(literal.getType()).empty()) {
      return;
   }
   if (&literal != literalBeingDeclared) {
      report_error(literal.getLocation(),
                   "a list of '" + current_symbol_table->classThatEndsIn(literal.getType())
                      + "' can only be written out where the list is declared: the class ends with a destructor, so "
                        "the list is built one object at a time. Give the list a name of its own first");
      return;
   }
   for (const auto& element : *literal.getElements()) {
      refuseGivingAwayWhatEnds(*element, literal.getLocation());
   }
}

void TypeInferenceVisitor::validateElementAssignment(const NameExpr& target, const Type& assigned,
                                                     const yy::location& loc) {
   const Symbol* const symbol = current_symbol_table->lookup(target.getName());
   if (symbol == nullptr) {
      return;
   }
   validateWriteInto(symbol->getType(), "'" + target.getName() + "'", target.getSubscript()->getType(), assigned, loc);
}

/**
 * @brief Refuses writing into 'grid[0][1]' what python would refuse, as for 'grid[0]'.
 *
 * The question is about what holds the element, which is 'grid[0]' here: the messages
 * call it an element of the name the subscripts are taken of.
 */
void TypeInferenceVisitor::validateElementOfAnElementAssignment(const SubscriptExpr& target, const Type& assigned,
                                                                const yy::location& loc) {
   const ExpressionNode* const named = target.namedContainer();
   std::string root = "it";
   if (const auto* const name = dynamic_cast<const NameExpr*>(named); name != nullptr) {
      root = name->getName();
   } else if (const auto* const access = dynamic_cast<const MemberAccessExpr*>(named); access != nullptr) {
      const auto* const owner = dynamic_cast<const NameExpr*>(access->getLeftExpression());
      const auto* const field = dynamic_cast<const NameExpr*>(access->getRightExpression());
      if (owner != nullptr && field != nullptr) {
         root = owner->getName() + "." + field->getName();
      }
   }
   validateWriteInto(target.getContainer()->getType(), "an element of '" + root + "'", target.getIndex()->getType(),
                     assigned, loc);
}

/**
 * @brief Refuses writing an element python would refuse, of a container 'what' describes.
 *
 * 'given' is the type of the index or key the element is written at.
 */
void TypeInferenceVisitor::validateWriteInto(const Type& container, const std::string& what, const Type& given,
                                             const Type& assigned, const yy::location& loc) {
   //python raises TypeError for all three of these, so there is no element to check:
   //what is wrong is the assignment itself
   if (container.is(BuiltinType::Str)) {
      report_error(loc, what + " is a str, which cannot be changed in place - build a new one instead");
      return;
   }
   if (container.is(BuiltinType::Tuple)) {
      report_error(loc,
                   what + " is a tuple, whose contents are fixed when it is built - use a list if it has to change");
      return;
   }
   if (container.is(BuiltinType::Set)) {
      report_error(loc, what + " is a set, which has no positions - use add() to put a value in");
      return;
   }
   //a list is indexed by position, which is an int; a dict by whatever its keys are
   const std::vector<Type>& holds = container.getParameters();
   const bool isDict = container.is(BuiltinType::Dict);
   if (container.is(BuiltinType::Int) || container.is(BuiltinType::Float) || container.is(BuiltinType::Bool)) {
      report_error(loc, "'" + describe(container) + "' object does not support item assignment");
      return;
   }
   if (!isDict && !container.is(BuiltinType::List)) {
      return;
   }
   const Type index = isDict && !holds.empty() ? holds.front() : Type(BuiltinType::Int);
   const Type element = isDict ? (holds.size() > 1 ? holds.back() : Type()) : (holds.empty() ? Type() : holds.front());
   if (!fitsDeclaredType(index, given)) {
      report_error(loc, what + " is indexed by " + describeWithArticle(index) + ", so " + describeWithArticle(given)
                           + " cannot be used");
      return;
   }
   const std::string ends = current_symbol_table->classThatEndsIn(element);
   if (!ends.empty()) {
      report_error(loc, "nothing can be assigned over an element of " + what + ": it holds a '" + ends
                           + "', which ends with a destructor, so there is nothing to assign over one with");
      return;
   }
   if (!fitsDeclaredType(element, assigned)) {
      report_error(loc, std::string("incompatible types in assignment: '") + describe(assigned)
                           + "' cannot be stored in " + what + ", which holds " + describeWithArticle(element));
   }
}

namespace {

   /** @brief Names the call that answered nothing, for the message. */
   std::string whatAnswered(const ExpressionNode& receiver) {
      const auto* const call = dynamic_cast<const CallExpr*>(&receiver);
      if (call != nullptr) {
         const auto* const named = dynamic_cast<const NameExpr*>(call->getExpression());
         if (named != nullptr) {
            return "'" + named->getName() + "()'";
         }
         const auto* const method = dynamic_cast<const MemberAccessExpr*>(call->getExpression());
         const auto* const field
            = method == nullptr ? nullptr : dynamic_cast<const NameExpr*>(method->getRightExpression());
         if (field != nullptr) {
            return "'" + field->getName() + "()'";
         }
      }
      return "this";
   }

}   // namespace

/**
 * @brief Whether this assignment is a None the name cannot hold, reported when it is.
 *
 * **What a None may be assigned to is a question about the name, not about this line**,
 * which is why the rule is here rather than in SemanticValidator: 'maybe = None' is
 * right when 'maybe' was declared 'int | None' and wrong when it was not, and that
 * declaration is an earlier statement. Asked before anything else, so the message is
 * the one that names None rather than a bare kind mismatch.
 */
bool TypeInferenceVisitor::refuseNoneAssignment(const AssignStatementNode& asn, const Type& annotation) {
   if (dynamic_cast<const NoneExpr*>(asn.getRightExpression()) == nullptr) {
      return false;
   }
   const auto* const assignee = dynamic_cast<const NameExpr*>(asn.getLeftExpression());
   const Symbol* const declared = assignee == nullptr ? nullptr : current_symbol_table->lookup(assignee->getName());
   //an attribute answers the type it was declared with in __init__
   const bool attribute = dynamic_cast<const MemberAccessExpr*>(asn.getLeftExpression()) != nullptr;
   const Type allowed = !annotation.is(BuiltinType::Unknown) ? annotation
                      : declared != nullptr                  ? declared->getType()
                      : attribute                            ? asn.getLeftExpression()->getType()
                                                             : annotation;
   if (allowed.is(BuiltinType::Optional)) {
      return false;
   }
   report_error(asn.getLocation(),
                "None cannot be assigned to a variable unless the variable is declared "
                "to allow it, as in 'value: str | None = None'");
   return true;
}

/**
 * @brief Compares a tuple against the tuple type it is being assigned to, position by
 * position.
 *
 * A tuple is the one container whose parameters can be compared outright: it has a
 * fixed width and a type per position, and every element of a literal is known. A list
 * is deliberately not checked this way - mypy reads 'x: list[float] = [1]' from the
 * annotation rather than from the literal, which is more than a parameter comparison.
 * Matched against mypy shape by shape.
 */
namespace {

   /**
    * @brief The first position at which one tuple does not match another, or nothing.
    *
    * A tuple's width is part of its type and so is the type at each position, which is
    * what makes it worth comparing where a list is not: every element is known. An int
    * standing where a float is declared promotes, exactly as a scalar does.
    *
    * Answered without wording so that the two places asking - an assignment and an
    * argument - can each say it their own way and cannot drift apart on the question.
    */
   std::optional<std::size_t> firstTupleMismatch(const Type& wanted, const Type& given) {
      const std::vector<Type>& declared = wanted.getParameters();
      const std::vector<Type>& carried = given.getParameters();
      for (std::size_t at = 0; at < declared.size() && at < carried.size(); ++at) {
         const bool promotes = declared[at].is(BuiltinType::Float) && carried[at].is(BuiltinType::Int);
         if (!declared[at].is(BuiltinType::Unknown) && !carried[at].is(BuiltinType::Unknown) && !promotes
             && declared[at].getKind() != carried[at].getKind()) {
            return at;
         }
      }
      return std::nullopt;
   }

}

void TypeInferenceVisitor::validateTupleAssignment(const yy::location& loc, const Type& annotation,
                                                   const Type& assigned) {
   const std::vector<Type>& wanted = annotation.getParameters();
   const std::vector<Type>& given = assigned.getParameters();
   if (wanted.size() != given.size()) {
      report_error(loc, std::string("incompatible types in assignment: a tuple of ") + std::to_string(given.size())
                           + " cannot be assigned to a tuple of " + std::to_string(wanted.size())
                           + ". A tuple has a fixed width, so '" + describe(assigned) + "' is not "
                           + describeWithArticle(annotation));
      return;
   }
   if (const std::optional<std::size_t> at = firstTupleMismatch(annotation, assigned); at.has_value()) {
      report_error(loc, std::string("incompatible types in assignment: element ") + std::to_string(*at)
                           + " of the tuple is " + describeWithArticle(given[*at]) + " where "
                           + describeWithArticle(wanted[*at]) + " was declared");
   }
}

/**
 * @brief Gives the assigned name its type, or checks the value against the type it has.
 *
 * A name that already has one was declared by an earlier statement, so the annotation on
 * this line cannot be what the value has to fit - the declaration is. c++ gives a
 * variable one type for its whole life, and without this the mismatch is left for the
 * c++ compiler to report.
 */
void TypeInferenceVisitor::declareOrCheckTarget(const AssignStatementNode& asn, const NameExpr& target,
                                                const Type& assigned, bool fitsTheAnnotation) {
   Symbol* const symbol = current_symbol_table->lookup(target.getName());
   if (symbol == nullptr) {
      return;
   }
   if (symbol->getType().is(BuiltinType::Unknown)) {
      const Type declared = asn.getDeclaredType();
      const Type held = declared.getKind() == BuiltinType::Unknown ? assigned : declared;
      //a constant written out is held as a constexpr string_view, and a read of it has
      //to know that or it will be handed to something wanting a std::string. A local
      //keeps its std::string, which can be given a new value and added to
      symbol->setType(isWrittenOutAsAConstant() ? constantType(held, asn.getRightExpression()) : held);
      return;
   }
   if (symbol->isParameter() && !parameterPassedByValue(symbol->getType())) {
      report_error(asn.getLocation(), describeWithArticle(symbol->getType())
                                         + " parameter cannot be given a new value: copy it into a local and "
                                           "change that instead");
      return;
   }
   if (fitsTheAnnotation && !fitsDeclaredType(symbol->getType(), assigned)) {
      const bool inFull = describedAlike(assigned, symbol->getType());
      report_error(asn.getLocation(), std::string("incompatible types in assignment: '") + describe(assigned, inFull)
                                         + "' cannot be assigned to '" + target.getName() + "', which is "
                                         + describeWithArticle(symbol->getType(), inFull));
   }
}

/**
 * Whether a name declared in this scope is written out as a constant rather than as a
 * variable - a class attribute, or a module constant of a module that gets a header.
 * A root module's constants are plain variables in its own source, so they are not.
 */
bool TypeInferenceVisitor::isWrittenOutAsAConstant() const {
   if (current_symbol_table == nullptr) {
      return false;
   }
   return current_symbol_table->isClassScope() || current_symbol_table->getParent() == nullptr;
}

/** 'self.x = <expression>' is what gives an instance attribute its type, or 'self.x: T = <expression>'. */
void TypeInferenceVisitor::typeInstanceAttribute(const AssignStatementNode& asn) {
   const auto* const access = dynamic_cast<const MemberAccessExpr*>(asn.getLeftExpression());
   if (access == nullptr) {
      return;
   }
   const auto* const base = dynamic_cast<const NameExpr*>(access->getLeftExpression());
   const auto* const field = dynamic_cast<const NameExpr*>(access->getRightExpression());
   if (base == nullptr || field == nullptr || base->getName() != "self") {
      return;
   }
   const SymbolTable* const class_table = current_symbol_table->getClosestClass();
   if (class_table == nullptr) {
      return;
   }
   Symbol* const attribute = class_table->lookup(field->getName());
   if (attribute == nullptr) {
      return;
   }
   //an attribute has the one type it was declared with, and a second annotation would
   //give the c++ member a second one
   if (!attribute->getType().is(BuiltinType::Unknown)) {
      if (!asn.getAnnotation().is(BuiltinType::Unknown)) {
         report_error(asn.getLocation(), "Attribute \"" + field->getName() + "\" already defined on line "
                                            + std::to_string(attribute->getFirstLocation().begin.line));
      }
      return;
   }
   //'self.x += y' reads self.x first, which python raises AttributeError for when
   //nothing has given it a value. Only __init__ is known to run before the rest: a
   //method written above it may well have an attribute it gives no type to yet
   const SymbolTable* method = current_symbol_table;
   while (method != nullptr && method->getParent() != class_table) {
      method = method->getParent();
   }
   if (asn.isAugmented() && method != nullptr && method->getName() == "__init__") {
      report_error(asn.getLocation(), "'" + class_table->getName() + "' has no attribute '" + field->getName() + "'");
      return;
   }
   //an annotation says what the attribute holds where the value cannot - an empty list,
   //or a None that a number will replace
   const Type& annotation = asn.getAnnotation();
   const Type given = annotation.is(BuiltinType::Unknown) ? asn.getRightExpression()->getType() : annotation;
   attribute->setType(given.isAStringView() ? Type(BuiltinType::Str) : given);
}

void TypeInferenceVisitor::visit(const AssignStatementNode* asn) {
   walkAssignment(asn);
   //asked once the value has a type. A static_assert may read only what is constexpr
   const auto* const target = dynamic_cast<const NameExpr*>(asn->getLeftExpression());
   if (target != nullptr && asn->declaresACompileTimeConstant()) {
      if (Symbol* const declared = current_symbol_table->lookup(target->getName()); declared != nullptr) {
         declared->markCompileTimeConstant();
      }
   }
}

/**
 * @brief Tells int() or float() the c++ number it is stored as, where a declaration names one.
 *
 * Before the call is walked, so that what is asked of it there is asked of that type.
 * A name declared that way keeps its type when it is given another value.
 */
void TypeInferenceVisitor::noteConversionTarget(const AssignStatementNode& asn) const {
   const auto* const converted = dynamic_cast<const CallExpr*>(asn.getRightExpression());
   if (converted == nullptr) {
      return;
   }
   Type stored = asn.getDeclaredType();
   const auto* const target = dynamic_cast<const NameExpr*>(asn.getLeftExpression());
   if (stored.is(BuiltinType::Unknown) && target != nullptr && target->getSubscript() == nullptr) {
      const Symbol* const assigned = current_symbol_table->lookup(target->getName());
      stored = assigned == nullptr ? Type() : assigned->getType();
   }
   if (converted->convertsTo(stored)) {
      converted->noteDeclaredType(stored);
   }
}

void TypeInferenceVisitor::walkAssignment(const AssignStatementNode* asn) {
   //the right hand side is walked first, and it has to be: nothing else visits the
   //expression a value comes from, so a tuple subscript there would reach codegen
   //unchecked. The left side is deliberately left alone - it may be a name this very
   //statement declares, which has no type until the lines below give it one
   //
   //An empty container is allowed here and nowhere else, because this is the one place
   //something else says what it holds. getDeclaredType() is what the generated
   //declaration will use, so asking it is asking exactly the right question.
   const bool enclosing = declarationSuppliesTheType;
   const ListExpr* const enclosingDeclared = literalBeingDeclared;
   //a list literal given to a slice is told its type by the list the slice is of
   declarationSuppliesTheType = !asn->getDeclaredType().is(BuiltinType::Unknown)
                             || (dynamic_cast<const SliceExpr*>(asn->getLeftExpression()) != nullptr
                                 && dynamic_cast<const ListExpr*>(asn->getRightExpression()) != nullptr);
   literalBeingDeclared = listBeingDeclared(*asn);
   noteConversionTarget(*asn);
   const BinaryExpr* const enclosingExtension = extensionBeingWalked;
   extensionBeingWalked = asn->isAugmented() ? dynamic_cast<const BinaryExpr*>(asn->getRightExpression()) : nullptr;
   asn->getRightExpression()->accept(this);
   extensionBeingWalked = enclosingExtension;
   literalBeingDeclared = enclosingDeclared;
   declarationSuppliesTheType = enclosing;
   noteDeclaredContainer(*asn->getRightExpression(), asn->getDeclaredType());
   if (const auto* const sliced = dynamic_cast<const SliceExpr*>(asn->getLeftExpression()); sliced != nullptr) {
      validateSliceAssignment(*sliced, *asn->getRightExpression(), asn->getLocation());
      return;
   }
   forgetWhatAnAssignmentUndoes(*asn);
   //Whether the value fits the annotation belongs to this pass rather than to
   //SemanticValidator, which runs first. A right hand side that is a *name* has no type
   //until the lines below give it one, so a check asking there would answer for a
   //literal and silently skip every variable: 'value = 1.5' then 'name: str = value'
   //is the shape that catches it out. mypy reports that one, and without the check it
   //reaches the c++ compiler instead, which complains about a language the author did
   //not write.
   const Type& annotation = asn->getAnnotation();
   const Type assigned = asn->getRightExpression()->getType();
   if (refuseNoneAssignment(*asn, annotation)) {
      return;
   }
   //a call that answers nothing has nothing to bind. SemanticValidator asks this of a
   //declared function; a container's method is only typed once its receiver is
   const auto* const answering = dynamic_cast<const CallExpr*>(asn->getRightExpression());
   if (answering != nullptr && assigned.is(BuiltinType::None) && !annotation.is(BuiltinType::Optional)) {
      report_error(asn->getLocation(),
                   whatAnswered(*asn->getRightExpression()) + " answers nothing, so there is nothing to assign");
      return;
   }
   if (tooWideForTheDeclaration(annotation, assigned)) {
      report_error(asn->getLocation(),
                   "this number needs more room than an 'int' has. Write '# fastidious_type: long long' "
                   "after it, which is how a wider c++ type is asked for");
      return;
   }
   //a '# fastidious_type:' names the c++ type outright, and the value still has to fit
   //it: a float asked for as an integer loses its fraction where the generated program
   //runs, silently, while the same mismatch written as an annotation is refused. The
   //other direction stays - a whole number asked for as a double is an int to python too
   const Type directive = asn->getDirectiveType();
   if (!fitsDeclaredType(directive, assigned)) {
      report_error(asn->getLocation(), "incompatible types in assignment: " + describeWithArticle(assigned)
                                          + " cannot be stored as '" + directive.getCppName() + "'");
      return;
   }
   //what the elements hold is asked below, of each one in turn
   const bool fitsTheAnnotation = fitsDeclaredType(annotation, assigned, false);
   if (!fitsTheAnnotation) {
      const bool inFull = describedAlike(assigned, annotation);
      report_error(asn->getLocation(), std::string("incompatible types in assignment: '") + describe(assigned, inFull)
                                          + "' cannot be assigned to " + describeWithArticle(annotation, inFull));
   } else if (annotation.is(BuiltinType::Tuple) && assigned.is(BuiltinType::Tuple)) {
      validateTupleAssignment(asn->getLocation(), annotation, assigned);
   } else {
      refuseElementsTheAnnotationCannotHold(asn->getLocation(), annotation, assigned);
   }
   const Type held = annotation.is(BuiltinType::Unknown) ? asn->getLeftExpression()->getType() : annotation;
   refuseSlicing(held.is(BuiltinType::Unknown) ? assigned : held, *asn->getRightExpression(), asn->getLocation());
   if (const auto* const element = dynamic_cast<const SubscriptExpr*>(asn->getLeftExpression()); element != nullptr) {
      //the subscripts read on the way to the element are walked as any read is; the
      //name they start from is changed rather than read, and the last subscript is
      //the write the checks below are about
      const ExpressionNode* const named = element->namedContainer();
      const NameExpr* const enclosingTarget = changeTargetBeingWalked;
      changeTargetBeingWalked = dynamic_cast<const NameExpr*>(named);
      element->getContainer()->accept(this);
      changeTargetBeingWalked = enclosingTarget;
      element->getIndex()->accept(this);
      noteChangeInPlace(named);
      validateElementOfAnElementAssignment(*element, assigned, asn->getLocation());
      return;
   }
   //a subscripted target is an element rather than the name itself - 'scores["a"] = 4'
   //says nothing about what 'scores' is, and everything about what it holds
   const auto* const target = dynamic_cast<const NameExpr*>(asn->getLeftExpression());
   if (target == nullptr) {
      noteTheInstanceChanges(asn->getLeftExpression());
      if (const MemberAccessExpr* const changed = subscriptedAttribute(asn->getLeftExpression()); changed != nullptr) {
         //the left of an assignment is never walked, so the two questions every other
         //position asks on the way past have to be asked of it here
         refuseUnknownMember(*changed);
         noteChangeInPlace(changed);
      }
      typeInstanceAttribute(*asn);
      return;
   }
   if (target->getSubscript() != nullptr) {
      //writing into a container is changing it, which a const reference cannot do
      noteChangeInPlace(target);
      validateElementAssignment(*target, assigned, asn->getLocation());
      return;
   }

   //python extends a list in place, the caller's too when the list is a parameter
   if (asn->addedToAList() != nullptr) {
      noteChangeInPlace(target);
      return;
   }
   refuseSecondNameForWhatEnds(*asn, *target);
   declareOrCheckTarget(*asn, *target, assigned, fitsTheAnnotation);
}

namespace {

   /**
    * @brief Whether an expression is a call to .keys() on a dict.
    *
    * Iterating that, or asking whether it holds something, is the long way round - the
    * dict answers both itself. pylint says so as C0201 consider-iterating-dictionary.
    */
   bool isDictKeys(const ExpressionNode* expression) {
      const auto* const call = dynamic_cast<const CallExpr*>(expression);
      if (call == nullptr) {
         return false;
      }
      const auto* const method = dynamic_cast<const MemberAccessExpr*>(call->getExpression());
      if (method == nullptr || !method->getLeftExpression()->getType().is(BuiltinType::Dict)) {
         return false;
      }
      const auto* const name = dynamic_cast<const NameExpr*>(method->getRightExpression());
      return name != nullptr && name->getName() == "keys";
   }

}

namespace {

   /**
    * @brief Whether an expression names storage, so that its address can be taken.
    *
    * python's 'is' asks whether two names denote the same object, which fastidious
    * translates to comparing addresses. A literal or a call result has no address to
    * compare, so those are refused rather than emitted as c++ that will not compile.
    */
   bool hasAnAddress(const ExpressionNode* expression) {
      return dynamic_cast<const NameExpr*>(expression) != nullptr
          || dynamic_cast<const MemberAccessExpr*>(expression) != nullptr;
   }

}

/**
 * @brief Refuses an operand of arithmetic that may be holding nothing.
 *
 * Arithmetic and concatenation read the value. A comparison does not and is left
 * alone: c++ and python agree that an absent optional is simply not equal.
 */
void TypeInferenceVisitor::refuseUnprovenOperands(const BinaryExpr& be) {
   if (!isArithmetic(be.getOperation()) && !isOrdering(be.getOperation())) {
      return;
   }
   refuseUnprovenOptional(*be.getLeftExpression());
   refuseUnprovenOptional(*be.getRightExpression());
}

/**
 * @brief Refuses a repetition by something that is not a whole number.
 *
 * `text * 3` repeats, and only a whole number of times means anything - python raises
 * TypeError for the rest, and c++ has no operator* for a string at all.
 */
void TypeInferenceVisitor::refuseWrongRepetitionCount(const BinaryExpr& be) {
   if (be.getOperation() != BinaryOperation::Star) {
      return;
   }
   const Type left = be.getLeftExpression()->getType();
   const Type right = be.getRightExpression()->getType();
   const bool leftRepeats = left.is(BuiltinType::Str) || left.is(BuiltinType::List);
   const bool rightRepeats = right.is(BuiltinType::Str) || right.is(BuiltinType::List);
   const Type counted = leftRepeats ? right : left;
   if ((!leftRepeats && !rightRepeats) || counted.is(BuiltinType::Int) || counted.is(BuiltinType::Unknown)) {
      return;
   }
   report_error(be.getLocation(), describeWithArticle(leftRepeats ? left : right)
                                     + " is repeated a whole number of times, and " + describeWithArticle(counted)
                                     + " is not one");
}

/** Refuses a division by a zero written out, which python raises ZeroDivisionError for. */
void TypeInferenceVisitor::refuseDivisionByWrittenOutZero(const BinaryExpr& be) {
   if (be.getOperation() != BinaryOperation::Slash && be.getOperation() != BinaryOperation::FloorDivide
       && be.getOperation() != BinaryOperation::Modulo) {
      return;
   }
   const auto* const divisor = dynamic_cast<const NumberExpr*>(be.getRightExpression());
   const bool isZero = divisor != nullptr && std::visit([](auto value) { return value == 0; }, divisor->getNumber());
   if (isZero) {
      report_error(be.getLocation(), "division by zero");
   }
}

/** Refuses a shift by a negative count written out, which python raises ValueError for. */
void TypeInferenceVisitor::refuseNegativeShiftCount(const BinaryExpr& be) {
   if (be.getOperation() != BinaryOperation::LeftShift && be.getOperation() != BinaryOperation::RightShift) {
      return;
   }
   const ConstantNumber count = wholeNumberValueOf(*be.getRightExpression());
   if (count.isConstant && count.value < 0) {
      report_error(be.getLocation(), "negative shift count");
   }
}

/**
 * @brief Refuses an int raised to an int whose sign only a run knows.
 *
 * python answers an int where the exponent is not negative and a float where it is,
 * and c++ has to give the expression one type before it runs.
 */
void TypeInferenceVisitor::refuseExponentOfUnknownSign(const BinaryExpr& be) {
   const auto isWhole = [](const Type& type) {
      const Type held = heldByAnOptional(type);
      return held.is(BuiltinType::Int) || held.is(BuiltinType::Bool);
   };
   if (be.getOperation() != BinaryOperation::Power || !isWhole(be.getLeftExpression()->getType())
       || !isWhole(be.getRightExpression()->getType()) || wholeNumberValueOf(*be.getRightExpression()).isConstant) {
      return;
   }
   report_error(be.getLocation(),
                "an int raised to an int is an int or a float depending on the exponent's sign, "
                "which only a run knows: write the exponent out, or raise a float");
}

namespace {

   /** An ordering or an arithmetic operator as python spells it in a TypeError. */
   std::string spelledOperator(BinaryOperation operation) {
      switch (operation) {
         case BinaryOperation::Less:
            return "<";
         case BinaryOperation::LessEqual:
            return "<=";
         case BinaryOperation::Greater:
            return ">";
         case BinaryOperation::GreaterEqual:
            return ">=";
         case BinaryOperation::Plus:
            return "+";
         case BinaryOperation::Minus:
            return "-";
         case BinaryOperation::Power:
            return "** or pow()";
         case BinaryOperation::Slash:
            return "/";
         case BinaryOperation::FloorDivide:
            return "//";
         case BinaryOperation::Modulo:
            return "%";
         case BinaryOperation::BitAnd:
            return "&";
         case BinaryOperation::BitOr:
            return "|";
         case BinaryOperation::BitXor:
            return "^";
         case BinaryOperation::LeftShift:
            return "<<";
         case BinaryOperation::RightShift:
            return ">>";
         default:
            return "*";
      }
   }

}

/**
 * @brief Refuses arithmetic whose two operands mean nothing together.
 *
 * `'alpha' + 1` is the sharp one: python raises TypeError and mypy reports it, where
 * the generated c++ compiles as pointer arithmetic and prints `lpha`. A silent wrong
 * answer outranks c++ that will not compile, and without this rule nothing asks.
 *
 * The two messages are a real distinction rather than politeness. Where python refuses
 * the pair itself the refusal is permanent and says so in python's own words; where
 * python joins or subtracts them it is fastidious that has nothing to write, and a
 * backlog entry names what it waits for.
 */
namespace {

   /** What a list holds, Unknown where nothing says. */
   Type elementOf(const Type& list) {
      return list.getParameters().empty() ? Type() : list.getParameters().front();
   }

   /** Whether every element of a tuple may stand where the list's elements do. */
   bool tupleFitsTheList(const Type& list, const Type& tuple) {
      const Type element = elementOf(list);
      return std::ranges::all_of(tuple.getParameters(),
                                 [&](const Type& held) { return fitsDeclaredType(element, held); });
   }

}

/**
 * @brief Refuses extending a list with a tuple a call answers, answering whether it did.
 *
 * Each element is reached with std::get, so anything but a tuple written out, a name or
 * an attribute would be worked out once per element.
 */
bool TypeInferenceVisitor::refuseTupleWorkedOutPerElement(const ExpressionNode& added) {
   const ExpressionNode* const tuple = expressionInside(added);
   const auto* const name = dynamic_cast<const NameExpr*>(tuple);
   if (dynamic_cast<const TupleExpr*>(tuple) != nullptr || (name != nullptr && name->getSubscript() == nullptr)
       || dynamic_cast<const MemberAccessExpr*>(tuple) != nullptr) {
      return false;
   }
   report_error(tuple->getLocation(),
                "python works out this tuple once, and the c++ would once per element: put it in a name first");
   return true;
}

void TypeInferenceVisitor::refuseOperandsThatDoNotFit(const BinaryExpr& be) {
   const Type left = be.getLeftExpression()->getType();
   const Type right = be.getRightExpression()->getType();
   if (be.getOperation() == BinaryOperation::Modulo && heldByAnOptional(left).is(BuiltinType::Str)) {
      report_error(be.getLocation(), "Formatting a regular string which could be an f-string");
      return;
   }
   const OperandFit fit = operandsFit(be.getOperation(), left, right);
   if (fit == OperandFit::Works) {
      return;
   }
   //a repetition has a message of its own, which names which side is not a count, so
   //one mistake keeps to one message
   if (be.getOperation() == BinaryOperation::Star
       && (left.is(BuiltinType::Str) || left.is(BuiltinType::List) || right.is(BuiltinType::Str)
           || right.is(BuiltinType::List))) {
      return;
   }
   const std::string spelled = spelledOperator(be.getOperation());
   //python extends the list in place with whatever it was given, a tuple as well
   if (&be == extensionBeingWalked && left.is(BuiltinType::List)
       && (right.is(BuiltinType::List) || right.is(BuiltinType::Tuple))) {
      if (right.is(BuiltinType::Tuple) && tupleFitsTheList(left, right)) {
         refuseTupleWorkedOutPerElement(*be.getRightExpression());
         return;
      }
      //mypy's sentence
      report_error(be.getLocation(), "'" + spelled + "=' on " + describeWithArticle(left, true)
                                        + " has incompatible type '" + describe(right, true) + "'; expected 'Iterable["
                                        + describe(elementOf(left), true) + "]'");
      return;
   }
   if (fit == OperandFit::RefusedByPython) {
      //python's own sentence, which is the one an author has already seen it raise
      report_error(be.getLocation(), "unsupported operand type(s) for " + spelled + ": '" + describe(left) + "' and '"
                                        + describe(right) + "'");
      return;
   }
   const bool inFull = describedAlike(left, right);
   report_error(be.getLocation(), "fastidious has no c++ meaning for '" + describe(left, inFull) + "' " + spelled + " '"
                                     + describe(right, inFull) + "' yet");
}

namespace {

   /** @brief One place inside a container that holds what its declaration refuses. */
   struct ElementMismatch {
      Type container;
      std::size_t at = 0;
      Type given;
      Type declared;
   };

   /**
    * @brief The innermost place where a container holds a kind its declaration refuses.
    *
    * The innermost, because describe() names only the outer kind: a `list[list[int]]`
    * given `[[0.5]]` is a list where a list was declared, and the float is the news.
    */
   std::optional<ElementMismatch> elementMismatch(const Type& annotation, const Type& assigned) {
      const std::vector<Type>& declared = annotation.getParameters();
      const std::vector<Type>& given = assigned.getParameters();
      if (annotation.getKind() != assigned.getKind() || declared.size() != given.size()) {
         return std::nullopt;
      }
      const auto isANumber = [](const Type& type) {
         return type.is(BuiltinType::Int) || type.is(BuiltinType::Float) || type.is(BuiltinType::Bool);
      };
      for (std::size_t at = 0; at < declared.size(); ++at) {
         if (declared[at].is(BuiltinType::Unknown) || given[at].is(BuiltinType::Unknown)) {
            continue;
         }
         if (declared[at].getKind() == given[at].getKind()) {
            if (auto inner = elementMismatch(declared[at], given[at])) {
               return inner;
            }
            continue;
         }
         const bool narrows = given[at].is(BuiltinType::Float) && !declared[at].is(BuiltinType::Float);
         if (isANumber(declared[at]) && isANumber(given[at]) && !narrows) {
            continue;
         }
         return ElementMismatch {.container = annotation, .at = at, .given = given[at], .declared = declared[at]};
      }
      return std::nullopt;
   }

}

/**
 * @brief Refuses a container declared to hold one kind and given another.
 *
 * `letters: set[int] = {"a", "b"}` is a `std::unordered_set<int>` built from a
 * `std::unordered_set<std::string>`, which does not convert. mypy refuses it too.
 *
 * Only kinds that cannot overlap: `values: list[float] = [1, 2]` is clean to mypy and
 * has to stay so, an int literal standing for a float being ordinary python. The other
 * way round is refused, since `std::vector<int>{0.5}` is a narrowing c++ will not
 * compile. A tuple is checked more closely by a rule of its own, position by position.
 */
void TypeInferenceVisitor::refuseElementsTheAnnotationCannotHold(const yy::location& where, const Type& annotation,
                                                                 const Type& assigned) {
   //a container given where one or None was declared is compared with the container
   if (annotation.is(BuiltinType::Optional) && !assigned.is(BuiltinType::Optional) && !assigned.is(BuiltinType::None)) {
      refuseElementsTheAnnotationCannotHold(where, annotation.getValueType(), assigned);
      return;
   }
   const std::optional<ElementMismatch> wrong = elementMismatch(annotation, assigned);
   if (!wrong) {
      return;
   }
   //an optional holds one value rather than a run of them, so what is wrong is the
   //whole assignment - which is the sentence every other mismatch takes, and what mypy
   //reports for it too
   if (annotation.is(BuiltinType::Optional)) {
      report_error(where, "incompatible types in assignment: '" + describe(assigned) + "' cannot be assigned to "
                             + describeWithArticle(annotation));
      return;
   }
   report_error(where, incompatibleInside(wrong->container, wrong->at, wrong->given, wrong->declared));
}

/**
 * @brief Refuses '==' between kinds that can never be equal.
 *
 * python compares anything with anything and answers False. c++ needs an operator== for
 * the pair, and between a str and a number there is none: the literal decays to a
 * pointer and what gets compared is an address. mypy refuses the same shapes.
 *
 * **About kinds rather than values, on purpose.** mypy refuses `"a" == "b"` too, having
 * narrowed each literal to a type of its own - but two str are a comparison fastidious
 * answers perfectly well, so that is cleverness about constants rather than about what
 * can be compared.
 */
namespace {

   /**
    * @brief Whether two types could ever describe the same value.
    *
    * mypy asks this of '==', 'is' and 'in' alike and calls all three answers
    * comparison-overlap, so fastidious asks it once: the three are the same question
    * about two kinds, and a second copy of it is a second thing to keep in step.
    *
    * Asked of KINDS rather than values. mypy narrows each literal to a type of its
    * own and so refuses '"a" == "b"', which fastidious answers perfectly well; what is
    * worth refusing is only a pair that could never meet - the numbers all can.
    */
   bool kindsCanOverlap(const Type& leftHeld, const Type& rightHeld) {
      //an optional is compared through what it holds, which is what c++ does with one
      const Type left = leftHeld.is(BuiltinType::Optional) ? leftHeld.getValueType() : leftHeld;
      const Type right = rightHeld.is(BuiltinType::Optional) ? rightHeld.getValueType() : rightHeld;
      //None is the business of the rules about optionals, and a kind nothing is known
      //about cannot be said to disagree with anything
      if (left.is(BuiltinType::Unknown) || right.is(BuiltinType::Unknown) || left.is(BuiltinType::None)
          || right.is(BuiltinType::None)) {
         return true;
      }
      const auto isANumber = [](const Type& type) {
         return type.is(BuiltinType::Int) || type.is(BuiltinType::Float) || type.is(BuiltinType::Bool);
      };
      return left.getKind() == right.getKind() || (isANumber(left) && isANumber(right));
   }

   /** What a container holds, for the one question 'in' asks of it. */
   Type heldBy(const Type& container) {
      //a str holds str: 'in' over one asks about a substring rather than a character,
      //python having no character type
      if (container.is(BuiltinType::Str)) {
         return Type(BuiltinType::Str);
      }
      //a dict is asked about its keys, which are its first parameter
      return container.getParameters().empty() ? Type() : container.getParameters().front();
   }

}

/**
 * @brief Refuses an order c++ would answer differently from python, or not at all.
 *
 * Two numbers and two strs mean the same in both: a std::string compares its bytes as
 * unsigned, which orders utf-8 as python orders code points. python's '<' on two sets
 * asks for a subset where c++'s compares them element by element.
 */
void TypeInferenceVisitor::refuseUnorderedOperands(const BinaryExpr& comparison) {
   if (!isOrdering(comparison.getOperation())) {
      return;
   }
   const Type left = heldByAnOptional(comparison.getLeftExpression()->getType());
   const Type right = heldByAnOptional(comparison.getRightExpression()->getType());
   if (left.is(BuiltinType::Unknown) || right.is(BuiltinType::Unknown)) {
      return;
   }
   const auto isANumber = [](const Type& type) {
      return type.is(BuiltinType::Int) || type.is(BuiltinType::Float) || type.is(BuiltinType::Bool);
   };
   if ((isANumber(left) && isANumber(right)) || (left.is(BuiltinType::Str) && right.is(BuiltinType::Str))) {
      return;
   }
   const std::string spelled = spelledOperator(comparison.getOperation());
   if (left.is(BuiltinType::Set) && right.is(BuiltinType::Set)) {
      report_error(comparison.getLocation(), "'" + spelled + "' between two sets asks whether one is a subset of the "
                                             "other, which fastidious does not understand yet");
   } else if (left.is(BuiltinType::Instance) && right.is(BuiltinType::Instance)) {
      report_error(comparison.getLocation(), "'" + left.getClassName()
                                                + "' says nothing about how two objects are ordered, and "
                                                  "fastidious does not understand __lt__ yet");
   } else if (left.getKind() == right.getKind() && (left.is(BuiltinType::List) || left.is(BuiltinType::Tuple))) {
      report_error(comparison.getLocation(),
                   "fastidious orders numbers and strs, and does not order two " + describe(left) + "s yet");
   } else {
      report_error(comparison.getLocation(), "Unsupported operand types for " + spelled + " (\"" + describe(left)
                                                + "\" and \"" + describe(right) + "\")");
   }
}

namespace {

   /** The class of an object this type is or holds anywhere, empty where there is none. */
   std::string classInside(const Type& type) {
      if (type.is(BuiltinType::Instance)) {
         return type.getClassName();
      }
      for (const Type& i : type.getParameters()) {
         if (std::string found = classInside(i); !found.empty()) {
            return found;
         }
      }
      return {};
   }

   bool isANumberKind(const Type& type) {
      return type.is(BuiltinType::Int) || type.is(BuiltinType::Float) || type.is(BuiltinType::Bool);
   }

   /** Two scalars c++ compares with each other: two numbers, or two strs. */
   bool scalarsCompare(const Type& left, const Type& right) {
      return (isANumberKind(left) && isANumberKind(right)) || (left.is(BuiltinType::Str) && right.is(BuiltinType::Str));
   }

   /** Whether two containers of one kind hold a str in one where the other holds a number. */
   bool elementsNeverMeet(const Type& left, const Type& right) {
      const std::vector<Type>& leftHeld = left.getParameters();
      const std::vector<Type>& rightHeld = right.getParameters();
      if (leftHeld.size() != rightHeld.size()) {
         return false;
      }
      for (std::size_t i = 0; i < leftHeld.size(); ++i) {
         if ((leftHeld[i].is(BuiltinType::Str) && isANumberKind(rightHeld[i]))
             || (isANumberKind(leftHeld[i]) && rightHeld[i].is(BuiltinType::Str))) {
            return true;
         }
      }
      return false;
   }

   /** Whether two containers of one kind hold elements c++ compares with each other. */
   bool elementsCompare(const Type& left, const Type& right) {
      const std::vector<Type>& leftHeld = left.getParameters();
      const std::vector<Type>& rightHeld = right.getParameters();
      if (leftHeld == rightHeld) {
         return true;
      }
      if (leftHeld.size() != rightHeld.size()) {
         return false;
      }
      for (std::size_t i = 0; i < leftHeld.size(); ++i) {
         if (!(leftHeld[i] == rightHeld[i]) && !scalarsCompare(leftHeld[i], rightHeld[i])) {
            return false;
         }
      }
      return true;
   }

}

/**
 * @brief Refuses == and != where c++ has no answer to give.
 *
 * An object of a class compares by identity in python until the class declares
 * __eq__, and a class here has no operator==. Two containers of different element
 * types are compared element by element, which c++ manages for numbers and strs and
 * not for containers of different types inside them. A set is unordered, so two of
 * different types have no sequence to walk side by side.
 */
void TypeInferenceVisitor::refuseEqualityWithoutAnAnswer(const BinaryExpr& comparison) {
   if (comparison.getOperation() != BinaryOperation::EqEqual
       && comparison.getOperation() != BinaryOperation::NotEqual) {
      return;
   }
   const Type left = heldByAnOptional(comparison.getLeftExpression()->getType());
   const Type right = heldByAnOptional(comparison.getRightExpression()->getType());
   std::string className = classInside(left);
   if (className.empty()) {
      className = classInside(right);
   }
   if (!className.empty() && current_symbol_table->classDeclares(className, "__eq__")) {
      report_error(comparison.getLocation(), "'==' over a '" + className + "' is not supported yet: its '__eq__' "
                                                "would have to become c++'s 'operator=='");
   } else if (!className.empty() && left.is(BuiltinType::Instance) && right.is(BuiltinType::Instance)) {
      report_error(comparison.getLocation(), "'" + className
                                                + "' has no __eq__, so '==' asks whether the two are the same "
                                                  "object. Ask that with 'is'");
   } else if (!className.empty()) {
      report_error(comparison.getLocation(), "comparing these compares the '" + className
                                                + "' objects they hold, which have no __eq__ to compare them with");
   } else if (left.getKind() == right.getKind() && elementsNeverMeet(left, right)) {
      report_error(comparison.getLocation(), describeWithArticle(left) + " of " + describe(left.getParameters().back())
                                                + " and " + describeWithArticle(right) + " of "
                                                + describe(right.getParameters().back())
                                                + " can never be equal, so comparing them asks nothing");
   } else if (left.is(BuiltinType::Set) && right.is(BuiltinType::Set)
              && left.getParameters() != right.getParameters()) {
      report_error(comparison.getLocation(), "comparing two sets that hold different types is not understood yet");
   } else if (left.getKind() == right.getKind() && !elementsCompare(left, right)) {
      report_error(comparison.getLocation(), "comparing " + describeWithArticle(left) + " with "
                                                + describeWithArticle(right)
                                                + " is not understood yet: what they hold differs in type, and c++ "
                                                  "compares only numbers and strs of different types");
   }
}

/**
 * @brief Refuses a bool compared with a number written out.
 *
 * A bool is False or True, 0 or 1, so a comparison with any other number has the
 * same answer every run, which gcc refuses (-Wbool-compare); one with 0 or 1 asks
 * what the bool itself already says.
 */
void TypeInferenceVisitor::refuseBoolAgainstANumber(const BinaryExpr& comparison) {
   if (!isAComparison(comparison.getOperation()) || comparison.getOperation() == BinaryOperation::In
       || comparison.getOperation() == BinaryOperation::NotIn) {
      return;
   }
   const ExpressionNode* const left = comparison.getLeftExpression();
   const ExpressionNode* const right = comparison.getRightExpression();
   const bool leftIsANumber = dynamic_cast<const NumberExpr*>(left) != nullptr;
   const bool rightIsANumber = dynamic_cast<const NumberExpr*>(right) != nullptr;
   if ((leftIsANumber && right->getType().is(BuiltinType::Bool))
       || (rightIsANumber && left->getType().is(BuiltinType::Bool))) {
      report_error(comparison.getLocation(),
                   "a bool is compared with a number here, and a bool is only ever "
                   "False or True: use it as a condition, or 'not' it");
   }
}

void TypeInferenceVisitor::refuseComparisonOfDisjointKinds(const BinaryExpr& comparison) {
   if (comparison.getOperation() != BinaryOperation::EqEqual
       && comparison.getOperation() != BinaryOperation::NotEqual) {
      return;
   }
   const Type left = comparison.getLeftExpression()->getType();
   const Type right = comparison.getRightExpression()->getType();
   if (kindsCanOverlap(left, right)) {
      return;
   }
   report_error(comparison.getLocation(), describeWithArticle(left) + " and " + describeWithArticle(right)
                                             + " can never be equal, so comparing them asks nothing");
}

/**
 * @brief What `is` and `is not` may be asked of.
 *
 * `is` asks whether two names denote the same object, which fastidious answers by
 * comparing their addresses - so both sides need one. `x is None` on an optional is
 * the exception: that asks whether it holds anything, a question about the value
 * rather than about where it lives.
 *
 * **It has to be asked in this pass**: an annotated local has no type until
 * visit(AssignStatementNode) here gives it one, so to SemanticValidator an optional is
 * indistinguishable from a literal comparison.
 */
void TypeInferenceVisitor::validateIdentityComparison(const BinaryExpr& comparison) {
   if (comparison.optionalComparedWithNone() != nullptr) {
      return;
   }
   //python names the operator the author wrote and offers the comparison that matches
   //it - "is not" with 'int' literal. Did you mean "!="?
   const std::string spelled = comparison.getOperation() == BinaryOperation::IsNot ? "is not" : "is";
   if (comparison.comparedAgainstNone() != nullptr) {
      //None is not a value with storage to point at, so the address sentence below says
      //nothing an author can act on here. The way out is the declaration, which is what
      //the sibling message about assigning None already asks for, in these words
      report_error(comparison.getLocation(), "only a variable declared to hold None can be compared with '" + spelled
                                                + " None', as in 'value: str | None = None'");
      return;
   }
   if (!hasAnAddress(comparison.getLeftExpression()) || !hasAnAddress(comparison.getRightExpression())) {
      const std::string compared = comparison.getOperation() == BinaryOperation::IsNot ? "!=" : "==";
      report_error(comparison.getLocation(),
                   "both sides of '" + spelled + "' must be a variable: use '" + compared + "' to compare values");
      return;
   }
   if (!kindsCanOverlap(comparison.getLeftExpression()->getType(), comparison.getRightExpression()->getType())) {
      //two names of kinds that can never meet are never the same object either, and
      //their addresses are of unrelated types, which c++ will not compare at all
      report_error(comparison.getLocation(), describeWithArticle(comparison.getLeftExpression()->getType()) + " and "
                                                + describeWithArticle(comparison.getRightExpression()->getType())
                                                + " can never be the same object, so comparing them asks nothing");
   }
}

/**
 * @brief Refuses a parameter that may be None and whose container the body changes.
 *
 * python hands the function the caller's own list, and `None` where there is none.
 * c++ has no reference to an optional that binds to both: a `std::vector` passed as
 * a `std::optional` is a converted copy, which a non-const reference will not take
 * and which the caller would not see changed in any case, and `std::nullopt` is a
 * temporary as well.
 */
void TypeInferenceVisitor::refuseChangedOptionalParameters(const FunctionDefNode& function) {
   const SymbolTable* const own = function.getCurrentSymbolTable();
   const ParameterList* const parameters = function.getParameters();
   if (own == nullptr || parameters == nullptr) {
      return;
   }
   for (const auto& parameter : parameters->getParameters()) {
      const Symbol* const symbol = own->lookupInThisScope(parameter->getName());
      if (symbol == nullptr || !symbol->isChangedInPlace() || !parameter->getType().is(BuiltinType::Optional)) {
         continue;
      }
      report_error(parameter->getLocation(),
                   "'" + function.getName() + "' changes what '" + parameter->getName()
                      + "' holds, and changing a container through a parameter that may be None is not supported "
                        "yet: check for None before the call and declare the parameter as "
                      + describeWithArticle(parameter->getType().getValueType()));
   }
}

/** Starts a block with nothing reassigned in it yet, answering what was before it. */
std::set<const Symbol*> TypeInferenceVisitor::enterBlock() {
   std::set<const Symbol*> before;
   std::swap(before, reassignedInBlock);
   return before;
}

/**
 * @brief Puts back what was proven before a block, less every variable it reassigned.
 *
 * What a block proves ends with it, and so does a proof from outside of a variable the
 * block gave another value - assigning to a name declared outside the block changes
 * that variable, not a copy. A name the block declared for itself is another symbol
 * and leaves the outside one proven. What was reassigned is handed on to the block
 * around this one, which has the same question to answer.
 */
void TypeInferenceVisitor::leaveBlock(std::set<std::string> provenBefore, std::set<const Symbol*> reassignedBefore,
                                      const SymbolTable& outside) {
   std::erase_if(provenBefore, [&](const std::string& name) {
      const Symbol* const variable = outside.lookup(name);
      return variable != nullptr && reassignedInBlock.contains(variable);
   });
   optionalsProvenPresent = std::move(provenBefore);
   reassignedInBlock.insert(reassignedBefore.begin(), reassignedBefore.end());
}

/** Notes an 'and' or an 'or' whose answer is asked only whether it is true. */
void TypeInferenceVisitor::noteTestedForTruth(const ExpressionNode& tested) {
   if (const auto* const binary = dynamic_cast<const BinaryExpr*>(&tested);
       binary != nullptr && isBooleanOperation(binary->getOperation())) {
      testedForTruth.insert(binary);
   }
}

/**
 * @brief Walks an 'and' or an 'or', whose operands c++ evaluates in the order python does.
 *
 * The right operand runs only where the left one has decided nothing, so what the left
 * one proves about an optional holds while the right one is walked: 'a is not None and
 * a + 1' is as safe as the same test written as an if.
 *
 * **Only the truth of the answer is supported yet.** python answers one of the operands
 * rather than True or False, and '||' answers a bool - the same thing exactly where
 * both operands are bools, or where nothing but the truth of the answer is asked.
 */
void TypeInferenceVisitor::visitBooleanOperation(const BinaryExpr& be) {
   const bool isAnd = be.getOperation() == BinaryOperation::And;
   const std::string spelled = isAnd ? "and" : "or";
   noteTestedForTruth(*be.getLeftExpression());
   noteTestedForTruth(*be.getRightExpression());
   be.getLeftExpression()->accept(this);
   validateCondition(*be.getLeftExpression(), "an operand of '" + spelled + "'");
   const std::set<std::string> enclosingProven = optionalsProvenPresent;
   const std::set<std::string> provenByTheLeft = optionalsProven(*be.getLeftExpression(), isAnd);
   optionalsProvenPresent.insert(provenByTheLeft.begin(), provenByTheLeft.end());
   be.getRightExpression()->accept(this);
   optionalsProvenPresent = enclosingProven;
   validateCondition(*be.getRightExpression(), "an operand of '" + spelled + "'");
   if (testedForTruth.contains(&be)) {
      return;
   }
   const Type left = be.getLeftExpression()->getType();
   const Type right = be.getRightExpression()->getType();
   if (!typeOfBooleanOperation(be.getOperation(), left, right).has_value()) {
      report_error(be.getLocation(), "this '" + spelled + "' answers either " + describeWithArticle(left) + " or "
                                        + describeWithArticle(right) + ", and c++ has to give it one type");
      return;
   }
   if (left.is(BuiltinType::Bool) && right.is(BuiltinType::Bool)) {
      return;   //'||' and '&&' answer exactly what python does
   }
   refuseOperandReadTwice(be);
}

namespace {
   /** Whether reading this a second time reads the same thing and does nothing else. */
   bool isOnlyAName(const ExpressionNode& operand) {
      if (const auto* const name = dynamic_cast<const NameExpr*>(&operand); name != nullptr) {
         return name->getSubscript() == nullptr;
      }
      const auto* const member = dynamic_cast<const MemberAccessExpr*>(&operand);
      return member != nullptr && isOnlyAName(*member->getLeftExpression())
          && isOnlyAName(*member->getRightExpression());
   }

   /**
    * The operand of a chain that is read twice and is not tested yet: the last of the
    * left side's. Every other one belongs to an 'and' or an 'or' further in, which
    * asks about it itself.
    */
   const ExpressionNode& lastOperandOf(const ExpressionNode& side, BinaryOperation operation) {
      const auto* const chained = dynamic_cast<const BinaryExpr*>(&side);
      if (chained != nullptr && chained->getOperation() == operation) {
         return lastOperandOf(*chained->getRightExpression(), operation);
      }
      return side;
   }
}

/**
 * @brief Refuses a left operand that the c++ would read twice and python reads once.
 *
 * `a or b` is written `a ? a : b`, which reads `a` once to test it and again to answer
 * it. That is the same thing for a name and something else for a call, which would run
 * twice. Naming the value first is what python programs do anyway when it is used again.
 */
void TypeInferenceVisitor::refuseOperandReadTwice(const BinaryExpr& be) {
   const ExpressionNode& readTwice = lastOperandOf(*be.getLeftExpression(), be.getOperation());
   if (isOnlyAName(readTwice)) {
      return;
   }
   const std::string spelled = be.getOperation() == BinaryOperation::And ? "and" : "or";
   //reading a literal twice is harmless, and asking it anything is pointless
   if (dynamic_cast<const NumberExpr*>(&readTwice) != nullptr || dynamic_cast<const StringExpr*>(&readTwice) != nullptr
       || dynamic_cast<const BoolExpr*>(&readTwice) != nullptr || dynamic_cast<const NoneExpr*>(&readTwice) != nullptr
       || dynamic_cast<const ListExpr*>(&readTwice) != nullptr) {
      report_error(readTwice.getLocation(), "this operand of '" + spelled + "' is written out, so it decides the "
                                            "answer the same way every run: write the operand it answers instead");
      return;
   }
   report_error(readTwice.getLocation(), "the c++ for '" + spelled + "' reads this operand twice, where python reads "
                                         "it once: give it a name first and use the name here");
}

void TypeInferenceVisitor::visit(const BinaryExpr* be) {
   if (isBooleanOperation(be->getOperation())) {
      visitBooleanOperation(*be);
      return;
   }
   const bool enclosingOrder = orderIsUnspecified;
   enterUnsequencedRegion(true);
   be->getLeftExpression()->accept(this);
   be->getRightExpression()->accept(this);
   orderIsUnspecified = enclosingOrder;
   if (be->getOperation() == BinaryOperation::Is || be->getOperation() == BinaryOperation::IsNot) {
      validateIdentityComparison(*be);
      return;
   }
   if (be->getOperation() != BinaryOperation::In && be->getOperation() != BinaryOperation::NotIn) {
      refuseUnprovenOperands(*be);
      refuseWrongRepetitionCount(*be);
      refuseOperandsThatDoNotFit(*be);
      refuseExponentOfUnknownSign(*be);
      refuseDivisionByWrittenOutZero(*be);
      refuseNegativeShiftCount(*be);
      refuseComparisonOfDisjointKinds(*be);
      refuseEqualityWithoutAnAnswer(*be);
      refuseBoolAgainstANumber(*be);
      refuseUnorderedOperands(*be);
      return;
   }
   //python asks 'is this in that' of anything iterable. fastidious answers it for the
   //four containers c++ can answer it about in one expression, and refuses the rest
   //rather than generating something that will not compile. The type is only known by
   //this pass, which is why the check is not in SemanticValidator
   //'k in d.keys()' asks what 'k in d' asks, the long way round. pylint calls it
   //C0201 consider-iterating-dictionary, so fastidious refuses it rather than quietly
   //accepting the roundabout form - and the direct one is answered in O(1)
   if (isDictKeys(be->getRightExpression())) {
      //the line this advises is the author's own, so it carries the operator they wrote
      const std::string spelled = be->getOperation() == BinaryOperation::NotIn ? "not in" : "in";
      report_error(be->getLocation(), "ask the dict itself: 'key " + spelled + " d' rather than 'key " + spelled
                                         + " d.keys()'. They mean the same, and the first does not build the "
                                           "list of keys to walk it");
      return;
   }
   const Type container = be->getRightExpression()->getType();
   if (container.is(BuiltinType::Dict) || container.is(BuiltinType::Set) || container.is(BuiltinType::List)
       || container.is(BuiltinType::Str)) {
      const Type sought = be->getLeftExpression()->getType();
      const Type held = heldBy(container);
      if (held.is(BuiltinType::Instance)) {
         refuseMembershipOfAClass(held.getClassName(), be->getLocation());
         return;
      }
      //a set and a dict look a key up by the type they hash, so a float would be made an
      //int first and 1.5 found as 1. A list compares each element as a number instead
      if ((container.is(BuiltinType::Set) || container.is(BuiltinType::Dict)) && held.is(BuiltinType::Int)
          && heldByAnOptional(sought).is(BuiltinType::Float)) {
         report_error(be->getLocation(), "this " + describe(container) + " is looked up by an int, and c++ would "
                                            "make the float one first, dropping its fraction");
         return;
      }
      if (!kindsCanOverlap(held, sought)) {
         //python says it of a str in those words - "'in <string>' requires string as
         //left operand" - and a str holding str makes the container wording read oddly
         report_error(be->getLocation(),
                      container.is(BuiltinType::Str)
                         ? "'in' over a str asks whether it holds a substring, so it requires a 'str' "
                           "on the left, and this is "
                              + describeWithArticle(sought)
                         : "this " + describe(container) + " holds " + describeWithArticle(held)
                              + ", so it can never hold " + describeWithArticle(sought)
                              + " - asking whether it does asks nothing");
      }
      return;
   }
   if (container.is(BuiltinType::Unknown)) {
      return; //nothing is known about it, so there is nothing to object to yet
   }
   report_error(be->getLocation(),
                "'in' asks whether a container holds something, and fastidious understands it for "
                "a dict, a set, a list and a str. This is "
                   + describeWithArticle(container) + ", which is none of those");
}
/**
 * @brief Refuses 'in' asked of a container holding instances of a class.
 *
 * python's 'in' compares with '==', which falls back to identity until a class says
 * otherwise. A container here holds values and copies what it is given, so the object
 * a name holds is not the object in the container and no identity survives to compare
 * - which is why comparing addresses would answer 'no' where python answers 'yes'.
 * A class that declares __eq__ is asking a question about values instead, and that one
 * is answerable: it waits for __eq__ to become operator==.
 */
void TypeInferenceVisitor::refuseMembershipOfAClass(const std::string& className, const yy::location& loc) {
   if (current_symbol_table->classDeclares(className, "__eq__")) {
      report_error(loc, "'in' over a '" + className + "' is not supported yet: its '__eq__' would have to become "
                           + "c++'s 'operator=='");
      return;
   }
   report_error(loc, "'in' asks whether a container holds this very '" + className
                        + "', and a container here holds copies, so there is no identity left to compare");
}

void TypeInferenceVisitor::visit([[maybe_unused]] const BoolExpr* node) {
   //True and False already know what they are; nothing to resolve
}

/**
 * @brief What may stand where c++ wants a bool.
 *
 * python calls an empty container false, which lowering turns into a call to empty()
 * - see cloneAsIrCondition. The two types it cannot do that for are refused here
 * rather than left to the c++ compiler, which would complain about a conversion the
 * author never wrote.
 */
void TypeInferenceVisitor::validateCondition(const ExpressionNode& condition, const std::string& role) {
   //'a or b' is asked about its operands, and visit(BinaryExpr) has validated each
   if (const auto* const binary = dynamic_cast<const BinaryExpr*>(&condition);
       binary != nullptr && isBooleanOperation(binary->getOperation())) {
      return;
   }
   const Type type = condition.getType();
   if (type.is(BuiltinType::Tuple)) {
      //a tuple has a fixed width, so python already knows the answer while compiling -
      //and std::tuple has no empty() to ask in any case
      report_error(condition.getLocation(),
         "a tuple cannot stand on its own as " + role + ". Its width is "
         "fixed, so the answer is the same every time the program runs - ask about what "
         "it holds instead");
   } else if (type.is(BuiltinType::Instance)) {
      report_error(condition.getLocation(),
         "an object of class '" + describe(type) + "' cannot stand on its own as "
         + role + ". python calls one true unless it says otherwise with "
         "__bool__ or __len__, and neither is understood yet - compare it with "
         "something instead");
   }
}

/**
 * @brief Refuses an empty container that nothing gives an element type.
 *
 * python can leave it open because the value carries its own type as it runs; c++ has
 * to spell the container out, and 'std::vector of what' has no answer here.
 *
 * **Without this the program is accepted and silently wrong.** Codegen writes an empty
 * container as a bare `{}`, which is right where a declaration supplies the element
 * type and meaningless anywhere else: that `{}` reaches `fastidious::to_string({})`,
 * where a braced-init-list converts to bool, so `print(set())` prints `0` where python
 * prints `set()`. The same goes for `[]`, for `{}`, and for an f-string placeholder.
 */
void TypeInferenceVisitor::refuseUntypedEmptyContainer(const yy::location& loc, const std::string& what,
                                                       const std::string& written, const std::string& example) {
   report_error(loc, "an empty " + what + " has no element type, and c++ has to know what it would hold. '" + written
                        + "' is therefore only meaningful as the value of a declaration that supplies one, as in '"
                        + example + "'");
}

/**
 * @brief Refuses an attribute or a method the class does not have.
 *
 * Every name a class owns is in its own symbol table by the time this pass runs: a
 * method is inserted where it is declared, and `self.x = ...` inserts the attribute
 * while the assignment is parsed. So the question is a lookup - and it is asked here
 * rather than in SemanticValidator because the receiver's type, which is what names
 * the class, is not resolved until this pass.
 */
void TypeInferenceVisitor::refuseUnknownMember(const MemberAccessExpr& access) {
   const Type receiver = access.getLeftExpression()->getType();
   const auto* const field = dynamic_cast<const NameExpr*>(access.getRightExpression());
   if (!receiver.is(BuiltinType::Instance) || field == nullptr) {
      return;
   }
   const SymbolTable* const body = current_symbol_table->findClass(receiver.getClassName());
   //one of python's own exceptions carries its message and nothing else fastidious reads
   if (body == nullptr && python_exceptions::isUnderstood(receiver.getClassName())) {
      report_error(access.getLocation(), "a '" + receiver.getClassName() + "' has no '" + field->getName()
                                            + "' that fastidious understands: what it carries is its message, "
                                              "written out as the exception itself");
      return;
   }
   if (body == nullptr) {
      return;
   }
   //python spells a private name after the class the line is written in, so what a base
   //keeps private is not reached from a class derived from it
   const SymbolTable* const writtenIn = current_symbol_table->getClosestClass();
   if (SymbolTable::isPrivateName(field->getName()) && body->lookupInThisScope(field->getName()) == nullptr
       && body->lookupMember(field->getName()) != nullptr
       && (writtenIn == nullptr || writtenIn->lookupInThisScope(field->getName()) == nullptr)) {
      report_error(access.getLocation(), "a '" + receiver.getClassName() + "' has no '" + field->getName()
                                            + "': a private name is its own class's, and a class derived from it "
                                              "does not reach it");
      return;
   }
   if (body->lookupMember(field->getName()) != nullptr) {
      return;
   }
   report_error(access.getLocation(), "a '" + receiver.getClassName() + "' has no '" + field->getName()
                                         + "': an attribute is set in __init__, and a method is declared in the "
                                           "class body");
}

/**
 * @brief Refuses a call of an attribute that is not a method.
 *
 * `self.total()` where `total` holds an int asks c++ to call an int, which has no
 * `operator()`. python raises TypeError and mypy refuses it while reading, so this is
 * at the floor. The rule about a plain name that is not a function cannot answer it:
 * only a name or a member access may stand before the brackets, and this is one - what
 * it names is the question, and the class's table is what holds the answer.
 */
void TypeInferenceVisitor::refuseCallOfANonMethod(const MemberAccessExpr& access) {
   const Type receiver = access.getLeftExpression()->getType();
   const auto* const field = dynamic_cast<const NameExpr*>(access.getRightExpression());
   if (!receiver.is(BuiltinType::Instance) || field == nullptr || &access != methodBeingCalled) {
      return;
   }
   const SymbolTable* const body = current_symbol_table->findClass(receiver.getClassName());
   const Symbol* const member = body == nullptr ? nullptr : body->lookupMember(field->getName());
   if (member == nullptr || member->isFunction()) {
      return;
   }
   report_error(access.getLocation(), "'" + field->getName() + "' is " + describeWithArticle(member->getType())
                                         + " rather than a method, so it cannot be called");
}

/**
 * @brief Refuses a method's name standing anywhere but in front of its arguments.
 *
 * `self.doubled` without the brackets is the method itself, which python treats as an
 * ordinary value and c++ has no plain spelling for: it reaches the generated source as
 * a pointer to member, *cannot convert from int (Counter::)() to int*. The rule for a
 * plain function's name is the same one; a method takes a different road to codegen,
 * through a member access whose attribute nothing else checks.
 */
void TypeInferenceVisitor::refuseMethodAsAValue(const MemberAccessExpr& access) {
   const Type receiver = access.getLeftExpression()->getType();
   const auto* const field = dynamic_cast<const NameExpr*>(access.getRightExpression());
   if (!receiver.is(BuiltinType::Instance) || field == nullptr || &access == methodBeingCalled) {
      return;
   }
   const SymbolTable* const body = current_symbol_table->findClass(receiver.getClassName());
   const Symbol* const member = body == nullptr ? nullptr : body->lookupMember(field->getName());
   if (member == nullptr || !member->isFunction()) {
      return;
   }
   report_error(access.getLocation(), "'" + field->getName()
                                         + "' is a method, which fastidious cannot use as a value. Call it: '"
                                         + field->getName() + "(...)'");
}

/**
 * @brief Refuses an optional read as the value it may not be holding.
 *
 * std::optional has no arithmetic and none of a str's methods, so codegen reaches the
 * value through `value()` - which throws when there is nothing there. Asked here
 * rather than left to that throw, a program that cannot be shown to have checked
 * being one fastidious should not accept; and asked in this pass because an
 * unannotated name has no type until this one gives it one.
 */
/**
 * print()'s end and sep take a str, or None for the default. An optional one would be
 * either, which only a run can tell.
 */
void TypeInferenceVisitor::refuseWrongPrintKeyword(const KeywordArgument& keyword) {
   const Type given = keyword.getExpression()->getType();
   if (given.is(BuiltinType::Str) || given.is(BuiltinType::None) || given.is(BuiltinType::Unknown)) {
      return;
   }
   report_error(keyword.getExpression()->getLocation(),
                keyword.getKeyword() + " must be None or a string, not " + describe(given));
}

/** A check proved something of the value a name or attribute held, and it holds another one now. */
void TypeInferenceVisitor::forgetWhatAnAssignmentUndoes(const AssignStatementNode& asn) {
   if (dynamic_cast<const MemberAccessExpr*>(asn.getLeftExpression()) != nullptr) {
      optionalsProvenPresent.erase(provenKey(*asn.getLeftExpression()));
   }
   const auto* const target = dynamic_cast<const NameExpr*>(asn.getLeftExpression());
   if (target == nullptr || target->getSubscript() != nullptr) {
      return;
   }
   std::erase_if(optionalsProvenPresent, [target](const std::string& key) { return undoneBy(key, target->getName()); });
   if (const Symbol* const assigned = current_symbol_table->lookup(target->getName()); assigned != nullptr) {
      reassignedInBlock.insert(assigned);
   }
}

void TypeInferenceVisitor::refuseUnprovenOptional(const ExpressionNode& used) {
   if (!used.getType().is(BuiltinType::Optional)) {
      return;
   }
   //a print or a call wraps its argument, so the name has to be reached through that
   const ExpressionNode* const inside = expressionInside(used);
   const std::string key = inside == nullptr ? std::string() : provenKey(*inside);
   if (!key.empty() && optionalsProvenPresent.contains(key)) {
      return;
   }
   const std::string held = describeWithArticle(used.getType().getValueType());
   if (key.empty()) {
      report_error(used.getLocation(), "this may be None, so it cannot be used as " + held
                                          + ": put it in a name and check that with 'is not None' first");
      return;
   }
   report_error(used.getLocation(), "'" + key + "' may be None, so it cannot be used as " + held
                                       + ": check it first, as in 'if " + key + " is not None:'");
}

/**
 * @brief Refuses an attribute read off a value of a builtin type.
 *
 * None of them is a c++ class with members to read. A call is refuseUnknownMethod's,
 * which says the better thing about a method that is merely unmapped.
 */
void TypeInferenceVisitor::refuseAttributeOfABuiltin(const MemberAccessExpr& access) {
   const Type held = access.getLeftExpression()->getType();
   const auto* const field = dynamic_cast<const NameExpr*>(access.getRightExpression());
   const Type receiver = held.is(BuiltinType::Optional) ? held.getValueType() : held;
   const bool isANumber
      = receiver.is(BuiltinType::Int) || receiver.is(BuiltinType::Float) || receiver.is(BuiltinType::Bool);
   const bool isBuiltin = isANumber || receiver.is(BuiltinType::Str) || receiver.is(BuiltinType::List)
                       || receiver.is(BuiltinType::Set) || receiver.is(BuiltinType::Dict)
                       || receiver.is(BuiltinType::Tuple);
   if (field == nullptr || !isBuiltin || &access == methodBeingCalled) {
      return;
   }
   //what python's numbers do have, where saying they have no such thing would be false
   const std::string& name = field->getName();
   const bool pythonHasIt = isANumber
                         && (name == "real" || name == "imag"
                             || (!receiver.is(BuiltinType::Float) && (name == "numerator" || name == "denominator")));
   if (pythonHasIt) {
      report_error(access.getLocation(), "'" + describe(receiver) + "." + name
                                            + "' is not supported yet: fastidious has no c++ meaning for it");
      return;
   }
   report_error(access.getLocation(), "'" + describe(receiver) + "' has no attribute '" + name + "'");
}

/** Whether this is a method of the program's own that writes the object it is called on. */
bool TypeInferenceVisitor::methodWritesItsObject(const MemberAccessExpr& method) const {
   const Type receiver = method.getLeftExpression()->getType();
   const auto* const named = dynamic_cast<const NameExpr*>(method.getRightExpression());
   const SymbolTable* const body = receiver.is(BuiltinType::Instance) && named != nullptr
                                    ? current_symbol_table->findClass(receiver.getClassName())
                                    : nullptr;
   const Symbol* const declared = body == nullptr ? nullptr : body->lookupMember(named->getName());
   return declared != nullptr && declared->isFunction() && declared->changesItsInstance();
}

/**
 * @brief Whether a call changes something that outlives it.
 *
 * Three ways one can: a container method that changes its receiver, a method that
 * writes the instance it was called on, and a function that changes a parameter. Each
 * is already answered for another reason - by the table beside the method lowerings,
 * and by the two marks a body leaves on its symbol for the const and the plain
 * reference its signature wants.
 */
bool TypeInferenceVisitor::callChangesSomething(const CallExpr& call) const {
   if (const auto* const through = dynamic_cast<const MemberAccessExpr*>(call.getExpression()); through != nullptr) {
      const auto* const method = dynamic_cast<const NameExpr*>(through->getRightExpression());
      if (method != nullptr && changesItsReceiver(through->getLeftExpression()->getType(), method->getName())) {
         return true;
      }
   }
   const Symbol* const called = calledFunction(call);
   if (called == nullptr) {
      return false;
   }
   if (called->changesItsInstance()) {
      return true;
   }
   for (std::size_t position = 0; position < called->getParameterNames().size(); ++position) {
      if (called->changesParameter(position)) {
         return true;
      }
   }
   return false;
}

/** The function or method of the program's own a call reaches, or nullptr. */
const Symbol* TypeInferenceVisitor::calledFunction(const CallExpr& call) const {
   const Symbol* called = nullptr;
   if (const auto* const through = dynamic_cast<const MemberAccessExpr*>(call.getExpression()); through != nullptr) {
      const auto* const method = dynamic_cast<const NameExpr*>(through->getRightExpression());
      const Type receiver = through->getLeftExpression()->getType();
      if (method == nullptr || !receiver.is(BuiltinType::Instance)) {
         return nullptr;
      }
      const SymbolTable* const body = current_symbol_table->findClass(receiver.getClassName());
      called = body == nullptr ? nullptr : body->lookupMember(method->getName());
   } else {
      const auto* const name = dynamic_cast<const NameExpr*>(call.getExpression());
      called = name == nullptr ? nullptr : current_symbol_table->lookup(name->getName());
   }
   return called != nullptr && called->isFunction() ? called : nullptr;
}

/** Starts a region whose order c++ chooses, where none is open already. */
void TypeInferenceVisitor::enterUnsequencedRegion(bool unsequenced) {
   if (unsequenced && !orderIsUnspecified) {
      ++unsequencedRegion;
   }
   orderIsUnspecified = orderIsUnspecified || unsequenced;
}

/**
 * @brief Writes down whether the function being walked prints, and what it calls.
 *
 * Whether a function prints is settled across the calls it makes, and a body may call
 * one written below it, so the answer waits until every body has been walked.
 */
void TypeInferenceVisitor::noteWhatTheCallerDoes(const CallExpr& call) {
   if (functionBeingWalked == nullptr) {
      return;
   }
   const auto* const name = dynamic_cast<const NameExpr*>(call.getExpression());
   const auto* const through = dynamic_cast<const MemberAccessExpr*>(call.getExpression());
   const auto* const method
      = through == nullptr ? nullptr : dynamic_cast<const NameExpr*>(through->getRightExpression());
   const bool writesAFile
      = method != nullptr && method->getName() == "write" && through->getLeftExpression()->getType().isWritableFile();
   if ((name != nullptr && name->getName() == "print" && calledFunction(call) == nullptr) || writesAFile) {
      functionsThatPrint.insert(functionBeingWalked);
   }
   if (const Symbol* const called = calledFunction(call); called != nullptr) {
      functionsCalled[functionBeingWalked].insert(called);
   }
}

/** Whether calling this function writes output, itself or through what it calls. */
bool TypeInferenceVisitor::printsSomething(const Symbol* function, std::set<const Symbol*>& seen) const {
   if (!seen.insert(function).second) {
      return false;
   }
   if (functionsThatPrint.contains(function)) {
      return true;
   }
   const auto calls = functionsCalled.find(function);
   return calls != functionsCalled.end()
       && std::ranges::any_of(calls->second, [&](const Symbol* called) { return printsSomething(called, seen); });
}

/**
 * @brief Refuses the calls held back above, now that every body has been walked.
 *
 * python works an expression out left to right, where c++ fixes the order only for a
 * stream of '<<' and for a braced list - so a call whose effect another part of the
 * expression could see answers differently depending on which compiler built it.
 *
 * It asks only whether the call changes anything, not whether the rest of the
 * expression touches what it changed: saying otherwise needs knowing what every part
 * reaches.
 */
void TypeInferenceVisitor::reportChangesOutOfOrder() {
   std::set<std::size_t> regionsThatPrint;
   for (const auto& [call, region] : callsInAnUnsequencedRegion) {
      if (callChangesSomething(*call)) {
         report_error(call->getLocation(),
                      "which part of an expression is worked out first is c++'s to choose and python's "
                      "to fix, so a call that changes something cannot stand in one beside anything "
                      "else: work the parts out in statements of their own, in the order they are "
                      "written");
         continue;
      }
      //one printing call shows nothing of the order; a second one shows it
      std::set<const Symbol*> seen;
      const Symbol* const called = calledFunction(*call);
      if (called != nullptr && printsSomething(called, seen) && !regionsThatPrint.insert(region).second) {
         report_error(call->getLocation(),
                      "which part of an expression is worked out first is c++'s to choose and python's "
                      "to fix, so two calls that print cannot stand in one: work the parts out in "
                      "statements of their own, in the order they are written");
      }
   }
   callsInAnUnsequencedRegion.clear();
}

/**
 * @brief Refuses the pops the runtime header cannot be handed.
 *
 * A pop on a line of its own has nothing reading what it answered, so a list built on
 * the spot leaves neither a shorter list nor an element behind and the line does
 * nothing at all. Where the answer IS read that same list is fine - it lives to the end
 * of the statement and the element is moved out of it - so the question is asked of the
 * one position where it means something.
 *
 * A position has to be a whole number, as python says when it is not.
 */
void TypeInferenceVisitor::validatePop(const CallExpr& call) {
   const auto* const method = dynamic_cast<const MemberAccessExpr*>(call.getExpression());
   const auto* const named = method == nullptr ? nullptr : dynamic_cast<const NameExpr*>(method->getRightExpression());
   if (named == nullptr || named->getName() != "pop" || !method->getLeftExpression()->getType().is(BuiltinType::List)) {
      return;
   }
   if (call.getArguments() != nullptr && call.getArguments()->getArguments().size() > 1) {
      report_error(call.getLocation(), "pop expected at most 1 argument, got "
                                          + std::to_string(call.getArguments()->getArguments().size()));
      return;
   }
   if (poppedEnd(call.getArguments()) == PoppedEnd::Between) {
      const Type position = expressionInside(*call.getArguments()->getArguments().front())->getType();
      if (!position.is(BuiltinType::Int) && !position.is(BuiltinType::Unknown)) {
         report_error(call.getLocation(), "'" + describe(position) + "' object cannot be interpreted as an integer");
         return;
      }
   }
   const ExpressionNode* const popped = method->getLeftExpression();
   if (&call == callAsAStatement && dynamic_cast<const NameExpr*>(popped) == nullptr && !isAnAttributeOfSelf(popped)) {
      report_error(call.getLocation(),
                   "this pop() changes a list nothing holds and answers an element nothing reads, so nothing "
                   "of it survives the line: give the list a name, or read what it answers");
   }
}

/**
 * @brief Refuses a member reached through something that answers nothing.
 *
 * `values.append(8).items()` asks a member of what append gave back, which is nothing.
 */
void TypeInferenceVisitor::refuseMemberOfNothing(const MemberAccessExpr& access) {
   const ExpressionNode* const receiver = access.getLeftExpression();
   const auto* const field = dynamic_cast<const NameExpr*>(access.getRightExpression());
   if (receiver == nullptr || field == nullptr || !receiver->getType().is(BuiltinType::None)) {
      return;
   }
   report_error(access.getLocation(), whatAnswered(*receiver) + " answers nothing, so '" + field->getName()
                                         + "' cannot be reached through it");
}

/**
 * @brief Refuses a method fastidious has no c++ meaning for.
 *
 * An unrecognised name is written out as it stands and reaches the c++ compiler as a
 * member that does not exist - `text.split(",")` is *'std::string' has no member named
 * split*, about a type the author never wrote. Asked of the four containers only: a
 * class's members are checked against the class itself, and a module's by spelling.
 *
 * **A name python has and a name it does not are different mistakes.** One is a method
 * waiting to be lowered, which the author may expect one day; the other is a slip, and
 * saying 'yet' about it would promise something that is never coming. Which is which is
 * python's own answer, read off the interpreter the build found.
 */
void TypeInferenceVisitor::refuseUnknownMethod(const MemberAccessExpr& access) {
   const Type held = access.getLeftExpression()->getType();
   const auto* const named = dynamic_cast<const NameExpr*>(access.getRightExpression());
   const Type receiver = held.is(BuiltinType::Optional) ? held.getValueType() : held;
   const bool isBuiltin = receiver.is(BuiltinType::Str) || receiver.is(BuiltinType::List)
                       || receiver.is(BuiltinType::Set) || receiver.is(BuiltinType::Dict)
                       || receiver.is(BuiltinType::Tuple) || receiver.is(BuiltinType::Int)
                       || receiver.is(BuiltinType::Float) || receiver.is(BuiltinType::Bool);
   if (named == nullptr || !isBuiltin || isLoweredMethod(receiver, named->getName())) {
      return;
   }
   if (!python::builtins::is_method_of(describe(receiver), named->getName())) {
      report_error(access.getLocation(),
                   describeWithArticle(receiver) + " has no attribute '" + named->getName() + "'");
      return;
   }
   report_error(access.getLocation(),
                "fastidious has no c++ meaning for '" + describe(receiver) + "." + named->getName() + "()' yet");
}

/**
 * @brief Refuses printing an optional, or a container holding one.
 *
 * A single one is refused until something has proved it holds a value; a container of
 * them is refused outright, there being no check that could speak for every element at
 * once. Walking it and printing each element once it has been checked is what python
 * writing `[1, None]` means, said in c++.
 */
void TypeInferenceVisitor::refuseUnprintableOptional(const ExpressionNode& printed) {
   refuseUnprovenOptional(printed);
   const Type type = printed.getType();
   if (type.is(BuiltinType::Optional)) {
      return;   //reported above as the thing itself, rather than as what it holds
   }
   const Type held = optionalHeldBy(type);
   if (!held.is(BuiltinType::Optional)) {
      return;
   }
   const NameExpr* const name = nameInside(printed);
   const std::string called = name == nullptr ? std::string("this") : "'" + name->getName() + "'";
   report_error(printed.getLocation(), called + " holds " + describeWithArticle(held)
                                          + ", so it cannot be printed: walk it and print each element once it "
                                            "has been checked");
}

/**
 * The class of the program's own that the type is or holds and that cannot be written,
 * or nothing. python writes an element of a container with __repr__, and anything else
 * with __str__ or, failing that, __repr__.
 */
std::string TypeInferenceVisitor::unprintableClassIn(const Type& type, bool asAnElement) const {
   if (type.is(BuiltinType::Instance)) {
      const std::string& name = type.getClassName();
      const SymbolTable* const body = current_symbol_table->findClass(name);
      //an exception is written as the message it carries
      const bool isAnException
         = python_exceptions::isUnderstood(name) || (body != nullptr && body->derivesFromException());
      const bool writable
         = body != nullptr
        && (body->lookupMember("__repr__") != nullptr || (!asAnElement && body->lookupMember("__str__") != nullptr));
      return isAnException || writable ? std::string() : name;
   }
   //an optional is printed as what it holds, once something has proved it holds one
   if (type.is(BuiltinType::Optional)) {
      return unprintableClassIn(type.getValueType(), asAnElement);
   }
   for (const Type& parameter : type.getParameters()) {
      if (std::string held = unprintableClassIn(parameter, true); !held.empty()) {
         return held;
      }
   }
   return {};
}

/**
 * @brief Refuses printing an object python would write as its class and an address.
 *
 * That is what python writes for an object whose class says nothing about how it is
 * written, and the address changes from run to run. The c++ would have no operator<< to
 * call, so it would not compile either.
 */
void TypeInferenceVisitor::refuseUnprintableObject(const ExpressionNode& printed) {
   const Type type = printed.getType();
   const std::string named = unprintableClassIn(type, false);
   if (named.empty()) {
      return;
   }
   const Type& itself = type.is(BuiltinType::Optional) ? type.getValueType() : type;
   if (itself.is(BuiltinType::Instance)) {
      report_error(printed.getLocation(), "a '" + named + "' cannot be printed: it has neither a '__str__' nor a "
                                             "'__repr__', so python would write its class and an address");
   } else {
      report_error(printed.getLocation(), "a '" + named + "' cannot be printed inside a container: python writes "
                                             "each element with '__repr__', and '" + named + "' has none");
   }
}

/** Reports a tuple argument whose width or elements do not match what was declared. */
void TypeInferenceVisitor::refuseTupleArgumentThatDoesNotFit(const ExpressionNode& argument, const Type& wanted,
                                                             const Type& given, const std::string& named,
                                                             const std::string& parameter) {
   if (!wanted.is(BuiltinType::Tuple) || !given.is(BuiltinType::Tuple)) {
      return;
   }
   if (wanted.getParameters().size() != given.getParameters().size()) {
      report_error(argument.getLocation(), "'" + named + "' takes " + describeWithArticle(wanted) + " as '" + parameter
                                              + "', and a tuple of " + std::to_string(given.getParameters().size())
                                              + " was given. A tuple has a fixed width");
      return;
   }
   if (const std::optional<std::size_t> at = firstTupleMismatch(wanted, given); at.has_value()) {
      report_error(argument.getLocation(), "'" + named + "' takes " + describeWithArticle(wanted) + " as '" + parameter
                                              + "', and element " + std::to_string(*at) + " is "
                                              + describeWithArticle(given.getParameters()[*at]) + " where "
                                              + describeWithArticle(wanted.getParameters()[*at]) + " was declared");
   }
}

/**
 * @brief Refuses a change to a container the module declares.
 *
 * Module level holds constants - fastidious has no global variables - and `inline const`
 * is what says so in the generated c++, where a changing member is then refused by the
 * compiler, about qualifiers, in a language the author did not write. The rule is the
 * python one and belongs here.
 *
 * The symbol is compared rather than the name: a local of the same name is a different
 * thing and may be changed freely.
 */
void TypeInferenceVisitor::refuseChangingAModuleConstant(const NameExpr& named, const Symbol* const symbol) {
   const SymbolTable* scope = current_symbol_table;
   while (scope->getParent() != nullptr) {
      scope = scope->getParent();
   }
   if (scope->lookupInThisScope(named.getName()) != symbol) {
      return;
   }
   report_error(named.getLocation(), "'" + named.getName()
                                        + "' is declared at module level, where fastidious has constants and no "
                                          "variables - so nothing can change it. Declare it inside the function "
                                          "that changes it");
}

/**
 * @brief Records that the method being walked writes something of its instance.
 *
 * A method that writes nothing is generated `const`, which is what lets a const
 * reference call it - and a class instance is passed by const reference. Every way of
 * writing to the instance reaches here, so the answer is decided once.
 */
void TypeInferenceVisitor::noteTheInstanceChanges(const ExpressionNode* const changed) {
   if (methodBeingWalked != nullptr && isAnAttributeOfSelf(changed)) {
      methodBeingWalked->markChangesItsInstance();
   }
}

/**
 * @brief Refuses a change to a container a class body declares.
 *
 * A class attribute is shared by every instance, which the generated c++ says with
 * `static` and a const - so a changing member is refused by the compiler, about
 * qualifiers, in a language the author did not write. The rule beside this one makes
 * the same argument one scope out.
 *
 * What the constructor sets is the instance's own and is deliberately untouched: the
 * two live in one table, and the marker the class body leaves is what tells them apart.
 */
void TypeInferenceVisitor::refuseChangingAClassAttribute(const MemberAccessExpr& access) {
   const auto* const field = dynamic_cast<const NameExpr*>(access.getRightExpression());
   const SymbolTable* const declaring
      = field == nullptr ? nullptr : classBodyReachedBy(access.getLeftExpression(), current_symbol_table);
   if (declaring == nullptr) {
      return;
   }
   const Symbol* const attribute = declaring->lookupMember(field->getName());
   if (attribute == nullptr || !attribute->isClassAttribute()) {
      return;
   }
   report_error(field->getLocation(), "'" + field->getName() + "' is declared in the body of '" + declaring->getName()
                                         + "', so every instance shares it and nothing can change it. Set it in "
                                           "__init__ instead, where each instance gets its own");
}

/**
 * @brief Records that a statement changes the container a name holds, and asks the rule.
 *
 * Only a parameter is worth remembering: a local is an object of its own, and what is
 * done to it is already written where it is declared. A parameter is told apart from a
 * local by the symbol alone, the two living in one table.
 *
 * Every way of changing a container reaches this one function, which is what lets the
 * rule above be written once rather than at each of them.
 */
void TypeInferenceVisitor::noteChangeInPlace(const ExpressionNode* const container) {
   if (const auto* const access = dynamic_cast<const MemberAccessExpr*>(container); access != nullptr) {
      refuseChangingAClassAttribute(*access);
      noteTheInstanceChanges(access);
      return;
   }
   const auto* const named = dynamic_cast<const NameExpr*>(container);
   if (named == nullptr || current_symbol_table == nullptr) {
      return;
   }
   Symbol* const symbol = current_symbol_table->lookup(named->getName());
   if (symbol == nullptr) {
      return;
   }
   refuseChangingAModuleConstant(*named, symbol);
   symbol->markChangedInPlace();
}

/**
 * @brief Records that a statement reads the container a name holds.
 *
 * A mention that changes the container is not a read of it, and there are three: the
 * receiver of a changing method, a subscripted target, which is never walked, and the
 * target of a 'del', which is. What is left answers whether the function has anything
 * to show for a call besides the container it was handed.
 */
void TypeInferenceVisitor::noteRead(const NameExpr& name) {
   if (current_symbol_table == nullptr || changeTargetBeingWalked == &name) {
      return;
   }
   if (methodBeingCalled != nullptr && methodBeingCalled->getLeftExpression() == &name) {
      const auto* const method = dynamic_cast<const NameExpr*>(methodBeingCalled->getRightExpression());
      if (method != nullptr && changesItsReceiver(name.getType(), method->getName())) {
         return;
      }
   }
   Symbol* const symbol = current_symbol_table->lookup(name.getName());
   if (symbol != nullptr) {
      symbol->noteRead(insideARuntimeAssert);
   }
   if (symbol != nullptr && symbol->isParameter()) {
      symbol->markReadBesidesChanging();
   }
}

/**
 * @brief Refuses an argument there is nothing to change, where the function changes it.
 *
 * Such a parameter is a plain reference, and nothing computed on the spot can be bound
 * to one. The two refusals ask the author for different things. Where the function
 * never reads the parameter again, the call can achieve nothing whatever is done about
 * the binding, and borrowing the compilers' own words for it says so. Where the
 * function does read it, the program means something and only the binding is in the
 * way, so the message asks for a name and claims nothing else.
 *
 * An argument that is a name carries the change back to its own caller, so passing one
 * on changes it as surely as a statement of its own does.
 */
void TypeInferenceVisitor::refuseArgumentThatCannotBeChanged(const ExpressionNode& argument, const bool alsoRead,
                                                             const std::string& called, const std::string& parameter) {
   const ExpressionNode* const passed = argumentInside(argument);
   if (dynamic_cast<const NameExpr*>(passed) != nullptr || isAnAttributeOfSelf(passed)) {
      noteChangeInPlace(passed);
      return;
   }
   if (alsoRead) {
      report_error(argument.getLocation(), "'" + called + "' changes '" + parameter
                                              + "', so there has to be something to change: give this a name of its "
                                                "own and pass that");
      return;
   }
   report_error(argument.getLocation(),
                "'" + called + "' changes '" + parameter + "' and never reads it, so this argument is set but "
                                                           "not used");
}

/**
 * @brief Refuses an argument the parameter standing in that position cannot hold.
 *
 * Asked only once the count fits, so every argument has a parameter to be compared
 * against, and through the same `fitsDeclaredType` as an assignment and a return - a
 * call is the third place a value has to stand where a type was declared.
 */
void TypeInferenceVisitor::refuseWrongArgumentTypes(const CallExpr& call, const Symbol& declared, std::size_t carried,

                                                    const std::string& named) {
   const std::vector<Type>& wanted = declared.getParameterTypes();
   const std::vector<std::string>& names = declared.getParameterNames();
   if (call.getArguments() == nullptr || wanted.size() != names.size()) {
      return;
   }
   const auto& given = call.getArguments()->getArguments();
   for (std::size_t position = 0; position < given.size(); ++position) {
      const std::size_t parameter = position + carried;
      Type carriedByTheArgument = given[position]->getType();
      //a proven optional is passed as what it holds, lowering reaching through value()
      const ExpressionNode* const argument = expressionInside(*given[position]);
      if (carriedByTheArgument.is(BuiltinType::Optional) && argument != nullptr
          && optionalsProvenPresent.contains(provenKey(*argument))) {
         carriedByTheArgument = carriedByTheArgument.getValueType();
      }
      if (parameter >= wanted.size()) {
         continue;
      }
      noteDeclaredContainer(*given[position], wanted[parameter]);
      //an optional one is refused where it is declared, which is the one mistake
      if (declared.changesParameter(parameter) && !wanted[parameter].is(BuiltinType::Optional)) {
         refuseArgumentThatCannotBeChanged(*given[position], declared.readsParameter(parameter), named,
                                           names[parameter]);
      }

      //a whole number wider than the parameter fits its kind and not its room, so the
      //value is narrowed on the way in and the program answers something else. A
      //declaration and a return ask the same question; the argument list is the third
      if (tooWideForTheDeclaration(wanted[parameter], carriedByTheArgument)) {
         report_error(given[position]->getLocation(), "'" + named + "' takes " + describeWithArticle(wanted[parameter])
                                                         + " as '" + names[parameter]
                                                         + "', and this number needs more room than that holds");
         continue;
      }
      if (wanted[parameter].is(BuiltinType::Callable)) {
         refuseIncompatibleCallable(*expressionInside(*given[position]), wanted[parameter], position + 1, named);
         continue;
      }
      if (fitsDeclaredType(wanted[parameter], carriedByTheArgument)) {
         //a tuple fits by kind and may still not fit by what it holds: its width and
         //the type at each position are part of the type, and a list's are not. Without
         //this a float standing where an int is declared is narrowed on the way in and
         //the program answers something else
         refuseTupleArgumentThatDoesNotFit(*given[position], wanted[parameter], carriedByTheArgument, named,
                                           names[parameter]);
         continue;
      }
      const bool inFull = describedAlike(wanted[parameter], carriedByTheArgument);
      report_error(given[position]->getLocation(),
                   "'" + named + "' takes " + describeWithArticle(wanted[parameter], inFull) + " as '"
                      + names[parameter] + "', and " + describeWithArticle(carriedByTheArgument, inFull)
                      + " was given");
   }
}

/**
 * @brief Refuses a call the declaration cannot take, by count and then by type.
 *
 * `carried` is the parameter the call does not write - the `self` of a method, which
 * the receiver supplies - so that the counts compared are both what appears between
 * the brackets.
 */
void TypeInferenceVisitor::refuseWrongArguments(const CallExpr& call, const Symbol& declared, std::size_t carried,
                                                const std::string& named) {
   if (declared.getParameterNames().size() < carried || declared.getRequiredParameterCount() < carried) {
      return;   //a method with no 'self' is refused where it is declared, not here
   }
   const std::size_t most = declared.getParameterNames().size() - carried;
   const std::size_t fewest = declared.getRequiredParameterCount() - carried;
   const std::size_t given = call.getArguments() == nullptr ? 0 : call.getArguments()->getArguments().size();
   if (given >= fewest && given <= most) {
      refuseWrongArgumentTypes(call, declared, carried, named);
      return;
   }
   const std::string takes = fewest == most ? std::to_string(most) + (most == 1 ? " argument" : " arguments")
                                            : std::to_string(fewest) + " to " + std::to_string(most) + " arguments";
   report_error(call.getLocation(), "'" + named + "' takes " + takes + ", and " + std::to_string(given)
                                       + (given == 1 ? " was given" : " were given"));
}

namespace {
   /** Whether a value is an object of this class, or of a class derived from it. */
   bool isAnObjectOf(const Type& value, const SymbolTable& wanted, const SymbolTable& scope) {
      const SymbolTable* held = value.is(BuiltinType::Instance) ? scope.findClass(value.getClassName()) : nullptr;
      while (held != nullptr && held != &wanted) {
         held = held->getBaseClass();
      }
      return held != nullptr;
   }
}

/**
 * @brief Refuses 'Animal.speak(x)' where 'x' is not an Animal for the method to run on.
 *
 * Answers whether the call is that shape at all, a method reached through its class
 * with its object as the first argument, which is counted with the object standing for
 * 'self'.
 */
bool TypeInferenceVisitor::refuseObjectOfAnotherClass(const CallExpr& call) {
   const auto* const through = dynamic_cast<const MemberAccessExpr*>(call.getExpression());
   const auto* const named = through == nullptr ? nullptr : dynamic_cast<const NameExpr*>(through->getLeftExpression());
   const auto* const method
      = through == nullptr ? nullptr : dynamic_cast<const NameExpr*>(through->getRightExpression());
   const SymbolTable* const declaring = named == nullptr ? nullptr : current_symbol_table->findClass(named->getName());
   const Symbol* const declared
      = declaring == nullptr || method == nullptr ? nullptr : declaring->lookupMember(method->getName());
   if (declared == nullptr || !declared->isFunction() || declared->isStaticMethod() || call.getArguments() == nullptr
       || call.getArguments()->getArguments().empty()) {
      return false;
   }
   const ExpressionNode* const object = argumentInside(*call.getArguments()->getArguments().front());
   if (object != nullptr && object->getType().is(BuiltinType::Instance)
       && !isAnObjectOf(object->getType(), *declaring, *current_symbol_table)) {
      report_error(call.getLocation(), "Argument 1 to '" + method->getName() + "' of '" + named->getName()
                                          + "' has incompatible type '" + object->getType().getClassName()
                                          + "'; expected '" + named->getName() + "'");
      return true;
   }
   if (object == nullptr || !isAnObjectOf(object->getType(), *declaring, *current_symbol_table)) {
      report_error(call.getLocation(), "'" + named->getName()
                                          + "' is a class, and a method is called on an instance of one rather than "
                                            "on the class itself. Build one first, as in 'thing = "
                                          + named->getName() + "(...)', and call the method on that");
      return true;
   }
   refuseWrongArguments(call, *declared, 0, method->getName());
   return true;
}

/**
 * @brief Refuses a copy that keeps only the base part of an object.
 *
 * python stores the object itself wherever it goes. c++ stores a value of the declared
 * class, so a 'Dog' kept where an 'Animal' is held is cut down to its 'Animal' part and
 * forgets its overrides. A parameter is a reference, the one way an object reaches a
 * place declared for its base whole, so copying one of a class something derives from
 * does the same, out of sight. Handing either to a function is not a copy, and fine.
 */
void TypeInferenceVisitor::refuseSlicing(const Type& held, const ExpressionNode& value, const yy::location& loc) {
   const Type wanted = held.is(BuiltinType::Optional) ? held.getValueType() : held;
   const ExpressionList* elements = nullptr;
   if (const auto* const list = dynamic_cast<const ListExpr*>(&value); list != nullptr) {
      elements = list->getElements();
   } else if (const auto* const tuple = dynamic_cast<const TupleExpr*>(&value); tuple != nullptr) {
      elements = tuple->getElements();
   }
   if (elements != nullptr) {
      std::size_t at = 0;
      for (const auto& element : *elements) {
         const std::vector<Type>& holds = wanted.getParameters();
         const bool sameForAll = wanted.is(BuiltinType::List);
         if (!holds.empty() && (sameForAll || at < holds.size())) {
            refuseSlicing(sameForAll ? holds.front() : holds[at], *element, loc);
         }
         ++at;
      }
      return;
   }
   const Type given = value.getType();
   if (!wanted.is(BuiltinType::Instance) || !given.is(BuiltinType::Instance)) {
      return;
   }
   const SymbolTable* const holds = current_symbol_table->findClass(wanted.getClassName());
   if (holds != nullptr && given.getClassName() != wanted.getClassName()) {
      report_error(loc, isAnObjectOf(given, *holds, *current_symbol_table)
                           ? "a '" + given.getClassName() + "' stored where " + describeWithArticle(wanted)
                                + " is held keeps only its '" + wanted.getClassName()
                                + "' part: c++ copies what the declared class has and no more, so what the '"
                                + given.getClassName() + "' adds and overrides is lost. Keep it as a '"
                                + given.getClassName() + "', or hand it to a function taking "
                                + describeWithArticle(wanted)
                           : "incompatible types in assignment: '" + given.getClassName() + "' cannot be stored as "
                                + describeWithArticle(wanted));
      return;
   }
   const auto* const named = dynamic_cast<const NameExpr*>(&value);
   const Symbol* const symbol = named == nullptr ? nullptr : current_symbol_table->lookup(named->getName());
   const Symbol* const declared = current_symbol_table->lookup(wanted.getClassName());
   if (symbol != nullptr && symbol->isParameter() && declared != nullptr && declared->isDerivedFrom()) {
      report_error(loc, "'" + named->getName() + "' may be any class derived from '" + wanted.getClassName()
                           + "', and a copy of it keeps only the '" + wanted.getClassName()
                           + "' part, losing what the derived class adds and overrides. Use '" + named->getName()
                           + "' itself, which reaches the whole object");
   }
}

/**
 * @brief Refuses python's Exception built from anything but the one str it carries.
 *
 * Asked of 'super().__init__(...)' in a class derived from Exception itself, and of a
 * class of exceptions built with no __init__ of its own, which is built by Exception's.
 * python takes any arguments at all; c++'s std::runtime_error holds one message, and
 * that is what str() of the exception answers in python when it was given one. Answers
 * whether the call is one of the two.
 */
bool TypeInferenceVisitor::refuseExceptionWithoutItsMessage(const CallExpr& call) {
   const auto* const through = dynamic_cast<const MemberAccessExpr*>(call.getExpression());
   const auto* const super = through == nullptr ? nullptr : dynamic_cast<const CallExpr*>(through->getLeftExpression());
   const auto* const superName = super == nullptr ? nullptr : dynamic_cast<const NameExpr*>(super->getExpression());
   const auto* const init = through == nullptr ? nullptr : dynamic_cast<const NameExpr*>(through->getRightExpression());
   const SymbolTable* const writtenIn = current_symbol_table->getClosestClass();
   const bool initialisesException = superName != nullptr && superName->getName() == "super" && init != nullptr
                                  && init->getName() == "__init__" && writtenIn != nullptr
                                  && writtenIn->getBaseClass() == nullptr && writtenIn->derivesFromException();
   const auto* const named = dynamic_cast<const NameExpr*>(call.getExpression());
   const SymbolTable* const built = named == nullptr ? nullptr : current_symbol_table->findClass(named->getName());
   const bool buildsByException
      = (built != nullptr && built->derivesFromException() && built->lookupMember("__init__") == nullptr)
     || (built == nullptr && named != nullptr && python_exceptions::isUnderstood(named->getName()));
   if (!initialisesException && !buildsByException) {
      return false;
   }
   const ArgumentListNode* const given = call.getArguments();
   const ExpressionNode* const message = given != nullptr && given->getArguments().size() == 1
                                          ? expressionInside(*given->getArguments().front())
                                          : nullptr;
   const bool isAStr
      = message != nullptr && (message->getType().is(BuiltinType::Str) || message->getType().is(BuiltinType::Unknown));
   if (!isAStr) {
      report_error(call.getLocation(),
                   "an exception is built from one str, the message it carries - which is what "
                   "c++'s std::runtime_error holds, and what python answers for str() of it");
   }
   return true;
}

/**
 * @brief Counts a call's arguments against what it is calling.
 *
 * Three shapes reach here and all three generated c++ that would not compile: building
 * a class, calling one of its methods, and calling a plain function. A builtin has no
 * symbol of its own and is left alone - what fastidious does with those is decided in
 * `known_names`.
 */
void TypeInferenceVisitor::refuseWrongArity(const CallExpr& call) {
   const auto* const through = dynamic_cast<const MemberAccessExpr*>(call.getExpression());
   if (refuseObjectOfAnotherClass(call) || refuseExceptionWithoutItsMessage(call)) {
      return;
   }
   if (through != nullptr) {
      const Type receiver = through->getLeftExpression()->getType();
      const auto* const method = dynamic_cast<const NameExpr*>(through->getRightExpression());
      if (!receiver.is(BuiltinType::Instance) || method == nullptr) {
         return;
      }
      const SymbolTable* const body = current_symbol_table->findClass(receiver.getClassName());
      const Symbol* const declared = body == nullptr ? nullptr : body->lookupMember(method->getName());
      if (declared != nullptr && declared->isFunction()) {
         refuseWrongArguments(call, *declared, 1, method->getName());
      }
      return;
   }
   const auto* const name = dynamic_cast<const NameExpr*>(call.getExpression());
   if (name == nullptr) {
      return;
   }
   //a class is not a function that answers one: 'Dog(...)' runs __init__, and a class
   //with none of its own takes nothing at all
   const SymbolTable* const built = current_symbol_table->findClass(name->getName());
   if (built != nullptr) {
      const Symbol* const constructor = built->lookupMember("__init__");
      if (constructor != nullptr && constructor->isFunction()) {
         refuseWrongArguments(call, *constructor, 1, name->getName());
      } else if (call.getArguments() != nullptr && !call.getArguments()->getArguments().empty()) {
         report_error(call.getLocation(), "'" + name->getName() + "' has no __init__, so it is built with no "
                                             "arguments at all");
      }
      return;
   }
   const Symbol* const function = current_symbol_table->lookup(name->getName());
   if (function != nullptr && function->isFunction()) {
      refuseWrongArguments(call, *function, 0, name->getName());
   }
}

/**
 * @brief Refuses a context manager built anywhere but in a with header.
 *
 * Its __enter__ and __exit__ become its constructor and destructor, which run wherever
 * one is built. python runs them only for a with.
 */
void TypeInferenceVisitor::refuseManagerBuiltOutsideAWith(const CallExpr& call) {
   const auto* const callee = dynamic_cast<const NameExpr*>(call.getExpression());
   if (callee == nullptr || &call == withHeaderBeingWalked
       || current_symbol_table->findClass(callee->getName()) == nullptr) {
      return;
   }
   if (!current_symbol_table->classDeclares(callee->getName(), "__enter__")
       && !current_symbol_table->classDeclares(callee->getName(), "__exit__")) {
      return;
   }
   report_error(call.getLocation(), "'" + callee->getName() + "' is a context manager, so it is built in a with "
                                       "header, as in 'with " + callee->getName() + "(...) as manager:'");
}

namespace {

   /** The one positional argument of a call whose others are all keyword arguments, or nullptr. */
   const ExpressionNode* onlyPositionalArgument(const ArgumentListNode* arguments) {
      if (arguments == nullptr || arguments->getArguments().empty()) {
         return nullptr;
      }
      const auto& all = arguments->getArguments();
      const bool restAreKeywords = std::ranges::all_of(all | std::views::drop(1), [](const auto& argument) {
         return dynamic_cast<const KeywordArgument*>(argument.get()) != nullptr;
      });
      const bool firstIsPositional = dynamic_cast<const KeywordArgument*>(all.front().get()) == nullptr;
      return firstIsPositional && restAreKeywords ? all.front().get() : nullptr;
   }

   /** The positional arguments of a call, unwrapped. */
   std::vector<const ExpressionNode*> positionalArguments(const ArgumentListNode* arguments) {
      std::vector<const ExpressionNode*> retval;
      if (arguments != nullptr) {
         for (const auto& argument : arguments->getArguments()) {
            if (const auto* const positional = dynamic_cast<const PositionalArgument*>(argument.get())) {
               retval.push_back(positional->getArgument());
            }
         }
      }
      return retval;
   }

   bool hasAKey(const ArgumentListNode* arguments) {
      return arguments != nullptr && std::ranges::any_of(arguments->getArguments(), [](const auto& argument) {
         const auto* const named = dynamic_cast<const KeywordArgument*>(argument.get());
         return named != nullptr && named->getKeyword() == "key";
      });
   }

   /** Whether this is the builtin min() or max(), rather than a function of the program's own. */
   const NameExpr* minOrMax(const CallExpr& call, const SymbolTable& scope) {
      const auto* const callee = dynamic_cast<const NameExpr*>(call.getExpression());
      const bool is = callee != nullptr && (callee->getName() == "min" || callee->getName() == "max")
                   && scope.lookup(callee->getName()) == nullptr;
      return is ? callee : nullptr;
   }

   /** Whether this is a call whose key= is called with elements: sorted(), list.sort(), min() or max(). */
   bool takesAKey(const CallExpr& call, const SymbolTable& scope) {
      if (const auto* const method = dynamic_cast<const MemberAccessExpr*>(call.getExpression())) {
         const auto* const named = dynamic_cast<const NameExpr*>(method->getRightExpression());
         return named != nullptr && named->getName() == "sort"
             && heldByAnOptional(method->getLeftExpression()->getType()).is(BuiltinType::List);
      }
      const auto* const callee = dynamic_cast<const NameExpr*>(call.getExpression());
      return minOrMax(call, scope) != nullptr
          || (callee != nullptr && callee->getName() == "sorted" && scope.lookup("sorted") == nullptr);
   }

   /**
    * What the key of that call is handed: an element of the one container it orders, or
    * one of the values min() and max() are given side by side.
    */
   Type elementTheKeyIsGiven(const CallExpr& call) {
      if (const auto* const method = dynamic_cast<const MemberAccessExpr*>(call.getExpression())) {
         return elementTypeOf(heldByAnOptional(method->getLeftExpression()->getType()));
      }
      const std::vector<const ExpressionNode*> given = positionalArguments(call.getArguments());
      if (given.empty()) {
         return {};
      }
      return given.size() == 1 ? elementTypeOf(heldByAnOptional(given.front()->getType())) : given.front()->getType();
   }

}

/** Refuses a call of a name that holds a value rather than a function or a class. */
void TypeInferenceVisitor::refuseCallingAValue(const CallExpr& call) {
   const auto* const callee = dynamic_cast<const NameExpr*>(call.getExpression());
   if (callee == nullptr || callee->getSubscript() != nullptr) {
      return;
   }
   const Symbol* const symbol = current_symbol_table->lookup(callee->getName());
   if (symbol == nullptr || symbol->isFunction() || !symbol->getImportedFrom().empty()
       || current_symbol_table->findClass(callee->getName()) != nullptr || symbol->getType().is(BuiltinType::Unknown)
       || symbol->getType().is(BuiltinType::Callable)) {
      return;
   }
   report_error(call.getLocation(), "'" + describe(symbol->getType()) + "' object is not callable");
}

/** Refuses a call of a Callable that does not fit its signature, in mypy's words. */
void TypeInferenceVisitor::refuseWrongCallableArguments(const CallExpr& call) {
   const bool ofACall = dynamic_cast<const CallExpr*>(call.getExpression()) != nullptr;
   const Type answered = ofACall ? call.getExpression()->getType() : Type();
   if (ofACall && !answered.is(BuiltinType::Callable) && !answered.is(BuiltinType::Unknown)) {
      report_error(call.getLocation(), "'" + describe(answered) + "' object is not callable");
      return;
   }
   const Type called = call.getCalledCallable();
   if (!called.is(BuiltinType::Callable) || call.getArguments() == nullptr) {
      return;
   }
   const std::vector<Type> wanted = called.getArgumentTypes();
   const auto& given = call.getArguments()->getArguments();
   if (given.size() != wanted.size()) {
      report_error(call.getLocation(), given.size() > wanted.size() ? "Too many arguments" : "Too few arguments");
      return;
   }
   for (std::size_t i = 0; i < given.size(); ++i) {
      const Type passed = expressionInside(*given[i])->getType();
      if (!passed.is(BuiltinType::Unknown) && !fitsDeclaredType(wanted[i], passed)) {
         report_error(given[i]->getLocation(), "Argument " + std::to_string(i + 1) + " has incompatible type \""
                                                  + describe(passed) + "\"; expected \"" + describe(wanted[i]) + "\"");
      }
   }
}

/**
 * @brief Refuses a copy that c++ would make otherwise than python.
 *
 * A c++ copy copies everything an object holds, which is python's copy.deepcopy; so
 * copy.copy is refused where what it shares can change. An object of a class that
 * ends has no copy at all to give.
 */
void TypeInferenceVisitor::refuseCopyThatDiffers(const CallExpr& ce) {
   const std::string function = ce.copyFunction();
   if (function.empty()) {
      return;
   }
   const std::size_t given = ce.getArguments() == nullptr ? 0 : ce.getArguments()->getArguments().size();
   if (given != 1) {
      //mypy's words
      report_error(ce.getLocation(), given == 0 ? "Missing positional argument \"x\" in call to \"" + function + "\""
                                                : "Too many arguments for \"" + function + "\"");
      return;
   }
   const auto* const positional
      = dynamic_cast<const PositionalArgument*>(ce.getArguments()->getArguments().front().get());
   if (positional == nullptr) {
      report_error(ce.getLocation(), "copy." + function + "() takes the value it copies by position");
      return;
   }
   const Type copied = positional->getArgument()->getType();
   if (const std::string ends = current_symbol_table->classThatEndsIn(copied); !ends.empty()) {
      report_error(ce.getLocation(), "a '" + ends
                                        + "' ends with a destructor, so it has only one owner in c++ and no copy "
                                          "to give");
      return;
   }
   if (function == "copy" && current_symbol_table->holdsWhatAShallowCopyShares(copied)) {
      report_error(ce.getLocation(),
                   "copy.copy shares the lists, dicts, sets and objects inside what it copies, where the c++ "
                   "copy copies them too, as copy.deepcopy does: use copy.deepcopy");
   }
}

void TypeInferenceVisitor::visit(const CallExpr* ce) {
   //the member access this call is about, while it is walked: a method's name means
   //the call everywhere else, and the two have to be told apart at the one node - the
   //shape the rule for a plain function's name already uses
   const MemberAccessExpr* const enclosingCalled = methodBeingCalled;
   methodBeingCalled = dynamic_cast<const MemberAccessExpr*>(ce->getExpression());
   ce->getExpression()->accept(this);
   methodBeingCalled = enclosingCalled;
   if (ce->getArguments() != nullptr) {
      //print streams its arguments one after another, which c++ does fix the order of,
      //so it is the one call whose arguments are worked out as python works them out
      const auto* const byName = dynamic_cast<const NameExpr*>(ce->getExpression());
      const bool streamed = byName != nullptr && byName->getName() == "print";
      const bool enclosingOrder = orderIsUnspecified;
      enterUnsequencedRegion(!streamed && ce->getArguments()->getArguments().size() > 1);
      noteLambdasGivenToACallable(*ce);
      const CallExpr* const enclosingKeyed
         = std::exchange(keyedCallBeingWalked, takesAKey(*ce, *current_symbol_table) ? ce : nullptr);
      ce->getArguments()->accept(this);
      keyedCallBeingWalked = enclosingKeyed;
      orderIsUnspecified = enclosingOrder;
   }
   refuseWrongArity(*ce);
   refuseCopyThatDiffers(*ce);
   refuseCallingAValue(*ce);
   refuseWrongCallableArguments(*ce);
   refuseFunctionsTheMethodDoesNotTake(*ce);
   refuseManagerBuiltOutsideAWith(*ce);
   //printing reads the value too. python writes None for an absent one and the runtime
   //header can spell that, but a c++ program that prints the word "None" is pretending
   //to have something - so what may be absent has to be told apart first
   const auto* const printed = dynamic_cast<const NameExpr*>(ce->getExpression());
   if (printed != nullptr && printed->getName() == "print" && ce->getArguments() != nullptr) {
      for (const auto& argument : ce->getArguments()->getArguments()) {
         if (const auto* const keyword = dynamic_cast<const KeywordArgument*>(argument.get()); keyword != nullptr) {
            refuseWrongPrintKeyword(*keyword);
            continue;
         }
         refuseUnprintableOptional(*argument);
         refuseUnprintableObject(*argument);
      }
   }
   //a method belongs to what the optional holds, so calling one reads the value
   const auto* const receiver = dynamic_cast<const MemberAccessExpr*>(ce->getExpression());
   if (receiver != nullptr) {
      refuseUnprovenOptional(*receiver->getLeftExpression());
      refuseUnknownMethod(*receiver);
      //a method that changes its receiver cannot be called through a const reference,
      //so a parameter one is called on has to remember that the body does it
      const auto* const named = dynamic_cast<const NameExpr*>(receiver->getRightExpression());
      if (named != nullptr
          && (changesItsReceiver(receiver->getLeftExpression()->getType(), named->getName())
              || methodWritesItsObject(*receiver))) {
         noteChangeInPlace(receiver->getLeftExpression());
      }
      refuseAppendingWhatEnds(*receiver, ce->getArguments());
      refuseElementThatDoesNotFit(*receiver, ce->getArguments());
      //.items() is lowered as what a for loop walks, and there is nothing else for it
      //to become: c++ has no view of the pairs to hand back
      if (named != nullptr && named->getName() == "items"
          && heldByAnOptional(receiver->getLeftExpression()->getType()).is(BuiltinType::Dict) && walkedByAFor != ce) {
         report_error(ce->getLocation(),
                      "'.items()' is understood as what a for loop walks, as in 'for key, value "
                      "in d.items():', and not yet anywhere else");
      }
   }

   validatePop(*ce);
   //what a function changes is written onto its symbol as its body is walked, and the
   //body may sit below this call, so the question waits until the module is done
   if (orderIsUnspecified) {
      callsInAnUnsequencedRegion.push_back({ce, unsequencedRegion});
   }
   noteWhatTheCallerDoes(*ce);
   validateFileMethod(*ce);
   validateStringMethod(*ce);
   validateContainerMethod(*ce);
   //'set()' is a call rather than a literal - python has no empty set literal, {} being
   //a dict - so it needs catching here as well as in visit(SetExpr). This mirrors the
   //recognition in CallExpr::cloneAsIr(), which turns the same shape into an empty
   //ir::SetExpr
   const auto* const callee = dynamic_cast<const NameExpr*>(ce->getExpression());
   const bool isEmptySetCall = callee != nullptr && callee->getName() == "set"
                            && (ce->getArguments() == nullptr || ce->getArguments()->getArguments().empty());
   if (isEmptySetCall && !declarationSuppliesTheType) {
      refuseUntypedEmptyContainer(ce->getLocation(), "set", "set()", "seen: set[int] = set()");
   }
   refuseUncheckedWalk(*ce);
   refuseUnwalkableArgument(*ce);
   refuseUnorderableArguments(*ce);
   refuseListSortArguments(*ce);
   refuseLengthOfNoLength(*ce);
   refuseAbsOfWhatIsNoNumber(*ce);
   refuseWhatCannotBeFolded(*ce);
   refuseWhatCannotBeConverted(*ce);
   refuseWhatIsNoCharacter(*ce);
   refuseUnwritableAsText(*ce);
   refuseGeneratorOutsideAFor(*ce);
   validateZip(*ce);
   validateEnumerate(*ce);
   refuseConversionOutOfRange(*ce);
}

/**
 * @brief Refuses a generator anywhere but as what a for loop walks.
 *
 * python finds a spent generator empty, and c++ may not walk a std::generator twice at
 * all, so one kept in a name is a promise fastidious cannot check yet.
 */
void TypeInferenceVisitor::refuseGeneratorOutsideAFor(const CallExpr& call) {
   if (!call.getType().is(BuiltinType::Iterator) || walkedByAFor == &call) {
      return;
   }
   report_error(call.getLocation(),
                "a generator is understood as what a for loop walks, as in 'for value in "
                "generator():', and not yet anywhere else");
}

/**
 * @brief Refuses zip() anywhere but as what a for walks, or of anything but lists.
 *
 * std::views::zip hands over references into the lists it walks, where python's zip()
 * answers tuples of their own, so it is a value only while a for walks it.
 */
void TypeInferenceVisitor::validateZip(const CallExpr& call) {
   if (!isZip(call)) {
      return;
   }
   if (walkedByAFor != &call) {
      report_error(call.getLocation(),
                   "zip() is understood as what a for walks, as in 'for a, b in zip(xs, ys)', and "
                   "not yet anywhere else");
      return;
   }
   const ArgumentListNode* const arguments = call.getArguments();
   if (arguments == nullptr || arguments->getArguments().size() < 2) {
      report_error(call.getLocation(), "zip() walks two lists or more side by side so far");
      return;
   }
   for (const auto& argument : arguments->getArguments()) {
      const auto* const positional = dynamic_cast<const PositionalArgument*>(argument.get());
      const Type walked = positional == nullptr ? Type() : positional->getArgument()->getType();
      if (!walked.is(BuiltinType::List) && !walked.is(BuiltinType::Unknown)) {
         report_error(argument->getLocation(), "zip() walks lists so far, and this is " + describeWithArticle(walked));
      }
   }
}

namespace {

   /**
    * The whole numbers an integer type holds wherever the program is built: its lowest,
    * and the first past its highest. A long is as narrow as an int on some of them, and
    * a char is signed on some and unsigned on others.
    */
   struct WholeRange {
      double lowest {0};
      double past {0};
      bool varies {false};   //wider on some platforms than on others
   };

   std::optional<WholeRange> wholeRangeOf(const std::string& spelling) {
      struct Width {
         std::string_view spelling;
         bool isSigned {false};
         int bits {0};
      };
      static constexpr std::array<Width, 13> widths {{{"", true, 31},
                                                      {"char", false, 7},
                                                      {"int", true, 31},
                                                      {"long", true, 31},
                                                      {"long long", true, 63},
                                                      {"short", true, 15},
                                                      {"signed char", true, 7},
                                                      {"unsigned", false, 32},
                                                      {"unsigned char", false, 8},
                                                      {"unsigned int", false, 32},
                                                      {"unsigned long", false, 32},
                                                      {"unsigned long long", false, 64},
                                                      {"unsigned short", false, 16}}};
      const auto* const found = std::ranges::find(widths, spelling, &Width::spelling);
      if (found == widths.end()) {
         return std::nullopt;
      }
      const double past = std::ldexp(1.0, found->bits);
      const bool varies = spelling == "char" || spelling == "long" || spelling == "unsigned long";
      return WholeRange {.lowest = found->isSigned ? -past : 0.0, .past = past, .varies = varies};
   }

}

/**
 * @brief Refuses int() of a float written out that the integer it answers cannot hold.
 *
 * python's int has no limit. c++ leaves converting a float to an integer undefined when
 * the whole part does not fit, a negative one into an unsigned type included, so a
 * value known while transpiling is checked here. One a run supplies cannot be.
 */
void TypeInferenceVisitor::refuseConversionOutOfRange(const CallExpr& call) {
   const auto* const callee = dynamic_cast<const NameExpr*>(call.getExpression());
   const ArgumentListNode* const arguments = call.getArguments();
   if (callee == nullptr || callee->getName() != "int" || callee->getSymbol() != nullptr || arguments == nullptr
       || arguments->getArguments().size() != 1) {
      return;
   }
   const auto* const positional = dynamic_cast<const PositionalArgument*>(arguments->getArguments().front().get());
   if (positional == nullptr || !positional->getArgument()->getType().is(BuiltinType::Float)) {
      return;
   }
   const std::optional<double> value = numberValueOf(*positional->getArgument());
   const Type answered = call.getType();
   const std::optional<WholeRange> range = wholeRangeOf(answered.getCppName());
   if (!value.has_value() || !range.has_value()) {
      return;
   }
   const double whole = std::trunc(*value);
   if (whole >= range->lowest && whole < range->past) {
      return;
   }
   const std::string spelled = answered.getCppName().empty() ? "int" : answered.getCppName();
   const std::string article = std::string_view("aeiou").contains(spelled.front()) ? "an" : "a";
   report_error(call.getLocation(), "this int() answers " + std::format("{:.0f}", whole) + ", which " + article + " '"
                                       + spelled + "' cannot hold" + (range->varies ? " on every platform" : "")
                                       + ": c++ leaves converting it undefined");
}

/** Refuses one name for what zip() of several lists walks, which c++ hands over as a tuple of references. */
void TypeInferenceVisitor::refuseOneNameForZip(const ExpressionNode& walked, std::size_t names) {
   const auto* const call = dynamic_cast<const CallExpr*>(&walked);
   const ArgumentListNode* const arguments = call == nullptr ? nullptr : call->getArguments();
   if (names == 1 && isZip(walked) && arguments != nullptr && arguments->getArguments().size() > 1) {
      report_error(walked.getLocation(), "walk zip() into a name per list, as in 'for a, b in zip(xs, ys)'");
   }
   if (names == 1 && isEnumerate(walked)) {
      report_error(walked.getLocation(), "walk enumerate() into two names, as in 'for index, value in enumerate(xs)'");
   }
}

/**
 * @brief Refuses enumerate() anywhere but as what a for walks, or of anything but a list.
 *
 * It is the list zipped with a count, a view of references like zip(), so it is a
 * value only while a for walks it.
 */
void TypeInferenceVisitor::validateEnumerate(const CallExpr& call) {
   if (!isEnumerate(call)) {
      return;
   }
   if (walkedByAFor != &call) {
      report_error(call.getLocation(),
                   "enumerate() is understood as what a for walks, as in 'for index, value in "
                   "enumerate(xs)', and not yet anywhere else");
      return;
   }
   const ArgumentListNode* const arguments = call.getArguments();
   const auto* const walked = arguments == nullptr || arguments->getArguments().empty()
                               ? nullptr
                               : dynamic_cast<const PositionalArgument*>(arguments->getArguments().front().get());
   if (walked == nullptr || arguments->getArguments().size() > 2) {
      report_error(call.getLocation(), "enumerate() walks one list, from 0 or from a start, so far");
      return;
   }
   const Type list = walked->getArgument()->getType();
   if (!list.is(BuiltinType::List) && !list.is(BuiltinType::Unknown)) {
      report_error(walked->getLocation(), "enumerate() walks a list so far, and this is " + describeWithArticle(list));
   }
   const ExpressionNode* const start = startOfEnumerate(*arguments);
   if (start != nullptr && !start->getType().is(BuiltinType::Int) && !start->getType().is(BuiltinType::Unknown)) {
      report_error(start->getLocation(),
                   "'" + describe(start->getType()) + "' object cannot be interpreted as an integer");
   }
}

/**
 * @brief Refuses len(), sorted() or set() of an optional not known to hold a value.
 *
 * python raises TypeError on None, and mypy refuses it before then. c++ is less
 * helpful: a std::optional is a range of no element or one, so a walk over one
 * compiles and walks the optional rather than the container python means.
 */
void TypeInferenceVisitor::refuseUncheckedWalk(const CallExpr& call) {
   const auto* const callee = dynamic_cast<const NameExpr*>(call.getExpression());
   const bool walks = callee != nullptr
                   && (callee->getName() == "len" || callee->getName() == "sorted" || callee->getName() == "set"
                       || callee->getName() == "min" || callee->getName() == "max");
   const ExpressionNode* const walked = walks ? onlyPositionalArgument(call.getArguments()) : nullptr;
   if (walked == nullptr) {
      return;
   }
   refuseUnprovenOptional(*walked);
}

/**
 * @brief Refuses sorted() or set() asked for a list of class instances.
 *
 * sorted() copies and runs std::ranges::sort, which orders its elements, and a class
 * has no operator<; set() hashes them, and there is nothing in a c++ value to hash.
 * mypy refuses the first whatever the list holds, where python only raises once there
 * are two elements to compare - a one-element list is sorted without comparing
 * anything at all.
 */
void TypeInferenceVisitor::refuseWalkingClassInstances(const NameExpr& callee, const std::string& className,
                                                       const yy::location& loc) {
   if (callee.getName() != "set") {
      report_error(loc, "'" + callee.getName() + "()' cannot order a '" + className
                           + "': '<' is not supported between two of them");
      return;
   }
   report_error(loc, cannotStoreAClass(BuiltinType::Set, className));
}

/**
 * @brief Refuses str() or repr() of what fastidious cannot write as text.
 *
 * Each is lowered as the one placeholder of an f-string, f"{x}" or f"{x!r}", so what
 * a placeholder refuses is refused here as well, in the same words.
 */
void TypeInferenceVisitor::refuseUnwritableAsText(const CallExpr& call) {
   const auto* const callee = dynamic_cast<const NameExpr*>(call.getExpression());
   if (callee == nullptr || (callee->getName() != "str" && callee->getName() != "repr")
       || current_symbol_table->lookup(callee->getName()) != nullptr) {
      return;
   }
   const std::string called = callee->getName() + "()";
   const ArgumentListNode* const arguments = call.getArguments();
   const auto* const positional = arguments == nullptr || arguments->getArguments().size() != 1
                                   ? nullptr
                                   : dynamic_cast<const PositionalArgument*>(arguments->getArguments().front().get());
   if (positional == nullptr) {
      report_error(call.getLocation(), called + " is understood with one argument, and not with any other number yet");
      return;
   }
   const ExpressionNode& given = *positional->getArgument();
   if (given.getType().is(BuiltinType::Optional)) {
      //written as what it holds, once something has proved it holds anything
      refuseUnprovenOptional(given);
      if (callee->getName() == "repr") {
         report_error(given.getLocation(),
                      "repr() of " + describeWithArticle(given.getType()) + " is not understood yet");
         return;
      }
   }
   const Type type = heldByAnOptional(given.getType());
   //an object of a class the program does not declare has nothing to write it with,
   //an exception apart, which is its message
   const bool known = !type.is(BuiltinType::Instance) || current_symbol_table->findClass(type.getClassName()) != nullptr
                   || python_exceptions::isUnderstood(type.getClassName());
   const bool writable
      = known
     && (type.is(BuiltinType::Int) || type.is(BuiltinType::Float) || type.is(BuiltinType::Bool)
         || type.is(BuiltinType::Str) || type.is(BuiltinType::List) || type.is(BuiltinType::Set)
         || type.is(BuiltinType::Tuple) || type.is(BuiltinType::Dict) || type.is(BuiltinType::Instance));
   if (!writable) {
      report_error(given.getLocation(), called + " of " + describeWithArticle(type) + " is not understood yet");
      return;
   }
   refuseUnprintableObject(given);
   if (callee->getName() != "repr" || !type.is(BuiltinType::Instance)) {
      return;
   }
   const std::string& name = type.getClassName();
   const SymbolTable* const body = current_symbol_table->findClass(name);
   if (python_exceptions::isUnderstood(name) || (body != nullptr && body->derivesFromException())) {
      report_error(given.getLocation(), "repr() of an exception is not understood yet");
   } else if (body != nullptr && body->lookupMember("__repr__") == nullptr
              && body->lookupMember("__str__") != nullptr) {
      report_error(given.getLocation(), "repr() writes a '" + name + "' with '__repr__', which it does not have, "
                                           "so python would write its class and an address");
   }
}

/**
 * @brief Refuses len() of what has no length, and of a tuple worked out on the spot.
 *
 * python raises TypeError for a number. A tuple's width is part of its type, so
 * len() of one is written as the width - and that would drop a call that built it.
 */
void TypeInferenceVisitor::refuseLengthOfNoLength(const CallExpr& call) {
   const auto* const callee = dynamic_cast<const NameExpr*>(call.getExpression());
   const ArgumentListNode* const arguments = call.getArguments();
   if (callee == nullptr || callee->getName() != "len" || arguments == nullptr
       || arguments->getArguments().size() != 1) {
      return;
   }
   const ExpressionNode* const given = arguments->getArguments().front().get();
   const auto* const positional = dynamic_cast<const PositionalArgument*>(given);
   const ExpressionNode* const counted = positional == nullptr ? given : positional->getArgument();
   const Type held = counted->getType();
   if (held.is(BuiltinType::Int) || held.is(BuiltinType::Float) || held.is(BuiltinType::Bool)) {
      report_error(counted->getLocation(), "object of type '" + describe(held) + "' has no len()");
   } else if (held.is(BuiltinType::Tuple) && dynamic_cast<const NameExpr*>(counted) == nullptr) {
      report_error(counted->getLocation(),
                   "len() of a tuple is its width, which is known without building it: "
                   "name the tuple first");
   }
}

/** Refuses abs() of what is not a number, in python's words. */
void TypeInferenceVisitor::refuseAbsOfWhatIsNoNumber(const CallExpr& call) {
   const auto* const callee = dynamic_cast<const NameExpr*>(call.getExpression());
   if (callee == nullptr || callee->getName() != "abs" || current_symbol_table->lookup("abs") != nullptr) {
      return;
   }
   const ArgumentListNode* const arguments = call.getArguments();
   const std::size_t given = arguments == nullptr ? 0 : arguments->getArguments().size();
   if (given != 1) {
      report_error(call.getLocation(), "abs() takes exactly one argument (" + std::to_string(given) + " given)");
      return;
   }
   const ExpressionNode* const value = expressionInside(*arguments->getArguments().front());
   const Type held = value->getType();
   if (held.is(BuiltinType::Bool)) {
      //clang's words: python answers 0 or 1, the bool as it is
      report_error(value->getLocation(), "taking the absolute value of a bool has no effect");
   } else if (!held.is(BuiltinType::Unknown) && !held.is(BuiltinType::Int) && !held.is(BuiltinType::Float)) {
      report_error(value->getLocation(), "bad operand type for abs(): '" + describe(held) + "'");
   }
}

namespace {

   bool isANumber(const Type& type) {
      return type.is(BuiltinType::Int) || type.is(BuiltinType::Float) || type.is(BuiltinType::Bool);
   }

   /** What python says of walking a number, or nothing for anything else. */
   std::string notIterable(const Type& given) {
      return isANumber(given) ? "'" + describe(given) + "' object is not iterable" : "";
   }

   /** Whether any() and all() know the truth of an element of this type. */
   bool hasAKnownTruth(const Type& element) {
      return element.is(BuiltinType::Bool) || element.is(BuiltinType::Int) || element.is(BuiltinType::Float)
          || element.is(BuiltinType::Str) || element.is(BuiltinType::List) || element.is(BuiltinType::Set)
          || element.is(BuiltinType::Dict) || element.is(BuiltinType::Unknown);
   }

}

/**
 * @brief Refuses sum(), any() or all() of what they cannot walk or add, in python's words.
 *
 * Each walks a list or a set so far. sum() adds numbers, and any() and all() ask the
 * truth of anything whose truth c++ can be told.
 */
void TypeInferenceVisitor::refuseWhatCannotBeFolded(const CallExpr& call) {
   const auto* const callee = dynamic_cast<const NameExpr*>(call.getExpression());
   if (callee == nullptr || current_symbol_table->lookup(callee->getName()) != nullptr) {
      return;
   }
   const std::string& name = callee->getName();
   if (name != "sum" && name != "any" && name != "all") {
      return;
   }
   const std::vector<std::unique_ptr<ExpressionNode>>& arguments = call.getArguments()->getArguments();
   const std::string given = " (" + std::to_string(arguments.size()) + " given)";
   if (name != "sum" && arguments.size() != 1) {
      report_error(call.getLocation(), name + "() takes exactly one argument" + given);
      return;
   }
   if (arguments.empty() || arguments.size() > 2) {
      report_error(call.getLocation(), arguments.empty() ? "sum() takes at least 1 positional argument" + given
                                                         : "sum() takes at most 2 arguments" + given);
      return;
   }
   const Type values = heldByAnOptional(expressionInside(*arguments.front())->getType());
   const Type element = elementTypeOf(values);
   if (values.is(BuiltinType::Unknown)) {
      return;
   }
   if (!notIterable(values).empty()) {
      report_error(call.getLocation(), notIterable(values));
   } else if (!values.is(BuiltinType::List) && !values.is(BuiltinType::Set) && !values.is(BuiltinType::Iterator)) {
      report_error(call.getLocation(),
                   name + "() is understood for a list or a set so far, and this is " + describeWithArticle(values));
   } else if (name == "sum" && !isANumber(element) && !element.is(BuiltinType::Unknown)) {
      report_error(call.getLocation(), "unsupported operand type(s) for +: 'int' and '" + describe(element) + "'");
   } else if (name != "sum" && !hasAKnownTruth(element)) {
      report_error(call.getLocation(), name + "() of a " + describe(values) + " of " + describe(element)
                                          + " is not implemented yet: c++ has no truth of one to ask");
   } else if (arguments.size() == 2) {
      const Type start = expressionInside(*arguments.back())->getType();
      if (start.is(BuiltinType::Str)) {
         report_error(call.getLocation(), "sum() can't sum strings [use ''.join(seq) instead]");
      } else if (!isANumber(start) && !start.is(BuiltinType::Unknown)) {
         report_error(call.getLocation(), "sum() is understood with a number to start from so far, and this is "
                                             + describeWithArticle(start));
      }
   }
}

/**
 * @brief Refuses int(), float() or round() of what they cannot convert, in python's words.
 *
 * Each takes a number, and int() and float() a str as well. A str in another base, and
 * an int rounded to a number of digits, are python fastidious has no c++ for yet.
 */
void TypeInferenceVisitor::refuseWhatCannotBeConverted(const CallExpr& call) {
   const auto* const callee = dynamic_cast<const NameExpr*>(call.getExpression());
   if (callee == nullptr || current_symbol_table->lookup(callee->getName()) != nullptr) {
      return;
   }
   const std::string& name = callee->getName();
   if (name != "int" && name != "float" && name != "round") {
      return;
   }
   const std::vector<std::unique_ptr<ExpressionNode>>& arguments = call.getArguments()->getArguments();
   if (arguments.empty()) {
      report_error(call.getLocation(), name == "round" ? "round() missing required argument 'number' (pos 1)"
                                                       : name + "() with no argument is "
                                                            + (name == "int" ? "0" : "0.0") + ": write that instead");
   } else if (name == "round") {
      refuseWhatCannotBeRounded(call);
   } else {
      refuseWhatCannotBeReadAsANumber(name, call);
   }
}

/**
 * @brief Refuses ord() of what is not one character, and chr() of what is not a code
 * point, in python's words. A value only a run knows raises there instead.
 */
void TypeInferenceVisitor::refuseWhatIsNoCharacter(const CallExpr& call) {
   const auto* const callee = dynamic_cast<const NameExpr*>(call.getExpression());
   if (callee == nullptr || (callee->getName() != "ord" && callee->getName() != "chr")
       || current_symbol_table->lookup(callee->getName()) != nullptr) {
      return;
   }
   const std::string& name = callee->getName();
   const std::vector<std::unique_ptr<ExpressionNode>>& arguments = call.getArguments()->getArguments();
   if (arguments.size() != 1) {
      report_error(call.getLocation(),
                   name + "() takes exactly one argument (" + std::to_string(arguments.size()) + " given)");
      return;
   }
   const ExpressionNode& given = *expressionInside(*arguments.front());
   const Type type = given.getType();
   const auto* const written = dynamic_cast<const StringExpr*>(&given);
   if (name == "ord" && !type.is(BuiltinType::Str) && !type.is(BuiltinType::Unknown)) {
      report_error(call.getLocation(), "ord() expected string of length 1, but " + describe(type) + " found");
   } else if (name == "ord" && written != nullptr) {
      //a character is what python counts, and UTF-8 spends a byte on each but its continuations
      const auto characters = std::ranges::count_if(
         written->getString(), [](char c) { return (static_cast<unsigned char>(c) & 0xC0) != 0x80; });
      if (characters != 1) {
         report_error(call.getLocation(),
                      "ord() expected a character, but string of length " + std::to_string(characters) + " found");
      }
   } else if (name == "chr" && !type.is(BuiltinType::Int) && !type.is(BuiltinType::Bool)
              && !type.is(BuiltinType::Unknown)) {
      report_error(call.getLocation(), "'" + describe(type) + "' object cannot be interpreted as an integer");
   } else if (name == "chr" && wholeNumberValueOf(given).isConstant
              && (wholeNumberValueOf(given).value < 0 || wholeNumberValueOf(given).value > 0x10FFFF)) {
      report_error(call.getLocation(), "chr() arg not in range(0x110000)");
   }
}

/** int() takes a number or a str, and a base; float() a number or a str alone. */
void TypeInferenceVisitor::refuseWhatCannotBeReadAsANumber(const std::string& name, const CallExpr& call) {
   const std::vector<std::unique_ptr<ExpressionNode>>& arguments = call.getArguments()->getArguments();
   const bool toInt = name == "int";
   if (arguments.size() > (toInt ? 2 : 1)) {
      report_error(call.getLocation(), name + " expected at most " + (toInt ? "2 arguments" : "1 argument") + ", got "
                                          + std::to_string(arguments.size()));
      return;
   }
   if (arguments.size() == 2) {
      report_error(call.getLocation(), "int() of a str in another base is not implemented yet");
      return;
   }
   const Type given = expressionInside(*arguments.front())->getType();
   if (isANumber(given) || given.is(BuiltinType::Str) || given.is(BuiltinType::Unknown)) {
      return;
   }
   report_error(call.getLocation(),
                toInt ? "int() argument must be a string, a bytes-like object or a real number, "
                        "not '"
                           + describe(given) + "'"
                      : "float() argument must be a string or a real number, not '" + describe(given) + "'");
}

/** round() takes a number and, for a float, a whole number of digits. */
void TypeInferenceVisitor::refuseWhatCannotBeRounded(const CallExpr& call) {
   const std::vector<std::unique_ptr<ExpressionNode>>& arguments = call.getArguments()->getArguments();
   const Type number = expressionInside(*arguments.front())->getType();
   if (arguments.size() > 2) {
      report_error(call.getLocation(),
                   "round() takes at most 2 arguments (" + std::to_string(arguments.size()) + " given)");
   } else if (!isANumber(number) && !number.is(BuiltinType::Unknown)) {
      report_error(call.getLocation(), "type " + describe(number) + " doesn't define __round__ method");
   } else if (arguments.size() == 2) {
      const Type digits = expressionInside(*arguments.back())->getType();
      if (digits.is(BuiltinType::None)) {
         report_error(call.getLocation(), "round(x, None) is what round(x) says: leave the None out");
      } else if (!digits.is(BuiltinType::Int) && !digits.is(BuiltinType::Unknown)) {
         report_error(call.getLocation(), "'" + describe(digits) + "' object cannot be interpreted as an integer");
      } else if (!number.is(BuiltinType::Float) && !number.is(BuiltinType::Unknown)) {
         report_error(call.getLocation(),
                      "round() of " + describeWithArticle(number) + " to a number of digits is not implemented yet");
      }
   }
}

/**
 * @brief Refuses sorted() or set() over something there is no walking.
 *
 * Both are given a container and hand back its elements, so what may stand there is
 * what `elementTypeOf` can name. python raises TypeError for a number, which is the
 * floor; a tuple it walks happily, so that one waits for a translation rather than
 * being refused for good.
 */
void TypeInferenceVisitor::refuseUnwalkableArgument(const CallExpr& call) {
   const auto* const callee = dynamic_cast<const NameExpr*>(call.getExpression());
   if (callee == nullptr
       || (callee->getName() != "sorted" && callee->getName() != "set" && callee->getName() != "min"
           && callee->getName() != "max")
       || current_symbol_table->lookup(callee->getName()) != nullptr) {
      return;
   }
   const ExpressionNode* const given = onlyPositionalArgument(call.getArguments());
   if (given == nullptr) {
      return;
   }
   const auto* const positional = dynamic_cast<const PositionalArgument*>(given);
   const ExpressionNode* const walked = positional == nullptr ? given : positional->getArgument();
   if (walked == nullptr) {
      return;
   }
   //an unchecked optional is refuseUncheckedWalk's; what it holds is what is walked.
   //A generator expression answers for what it walks itself
   const Type held = heldByAnOptional(walked->getType());
   if (held.is(BuiltinType::Unknown) || held.is(BuiltinType::Iterator)) {
      return;
   }
   const Type element = elementTypeOf(held);
   if (!element.is(BuiltinType::Unknown)) {
      //with a key, the key is what is compared
      if (element.is(BuiltinType::Instance) && !hasAKey(call.getArguments())) {
         refuseWalkingClassInstances(*callee, element.getClassName(), walked->getLocation());
      }
      return;
   }
   if (held.is(BuiltinType::Tuple)) {
      report_error(walked->getLocation(),
                   "'" + callee->getName() + "()' cannot walk a tuple yet: put the values in a list instead");
      return;
   }
   report_error(walked->getLocation(), "'" + callee->getName() + "()' walks what it is given, and "
                                          + describeWithArticle(held) + " is not iterable");
}

/**
 * @brief Refuses min() or max() of values c++ cannot put side by side.
 *
 * Given two or more, they become one std::initializer_list, which holds one type: python
 * answers whichever value it picked, as the type it was, and c++ would have to pick one
 * type for all of them first.
 */
void TypeInferenceVisitor::refuseUnorderableArguments(const CallExpr& call) {
   const NameExpr* const callee = minOrMax(call, *current_symbol_table);
   if (callee == nullptr) {
      return;
   }
   const std::vector<const ExpressionNode*> given = positionalArguments(call.getArguments());
   if (given.empty()) {
      report_error(call.getLocation(), callee->getName() + " expected at least 1 argument, got 0");
      return;
   }
   if (given.size() == 1) {
      return;
   }
   const Type first = given.front()->getType();
   for (const ExpressionNode* const other : given) {
      const Type type = other->getType();
      //a constant str is a view and a literal a char array, but each is lowered as a std::string
      const bool bothStr = type.is(BuiltinType::Str) && first.is(BuiltinType::Str);
      if (!type.is(BuiltinType::Unknown) && !first.is(BuiltinType::Unknown) && !(type == first) && !bothStr) {
         report_error(other->getLocation(), "'" + callee->getName() + "()' answers one of its arguments as it is, "
                                               "and c++ has one type for all of them: this is "
                                               + describeWithArticle(type) + " and the first is "
                                               + describeWithArticle(first));
         return;
      }
   }
   if (first.is(BuiltinType::Instance) && !hasAKey(call.getArguments())) {
      refuseWalkingClassInstances(*callee, first.getClassName(), given.front()->getLocation());
   }
}

/**
 * @brief Refuses what list.sort() does not take, and a keyword passed to a class's sort().
 *
 * A list built on the spot is sorted and never read again, in either language.
 *
 * python takes the key and reverse by name only. SemanticValidator accepted them for
 * any method of that name, not knowing yet what it is called on; a str or a dict has
 * no sort() at all, which refuseUnknownMethod says.
 */
void TypeInferenceVisitor::refuseListSortArguments(const CallExpr& call) {
   const auto* const method = dynamic_cast<const MemberAccessExpr*>(call.getExpression());
   const auto* const named = method == nullptr ? nullptr : dynamic_cast<const NameExpr*>(method->getRightExpression());
   if (named == nullptr || named->getName() != "sort" || call.getArguments() == nullptr) {
      return;
   }
   const Type receiver = heldByAnOptional(method->getLeftExpression()->getType());
   const bool ofAList = receiver.is(BuiltinType::List);
   const ExpressionNode* const sorted = method->getLeftExpression();
   if (ofAList
       && (dynamic_cast<const ListExpr*>(sorted) != nullptr || dynamic_cast<const CallExpr*>(sorted) != nullptr)) {
      report_error(sorted->getLocation(),
                   "'sort()' orders the list it is called on, and nothing reads this one "
                   "afterwards: give it a name of its own and sort that");
   }
   for (const auto& argument : call.getArguments()->getArguments()) {
      const auto* const keyword = dynamic_cast<const KeywordArgument*>(argument.get());
      if (ofAList && keyword == nullptr) {
         report_error(argument->getLocation(), "sort() takes no positional arguments");
         return;
      }
      if (receiver.is(BuiltinType::Instance) && keyword != nullptr) {
         report_error(keyword->getLocation(), keywordNamingNoKnownParameter(keyword->getKeyword()));
      }
   }
}

/**
 * @brief What may be asked of an open file.
 *
 * write() and nothing else, and only of a file opened to write to. python raises
 * here as well - io.UnsupportedOperation - but not until the line runs, and c++
 * would complain about a member of a stream the author never named.
 */
void TypeInferenceVisitor::validateFileMethod(const CallExpr& call) {
   const auto* const method = dynamic_cast<const MemberAccessExpr*>(call.getExpression());
   if (method == nullptr || !method->getLeftExpression()->getType().is(BuiltinType::File)) {
      return;
   }
   const auto* const name = dynamic_cast<const NameExpr*>(method->getRightExpression());
   if (name == nullptr) {
      return;
   }
   if (name->getName() != "write") {
      report_error(call.getLocation(),
         "'" + name->getName() + "()' is not understood on an open file. Writing is "
         "f.write(text), and reading is 'for line in f' - read(), readline(), "
         "readlines(), close() and flush() are not implemented yet");
      return;
   }
   if (!method->getLeftExpression()->getType().isWritableFile()) {
      report_error(call.getLocation(),
                   "this file was opened to read from, so it cannot be written to. Open it with "
                   "the mode 'w' to replace it or 'a' to add to it");
   } else if (call.getArguments() == nullptr || call.getArguments()->getArguments().size() != 1) {
      report_error(call.getLocation(), "write() takes the one piece of text to write");
   }
}

/**
 * @brief The shapes of a str method that c++ has a member for.
 *
 * `s.startswith(prefix)` is `s.starts_with(prefix)` exactly. python's other two
 * forms are not: a tuple of prefixes is an || chain of separate tests, and a start
 * and an end look inside a slice of the string. Both are buildable during lowering
 * and neither is built yet, so they are refused rather than quietly mapped to the
 * one-prefix member, which would answer a different question. A prefix that is not
 * a str is refused for good - python raises TypeError for that too.
 *
 * It lives in this pass because it asks the receiver and the argument for their
 * types, which SemanticValidator runs too early to know.
 */
void TypeInferenceVisitor::validateStringMethod(const CallExpr& call) {
   const auto* const method = dynamic_cast<const MemberAccessExpr*>(call.getExpression());
   if (method == nullptr || !method->getLeftExpression()->getType().is(BuiltinType::Str)) {
      return;
   }
   const auto* const name = dynamic_cast<const NameExpr*>(method->getRightExpression());
   if (name == nullptr) {
      return;
   }
   const std::vector<std::unique_ptr<ExpressionNode>>& arguments = call.getArguments()->getArguments();
   if (name->getName() == "strip" || name->getName() == "lstrip" || name->getName() == "rstrip") {
      refuseWhatCannotBeStripped(name->getName(), call);
      return;
   }
   refuseWrongStringArguments(name->getName(), call);
   if (name->getName() != "startswith" && name->getName() != "endswith") {
      return;
   }
   if (arguments.size() != 1) {
      report_error(call.getLocation(),
         name->getName() + "() takes one prefix here. Looking between a start and an "
         "end is not implemented yet - c++ has no member for it, so it wants a substr "
         "or a compare() built during lowering");
      return;
   }
   const auto* const positional = dynamic_cast<const PositionalArgument*>(arguments.front().get());
   const Type prefix = positional == nullptr ? Type() : positional->getArgument()->getType();
   if (prefix.is(BuiltinType::Tuple)) {
      refuseUnwrittenPrefixes(*name, *method->getLeftExpression(), *positional->getArgument());
   } else if (!prefix.is(BuiltinType::Str) && !prefix.is(BuiltinType::Unknown)) {
      report_error(call.getLocation(),
                   name->getName() + "() needs a str to look for, and this one is " + describeWithArticle(prefix));
   }
}

namespace {

   /** The type of what a positional argument holds, Unknown for a keyword one. */
   Type positionalTypeOf(const ExpressionNode& argument) {
      const auto* const positional = dynamic_cast<const PositionalArgument*>(&argument);
      return positional == nullptr ? Type() : positional->getArgument()->getType();
   }

   bool isAStrOrUnknown(const Type& type) {
      return type.is(BuiltinType::Str) || type.is(BuiltinType::Unknown);
   }

   /** str methods that take nothing, as python says when they are given something. */
   bool takesNoArguments(const std::string& method) {
      return method == "upper" || method == "lower" || method.starts_with("is");
   }

}

/**
 * Refuses what a str method that becomes a runtime function cannot be given, in python's
 * words. find(), index() and count() take a start and an end as well in python, and
 * split() a most number of splits, which have no runtime function yet.
 */
void TypeInferenceVisitor::refuseWrongStringArguments(const std::string& method, const CallExpr& call) {
   const std::vector<std::unique_ptr<ExpressionNode>>& arguments = call.getArguments()->getArguments();
   const std::string given = std::to_string(arguments.size());
   if (takesNoArguments(method)) {
      if (!arguments.empty()) {
         report_error(call.getLocation(), "str." + method + "() takes no arguments (" + given + " given)");
      }
   } else if (method == "find" || method == "index" || method == "count") {
      if (arguments.empty()) {
         report_error(call.getLocation(), method + " expected at least 1 argument, got 0");
      } else if (arguments.size() > 1) {
         report_error(call.getLocation(), method + "() between a start and an end is not implemented yet");
      } else if (!isAStrOrUnknown(positionalTypeOf(*arguments.front()))) {
         report_error(call.getLocation(),
                      method + "() argument 1 must be str, not " + describe(positionalTypeOf(*arguments.front())));
      }
   } else if (method == "replace") {
      refuseWrongReplaceArguments(call);
   } else if (method == "split") {
      refuseWrongSplitArguments(call);
   } else if (method == "join") {
      refuseWrongJoinArguments(call);
   }
}

void TypeInferenceVisitor::refuseWrongReplaceArguments(const CallExpr& call) {
   const std::vector<std::unique_ptr<ExpressionNode>>& arguments = call.getArguments()->getArguments();
   if (arguments.size() < 2) {
      report_error(call.getLocation(),
                   "replace() takes at least 2 positional arguments (" + std::to_string(arguments.size()) + " given)");
      return;
   }
   if (arguments.size() > 3) {
      report_error(call.getLocation(),
                   "replace() takes at most 3 arguments (" + std::to_string(arguments.size()) + " given)");
      return;
   }
   for (std::size_t i = 0; i < 2; ++i) {
      if (!isAStrOrUnknown(positionalTypeOf(*arguments[i]))) {
         report_error(call.getLocation(), "replace() argument " + std::to_string(i + 1) + " must be str, not "
                                             + describe(positionalTypeOf(*arguments[i])));
      }
   }
   if (arguments.size() == 3) {
      const Type times = positionalTypeOf(*arguments[2]);
      if (!times.is(BuiltinType::Int) && !times.is(BuiltinType::Unknown)) {
         report_error(call.getLocation(), "'" + describe(times) + "' object cannot be interpreted as an integer");
      }
   }
}

void TypeInferenceVisitor::refuseWrongSplitArguments(const CallExpr& call) {
   const std::vector<std::unique_ptr<ExpressionNode>>& arguments = call.getArguments()->getArguments();
   if (arguments.empty()) {
      return;
   }
   if (arguments.size() > 1) {
      report_error(call.getLocation(), "split() with a most number of splits is not implemented yet");
      return;
   }
   const Type separator = positionalTypeOf(*arguments.front());
   const auto* const positional = dynamic_cast<const PositionalArgument*>(arguments.front().get());
   const auto* const written
      = positional == nullptr ? nullptr : dynamic_cast<const StringExpr*>(positional->getArgument());
   if (separator.is(BuiltinType::None)) {
      report_error(call.getLocation(),
                   "split(None) splits on whitespace, which is what split() says: leave the None out");
   } else if (!isAStrOrUnknown(separator)) {
      report_error(call.getLocation(), "must be str or None, not " + describe(separator));
   } else if (written != nullptr && written->getString().empty()) {
      report_error(call.getLocation(), "empty separator");
   }
}

void TypeInferenceVisitor::refuseWrongJoinArguments(const CallExpr& call) {
   const std::vector<std::unique_ptr<ExpressionNode>>& arguments = call.getArguments()->getArguments();
   if (arguments.size() != 1) {
      report_error(call.getLocation(),
                   "str.join() takes exactly one argument (" + std::to_string(arguments.size()) + " given)");
      return;
   }
   const Type joined = positionalTypeOf(*arguments.front());
   if (joined.is(BuiltinType::Unknown)) {
      return;
   }
   if (!joined.is(BuiltinType::List) && !joined.is(BuiltinType::Iterator)) {
      report_error(call.getLocation(),
                   "join() is understood for a list of str so far, and this is " + describeWithArticle(joined));
   } else if (!joined.getParameters().empty() && !isAStrOrUnknown(joined.getParameters().front())) {
      const std::string given = describe(joined.getParameters().front());
      report_error(call.getLocation(), joined.is(BuiltinType::Iterator)
                                          ? "Generator has incompatible item type \"" + given + "\"; expected \"str\""
                                          : "Argument 1 to \"join\" of \"str\" has incompatible type \"list[" + given
                                               + "]\"; expected \"Iterable[str]\"");
   }
}

/**
 * Refuses what a list, set or dict method fastidious lowers cannot be given, in python's
 * words where python raises and in mypy's where only mypy sees it. index() between a
 * start and an end has no runtime function yet.
 */
void TypeInferenceVisitor::validateContainerMethod(const CallExpr& call) {
   const auto* const method = dynamic_cast<const MemberAccessExpr*>(call.getExpression());
   const auto* const name = method == nullptr ? nullptr : dynamic_cast<const NameExpr*>(method->getRightExpression());
   if (name == nullptr) {
      return;
   }
   const Type container = heldByAnOptional(method->getLeftExpression()->getType());
   if (!container.is(BuiltinType::List) && !container.is(BuiltinType::Set) && !container.is(BuiltinType::Dict)) {
      return;
   }
   const std::string& called = name->getName();
   const std::size_t count = call.getArguments()->getArguments().size();
   const std::string given = " (" + std::to_string(count) + " given)";
   const bool everyContainer = called == "clear" || called == "copy";
   if (everyContainer && count != 0) {
      report_error(call.getLocation(), describe(container) + "." + called + "() takes no arguments" + given);
   }
   if (called == "copy" && count == 0) {
      refuseCopyingWhatEnds(container, call.getLocation());
   }
   if (!container.is(BuiltinType::List)) {
      return;
   }
   if (called == "reverse" && count != 0) {
      report_error(call.getLocation(), "list.reverse() takes no arguments" + given);
   } else if ((called == "extend" || called == "count" || called == "remove") && count != 1) {
      report_error(call.getLocation(), "list." + called + "() takes exactly one argument" + given);
   } else if (called == "index" && count != 1) {
      report_error(call.getLocation(), count == 0 ? "index expected at least 1 argument, got 0"
                                                  : "index() between a start and an end is not implemented yet");
   } else if (called == "insert") {
      refuseWrongInsertArguments(call);
   } else if (called == "extend") {
      refuseWhatCannotExtend(container, call);
   }
}

/** insert() takes a position, which has to be a whole number, and the element. */
void TypeInferenceVisitor::refuseWrongInsertArguments(const CallExpr& call) {
   const std::vector<std::unique_ptr<ExpressionNode>>& arguments = call.getArguments()->getArguments();
   if (arguments.size() != 2) {
      report_error(call.getLocation(), "insert expected 2 arguments, got " + std::to_string(arguments.size()));
      return;
   }
   const Type position = expressionInside(*arguments.front())->getType();
   if (!position.is(BuiltinType::Int) && !position.is(BuiltinType::Unknown)) {
      report_error(call.getLocation(), "'" + describe(position) + "' object cannot be interpreted as an integer");
   }
}

/**
 * extend() is append_range(), which takes a list or a set of what the list holds, or
 * insert() of the elements of a tuple. A str would add its chars where the list holds strs.
 */
void TypeInferenceVisitor::refuseWhatCannotExtend(const Type& list, const CallExpr& call) {
   const Type given = expressionInside(*call.getArguments()->getArguments().front())->getType();
   const Type element = list.getParameters().empty() ? Type() : list.getParameters().front();
   if (given.is(BuiltinType::Unknown)) {
      return;
   }
   if (given.is(BuiltinType::Tuple)) {
      if (!tupleFitsTheList(list, given)) {
         report_error(call.getLocation(), "Argument 1 to \"extend\" of \"list\" has incompatible type \""
                                             + describe(given, true) + "\"; expected \"Iterable["
                                             + describe(element, true) + "]\"");
         return;
      }
      refuseTupleWorkedOutPerElement(*call.getArguments()->getArguments().front());
      return;
   }
   const bool aRange = given.is(BuiltinType::List) || given.is(BuiltinType::Set);
   const bool notIterable = given.is(BuiltinType::Int) || given.is(BuiltinType::Float) || given.is(BuiltinType::Bool);
   const Type held = aRange && !given.getParameters().empty() ? given.getParameters().front() : Type();
   if (notIterable
       || (aRange && !held.is(BuiltinType::Unknown) && !element.is(BuiltinType::Unknown)
           && !fitsDeclaredType(element, held))) {
      const std::string spelled = aRange ? describe(given) + "[" + describe(held) + "]" : describe(given);
      report_error(call.getLocation(), "Argument 1 to \"extend\" of \"list\" has incompatible type \"" + spelled
                                          + "\"; expected \"Iterable[" + describe(element) + "]\"");
   } else if (!aRange) {
      report_error(call.getLocation(),
                   "extend() is understood for a list or a set so far, and this is " + describeWithArticle(given));
   }
}

/** A container of a class that ends with a destructor has no copy in c++. */
void TypeInferenceVisitor::refuseCopyingWhatEnds(const Type& container, const yy::location& loc) {
   const std::string ends = current_symbol_table->classThatEndsIn(container);
   if (!ends.empty()) {
      report_error(loc, "a " + describe(container) + " of '" + ends
                           + "' cannot be copied: the class ends with a destructor, so the generated c++ has no copy "
                             "of one");
   }
}

/** strip() and its halves take whitespace, or one str of the characters to remove. */
void TypeInferenceVisitor::refuseWhatCannotBeStripped(const std::string& method, const CallExpr& call) {
   const std::vector<std::unique_ptr<ExpressionNode>>& arguments = call.getArguments()->getArguments();
   if (arguments.size() > 1) {
      report_error(call.getLocation(),
                   method + " expected at most 1 argument, got " + std::to_string(arguments.size()));
      return;
   }
   if (arguments.empty()) {
      return;
   }
   //a keyword argument was refused by SemanticValidator, which knows no parameter for it
   const auto* const positional = dynamic_cast<const PositionalArgument*>(arguments.front().get());
   if (positional == nullptr) {
      return;
   }
   const Type characters = positional->getArgument()->getType();
   if (characters.is(BuiltinType::None)) {
      report_error(positional->getLocation(),
                   method + "(None) strips whitespace, which is what " + method + "() says: leave the None out");
   } else if (!characters.is(BuiltinType::Str) && !characters.is(BuiltinType::Unknown)) {
      report_error(positional->getLocation(), method + " arg must be None or str");
   }
}

/**
 * startswith() given a tuple becomes one test per prefix, so the prefixes have to be
 * written out where the call is, and the str has to be one that reading again costs
 * nothing and changes nothing.
 */
void TypeInferenceVisitor::refuseUnwrittenPrefixes(const NameExpr& method, const ExpressionNode& receiver,
                                                   const ExpressionNode& prefixes) {
   const auto* const written = dynamic_cast<const TupleExpr*>(&prefixes);
   if (written == nullptr) {
      report_error(prefixes.getLocation(),
                   method.getName() + "() is given a tuple held in a name, which it cannot take apart yet: write "
                   "the prefixes out where it is called");
      return;
   }
   if (dynamic_cast<const NameExpr*>(&receiver) == nullptr && dynamic_cast<const StringExpr*>(&receiver) == nullptr
       && dynamic_cast<const MemberAccessExpr*>(&receiver) == nullptr) {
      report_error(receiver.getLocation(),
                   method.getName() + "() given several prefixes looks at the str once for each, so give it a "
                   "name first");
      return;
   }
   for (const auto& i : *written->getElements()) {
      if (!i->getType().is(BuiltinType::Str) && !i->getType().is(BuiltinType::Unknown)) {
         report_error(i->getLocation(), method.getName() + "() needs a str to look for, and this one is "
                                           + describeWithArticle(i->getType()));
      }
   }
}

namespace {

   /**
    * @brief Carries 'this method writes' along the calls between methods, until it stops.
    *
    * c++ binds no order on which method may call which, so a method that reaches one
    * declared below it is only answerable once the whole class has been walked.
    * Repeating until nothing moves is what settles a chain of any length.
    */
   bool settleWhichMethodsOnlyRead(const ClassDef& definition) {
      const FunctionDefList* const methods = definition.getMemberFunctions();
      const SymbolTable* const body = definition.getSymbolTable();
      if (methods == nullptr || body == nullptr) {
         return false;
      }
      bool anything = false;
      for (bool moved = true; moved;) {
         moved = false;
         for (const auto& i : *methods) {
            Symbol* const method = body->lookupInThisScope(i->getName());
            if (method == nullptr || method->changesItsInstance()) {
               continue;
            }
            for (const std::string& reached : method->getCalledSiblings()) {
               const Symbol* const sibling = body->lookupMember(reached);
               if (sibling != nullptr && sibling->changesItsInstance()) {
                  method->markChangesItsInstance();
                  moved = true;
                  anything = true;
                  break;
               }
            }
         }
      }
      return anything;
   }

   /**
    * @brief Makes an override and the method it replaces agree on writing the object.
    *
    * c++ overrides a const member function only with a const one, so if either writes
    * the object, neither can be const.
    */
   bool alignOverrides(const ClassDef& definition) {
      const FunctionDefList* const methods = definition.getMemberFunctions();
      const SymbolTable* const body = definition.getSymbolTable();
      const SymbolTable* const base = body == nullptr ? nullptr : body->getBaseClass();
      if (methods == nullptr || base == nullptr) {
         return false;
      }
      bool moved = false;
      for (const auto& i : *methods) {
         Symbol* const own = body->lookupInThisScope(i->getName());
         Symbol* const replaced = own != nullptr && own->overrides() ? base->lookupMember(i->getName()) : nullptr;
         if (replaced == nullptr || own->changesItsInstance() == replaced->changesItsInstance()) {
            continue;
         }
         own->markChangesItsInstance();
         replaced->markChangesItsInstance();
         moved = true;
      }
      return moved;
   }

}

void TypeInferenceVisitor::visit(const ClassDef* cd) {
   current_symbol_table = cd->getSymbolTable();
   //The attributes are walked as well as the methods, and before them, as python writes
   //them. Walking only getMemberFunctions() would leave a class attribute's
   //AssignStatementNode undispatched, and **every rule living in
   //visit(AssignStatementNode) would pass it by** - the type compatibility check, the
   //'# type:' refusal, the None assignment. 'species: str = 42' would be accepted and
   //left for the c++ compiler to complain about.
   const ClassAttributeList* const attributes = cd->getClassAttributes();
   if (attributes != nullptr) {
      for (const auto& i : *attributes) {
         i.assignment->accept(this);
      }
   }
   //__init__ first, being what runs first: the attributes it gives a type to are then
   //known to a method written above it, which reads them only after it has run
   const FunctionDefList* fdl = cd->getMemberFunctions();
   if (fdl != nullptr) {
      for (const bool constructor : {true, false}) {
         for (const auto& i : *fdl) {
            if ((i->getName() == "__init__") == constructor) {
               i->accept(this);
            }
         }
      }
   }
   settleWhichMethodsOnlyRead(*cd);
   classesWalked.push_back(cd);
   settleAcrossTheHierarchy();
   refuseTextFormThatWrites(*cd);
   current_symbol_table = cd->getSymbolTable()->getParent();
}

/** Walks one branch of a conditional expression with what the condition proves there. */
void TypeInferenceVisitor::visitBranch(const ExpressionNode& branch, const ExpressionNode& condition,
                                       bool whereTheConditionHolds) {
   const std::set<std::string> enclosingProven = optionalsProvenPresent;
   const std::set<std::string> proven = optionalsProven(condition, whereTheConditionHolds);
   optionalsProvenPresent.insert(proven.begin(), proven.end());
   branch.accept(this);
   optionalsProvenPresent = enclosingProven;
}

/** Refuses a branch answering what an optional holds where the condition has not proven it present. */
void TypeInferenceVisitor::refuseUnprovenBranch(const ExpressionNode& branch, const ExpressionNode& condition,
                                                bool whereTheConditionHolds) {
   const std::set<std::string> enclosingProven = optionalsProvenPresent;
   const std::set<std::string> proven = optionalsProven(condition, whereTheConditionHolds);
   optionalsProvenPresent.insert(proven.begin(), proven.end());
   refuseUnprovenOptional(branch);
   optionalsProvenPresent = enclosingProven;
}

void TypeInferenceVisitor::visit(const ConditionalExpr* ce) {
   const ExpressionNode& condition = *ce->getCondition();
   noteTestedForTruth(condition);
   condition.accept(this);
   validateCondition(condition, "the condition of a conditional expression");
   visitBranch(*ce->getWhenTrue(), condition, true);
   visitBranch(*ce->getWhenFalse(), condition, false);
   const Type whenTrue = ce->getWhenTrue()->getType();
   const Type whenFalse = ce->getWhenFalse()->getType();
   const std::optional<Type> answer = typeOfConditional(whenTrue, whenFalse);
   if (!answer.has_value()) {
      report_error(ce->getLocation(), "this conditional expression answers either " + describeWithArticle(whenTrue)
                                         + " or " + describeWithArticle(whenFalse)
                                         + ", and c++ has to give it one type");
      return;
   }
   if (!answer->is(BuiltinType::Optional)) {
      refuseUnprovenBranch(*ce->getWhenTrue(), condition, true);
      refuseUnprovenBranch(*ce->getWhenFalse(), condition, false);
   }
}

void TypeInferenceVisitor::visit(
   [[maybe_unused]] const CommentNode* node) { /* a comment carries nothing to infer a type from */
}
void TypeInferenceVisitor::visit(const DictExpr* de) {
   if (de->getElements() == nullptr) {
      return;
   }
   if (de->getElements()->empty() && !declarationSuppliesTheType) {
      refuseUntypedEmptyContainer(de->getLocation(), "dict", "{}", "scores: dict[str, int] = {}");
   }
   for (const auto& entry : *de->getElements()) {
      entry->getKey()->accept(this);
      entry->getValue()->accept(this);
   }
   //an inner literal spells its own type, so it is told what the widened whole holds
   const Type held = de->getType();
   const std::vector<Type>& sides = held.getParameters();
   if (sides.size() == 2) {
      for (const auto& entry : *de->getElements()) {
         noteDeclaredContainer(*entry->getKey(), sides.front());
         noteDeclaredContainer(*entry->getValue(), sides.back());
      }
   }
}
void TypeInferenceVisitor::visit(const ExpressionList* el) {
   for (const auto& expression : *el) {
      expression->accept(this);
   }
}

void TypeInferenceVisitor::visit(const ExpressionStatement* es) {
   //records the call standing on a line of its own, so a rule can tell that position
   //from every other one
   const CallExpr* const enclosing = callAsAStatement;
   callAsAStatement = dynamic_cast<const CallExpr*>(es->getExpression());
   es->getExpression()->accept(this);
   callAsAStatement = enclosing;
}

void TypeInferenceVisitor::visit(const FastModuleNode* fmn) {
   const StatementList* statements = fmn->getStatements();
   for (const auto& i : statements->getStatements()) {
      i->accept(this);
   }
   reportChangesOutOfOrder();
   refuseReturnedFunctionsThatCaptureChanges();
}

/**
 * @brief Carries 'this method writes the object' between an override and what it replaces.
 *
 * It reaches every method calling either, in whichever class. Done as each class is
 * walked, so that a function below it already knows what a call on one changes.
 */
/** Refuses a __str__ or __repr__ that changes its object, which its operator<< is given as const. */
void TypeInferenceVisitor::refuseTextFormThatWrites(const ClassDef& definition) {
   const FunctionDefList* const methods = definition.getMemberFunctions();
   if (methods == nullptr) {
      return;
   }
   for (const auto& method : *methods) {
      const std::string& name = method->getName();
      const Symbol* const symbol = definition.getSymbolTable()->lookupInThisScope(name);
      if ((name == "__str__" || name == "__repr__") && symbol != nullptr && symbol->changesItsInstance()) {
         report_error(method->getLocation(), "'" + name + "' changes the object it is asked to write: printing "
                                                "one should leave it as it was");
      }
   }
}

void TypeInferenceVisitor::settleAcrossTheHierarchy() {
   for (bool moved = true; moved;) {
      moved = false;
      for (const ClassDef* const definition : classesWalked) {
         moved = alignOverrides(*definition) || moved;
         moved = settleWhichMethodsOnlyRead(*definition) || moved;
      }
   }
}

void TypeInferenceVisitor::visit(const DelStatement* ds) {
   if (const auto* const sliced = dynamic_cast<const SliceExpr*>(ds->getTarget()); sliced != nullptr) {
      validateSliceChange(*sliced, "deletion");
      return;
   }
   //removing an entry changes the container rather than reading it, and the name is
   //reached through the ordinary walk, so it has to be told apart there
   const NameExpr* const enclosingTarget = changeTargetBeingWalked;
   changeTargetBeingWalked = dynamic_cast<const NameExpr*>(ds->getTarget());
   ds->getTarget()->accept(this);
   changeTargetBeingWalked = enclosingTarget;
   //a dict entry or a list element can be deleted; a bare 'del x' has no c++ meaning at
   //all, a name being a scope's business rather than a value's
   const auto* const target = dynamic_cast<const NameExpr*>(ds->getTarget());
   const MemberAccessExpr* const entryOfAnAttribute = subscriptedAttribute(ds->getTarget());
   if (entryOfAnAttribute == nullptr && dynamic_cast<const MemberAccessExpr*>(ds->getTarget()) != nullptr) {
      report_error(ds->getLocation(),
                   "an attribute cannot be deleted. In c++ it is part of what the class is, not "
                   "something an instance happens to be carrying, so there is nothing to remove - "
                   "set it to another value, or keep a dict if the members really vary");
      return;
   }
   if (dynamic_cast<const SubscriptExpr*>(ds->getTarget()) != nullptr) {
      report_error(ds->getLocation(),
                   "deleting an element of an element, as in 'del grid[0][1]', is not supported yet");
      return;
   }
   if (entryOfAnAttribute == nullptr && (target == nullptr || target->getSubscript() == nullptr)) {
      report_error(ds->getLocation(),
                   "del removes an entry from a dict or a list, as in 'del d[key]'. c++ has nothing to do "
                   "for a name on its own - a variable lives until its block ends");
      return;
   }
   //the question is about the container rather than about the entry: a subscripted name
   //answers what the subscript reads, where the symbol and the attribute both answer
   //what holds it
   const Symbol* const holder = target == nullptr ? nullptr : target->getSymbol();
   const Type container = entryOfAnAttribute != nullptr ? entryOfAnAttribute->getAttributeType()
                        : holder == nullptr             ? Type(BuiltinType::Unknown)
                                                        : holder->getType();
   noteChangeInPlace(entryOfAnAttribute != nullptr ? static_cast<const ExpressionNode*>(entryOfAnAttribute) : target);
   if (container.is(BuiltinType::List)) {
      const auto* const subscripted = entryOfAnAttribute != nullptr
                                       ? dynamic_cast<const NameExpr*>(entryOfAnAttribute->getRightExpression())
                                       : target;
      const ExpressionNode* const index = subscripted->getSubscript();
      if (index != nullptr && !index->getType().is(BuiltinType::Int) && !index->getType().is(BuiltinType::Unknown)) {
         report_error(ds->getLocation(), "list indices must be integers or slices, not " + describe(index->getType()));
      }
   } else if (!container.is(BuiltinType::Dict) && !container.is(BuiltinType::Unknown)) {
      report_error(ds->getLocation(), "'" + describe(container) + "' object doesn't support item deletion");
   }
}

/**
 * @brief Refuses a range() argument no signed counter can hold.
 *
 * The counter widens to a 'long long' where a bound needs it, so what is left to refuse
 * is what no signed counter holds at all. python counts with a signed number and a step
 * may go backwards, so an unsigned counter is not the way out.
 *
 * It has to be this pass: a bound may be a name, and a name carries the width the author
 * asked for only once its symbol has been given a type, which SemanticValidator runs too
 * early to see.
 */
void TypeInferenceVisitor::refuseWideRangeArgument(const ExpressionNode& iterable) {
   const auto* const call = dynamic_cast<const CallExpr*>(&iterable);
   const auto* const callee = call == nullptr ? nullptr : dynamic_cast<const NameExpr*>(call->getExpression());
   if (callee == nullptr || callee->getName() != "range" || call->getArguments() == nullptr) {
      return;
   }
   const std::vector<std::unique_ptr<ExpressionNode>>& arguments = call->getArguments()->getArguments();
   for (std::size_t position = 0; position < arguments.size(); ++position) {
      const auto* const positional = dynamic_cast<const PositionalArgument*>(arguments[position].get());
      const ExpressionNode* const value = positional == nullptr ? nullptr : positional->getArgument();
      if (value == nullptr) {
         continue;
      }
      const Type held = value->getType();
      if (!held.is(BuiltinType::Int) || fitsASignedCounter(held)) {
         continue;
      }
      report_error(value->getLocation(), "a range counts with a signed number, so '" + held.getCppName()
                                            + "' cannot say how far: declare it signed instead");
   }
}

namespace {

   /**
    * @brief What is wrong with unpacking a value into this many names, in mypy's words.
    *
    * c++ unpacks with a structured binding, which has to know while compiling how many
    * parts there are, so only a tuple of exactly that many is unpacked. Where mypy has
    * nothing to say - a list, whose length only a run knows - the caller's words are used.
    */
   std::string unpackingComplaint(const Type& value, std::size_t names, const std::string& otherwise) {
      const std::size_t parts = value.getParameters().size();
      const std::string expected = std::to_string(names) + " expected";
      if (value.is(BuiltinType::Tuple) && parts == names) {
         return "";
      }
      if (value.is(BuiltinType::Tuple) && parts > names) {
         return "Too many values to unpack (" + expected + ", " + std::to_string(parts) + " provided)";
      }
      if (value.is(BuiltinType::Tuple)) {
         return "Need more than " + std::to_string(parts) + (parts == 1 ? " value" : " values") + " to unpack ("
              + expected + ")";
      }
      if (value.is(BuiltinType::Str)) {
         return "Unpacking a string is disallowed";
      }
      if (value.is(BuiltinType::Int) || value.is(BuiltinType::Float) || value.is(BuiltinType::Bool)) {
         return "\"" + describe(value) + "\" object is not iterable";
      }
      return otherwise;
   }

}

/** Refuses loop variables given something other than a tuple of as many parts each turn. */
void TypeInferenceVisitor::refuseUnpackingWhatIsNoTuple(const ForStatementNode& loop) {
   const std::vector<std::string>& names = loop.getUnpackedVariables();
   std::string written;
   for (const std::string& name : names) {
      written += (written.empty() ? "" : ", ") + name;
   }
   //a dict's entry is a key and its value, a pair
   const Type element = loop.isIteratingDictItems() ? Type::tupleOf({Type(), Type()}) : loop.getElementType();
   const std::string complaint
      = unpackingComplaint(element, names.size(),
                           "'for " + written
                              + " in ...' unpacks a dict's entries, as in 'for key, value in d.items():', or tuples. "
                                "c++ binds the names while compiling, so it has to know how many parts there are");
   if (!complaint.empty()) {
      report_error(loop.getLocation(), complaint);
   }
}

void TypeInferenceVisitor::visit(const UnpackingAssignment* ua) {
   ua->getValue()->accept(this);
   const Type value = ua->getValue()->getType();
   const std::vector<UnpackedName>& targets = ua->getTargets();
   const std::string complaint
      = unpackingComplaint(value, targets.size(),
                           "only a tuple is unpacked into names: c++ binds them while compiling, so it has to know "
                           "how many parts there are");
   if (!complaint.empty()) {
      report_error(ua->getLocation(), complaint);
      return;
   }
   for (std::size_t position = 0; position < targets.size(); ++position) {
      Symbol* const symbol = current_symbol_table->lookup(targets[position].name);
      const Type& part = value.getParameters()[position];
      if (symbol == nullptr) {
         continue;
      }
      if (symbol->getType().is(BuiltinType::Unknown)) {
         symbol->setType(part);
      } else if (symbol->isParameter() && !parameterPassedByValue(symbol->getType())) {
         report_error(targets[position].location, describeWithArticle(symbol->getType())
                                                     + " parameter cannot be given a new value: copy it into a "
                                                       "local and change that instead");
      } else if (!fitsDeclaredType(symbol->getType(), part)) {
         report_error(targets[position].location, "incompatible types in assignment: '" + describe(part)
                                                     + "' cannot be assigned to '" + targets[position].name
                                                     + "', which is " + describeWithArticle(symbol->getType()));
      }
   }
}

void TypeInferenceVisitor::visit(const ForStatementNode* fsn) {
   const ExpressionNode* const enclosingWalk = std::exchange(walkedByAFor, fsn->getExpression());
   fsn->getExpression()->accept(this);
   walkedByAFor = enclosingWalk;
   refuseUnprovenOptional(*fsn->getExpression());
   refuseWideRangeArgument(*fsn->getExpression());
   //saved and put back, or everything AFTER the loop would be typed inside the loop's
   //scope. SemanticValidator has the same save; block scope is the reason for both
   SymbolTable* const enclosingScope = current_symbol_table;
   current_symbol_table = fsn->getStatements()->getSymbolTable();
   Symbol* const loopVariable = current_symbol_table->lookup(fsn->getLoopVariableName());
   if (loopVariable != nullptr && loopVariable->getType().is(BuiltinType::Unknown)) {
      loopVariable->setType(fsn->getLoopVariableType());
      if (heldByAnOptional(fsn->getExpression()->getType()).is(BuiltinType::Str)) {
         loopVariable->markHoldsACharacter();
      }
   }
   const std::vector<std::string>& unpacked = fsn->getUnpackedVariables();
   for (std::size_t place = 1; place < unpacked.size(); ++place) {
      Symbol* const part = current_symbol_table->lookup(unpacked[place]);
      if (part != nullptr && part->getType().is(BuiltinType::Unknown)) {
         part->setType(fsn->getUnpackedVariableType(place));
      }
   }
   if (!unpacked.empty()) {
      refuseUnpackingWhatIsNoTuple(*fsn);
   }
   refuseOneNameForZip(*fsn->getExpression(), std::max<std::size_t>(unpacked.size(), 1));
   if (fsn->getExpression()->getType().isWritableFile()) {
      report_error(fsn->getLocation(),
                   "this file was opened to write to, so there are no lines to walk. Open it "
                   "with the mode 'r' to read it");
   }
   if (isDictKeys(fsn->getExpression())) {
      report_error(fsn->getLocation(),
         "walk the dict itself: 'for " + fsn->getLoopVariableName() + " in d' rather "
         "than 'for " + fsn->getLoopVariableName() + " in d.keys()'. They walk the same "
         "keys in the same order, and the first does not build a list to do it");
   }
   //'for key in d:' with 'd[key]' inside it is what .items() is for - pylint calls it
   //C0206 consider-using-dict-items. Remembering the pair here lets visit(NameExpr),
   //which already walks every name in the body, do the recognising. It has to be this
   //pass rather than SemanticValidator: an unannotated 'd = {...}' has no type until
   //visit(AssignStatementNode) here gives it one, so the validator would see Unknown
   const std::string outerDict = dictBeingIterated;
   const std::string outerVariable = dictLoopVariable;
   const auto* const iterable = dynamic_cast<const NameExpr*>(fsn->getExpression());
   if (iterable != nullptr && iterable->getType().is(BuiltinType::Dict)) {
      dictBeingIterated = iterable->getName();
      dictLoopVariable = fsn->getLoopVariableName();
   } else {
      dictBeingIterated.clear();
      dictLoopVariable.clear();
   }
   std::set<std::string> beforeTheLoop = optionalsProvenPresent;
   std::set<const Symbol*> reassignedBefore = enterBlock();
   forgetWhatALoopReassigns(fsn->getStatements(), optionalsProvenPresent);
   for (const auto& i : fsn->getStatements()->getStatements()) {
      i->accept(this);
   }
   leaveBlock(std::move(beforeTheLoop), std::move(reassignedBefore), *enclosingScope);
   dictBeingIterated = outerDict;
   dictLoopVariable = outerVariable;
   current_symbol_table = enclosingScope;
}

void TypeInferenceVisitor::visit(const FstringMiddleList* fml) {
   const std::vector<std::unique_ptr<FstringMiddleNode>>& nodes = fml->getMiddleNodes();
   for (const auto& i : nodes) {
      i->accept(this);
   }
}

/**
 * @brief Refuses a format spec c++ cannot read, or one that does not suit its value.
 *
 * The spec reaches std::format as a literal, which it checks while compiling - so one
 * c++ cannot read is an error in the generated project rather than here, about a line
 * the author never wrote. python is the more generous of the two: it groups with `,`,
 * aligns with `=`, has `n` and `%`, and will format an int with `.2f`.
 *
 * **That last one is not refused**: python prints `3.00` for it, and so does c++ once
 * the value is a double, which is what codegen writes.
 */
void TypeInferenceVisitor::refuseUnusableFormatSpec(const FstringMiddleNode& placeholder) {
   const std::string& spec = placeholder.getFormatSpec();
   const ExpressionNode* const en = placeholder.getExpression();
   if (spec.empty() || en == nullptr) {
      return;
   }
   const format_spec::Parts parts = format_spec::partsOf(spec);
   if (!parts.understood) {
      report_error(placeholder.getLocation(), "fastidious has no c++ meaning for the format spec '" + spec + "' yet");
      return;
   }
   //the precision is compared by its length first, being any number of digits
   const std::string precision = parts.precision.substr(parts.precision.find_first_not_of('0') == std::string::npos
                                                           ? parts.precision.size()
                                                           : parts.precision.find_first_not_of('0'));
   const std::string widest = std::to_string(format_spec::widest);
   if (parts.width > format_spec::widest || precision.size() > widest.size()
       || (precision.size() == widest.size() && precision > widest)) {
      report_error(placeholder.getLocation(), "the format spec '" + spec + "' asks for a width or a precision over "
                                                 + widest + ", which is more than c++'s std::format accepts");
      return;
   }
   const Type held = en->getType();
   if (held.is(BuiltinType::List) || held.is(BuiltinType::Tuple) || held.is(BuiltinType::Set)
       || held.is(BuiltinType::Dict) || held.is(BuiltinType::Instance)) {
      report_error(placeholder.getLocation(), "unsupported format string passed to " + describe(held) + ".__format__");
      return;
   }
   const bool isWholeNumber = held.is(BuiltinType::Int) || held.is(BuiltinType::Bool);
   //a sign and the alternate form are about how a number is written, and python refuses
   //both for anything else - 'Sign not allowed in string format specifier'
   const bool flagsSuit = isWholeNumber || held.is(BuiltinType::Float) || (parts.sign == '\0' && !parts.alternateForm);
   //a precision truncates a str in both languages, and says how many decimals a float
   //wants; python refuses it for a whole number, which c++ does as well
   const bool suits
      = flagsSuit
     && (parts.letter == '\0' ? (parts.precision.empty() || held.is(BuiltinType::Float) || held.is(BuiltinType::Str))
                              : (isAFloatLetter(parts.letter) ? (held.is(BuiltinType::Float) || isWholeNumber)
                                 : parts.letter == 's'        ? held.is(BuiltinType::Str)
                                                              : isWholeNumber));
   if (!suits && !held.is(BuiltinType::Unknown)) {
      report_error(placeholder.getLocation(), "the format spec '" + spec + "' does not suit "
                                                 + describeWithArticle(held) + ", which is what it is given");
   }
}

void TypeInferenceVisitor::visit(const FstringMiddleNode* fmn) {
   const ExpressionNode* en = fmn->getExpression();
   if (en != nullptr) {
      en->accept(this);
      //a placeholder is printing by another road, and asks the same of what it holds
      refuseUnprintableOptional(*en);
      refuseUnprintableObject(*en);
      refuseUnusableFormatSpec(*fmn);
      refuseUnwritableRepr(*fmn);
   }
}

/** Refuses a '!r' that would write something the c++ cannot, or that a spec would pad differently. */
void TypeInferenceVisitor::refuseUnwritableRepr(const FstringMiddleNode& placeholder) {
   if (placeholder.getConversion() != "r") {
      return;
   }
   const Type type = placeholder.getExpression()->getType();
   const yy::location& where = placeholder.getLocation();
   if (type.is(BuiltinType::Optional)) {
      report_error(where, "'!r' is not understood for " + describeWithArticle(type) + " yet");
      return;
   }
   if (type.is(BuiltinType::Instance)) {
      const std::string& name = type.getClassName();
      const SymbolTable* const body = current_symbol_table->findClass(name);
      if (python_exceptions::isUnderstood(name) || (body != nullptr && body->derivesFromException())) {
         report_error(where, "'!r' is not understood for an exception yet");
      } else if (body != nullptr && body->lookupMember("__repr__") == nullptr) {
         report_error(where, "'!r' writes a '" + name + "' with '__repr__', which it does not have, so python "
                                "would write its class and an address");
      }
      return;
   }
   //python's repr() of a number is the text str() gives, which a spec then pads as a
   //str rather than as a number: to the left
   if (!type.is(BuiltinType::Str) && !placeholder.getFormatSpec().empty()) {
      report_error(where, "'!r' with a format spec is understood for a str and an object, and not for "
                             + describeWithArticle(type) + " yet");
   }
}

/**
 * @brief Refuses a generator that changes a parameter in place.
 *
 * A coroutine outlives the call that made it, so it holds copies of its arguments
 * rather than references that could dangle, and a change to a copy never reaches the
 * caller that python's own list would.
 */
void TypeInferenceVisitor::refuseGeneratorChangingAParameter(const FunctionDefNode& function) {
   const ParameterList* const parameters = function.getParameters();
   if (!function.getReturnType().is(BuiltinType::Iterator) || parameters == nullptr) {
      return;
   }
   for (const auto& parameter : parameters->getParameters()) {
      const Symbol* const symbol = function.getStatements()->getSymbolTable()->lookup(parameter->getName());
      if (symbol != nullptr && symbol->isChangedInPlace()) {
         report_error(parameter->getLocation(),
                      "'" + function.getName() + "' changes '" + parameter->getName()
                         + "', and a generator is handed a copy of it: c++ may not keep a reference "
                           "past the call, so the change would never reach the caller");
      }
   }
}

void TypeInferenceVisitor::visit(const FunctionDefNode* fdn) {
   const bool enclosingInsideMain = isInsideMain;
   if (fdn->isMain()) {
      hasProperMainFunction = true;
      isInsideMain = true;
   } else if (fdn->isNested()) {
      isInsideMain = false;
   }
   SymbolTable* const enclosingTable = current_symbol_table;
   current_symbol_table = fdn->getCurrentSymbolTable();
   //the method whose body this is, so that what it writes can be recorded against it.
   //A function outside a class has no instance to write to and marks nothing
   Symbol* const enclosingMethod = methodBeingWalked;
   const SymbolTable* const declaring
      = fdn->getCurrentSymbolTable() == nullptr ? nullptr : fdn->getCurrentSymbolTable()->getParent();
   methodBeingWalked
      = declaring != nullptr && declaring->isClassScope() ? declaring->lookupInThisScope(fdn->getName()) : nullptr;
   const StatementList* statements = fdn->getStatements();
   const Type enclosingReturnType = currentReturnType;
   currentReturnType = fdn->getReturnType();
   const Symbol* const enclosingFunction = functionBeingWalked;
   functionBeingWalked = declaring == nullptr ? nullptr : declaring->lookupInThisScope(fdn->getName());
   //what was proven about a name holds in the body that proved it and in no other: the
   //next function's parameter of the same name is another optional altogether
   std::set<std::string> enclosingProven;
   std::swap(enclosingProven, optionalsProvenPresent);
   const std::set<const Symbol*> enclosingReassigned = enterBlock();
   for (const auto& i : statements->getStatements()) {
      i->accept(this);
   }
   refuseGeneratorChangingAParameter(*fdn);
   optionalsProvenPresent = std::move(enclosingProven);
   reassignedInBlock = enclosingReassigned;
   functionBeingWalked = enclosingFunction;
   currentReturnType = enclosingReturnType;
   methodBeingWalked = enclosingMethod;
   recordChangedParameters(*fdn);
   refuseChangedOptionalParameters(*fdn);
   isInsideMain = fdn->isNested() && enclosingInsideMain;
   current_symbol_table = enclosingTable;
}

void TypeInferenceVisitor::visit(const IfStatement* is) {
   if (!hasProperMainFunction && is->isMain()) {
      isInsideMain = true;
   }
   if (is->isMain()) {
   } else {
      noteTestedForTruth(*is->getExpression());
      is->getExpression()->accept(this);
      validateCondition(*is->getExpression(), "an if condition");
   }
   const StatementList* thenStatements = is->getThenStatements();
   const SymbolTable* const outside = thenStatements->getSymbolTable()->getParent();
   current_symbol_table = thenStatements->getSymbolTable();
   //what the condition proves holds for the branch it proves it in and no further
   std::set<std::string> beforeTheBranch = optionalsProvenPresent;
   std::set<const Symbol*> reassignedBefore = enterBlock();
   const std::set<std::string> provenWhenTrue = optionalsProven(*is->getExpression(), true);
   optionalsProvenPresent.insert(provenWhenTrue.begin(), provenWhenTrue.end());
   for (const auto& i : thenStatements->getStatements()) {
      i->accept(this);
   }
   leaveBlock(std::move(beforeTheBranch), std::move(reassignedBefore), *outside);
   //'if a is None: return' leaves what follows reachable only where 'a' holds a value,
   //so that branch's proof outlives it - the guard most python is written with. An elif
   //and an else are part of what follows
   const std::set<std::string> provenWhenFalse = optionalsProven(*is->getExpression(), false);
   if (certainlyLeaves(thenStatements)) {
      optionalsProvenPresent.insert(provenWhenFalse.begin(), provenWhenFalse.end());
   }
   //an elif hangs off the if as another if, and has to be walked like one
   if (is->getElseIf() != nullptr) {
      is->getElseIf()->accept(this);
   }
   const StatementList* elseStatements = is->getElseStatements();
   if (elseStatements != nullptr) {
      current_symbol_table = elseStatements->getSymbolTable();
      beforeTheBranch = optionalsProvenPresent;
      reassignedBefore = enterBlock();
      optionalsProvenPresent.insert(provenWhenFalse.begin(), provenWhenFalse.end());
      for (const auto& i : elseStatements->getStatements()) {
         i->accept(this);
      }
      leaveBlock(std::move(beforeTheBranch), std::move(reassignedBefore), *outside);
   }
   isInsideMain = false;
   current_symbol_table = thenStatements->getSymbolTable()->getParent();
}

void TypeInferenceVisitor::visit([[maybe_unused]] const ImportStatement* node) {
   //nothing here to infer
}

void TypeInferenceVisitor::visit(const JoinedStringExpr* jse) {
   const FstringMiddleList* ml = jse->getMiddleList();
   if (ml != nullptr) {
      //an f-string that is stored rather than printed is joined with '+', and which piece
      //is worked out first is then the compiler's to decide
      const bool enclosingOrder = orderIsUnspecified;
      enterUnsequencedRegion(true);
      ml->accept(this);
      orderIsUnspecified = enclosingOrder;
   }
}
/** The function a call is of: a plain one, or a method of a class the receiver is an instance of. */
const Symbol* TypeInferenceVisitor::functionCalled(const CallExpr& call) const {
   if (const auto* const callee = dynamic_cast<const NameExpr*>(call.getExpression())) {
      const Symbol* const declared = current_symbol_table->lookup(callee->getName());
      return declared != nullptr && declared->isFunction() ? declared : nullptr;
   }
   const auto* const method = dynamic_cast<const MemberAccessExpr*>(call.getExpression());
   const auto* const name = method == nullptr ? nullptr : dynamic_cast<const NameExpr*>(method->getRightExpression());
   const Type receiver = method == nullptr ? Type() : heldByAnOptional(method->getLeftExpression()->getType());
   if (name == nullptr || !receiver.is(BuiltinType::Instance)) {
      return nullptr;
   }
   const SymbolTable* const body = current_symbol_table->findClass(receiver.getClassName());
   const Symbol* const declared = body == nullptr ? nullptr : body->lookupMember(name->getName());
   return declared != nullptr && declared->isFunction() ? declared : nullptr;
}

/**
 * @brief Refuses a lambda or a function's name passed to a method whose parameter is no Callable.
 *
 * SemanticValidator let them through, not knowing the receiver's class yet; these are
 * its words.
 */
void TypeInferenceVisitor::refuseFunctionsTheMethodDoesNotTake(const CallExpr& call) {
   if (dynamic_cast<const MemberAccessExpr*>(call.getExpression()) == nullptr || call.getArguments() == nullptr) {
      return;
   }
   const Symbol* const declared = functionCalled(call);
   const bool isStatic = declared != nullptr && declared->isStaticMethod();
   std::size_t parameter = isStatic ? 0 : 1;
   for (const auto& argument : call.getArguments()->getArguments()) {
      const auto* const positional = dynamic_cast<const PositionalArgument*>(argument.get());
      const std::size_t position = parameter++;
      if (positional == nullptr) {
         continue;
      }
      const ExpressionNode* const given = positional->getArgument();
      const bool takesOne = declared != nullptr && position < declared->getParameterTypes().size()
                         && declared->getParameterTypes()[position].is(BuiltinType::Callable);
      const auto* const named = dynamic_cast<const NameExpr*>(given);
      const Symbol* const function = named == nullptr ? nullptr : current_symbol_table->lookup(named->getName());
      if (takesOne) {
         continue;
      }
      if (dynamic_cast<const LambdaExpr*>(given) != nullptr) {
         report_error(given->getLocation(), lambdaWithNothingToTypeIt());
      } else if (function != nullptr && function->isFunction() && named->getSubscript() == nullptr) {
         report_error(given->getLocation(), functionUsedAsAValue(named->getName()));
      }
   }
}

/** Gives each lambda handed to a Callable parameter the types that parameter is called with. */
void TypeInferenceVisitor::noteLambdasGivenToACallable(const CallExpr& call) {
   const Symbol* const declared = functionCalled(call);
   if (declared == nullptr || call.getArguments() == nullptr) {
      return;
   }
   const std::vector<Type>& types = declared->getParameterTypes();
   const std::vector<std::string>& names = declared->getParameterNames();
   const bool isMethod = dynamic_cast<const MemberAccessExpr*>(call.getExpression()) != nullptr;
   std::size_t position = isMethod && !declared->isStaticMethod() ? 1 : 0;
   for (const auto& argument : call.getArguments()->getArguments()) {
      std::size_t parameter = position++;
      if (const auto* const keyword = dynamic_cast<const KeywordArgument*>(argument.get())) {
         parameter = static_cast<std::size_t>(std::ranges::find(names, keyword->getKeyword()) - names.begin());
      }
      const auto* const lambda = dynamic_cast<const LambdaExpr*>(expressionInside(*argument));
      if (lambda != nullptr && parameter < types.size() && types[parameter].is(BuiltinType::Callable)) {
         lambdaParameterTypes[lambda] = types[parameter].getArgumentTypes();
      }
   }
}

/**
 * @brief A function or lambda returned where a Callable is declared.
 *
 * A lambda's parameters are typed by the declaration. What either uses of the function
 * around it is checked once every function has been walked, which is when the names
 * it captures have shown whether they change.
 */
void TypeInferenceVisitor::returnCallable(const ExpressionNode& returned) {
   const auto* const lambda = dynamic_cast<const LambdaExpr*>(&returned);
   if (lambda != nullptr) {
      lambdaParameterTypes[lambda] = currentReturnType.getArgumentTypes();
   }
   returned.accept(this);
   const Type passed = callableTypeOf(returned, currentReturnType);
   if (!passed.is(BuiltinType::Unknown) && !passed.getAnsweredType().is(BuiltinType::Unknown)
       && !(passed == currentReturnType)) {
      report_error(returned.getLocation(), "Incompatible return value type (got \"" + describe(passed)
                                              + "\", expected \"" + describe(currentReturnType) + "\")");
   }
   const auto* const named = dynamic_cast<const NameExpr*>(&returned);
   const Symbol* const function = named == nullptr ? nullptr : current_symbol_table->lookup(named->getName());
   if (lambda != nullptr) {
      returnedFunctions.push_back(
         {lambda->getSymbolTable()->lookupInThisScope(LambdaExpr::ownSymbol), current_symbol_table, &returned});
   } else if (function != nullptr && function->isFunction()) {
      returnedFunctions.push_back({function, current_symbol_table, &returned});
   }
}

/**
 * @brief Refuses a returned function that captures a name which goes on changing.
 *
 * It keeps a copy of each, taken where it is defined, and python reads the name when
 * the function is called - so the two agree only about a name nothing changes. self is
 * the object itself, which a copy would not be, and a Callable parameter only refers to
 * what the caller passed.
 */
void TypeInferenceVisitor::refuseReturnedFunctionsThatCaptureChanges() {
   for (const ReturnedFunction& returned : returnedFunctions) {
      if (returned.function == nullptr) {
         continue;
      }
      for (const std::string& captured : returned.function->getCaptures()) {
         const Symbol* const symbol = returned.scope->lookup(captured);
         if (captured == "self") {
            report_error(returned.where->getLocation(),
                         "this function uses 'self' and is returned, so it would keep a copy of the object rather "
                         "than the object itself");
         } else if (symbol != nullptr && symbol->isParameter() && symbol->getType().is(BuiltinType::Callable)) {
            report_error(returned.where->getLocation(),
                         "this function is returned, and uses '" + captured
                            + "', which refers to what the caller passed and may end with the call");
         } else if (symbol != nullptr && (!symbol->isAssignedOnce() || symbol->isChangedInPlace())) {
            report_error(returned.where->getLocation(),
                         "this function is returned, so it keeps a copy of '" + captured
                            + "', and the name goes on changing where python would read it when the function is "
                              "called. Give what it uses a name of its own that nothing changes");
         }
      }
   }
}

/** What a function, a lambda or a Callable name passed where a Callable is wanted takes and answers. */
Type TypeInferenceVisitor::callableTypeOf(const ExpressionNode& given, const Type& wanted) const {
   if (const auto* const lambda = dynamic_cast<const LambdaExpr*>(&given)) {
      const std::vector<Type> wantedArguments = wanted.getArgumentTypes();
      std::vector<Type> taken;
      for (std::size_t i = 0; i < lambda->getParameterNames().size(); ++i) {
         taken.push_back(i < wantedArguments.size() ? wantedArguments[i] : Type());
      }
      Type passed = Type::callableOf(taken, lambda->getBody()->getType());
      if (taken.size() != wantedArguments.size() && passed.getAnsweredType().is(BuiltinType::Unknown)) {
         passed = Type::callableOf(taken, wanted.getAnsweredType());
      }
      return passed;
   }
   const auto* const name = dynamic_cast<const NameExpr*>(&given);
   const Symbol* const symbol = name == nullptr ? nullptr : current_symbol_table->lookup(name->getName());
   if (symbol != nullptr && symbol->isFunction()) {
      return Type::callableOf(symbol->getParameterTypes(), symbol->getType());
   }
   return symbol != nullptr ? symbol->getType() : given.getType();
}

/**
 * @brief Refuses a function, or a lambda, that does not have the Callable's signature.
 *
 * mypy's words. A lambda takes its parameters' types from the Callable, so only what
 * its body answers can disagree.
 */
bool TypeInferenceVisitor::refuseIncompatibleCallable(const ExpressionNode& given, const Type& wanted,
                                                      std::size_t position, const std::string& named) {
   const Type passed = callableTypeOf(given, wanted);
   if (passed.is(BuiltinType::Unknown) || passed.getAnsweredType().is(BuiltinType::Unknown) || passed == wanted) {
      return false;
   }
   report_error(given.getLocation(), "Argument " + std::to_string(position) + " to \"" + named
                                        + "\" has incompatible type \"" + describe(passed) + "\"; expected \""
                                        + describe(wanted) + "\"");
   return true;
}

/**
 * @brief A lambda, whose parameters are typed by the call it is handed to.
 *
 * A key is called with each element of what is ordered, which is what mypy infers for
 * it too, so its one parameter needs no annotation.
 */
void TypeInferenceVisitor::visit(const LambdaExpr* le) {
   SymbolTable* const scope = le->getSymbolTable();
   if (const auto given = lambdaParameterTypes.find(le); given != lambdaParameterTypes.end()) {
      const std::vector<std::string>& names = le->getParameterNames();
      for (std::size_t i = 0; i < names.size() && i < given->second.size(); ++i) {
         if (Symbol* const symbol = scope->lookupInThisScope(names[i]); symbol != nullptr) {
            symbol->setType(given->second[i]);
         }
      }
   } else if (keyedCallBeingWalked != nullptr) {
      const Type element = elementTheKeyIsGiven(*keyedCallBeingWalked);
      for (const std::string& parameter : le->getParameterNames()) {
         if (Symbol* const symbol = scope->lookupInThisScope(parameter); symbol != nullptr) {
            symbol->setType(element);
         }
      }
   }
   //a keyed call inside the body is a call of its own
   const CallExpr* const enclosingKeyed = std::exchange(keyedCallBeingWalked, nullptr);
   SymbolTable* const around = std::exchange(current_symbol_table, scope);
   le->getBody()->accept(this);
   current_symbol_table = around;
   keyedCallBeingWalked = enclosingKeyed;
}

namespace {

   /** Gives each name a clause walks with its type, in both the scopes that hold it. */
   void setGeneratorVariableTypes(const ForClause& clause, const std::vector<Type>& types) {
      for (std::size_t place = 0; place < clause.names.size(); ++place) {
         for (SymbolTable* const scope : {clause.conditionScope, clause.body}) {
            if (Symbol* const symbol = scope->lookupInThisScope(clause.names[place]); symbol != nullptr) {
               symbol->setType(place < types.size() ? types[place] : Type());
            }
         }
      }
   }

}

/**
 * @brief What a range() counts with, or nothing when this is no call to one.
 *
 * The widest of its bounds, as a for loop counts. A step waits for std::views::stride.
 */
std::optional<Type> TypeInferenceVisitor::rangeCounterType(const ExpressionNode& walked) {
   const auto* const call = dynamic_cast<const CallExpr*>(&walked);
   const auto* const callee = call == nullptr ? nullptr : dynamic_cast<const NameExpr*>(call->getExpression());
   if (callee == nullptr || callee->getName() != "range" || current_symbol_table->lookup("range") != nullptr
       || call->getArguments() == nullptr) {
      return std::nullopt;
   }
   const std::vector<std::unique_ptr<ExpressionNode>>& arguments = call->getArguments()->getArguments();
   if (arguments.size() > 2) {
      report_error(walked.getLocation(), "a range with a step is walked only by a for loop so far");
   }
   const bool wide = std::ranges::any_of(
      arguments, [](const auto& argument) { return widerThanAnInt(expressionInside(*argument)->getType()); });
   return wide ? Type::named(BuiltinType::Int, "long long") : Type(BuiltinType::Int);
}

/**
 * @brief Gives the names a generator expression walks with the types of what it walks.
 *
 * A str is walked as chars in c++, where python hands over a str of one, so that waits
 * for a translation of its own.
 */
void TypeInferenceVisitor::visit(const GeneratorExpr* ge) {
   //a keyed call inside it is a call of its own
   const CallExpr* const enclosingKeyed = std::exchange(keyedCallBeingWalked, nullptr);
   inferForClause(*ge, 0);
   keyedCallBeingWalked = enclosingKeyed;
}

/**
 * @brief What each element of what a 'for' walks is, a dict's items() being pairs.
 *
 * Something refused says nothing more about the elements.
 */
Type TypeInferenceVisitor::walkedElementType(const GeneratorExpr& ge, const ExpressionNode& walked) {
   if (const ExpressionNode* const dict = GeneratorExpr::itemsOf(walked); dict != nullptr) {
      const std::vector<Type> sides = dict->getType().getParameters();
      return sides.size() == 2 ? Type::tupleOf(sides) : Type();
   }
   if (const std::optional<Type> counter = rangeCounterType(walked)) {
      return *counter;
   }
   const Type type = walked.getType();
   if (type.is(BuiltinType::List) || type.is(BuiltinType::Set) || type.is(BuiltinType::Dict)) {
      return elementTypeOf(type);
   }
   if (!type.is(BuiltinType::Unknown) && !notIterable(type).empty()) {
      report_error(walked.getLocation(), notIterable(type));
   } else if (!type.is(BuiltinType::Unknown)) {
      report_error(walked.getLocation(), ge.describe() + " walks a list, a set, a dict or a range so far, and this is "
                                            + describeWithArticle(type));
   }
   return {};
}

/** A 'for' of a generator expression, then everything after it, in the scopes that hold its names. */
void TypeInferenceVisitor::inferForClause(const GeneratorExpr& ge, std::size_t at) {
   const ForClause& clause = ge.getClauses()[at];
   const ExpressionNode* const enclosingWalk = std::exchange(walkedByAFor, clause.walked.get());
   clause.walked->accept(this);
   walkedByAFor = enclosingWalk;
   const Type element = walkedElementType(ge, *clause.walked);
   refuseOneNameForZip(*clause.walked, clause.names.size());
   if (clause.names.size() == 1) {
      if (GeneratorExpr::itemsOf(*clause.walked) != nullptr) {
         report_error(clause.walked->getLocation(), ge.describe()
                                                       + " walks '.items()' only into two names so far, as in 'for "
                                                         "key, value in d.items()'");
      }
      setGeneratorVariableTypes(clause, {element});
   } else {
      std::string written;
      for (const std::string& name : clause.names) {
         written += (written.empty() ? "" : ", ") + name;
      }
      const std::string complaint = unpackingComplaint(
         element, clause.names.size(),
         "'for " + written
            + " in ...' unpacks a dict's items(), as in 'for key, value in d.items()', or tuples. c++ binds the "
              "names while compiling, so it has to know how many parts there are");
      if (!element.is(BuiltinType::Unknown) && !complaint.empty()) {
         report_error(clause.walked->getLocation(), complaint);
      }
      setGeneratorVariableTypes(clause, complaint.empty() ? element.getParameters() : std::vector<Type> {});
   }
   SymbolTable* const around = current_symbol_table;
   current_symbol_table = clause.conditionScope;
   for (const std::unique_ptr<ExpressionNode>& condition : clause.conditions) {
      condition->accept(this);
   }
   current_symbol_table = clause.body;
   if (at + 1 < ge.getClauses().size()) {
      inferForClause(ge, at + 1);
   } else {
      ge.getElement()->accept(this);
      if (ge.getValue() != nullptr) {
         ge.getValue()->accept(this);
      }
   }
   current_symbol_table = around;
}

void TypeInferenceVisitor::visit(const KeywordArgument* ka) {
   ka->getExpression()->accept(this);
}
void TypeInferenceVisitor::visit(const ListExpr* le) {
   if (le->getElements()->begin() == le->getElements()->end() && !declarationSuppliesTheType) {
      refuseUntypedEmptyContainer(le->getLocation(), "list", "[]", "values: list[int] = []");
   }
   validateListOfWhatEnds(*le);
   le->getElements()->accept(this);
   //an inner literal spells its own type, so it is told what the widened whole holds
   for (const auto& element : *le->getElements()) {
      noteDeclaredContainer(*element, le->getElementType());
   }
}

/**
 * @brief Records that this method reaches another of the same class.
 *
 * c++ refuses a const method that calls a non-const one, so a method is only as
 * read-only as everything it reaches. The edge is kept rather than answered here: a
 * method may call one declared below it, so nothing is known until the class is walked.
 */
void TypeInferenceVisitor::noteSiblingReached(const MemberAccessExpr& access) {
   const auto* const field = dynamic_cast<const NameExpr*>(access.getRightExpression());
   if (methodBeingWalked == nullptr || field == nullptr || !isAnAttributeOfSelf(&access)) {
      return;
   }
   const SymbolTable* const body = current_symbol_table == nullptr ? nullptr : current_symbol_table->getClosestClass();
   const Symbol* const reached = body == nullptr ? nullptr : body->lookupMember(field->getName());
   if (reached != nullptr && reached->isFunction()) {
      methodBeingWalked->noteCallsSibling(field->getName());
   }
}

void TypeInferenceVisitor::visit(const MemberAccessExpr* mae) {
   noteSiblingReached(*mae);
   mae->getLeftExpression()->accept(this);
   mae->getRightExpression()->accept(this);
   refuseUnknownMember(*mae);
   refuseCallOfANonMethod(*mae);
   refuseMethodAsAValue(*mae);
   refuseAttributeOfABuiltin(*mae);
   refuseMemberOfNothing(*mae);
}

void TypeInferenceVisitor::visit(const NameExpr* ne) {
   noteRead(*ne);
   //nothing to infer for a name - it has whatever type its symbol has - but a tuple
   //subscript has to be checked here rather than in SemanticValidator, because the
   //symbol is not given its type until this pass, one statement at a time. Anything
   //the validator asked would still be Unknown.
   if (!dictBeingIterated.empty() && ne->getName() == dictBeingIterated) {
      const auto* const subscript = dynamic_cast<const NameExpr*>(ne->getSubscript());
      if (subscript != nullptr && subscript->getName() == dictLoopVariable) {
         report_error(ne->getLocation(),
            "'" + dictBeingIterated + "[" + dictLoopVariable + "]' inside 'for "
            + dictLoopVariable + " in " + dictBeingIterated + "' looks the value up again "
            "for every key. Write 'for " + dictLoopVariable + ", value in "
            + dictBeingIterated + ".items():' instead");
      }
   }
   if (ne->getSubscript() == nullptr) {
      return;
   }
   //the question is about what is being read FROM, which the symbol holds: a
   //subscripted name answers what the subscript reads, which is one element
   const Symbol* const holder = ne->getSymbol();
   validateSubscript(holder == nullptr ? Type(BuiltinType::Unknown) : holder->getType(), *ne->getSubscript(),
                     ne->getLocation());
}

/**
 * @brief Types a slice, and refuses a slice of a tuple, which is not written yet.
 */
void TypeInferenceVisitor::visit(const SliceExpr* se) {
   se->getContainer()->accept(this);
   walkSliceParts(*se);
   const Type container = se->getContainer()->getType();
   if (container.is(BuiltinType::Tuple)) {
      report_error(se->getLocation(), "slicing a tuple is not supported yet");
      return;
   }
   if (refuseSliceOfADict(*se)) {
      return;
   }
   if (!container.is(BuiltinType::List) && !container.is(BuiltinType::Str) && !container.is(BuiltinType::Unknown)) {
      report_error(se->getLocation(), "'" + describe(container) + "' object is not subscriptable");
      return;
   }
   if (const std::string ends = current_symbol_table->classThatEndsIn(container); !ends.empty()) {
      report_error(se->getLocation(), "a slice of a list of '" + ends
                                         + "' would hold the very objects the list holds, and an object of a class "
                                           "that ends has only one owner in c++. Read them where they are");
      return;
   }
   refuseSliceIndices(*se);
}

void TypeInferenceVisitor::walkSliceParts(const SliceExpr& se) {
   for (const ExpressionNode* const part : {se.getStart(), se.getStop(), se.getStep()}) {
      if (part != nullptr) {
         part->accept(this);
      }
   }
}

/** @brief Refuses a slice of a dict, in mypy's words: a dict is looked up by key, and a slice is not one. */
bool TypeInferenceVisitor::refuseSliceOfADict(const SliceExpr& se) {
   const Type container = se.getContainer()->getType();
   if (!container.is(BuiltinType::Dict)) {
      return false;
   }
   std::string slice = "slice[";
   const char* separator = "";
   for (const ExpressionNode* const part : {se.getStart(), se.getStop(), se.getStep()}) {
      slice += separator + (part == nullptr ? std::string("None") : describe(part->getType(), true));
      separator = ", ";
   }
   report_error(se.getLocation(), "Invalid index type \"" + slice + "]\" for \"" + describe(container, true)
                                     + "\"; expected type \"" + describe(container.getParameters().front(), true)
                                     + "\"");
   return true;
}

/** @brief Refuses a bound or a step that is not a number, and a step written out as zero. */
void TypeInferenceVisitor::refuseSliceIndices(const SliceExpr& se) {
   for (const ExpressionNode* const bound : {se.getStart(), se.getStop(), se.getStep()}) {
      if (bound != nullptr && !bound->getType().is(BuiltinType::Int) && !bound->getType().is(BuiltinType::Optional)
          && !bound->getType().is(BuiltinType::Unknown)) {
         report_error(bound->getLocation(), "slice indices must be integers or None or have an __index__ method");
      }
   }
   if (se.getStep() != nullptr && writtenOutIndex(se.getStep()) == 0) {
      //python's ValueError, which a step written out as zero would raise every time
      report_error(se.getStep()->getLocation(), "slice step cannot be zero");
   }
}

/**
 * @brief Checks a slice that is assigned to or deleted, which changes the list rather
 * than reading it. Only a list can be changed so; a str cannot, in python's words.
 */
bool TypeInferenceVisitor::validateSliceChange(const SliceExpr& se, const std::string& change) {
   const ExpressionNode* const named = se.namedContainer();
   const NameExpr* const enclosingTarget = changeTargetBeingWalked;
   changeTargetBeingWalked = dynamic_cast<const NameExpr*>(named);
   se.getContainer()->accept(this);
   changeTargetBeingWalked = enclosingTarget;
   walkSliceParts(se);
   if (named == nullptr) {
      report_error(se.getLocation(), "this changes a value with no name, so nothing can read what it changed");
      return false;
   }
   noteChangeInPlace(named);
   if (refuseSliceOfADict(se)) {
      return false;
   }
   const Type container = se.getContainer()->getType();
   if (!container.is(BuiltinType::List) && !container.is(BuiltinType::Unknown)) {
      report_error(se.getLocation(), "'" + describe(container) + "' object does not support item " + change);
      return false;
   }
   refuseSliceIndices(se);
   return true;
}

/**
 * @brief Checks the list a slice is given, whose elements replace the slice's.
 *
 * They are copied in, so a list of objects of a class that ends, which cannot be
 * copied, is refused.
 */
void TypeInferenceVisitor::validateSliceAssignment(const SliceExpr& target, const ExpressionNode& value,
                                                   const yy::location& where) {
   if (!validateSliceChange(target, "assignment")) {
      return;
   }
   const Type container = target.getContainer()->getType();
   noteDeclaredContainer(value, container);
   const Type assigned = value.getType();
   if (const std::string ends = current_symbol_table->classThatEndsIn(container); !ends.empty()) {
      report_error(where, "a slice of a list of '" + ends
                             + "' cannot be given other elements: they would be copies, and an object of a class "
                               "that ends has only one owner in c++");
      return;
   }
   if (assigned.is(BuiltinType::Tuple) || assigned.is(BuiltinType::Str) || assigned.is(BuiltinType::Set)
       || assigned.is(BuiltinType::Dict)) {
      report_error(where, "assigning " + describeWithArticle(assigned)
                             + " to a slice is not supported yet: make it a list first");
      return;
   }
   if (!assigned.is(BuiltinType::List) && !assigned.is(BuiltinType::Unknown)) {
      //python's TypeError
      report_error(where, "can only assign an iterable");
      return;
   }
   if (!fitsDeclaredType(container, assigned)) {
      report_error(where, "incompatible types in assignment: '" + describe(assigned, true)
                             + "' cannot be assigned to a slice of '" + describe(container, true) + "'");
   }
}

void TypeInferenceVisitor::visit(const SubscriptExpr* se) {
   se->getContainer()->accept(this);
   se->getIndex()->accept(this);
   validateSubscript(se->getContainer()->getType(), *se->getIndex(), se->getLocation());
}

/**
 * @brief Refuses a subscript of what has no elements, and one of a tuple that names none.
 */
void TypeInferenceVisitor::validateSubscript(const Type& container, const ExpressionNode& index,
                                             const yy::location& where) {
   //an index is read as a number, which an absent optional has none of
   refuseUnprovenOptional(index);
   static constexpr std::array subscriptable {BuiltinType::Dict, BuiltinType::List,  BuiltinType::Optional,
                                              BuiltinType::Str,  BuiltinType::Tuple, BuiltinType::Unknown};
   if (std::ranges::none_of(subscriptable, [&container](BuiltinType kind) { return container.is(kind); })) {
      report_error(where, "'" + describe(container) + "' object is not subscriptable");
      return;
   }
   if (!container.is(BuiltinType::Tuple)) {
      return;
   }
   //a tuple is heterogeneous, so t[i] becomes std::get<i>(t) and the index has to be
   //known while compiling: the type of the result depends on which element it is
   const std::optional<long long> written = writtenOutIndex(&index);
   const std::size_t width = container.getParameters().size();
   if (!written.has_value()) {
      report_error(where,
                   "a tuple can only be indexed by a whole number written out in full. Use a "
                   "list where the index varies");
      return;
   }
   if (!tuplePositionOf(&index, width).has_value()) {
      report_error(where, "index " + std::to_string(*written) + " is past the " + (*written < 0 ? "start" : "end")
                             + " of a tuple of " + std::to_string(width)
                             + ". A tuple has a fixed width, so this is an error here rather than the "
                               "IndexError python would raise while running");
   }
}

void TypeInferenceVisitor::visit([[maybe_unused]] const NoneExpr* node) {
   //None is None; there is nothing to resolve
}

void TypeInferenceVisitor::visit(const NumberExpr*) {
   //nothing to do?
}

void TypeInferenceVisitor::visit([[maybe_unused]] const BreakStatement* node) { /* a break has nothing to infer */
}
void TypeInferenceVisitor::visit([[maybe_unused]] const ContinueStatement* node) { /* nor has a continue */
}
void TypeInferenceVisitor::visit([[maybe_unused]] const NonlocalStatement* node) {
   //it names what is already there, and has no type of its own
}

void TypeInferenceVisitor::visit(
   [[maybe_unused]] const PassStatement* node) { /* a pass does nothing, so there is nothing to infer */
}

void TypeInferenceVisitor::visit(const PositionalArgument* parg) {
   parg->getArgument()->accept(this);
}

/**
 * @brief Checks what is returned against what the function said it returns.
 *
 * **It lives here rather than in SemanticValidator** for the same reason the annotated
 * assignment's check does: `return value` has no type until this pass gives the name
 * one, so a check asking earlier would answer for a literal and skip every variable.
 *
 * Both directions are checked - `-> int` answering None, and `-> None` answering a
 * value. mypy reports either as `return-value`.
 *
 * A third shape is refused that mypy allows: `return None` from a `-> None` function.
 * It generates the same `return;` a bare return does, so the extra word tells a reader
 * nothing and suggests a value could come back. pylint refuses it in both the positions
 * it usually takes, as `useless-return` and `inconsistent-return-statements`.
 */
void TypeInferenceVisitor::visit(const ReturnStatement* rs) {
   const ExpressionNode* en = rs->getExpression();
   if (en != nullptr && currentReturnType.is(BuiltinType::Callable)) {
      returnCallable(*en);
      return;
   }
   if (en != nullptr) {
      en->accept(this);
      noteDeclaredContainer(*en, currentReturnType);
   }
   //a generator's return only ends it, and one carrying a value is refused before here
   if (currentReturnType.is(BuiltinType::Iterator)) {
      return;
   }
   //a bare 'return' answers None, which is what python means by it
   const Type returned = en == nullptr ? Type(BuiltinType::None) : en->getType();
   if (currentReturnType.is(BuiltinType::None) && dynamic_cast<const NoneExpr*>(en) != nullptr) {
      report_error(rs->getLocation(),
                   "'return None' in a function declared '-> None' says no more than a bare 'return', "
                   "and reads as though a value could come back. Write 'return', or nothing at all");
      return;
   }
   //'return None' is the empty optional; a bare 'return' reads as leaving with nothing
   if (en == nullptr && currentReturnType.is(BuiltinType::Optional)) {
      report_error(rs->getLocation(), "return value expected: a function declared to return "
                                         + describeWithArticle(currentReturnType)
                                         + " says 'return None' for the empty one");
      return;
   }
   if (en != nullptr) {
      refuseSlicing(currentReturnType, *en, rs->getLocation());
   }
   if (tooWideForTheDeclaration(currentReturnType, returned)) {
      report_error(rs->getLocation(),
                   "this number needs more room than the 'int' the function is declared to return. "
                   "A return type cannot be given a c++ width, so answer a number an 'int' holds");
      return;
   }
   if (fitsDeclaredType(currentReturnType, returned)) {
      return;
   }
   if (currentReturnType.is(BuiltinType::None)) {
      report_error(rs->getLocation(),
                   "a function declared '-> None' has nothing to answer with, so there is nothing to "
                   "return. Drop the value, or declare what the function answers; returning "
                      + describeWithArticle(returned) + " is not possible");
      return;
   }
   const bool inFull = describedAlike(returned, currentReturnType);
   report_error(rs->getLocation(), "incompatible return type: " + describeWithArticle(returned, inFull)
                                      + " cannot be returned from a function declared to return "
                                      + describeWithArticle(currentReturnType, inFull));
}

/**
 * @brief Types an assert, and lets what it proves stand for the rest of the block.
 *
 * Outside a function there is no run for a runtime check to belong to, so only one
 * that becomes a static_assert is taken there.
 */
void TypeInferenceVisitor::visit(const AssertStatement* as) {
   const ExpressionNode& condition = *as->getCondition();
   noteTestedForTruth(condition);
   insideARuntimeAssert = !as->isStatic();
   condition.accept(this);
   insideARuntimeAssert = false;
   if (dynamic_cast<const TupleExpr*>(&condition) != nullptr) {
      //the comma that was meant to come before the message, bracketed in
      report_error(condition.getLocation(), "Assert called on a populated tuple. Did you mean 'assert x,y'?");
      return;
   }
   validateCondition(condition, "an assert condition");
   if (as->getMessage() != nullptr) {
      as->getMessage()->accept(this);
   }
   if (current_symbol_table->getParent() == nullptr && !as->isStatic()) {
      report_error(as->getLocation(),
                   "an assert outside a function becomes a static_assert, which can only read "
                   "constants. Move this one into the function it is about");
   }
   //'assert x is not None' is how python narrows an optional, and mypy reads it so
   const std::set<std::string> proven = optionalsProven(condition, true);
   optionalsProvenPresent.insert(proven.begin(), proven.end());
}

/** Refuses a value the generator was not declared to yield, in mypy's words. */
void TypeInferenceVisitor::visit(const YieldStatement* ys) {
   const ExpressionNode* const yielded = ys->getExpression();
   yielded->accept(this);
   const Type expected = elementTypeOf(currentReturnType);
   if (!currentReturnType.is(BuiltinType::Iterator) || fitsDeclaredType(expected, yielded->getType())) {
      return;
   }
   report_error(ys->getLocation(), "Incompatible types in 'yield' (actual type '" + describe(yielded->getType())
                                      + "', expected type '" + describe(expected) + "')");
}

void TypeInferenceVisitor::visit(const SetExpr* se) {
   if (se->getElements() == nullptr) {
      return;
   }
   if (se->getElements()->begin() == se->getElements()->end() && !declarationSuppliesTheType) {
      refuseUntypedEmptyContainer(se->getLocation(), "set", "set()", "seen: set[int] = set()");
   }
   se->getElements()->accept(this);
   //an inner literal spells its own type, so it is told what the widened whole holds
   for (const auto& element : *se->getElements()) {
      noteDeclaredContainer(*element, elementTypeOf(se->getType()));
   }
}
/**
 * @brief Never dispatched to, and that is a choice rather than a gap.
 *
 * SemanticValidator and CodeGeneratingVisitor reach a body through
 * `getStatements()->accept(this)`; this pass iterates `getStatements()` at every
 * site instead. It can, because **type inference is per-statement** - it has no
 * rule that belongs to a whole scope, the way the validator's `pass` placement
 * does, and that rule is exactly why the validator was changed to dispatch.
 *
 * **If this pass ever grows a whole-scope rule, putting it here is not enough:**
 * every site that iterates has to be changed to accept() first, or the rule will
 * silently never run.
 */
void TypeInferenceVisitor::visit(const StatementList*) {
   throw std::logic_error(
      "a StatementList is never visited by TypeInferenceVisitor: it walks the statements directly, having no "
      "whole-scope rule to apply");
}

void TypeInferenceVisitor::visit([[maybe_unused]] const StringExpr* node) {
   //nothing to do
}

void TypeInferenceVisitor::visit(const TupleExpr* te) {
   te->getElements()->accept(this);
}
/**
 * '~' inverts the bits of an int. python deprecates it on a bool, which it answers as
 * the int, so ~True is -2 rather than False; anything else is its TypeError.
 */
void TypeInferenceVisitor::refuseInversionOfWhatIsNoInt(const UnaryExpr& ue) {
   refuseUnprovenOptional(*ue.getExpression());
   const Type held = heldByAnOptional(ue.getExpression()->getType());
   if (held.is(BuiltinType::Bool)) {
      report_error(ue.getLocation(),
                   "Bitwise inversion '~' on bool is deprecated. Use the 'not' operator for boolean "
                   "negation or ~int(x) if you really want the bitwise inversion of the underlying "
                   "int");
   } else if (!held.is(BuiltinType::Int) && !held.is(BuiltinType::Unknown)) {
      report_error(ue.getLocation(), "bad operand type for unary ~: '" + describe(held) + "'");
   }
}

void TypeInferenceVisitor::visit(const UnaryExpr* ue) {
   //nothing to resolve for the operator itself - UnaryExpr::getType() already
   //answers (minus keeps its operand's type, not is a bool) - but the operand
   //may be a name that still needs looking up
   if (ue->getOperation() == UnaryOperation::Not) {
      noteTestedForTruth(*ue->getExpression());
   }
   ue->getExpression()->accept(this);
   if (ue->getOperation() == UnaryOperation::Not) {
      validateCondition(*ue->getExpression(), "the operand of 'not'");
   }
   if (ue->getOperation() == UnaryOperation::Invert) {
      refuseInversionOfWhatIsNoInt(*ue);
   }
   //'-a' needs the value where 'not a' asks only whether there is one
   if (ue->getOperation() == UnaryOperation::Minus) {
      refuseUnprovenOptional(*ue->getExpression());
      //python raises TypeError for a minus in front of anything but a number, and c++
      //has no operator- for a container either - so without this it reaches the c++
      //compiler as a complaint about std::vector
      const Type held = ue->getExpression()->getType();
      const bool isNumber = held.is(BuiltinType::Int) || held.is(BuiltinType::Float) || held.is(BuiltinType::Bool)
                         || held.is(BuiltinType::Unknown) || held.is(BuiltinType::Optional);
      if (!isNumber) {
         report_error(ue->getLocation(),
                      "a minus sign asks for a number, and " + describeWithArticle(held) + " is not one");
      }
   }
}
void TypeInferenceVisitor::visit(const RaiseStatement* rs) {
   if (rs->getRaised() != nullptr) {
      rs->getRaised()->accept(this);
   }
}

/**
 * @brief Walks a try statement as an if walks its branches.
 *
 * An exception may leave the body at any line, so nothing it proves outlives it, and a
 * handler starts from what was proven before the try. The object a handler catches is
 * of the class it names. A finally block may run after any of them, so it too starts
 * from before the try.
 */
void TypeInferenceVisitor::visit(const TryStatement* ts) {
   SymbolTable* const enclosingScope = current_symbol_table;
   const auto walk = [this, enclosingScope](const StatementList& block) {
      current_symbol_table = block.getSymbolTable();
      std::set<std::string> before = optionalsProvenPresent;
      std::set<const Symbol*> reassignedBefore = enterBlock();
      for (const auto& i : block.getStatements()) {
         i->accept(this);
      }
      leaveBlock(std::move(before), std::move(reassignedBefore), *enclosingScope);
      current_symbol_table = enclosingScope;
   };
   walk(*ts->getStatements());
   for (const auto& handler : ts->getHandlers()) {
      Symbol* const caught = handler->getVariable().empty()
                              ? nullptr
                              : handler->getStatements()->getSymbolTable()->lookupInThisScope(handler->getVariable());
      if (caught != nullptr) {
         caught->setType(Type::instanceOf(handler->getClassName()));
      }
      walk(*handler->getStatements());
   }
   if (ts->getFinally() != nullptr) {
      walk(*ts->getFinally()->getStatements());
   }
}

void TypeInferenceVisitor::visit(const WhileStatement* ws) {
   noteTestedForTruth(*ws->getExpression());
   ws->getExpression()->accept(this);
   validateCondition(*ws->getExpression(), "a while condition");
   SymbolTable* const enclosingScope = current_symbol_table;   //see visit(ForStatementNode)
   current_symbol_table = ws->getStatements()->getSymbolTable();
   //every turn of the body begins with the condition holding, so it proves what an if
   //proves for its branch, and no further
   std::set<std::string> beforeTheLoop = optionalsProvenPresent;
   std::set<const Symbol*> reassignedBefore = enterBlock();
   forgetWhatALoopReassigns(ws->getStatements(), optionalsProvenPresent);
   const std::set<std::string> provenWhileItHolds = optionalsProven(*ws->getExpression(), true);
   optionalsProvenPresent.insert(provenWhileItHolds.begin(), provenWhileItHolds.end());
   for (const auto& i : ws->getStatements()->getStatements()) {
      i->accept(this);
   }
   leaveBlock(std::move(beforeTheLoop), std::move(reassignedBefore), *enclosingScope);
   current_symbol_table = enclosingScope;
}
void TypeInferenceVisitor::visit(const WithStatement* ws) {
   const ExpressionNode* const enclosingHeader = withHeaderBeingWalked;
   withHeaderBeingWalked = ws->getExpression();
   ws->getExpression()->accept(this);
   withHeaderBeingWalked = enclosingHeader;
   SymbolTable* const enclosingScope = current_symbol_table;   //see visit(ForStatementNode)
   current_symbol_table = ws->getStatements()->getSymbolTable();
   if (!ws->getManagerClassName().empty()) {
      //a context manager of the author's own: the variable IS the object, so it has
      //the object's type and nothing about files applies
      Symbol* const managed = current_symbol_table->lookup(ws->getVariableName());
      if (managed != nullptr && managed->getType().is(BuiltinType::Unknown)) {
         managed->setType(ws->getExpression()->getType());
      }
      for (const auto& i : ws->getStatements()->getStatements()) {
         i->accept(this);
      }
      current_symbol_table = enclosingScope;
      return;
   }
   //the name of the file has to be one, which is only knowable here: an
   //unannotated local has no type until this pass gives it one
   const ExpressionNode* const fileName = ws->getFileNameArgument();
   if (fileName != nullptr && !fileName->getType().is(BuiltinType::Str)
       && !fileName->getType().is(BuiltinType::Unknown)) {
      report_error(fileName->getLocation(),
                   "open() needs the name of a file, and this one is " + describeWithArticle(fileName->getType()));
   }
   //'with open(...) as f' binds a file, which is the one thing a with opens so far;
   //SemanticValidator has already refused anything else
   //the mode is read into the stream's type and written nowhere, so a name that
   //carried it is read by nothing in the generated c++. Saying so on the symbol is
   //what keeps its declaration from drawing -Wunused-but-set-variable, a complaint
   //the author could do nothing about
   if (const auto* const named = dynamic_cast<const NameExpr*>(ws->getModeArgument()); named != nullptr) {
      if (Symbol* const mode = current_symbol_table->lookup(named->getName()); mode != nullptr) {
         mode->markTextConsumed();
      }
   }
   Symbol* const variable = current_symbol_table->lookup(ws->getVariableName());
   if (variable != nullptr && variable->getType().is(BuiltinType::Unknown)) {
      variable->setType(Type::fileOpenedFor(ws->getMode()));
   }
   for (const auto& i : ws->getStatements()->getStatements()) {
      i->accept(this);
   }
   current_symbol_table = enclosingScope;
}
