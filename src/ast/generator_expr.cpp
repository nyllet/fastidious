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

#include "ast/generator_expr.hpp"
#include "ast/expression_node.hpp"
#include "ast/argument_list_node.hpp"
#include "ast/binary_expr.hpp"
#include "ast/call_expr.hpp"
#include "ast/lambda_expr.hpp"
#include "ast/member_access_expr.hpp"
#include "ast/name_expr.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "symbol.hpp"
#include "symbol_table.hpp"
#include "type_inference_visitor.hpp"
#include <cstddef>
#include <memory>
#include <ranges>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

GeneratorExpr::GeneratorExpr(const yy::location& loc, std::unique_ptr<ExpressionNode> element,
                             std::vector<ForClause> clauses, Comprehension kind, std::unique_ptr<ExpressionNode> value)
   : ExpressionNode(loc), myElement(std::move(element)), myClauses(std::move(clauses)), myKind(kind),
     myValue(std::move(value)) {
}

void GeneratorExpr::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void GeneratorExpr::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

std::unique_ptr<ir::ExpressionNode> GeneratorExpr::cloneAsIr() const {
   if (isAComprehension()) {
      return loweredFor(ir::Consumer::Collect, nullptr, getType());
   }
   //SemanticValidator lets one stand only as what a builtin is handed, which lowers it
   throw std::logic_error("a generator expression is lowered by the builtin it is handed to");
}

std::unique_ptr<ir::ExpressionNode> GeneratorExpr::loweredFor(ir::Consumer consumer, const ExpressionNode* separator,
                                                              Type type) const {
   return loweredClause(0, consumer, separator, std::move(type));
}

namespace {

   /**
    * What is walked, a range() being the runtime header's view of the numbers it counts,
    * and a dict's items() the entries fastidious::dict keeps.
    */
   std::unique_ptr<ir::ExpressionNode> loweredWalked(const ExpressionNode& walked) {
      if (const ExpressionNode* const dict = GeneratorExpr::itemsOf(walked); dict != nullptr) {
         auto entries = std::make_unique<ir::MemberAccessExpr>(
            dict->cloneAsIr(), std::make_unique<ir::NameExpr>("entries", Type()), Type());
         return std::make_unique<ir::CallExpr>(std::move(entries), std::make_unique<ir::ArgumentListNode>());
      }
      const auto* const call = dynamic_cast<const CallExpr*>(&walked);
      const auto* const callee = call == nullptr ? nullptr : dynamic_cast<const NameExpr*>(call->getExpression());
      if (callee == nullptr || callee->getName() != "range" || callee->getSymbol() != nullptr) {
         return walked.cloneAsIr();
      }
      auto counter = std::make_unique<ir::NameExpr>("fastidious::range", Type(BuiltinType::Int));
      counter->setRuntimeHeader("fastidious/arithmetic.hpp");
      auto arguments = std::make_unique<ir::ArgumentListNode>();
      for (const auto& argument : call->getArguments()->getArguments()) {
         arguments->append(argument->cloneAsIr());
      }
      return std::make_unique<ir::CallExpr>(std::move(counter), std::move(arguments));
   }

   /** Whether this is the one name the 'for' walks with, as it is. */
   bool isTheName(const ExpressionNode* expression, const ForClause& clause) {
      const auto* const named = dynamic_cast<const NameExpr*>(expression);
      return named != nullptr && clause.names.size() == 1 && named->getName() == clause.names.front()
          && named->getSubscript() == nullptr;
   }

}

/**
 * @brief A 'for' and everything after it, the consumer being the builtin's.
 *
 * A 'for' with another after it is transformed into the view that one walks, which
 * is flattened. A later 'for' walking the very name, with nothing more to say, is
 * flattened without the lambda. Two joins in a row read to cppcheck as an operand
 * on both sides of a bitwise or, so that is done once.
 */
