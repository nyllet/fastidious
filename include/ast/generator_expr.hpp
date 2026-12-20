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

#pragma once

#include <memory>
#include <set>
#include <string>
#include "ast/expression_node.hpp"
#include "builtin_types.hpp"
#include "location.hh"

class SymbolTable;

namespace ir {

   class LambdaExpr;

   /** The builtin a generator expression is handed to, each of which c++ spells its own way. */
   enum class Consumer {
      Any,   //std::ranges::any_of(values, [&](const auto& x) { return ...; })
      All,   //std::ranges::all_of
      Sum,   //std::ranges::fold_left(values | std::views::transform(...), 0, std::plus()), fastidious::sum of floats
      Count, //sum(1 for x in values if ...): std::ranges::count_if
      Min,   //fastidious::min over a transform, which raises where std::ranges::min has no answer
      Max,
      Join,  //fastidious::join over a transform
      Collect, //a comprehension: std::ranges::to of a filter and a transform, as the list, set or dict it builds
   };

   /** A generator expression, as the builtin it is handed to reads it. */
   class GeneratorExpr : public ExpressionNode {
   public:
      GeneratorExpr(Consumer consumer, std::unique_ptr<ExpressionNode> walked, std::unique_ptr<LambdaExpr> element,
                    std::unique_ptr<LambdaExpr> condition, std::unique_ptr<ExpressionNode> separator, Type type);
      ~GeneratorExpr() override;
      GeneratorExpr(const GeneratorExpr&) = delete;
      GeneratorExpr& operator=(const GeneratorExpr&) = delete;
      void accept(CodeGeneratingVisitor*) const override;
      Consumer getConsumer() const;
      const ExpressionNode* getWalked() const;
      /** What each element becomes: nothing for count_if, which counts, or where it is the value walked. */
      const LambdaExpr* getElement() const;
      /** The 'if', nothing where there is none. */
      const LambdaExpr* getCondition() const;
      /** What join() puts between two elements. */
      const ExpressionNode* getSeparator() const;
      std::set<std::string> getSourceIncludes() const override;
      Type getType() const override;
      bool isUsingCommandLineArguments() const override;

   private:
      Consumer myConsumer;
      std::unique_ptr<ExpressionNode> myWalked;
      std::unique_ptr<LambdaExpr> myElement;
      std::unique_ptr<LambdaExpr> myCondition;
      std::unique_ptr<ExpressionNode> mySeparator;
      Type myType;
   };

}

/** The name a generator expression walks with, and the scopes of its element and its 'if', which both hold it. */
struct GeneratorScopes {
   std::string variable;
   SymbolTable* element;
   SymbolTable* condition;
};

/** What a generator expression's brackets make of it. */
enum class Comprehension {
   Generator,   //(f(x) for x in values)
   List,        //[f(x) for x in values]
   Set,         //{f(x) for x in values}
   Dict,        //{k(x): v(x) for x in values}
};

/**
 * python's `(f(x) for x in values if c(x))`, or a list, set or dict comprehension.
 *
 * A generator expression is lowered by the builtin it is handed to, which is the only
 * place it may stand, so cloneAsIr() is asked only of a comprehension. The element and
 * the condition each become a lambda, so each has a scope of its own holding the name,
 * and what each captures is what it reads. A dict's key and value share the element's.
 */
class GeneratorExpr : public ExpressionNode {
public:
   GeneratorExpr(const yy::location&, std::unique_ptr<ExpressionNode> element, std::unique_ptr<ExpressionNode> walked,
                 std::unique_ptr<ExpressionNode> condition, GeneratorScopes scopes, Comprehension kind,
                 std::unique_ptr<ExpressionNode> value = nullptr);
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::ExpressionNode> cloneAsIr() const override;
   /** The generator expression as this builtin reads it, the separator being join()'s. */
   std::unique_ptr<ir::ExpressionNode> loweredFor(ir::Consumer consumer, const ExpressionNode* separator,
                                                  Type type) const;
   /** The element, which is the key of a dict comprehension. */
   const ExpressionNode* getElement() const;
   /** A dict comprehension's value, nothing for anything else. */
   const ExpressionNode* getValue() const;
   const std::string& getVariable() const;
   const ExpressionNode* getWalked() const;
   const ExpressionNode* getCondition() const;
   SymbolTable* getElementScope() const;
   SymbolTable* getConditionScope() const;
   Comprehension getKind() const;
   /** Whether this builds a list, a set or a dict, rather than being a generator expression. */
   bool isAComprehension() const;
   /** What a diagnostic calls it: "a generator expression", "a list comprehension"... */
   std::string describe() const;
   /** The container a comprehension is stored as, where a declaration names a wider element. */
   void noteDeclaredType(const Type& declared) const;
   /** The container it builds, or an iterator over the elements, which is what python calls it too. */
   Type getType() const override;

private:
   std::unique_ptr<ir::ExpressionNode> loweredWalked() const;
   Type built() const;
   std::unique_ptr<ExpressionNode> myElement;
   std::unique_ptr<ExpressionNode> myWalked;
   std::unique_ptr<ExpressionNode> myCondition;
   GeneratorScopes myScopes;
   Comprehension myKind;
   std::unique_ptr<ExpressionNode> myValue;
   mutable Type myDeclaredType;
};
