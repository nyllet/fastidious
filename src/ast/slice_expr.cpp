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

#include "ast/slice_expr.hpp"
#include "ast/argument_list_node.hpp"
#include "ast/call_expr.hpp"
#include "ast/expression_node.hpp"
#include "ast/member_access_expr.hpp"
#include "ast/name_expr.hpp"
#include "ast/none_expr.hpp"
#include "ast/number_expr.hpp"
#include "ast/string_expr.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"
#include <algorithm>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>

namespace ir {

   SliceExpr::SliceExpr(std::unique_ptr<ExpressionNode> container, std::optional<long long> dropped,
                        std::optional<long long> taken, Type type, bool reversed)
      : myContainer(std::move(container)), myDropped(dropped), myTaken(taken), myType(std::move(type)),
        myReversed(reversed) {
   }

   bool SliceExpr::isReversed() const {
      return myReversed;
   }

   void SliceExpr::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }

   const ExpressionNode* SliceExpr::getContainer() const {
      return myContainer.get();
   }

   const std::optional<long long>& SliceExpr::getDropped() const {
      return myDropped;
   }

   const std::optional<long long>& SliceExpr::getTaken() const {
      return myTaken;
   }

   std::set<std::string> SliceExpr::getSourceIncludes() const {
      std::set<std::string> retval = myContainer->getSourceIncludes();
      retval.merge(myType.getSourceIncludes());
      retval.insert("<ranges>");
      return retval;
   }

   Type SliceExpr::getType() const {
      return myType;
   }

   bool SliceExpr::isUsingCommandLineArguments() const {
      return myContainer->isUsingCommandLineArguments();
   }

}

SliceExpr::SliceExpr(const yy::location& loc, std::unique_ptr<ExpressionNode> start,
                     std::unique_ptr<ExpressionNode> stop, std::unique_ptr<ExpressionNode> step)
   : ExpressionNode(loc), myStart(std::move(start)), myStop(std::move(stop)), myStep(std::move(step)) {
   //python's None in a slice means the same as leaving that part out
   for (std::unique_ptr<ExpressionNode>* const part : {&myStart, &myStop, &myStep}) {
      if (dynamic_cast<const NoneExpr*>(part->get()) != nullptr) {
         part->reset();
      }
   }
}

void SliceExpr::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void SliceExpr::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

const ExpressionNode* SliceExpr::getContainer() const {
   return myContainer.get();
}

const ExpressionNode* SliceExpr::getStart() const {
   return myStart.get();
}

const ExpressionNode* SliceExpr::getStop() const {
   return myStop.get();
}

const ExpressionNode* SliceExpr::getStep() const {
   return myStep.get();
}

const ExpressionNode* SliceExpr::namedContainer() const {
   const auto* const name = dynamic_cast<const NameExpr*>(myContainer.get());
   if ((name != nullptr && name->getSubscript() == nullptr)
       || dynamic_cast<const MemberAccessExpr*>(myContainer.get()) != nullptr) {
      return myContainer.get();
   }
   return nullptr;
}

void SliceExpr::setContainer(std::unique_ptr<ExpressionNode> container, const yy::location& whole) {
   myContainer = std::move(container);
   setLocation(whole);
}

Type SliceExpr::getType() const {
   const Type container = myContainer == nullptr ? Type(BuiltinType::Unknown) : myContainer->getType();
   if (container.is(BuiltinType::List)) {
      return container;
   }
   //a slice of a constant owns its characters, as a copy of any str does
   return container.is(BuiltinType::Str) ? Type(BuiltinType::Str) : Type(BuiltinType::Unknown);
}

namespace {

   /** A bound lowered as an argument of the runtime's slice functions, where a left-out one is std::nullopt. */
   std::unique_ptr<ir::ExpressionNode> loweredBound(const ExpressionNode* bound) {
      if (bound != nullptr) {
         return bound->cloneAsIr();
      }
      std::unique_ptr<ir::NameExpr> absent = std::make_unique<ir::NameExpr>("std::nullopt", Type(BuiltinType::None));
      absent->setRuntimeHeader("<optional>");
      return absent;
   }

}