std::unique_ptr<ir::GeneratorExpr> GeneratorExpr::loweredClause(std::size_t at, ir::Consumer consumer,
                                                                const ExpressionNode* separator, Type type) const {
   const ForClause& clause = myClauses[at];
   //several names are a structured binding of the one parameter, whatever it is called
   const auto lambda = [&clause](SymbolTable* scope, std::unique_ptr<ir::ExpressionNode> body) {
      if (clause.names.size() > 1) {
         auto unpacking = std::make_unique<ir::LambdaExpr>(
            std::vector<std::string> {scope->nameNoScopeDeclares("entry")},
            std::vector<Type> {Type::named(BuiltinType::Tuple, "auto")}, std::move(body), scope);
         unpacking->unpackParameter(clause.names);
         return unpacking;
      }
      const Symbol* const walking = scope->lookupInThisScope(clause.names.front());
      return std::make_unique<ir::LambdaExpr>(
         clause.names, std::vector<Type> {walking == nullptr ? Type() : walking->getType()}, std::move(body), scope);
   };
   //any() and all() ask each element for its truth, which c++ asks of a bool alone
   const bool asksTruth = consumer == ir::Consumer::Any || consumer == ir::Consumer::All;
   std::unique_ptr<ir::LambdaExpr> element;
   const bool flattens = at + 1 < myClauses.size();
   if (flattens) {
      std::unique_ptr<ir::GeneratorExpr> inner = loweredClause(at + 1, consumer, nullptr, Type());
      const bool asItIs = inner->getCondition() == nullptr && inner->getElement() == nullptr && !inner->flattens();
      if (!asItIs || !isTheName(myClauses[at + 1].walked.get(), clause)) {
         element = lambda(clause.body, std::move(inner));
      }
   } else if (myValue != nullptr) {
      //an entry, which the dict stores through operator[] so that a later one wins as in python
      auto pair = std::make_unique<ir::NameExpr>("std::pair", Type());
      pair->setRuntimeHeader("<utility>");
      auto halves = std::make_unique<ir::ArgumentListNode>();
      halves->append(myElement->cloneAsIr());
      halves->append(myValue->cloneAsIr());
      element = lambda(clause.body, std::make_unique<ir::CallExpr>(std::move(pair), std::move(halves)));
   } else if (consumer != ir::Consumer::Count && (asksTruth || !isTheName(myElement.get(), clause))) {
      //an element that is the value walked needs no view to say so
      element = lambda(clause.body, asksTruth ? cloneAsIrCondition(*myElement) : myElement->cloneAsIr());
   }
   std::unique_ptr<ir::LambdaExpr> condition;
   if (!clause.conditions.empty()) {
      //'if p if q' means 'if p and q'
      std::unique_ptr<ir::ExpressionNode> joined = cloneAsIrCondition(*clause.conditions.front());
      for (const std::unique_ptr<ExpressionNode>& next : clause.conditions | std::views::drop(1)) {
         joined = std::make_unique<ir::BinaryExpr>(std::move(joined), BinaryOperation::And, cloneAsIrCondition(*next));
      }
      condition = lambda(clause.conditionScope, std::move(joined));
   }
   return std::make_unique<ir::GeneratorExpr>(
      at == 0 ? consumer : ir::Consumer::View, loweredWalked(*clause.walked), std::move(element), std::move(condition),
      separator == nullptr ? nullptr : separator->cloneAsIr(), std::move(type), flattens);
}

const ExpressionNode* GeneratorExpr::getElement() const {
   return myElement.get();
}

const ExpressionNode* GeneratorExpr::getValue() const {
   return myValue.get();
}

const std::vector<ForClause>& GeneratorExpr::getClauses() const {
   return myClauses;
}

const ExpressionNode* GeneratorExpr::itemsOf(const ExpressionNode& walked) {
   const auto* const call = dynamic_cast<const CallExpr*>(&walked);
   const auto* const method = call == nullptr ? nullptr : dynamic_cast<const MemberAccessExpr*>(call->getExpression());
   if (method == nullptr) {
      return nullptr;
   }
   const auto* const name = dynamic_cast<const NameExpr*>(method->getRightExpression());
   const bool walksItems
      = name != nullptr && name->getName() == "items" && method->getLeftExpression()->getType().is(BuiltinType::Dict);
   return walksItems ? method->getLeftExpression() : nullptr;
}

Comprehension GeneratorExpr::getKind() const {
   return myKind;
}

bool GeneratorExpr::isAComprehension() const {
   return myKind != Comprehension::Generator;
}

std::string GeneratorExpr::describe() const {
   switch (myKind) {
      case Comprehension::Generator:
         return "a generator expression";
      case Comprehension::List:
         return "a list comprehension";
      case Comprehension::Set:
         return "a set comprehension";
      case Comprehension::Dict:
         return "a dict comprehension";
   }
   return "";
}

