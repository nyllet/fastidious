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
#include "ast/call_expr.hpp"
#include "ast/lambda_expr.hpp"
#include "ast/name_expr.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "symbol.hpp"
#include "symbol_table.hpp"
#include "type_inference_visitor.hpp"
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

GeneratorExpr::GeneratorExpr(const yy::location& loc, std::unique_ptr<ExpressionNode> element,
                             std::unique_ptr<ExpressionNode> walked, std::unique_ptr<ExpressionNode> condition,
                             GeneratorScopes scopes, Comprehension kind, std::unique_ptr<ExpressionNode> value)
   : ExpressionNode(loc), myElement(std::move(element)), myWalked(std::move(walked)), myCondition(std::move(condition)),
     myScopes(std::move(scopes)), myKind(kind), myValue(std::move(value)) {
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
   const auto lambda = [this](SymbolTable* scope, std::unique_ptr<ir::ExpressionNode> body) {
      const Symbol* const walking = scope->lookupInThisScope(myScopes.variable);
      return std::make_unique<ir::LambdaExpr>(std::vector<std::string> {myScopes.variable},
                                              std::vector<Type> {walking == nullptr ? Type() : walking->getType()},
                                              std::move(body), scope);
   };
   //any() and all() ask each element for its truth, which c++ asks of a bool alone
   const bool asksTruth = consumer == ir::Consumer::Any || consumer == ir::Consumer::All;
   //an element that is the value walked needs no view to say so
   const auto* const named = dynamic_cast<const NameExpr*>(myElement.get());
   const bool walkedAsItIs = named != nullptr && named->getName() == myScopes.variable
                          && named->getSubscript() == nullptr && myValue == nullptr;
   std::unique_ptr<ir::LambdaExpr> element;
   if (myValue != nullptr) {
      //an entry, which the dict stores through operator[] so that a later one wins as in python
      auto pair = std::make_unique<ir::NameExpr>("std::pair", Type());
      pair->setRuntimeHeader("<utility>");
      auto halves = std::make_unique<ir::ArgumentListNode>();
      halves->append(myElement->cloneAsIr());
      halves->append(myValue->cloneAsIr());
      element = lambda(myScopes.element, std::make_unique<ir::CallExpr>(std::move(pair), std::move(halves)));
   } else if (consumer != ir::Consumer::Count && (asksTruth || !walkedAsItIs)) {
      element = lambda(myScopes.element, asksTruth ? cloneAsIrCondition(*myElement) : myElement->cloneAsIr());
   }
   std::unique_ptr<ir::LambdaExpr> condition;
   if (myCondition != nullptr) {
      condition = lambda(myScopes.condition, cloneAsIrCondition(*myCondition));
   }
   return std::make_unique<ir::GeneratorExpr>(consumer, loweredWalked(), std::move(element), std::move(condition),
                                              separator == nullptr ? nullptr : separator->cloneAsIr(), std::move(type));
}

/** What is walked, a range() being the runtime header's view of the numbers it counts. */
std::unique_ptr<ir::ExpressionNode> GeneratorExpr::loweredWalked() const {
   const auto* const call = dynamic_cast<const CallExpr*>(myWalked.get());
   const auto* const callee = call == nullptr ? nullptr : dynamic_cast<const NameExpr*>(call->getExpression());
   if (callee == nullptr || callee->getName() != "range" || callee->getSymbol() != nullptr) {
      return myWalked->cloneAsIr();
   }
   auto counter = std::make_unique<ir::NameExpr>("fastidious::range", Type(BuiltinType::Int));
   counter->setRuntimeHeader("fastidious/arithmetic.hpp");
   auto arguments = std::make_unique<ir::ArgumentListNode>();
   for (const auto& argument : call->getArguments()->getArguments()) {
      arguments->append(argument->cloneAsIr());
   }
   return std::make_unique<ir::CallExpr>(std::move(counter), std::move(arguments));
}

const ExpressionNode* GeneratorExpr::getElement() const {
   return myElement.get();
}

const ExpressionNode* GeneratorExpr::getValue() const {
   return myValue.get();
}

const std::string& GeneratorExpr::getVariable() const {
   return myScopes.variable;
}

const ExpressionNode* GeneratorExpr::getWalked() const {
   return myWalked.get();
}

const ExpressionNode* GeneratorExpr::getCondition() const {
   return myCondition.get();
}

SymbolTable* GeneratorExpr::getElementScope() const {
   return myScopes.element;
}

SymbolTable* GeneratorExpr::getConditionScope() const {
   return myScopes.condition;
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
                                std::unique_ptr<ExpressionNode> separator, Type type)
      : myConsumer(consumer), myWalked(std::move(walked)), myElement(std::move(element)),
        myCondition(std::move(condition)), mySeparator(std::move(separator)), myType(std::move(type)) {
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
      }
      const bool filters = myCondition != nullptr && myConsumer != Consumer::Count;
      const bool transforms = myElement != nullptr && myConsumer != Consumer::Any && myConsumer != Consumer::All;
      if (filters || transforms) {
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