bool SliceExpr::isStepped() const {
   return myStep != nullptr && writtenOutIndex(myStep.get()) != 1;
}

std::unique_ptr<ir::ArgumentListNode> SliceExpr::loweredArguments(std::unique_ptr<ir::ExpressionNode> container,
                                                                  bool stopWrittenOut) const {
   std::unique_ptr<ir::ArgumentListNode> arguments = std::make_unique<ir::ArgumentListNode>();
   arguments->append(std::move(container));
   if (isStepped()) {
      arguments->append(loweredBound(myStart.get()));
      arguments->append(loweredBound(myStop.get()));
      arguments->append(myStep->cloneAsIr());
      return arguments;
   }
   arguments->append(myStart == nullptr ? std::make_unique<ir::NumberExpr>(0) : myStart->cloneAsIr());
   if (myStop != nullptr || stopWrittenOut) {
      arguments->append(loweredBound(myStop.get()));
   }
   return arguments;
}

std::unique_ptr<ir::ExpressionNode> SliceExpr::loweredChange(const std::string& function,
                                                             std::unique_ptr<ir::ExpressionNode> value) const {
   //'del xs[:]' is python's way of saying what c++ says with clear()
   if (value == nullptr && myStart == nullptr && myStop == nullptr && !isStepped()) {
      std::unique_ptr<ir::ExpressionNode> cleared = std::make_unique<ir::MemberAccessExpr>(
         myContainer->cloneAsIr(), std::make_unique<ir::NameExpr>("clear", Type(BuiltinType::None)),
         Type(BuiltinType::None));
      return std::make_unique<ir::CallExpr>(std::move(cleared), std::make_unique<ir::ArgumentListNode>());
   }
   std::unique_ptr<ir::NameExpr> called = std::make_unique<ir::NameExpr>(function, Type(BuiltinType::None));
   called->setRuntimeHeader("fastidious/element.hpp");
   std::unique_ptr<ir::ArgumentListNode> arguments = loweredArguments(myContainer->cloneAsIr(), value != nullptr);
   if (value != nullptr) {
      arguments->append(std::move(value));
   }
   return std::make_unique<ir::CallExpr>(std::move(called), std::move(arguments));
}

std::unique_ptr<ir::ExpressionNode> SliceExpr::cloneAsIr() const {
   const std::optional<long long> step
      = myStep == nullptr ? std::optional<long long>(1) : writtenOutIndex(myStep.get());
   const std::optional<long long> start
      = myStart == nullptr ? std::optional<long long>(0) : writtenOutIndex(myStart.get());
   const std::optional<long long> stop = myStop == nullptr ? std::nullopt : writtenOutIndex(myStop.get());
   //a literal is a char array, whose last element is the '\0' python's str does not hold
   const bool literal = dynamic_cast<const StringExpr*>(myContainer.get()) != nullptr;
   const auto container
      = [this, literal] { return literal ? loweredAsAString(*myContainer) : myContainer->cloneAsIr(); };
   if (step == -1 && myStart == nullptr && myStop == nullptr) {
      return std::make_unique<ir::SliceExpr>(container(), std::nullopt, std::nullopt, getType(), true);
   }
   const bool known = step == 1 && start.value_or(-1) >= 0 && (myStop == nullptr || stop.value_or(-1) >= 0);
   if (known) {
      const std::optional<long long> dropped = *start > 0 ? start : std::nullopt;
      const std::optional<long long> taken
         = stop.has_value() ? std::optional<long long>(std::max(*stop - *start, 0LL)) : std::nullopt;
      return std::make_unique<ir::SliceExpr>(container(), dropped, taken, getType(), false);
   }
   //where a bound counts from the end, or is not known until the program runs, the
   //length it is measured against is not known either; and a step has to be walked
   std::unique_ptr<ir::NameExpr> called = std::make_unique<ir::NameExpr>("fastidious::slice", getType());
   called->setRuntimeHeader("fastidious/element.hpp");
   return std::make_unique<ir::CallExpr>(std::move(called), loweredArguments(container(), false));
}