void GeneratorExpr::noteDeclaredType(const Type& declared) const {
   if (isAComprehension() && declared.getKind() == built().getKind()) {
      myDeclaredType = declared;
   }
}

/** The container a comprehension builds of what its parts answer. */
Type GeneratorExpr::built() const {
   switch (myKind) {
      case Comprehension::Generator:
         return Type::iteratorOf(myElement->getType());
      case Comprehension::List:
         return Type::listOf(myElement->getType());
      case Comprehension::Set:
         return Type::setOf(myElement->getType());
      case Comprehension::Dict:
         return Type::dictOf(myElement->getType(), myValue->getType());
   }
   return {};
}

Type GeneratorExpr::getType() const {
   return myDeclaredType.is(BuiltinType::Unknown) ? built() : myDeclaredType;
}

namespace ir {
   GeneratorExpr::GeneratorExpr(Consumer consumer, std::unique_ptr<ExpressionNode> walked,
                                std::unique_ptr<LambdaExpr> element, std::unique_ptr<LambdaExpr> condition,
                                std::unique_ptr<ExpressionNode> separator, Type type, bool flattens)
      : myConsumer(consumer), myWalked(std::move(walked)), myElement(std::move(element)),
        myCondition(std::move(condition)), mySeparator(std::move(separator)), myType(std::move(type)),
        myFlattens(flattens) {
   }

   GeneratorExpr::~GeneratorExpr() = default;

   void GeneratorExpr::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }

   Consumer GeneratorExpr::getConsumer() const {
      return myConsumer;
   }

   const ExpressionNode* GeneratorExpr::getWalked() const {
      return myWalked.get();
   }

   const LambdaExpr* GeneratorExpr::getElement() const {
      return myElement.get();
   }

   const LambdaExpr* GeneratorExpr::getCondition() const {
      return myCondition.get();
   }

   const ExpressionNode* GeneratorExpr::getSeparator() const {
      return mySeparator.get();
   }

   bool GeneratorExpr::flattens() const {
      return myFlattens;
   }

   std::set<std::string> GeneratorExpr::getSourceIncludes() const {
      std::set<std::string> includes = myWalked->getSourceIncludes();
      const std::vector<const ExpressionNode*> parts {myElement.get(), myCondition.get(), mySeparator.get()};
      for (const ExpressionNode* const part : parts) {
         if (part != nullptr) {
            const std::set<std::string> more = part->getSourceIncludes();
            includes.insert(more.begin(), more.end());
         }
      }
      switch (myConsumer) {
         case Consumer::Any:
         case Consumer::All:
            includes.insert("<algorithm>");
            if (myFlattens) {
               includes.insert("<functional>");
            }
            break;
         case Consumer::Count:
            includes.insert("<algorithm>");
            break;
         case Consumer::Sum:
            if (myType.is(BuiltinType::Float)) {
               includes.insert("\"fastidious/arithmetic.hpp\"");
            } else {
               includes.insert({"<algorithm>", "<functional>"});
            }
            break;
         case Consumer::Min:
         case Consumer::Max:
            includes.insert("\"fastidious/element.hpp\"");
            break;
         case Consumer::Join:
            includes.insert("\"fastidious/str.hpp\"");
            break;
         case Consumer::Collect: {
            const std::set<std::string> stored = myType.getSourceIncludes();
            includes.insert(stored.begin(), stored.end());
            includes.insert("<ranges>");
            break;
         }
         case Consumer::View:
            includes.insert("<ranges>");
            break;
      }
      const bool filters = myCondition != nullptr && myConsumer != Consumer::Count;
      const bool transforms
         = myElement != nullptr && (myFlattens || (myConsumer != Consumer::Any && myConsumer != Consumer::All));
      if (filters || transforms || myFlattens) {
         includes.insert("<ranges>");
      }
      return includes;
   }

   Type GeneratorExpr::getType() const {
      return myType;
   }

   bool GeneratorExpr::isUsingCommandLineArguments() const {
      return myWalked->isUsingCommandLineArguments()
          || (myElement != nullptr && myElement->getBody()->isUsingCommandLineArguments())
          || (myCondition != nullptr && myCondition->getBody()->isUsingCommandLineArguments());
   }
}
