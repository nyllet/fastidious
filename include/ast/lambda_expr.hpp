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
#include <vector>
#include "ast/expression_node.hpp"
#include "builtin_types.hpp"
#include "location.hh"

class SymbolTable;

namespace ir {

   /** A c++ lambda, which captures what it uses of the function around it by reference. */
   class LambdaExpr : public ExpressionNode {
   public:
      LambdaExpr(std::vector<std::string> parameters, std::vector<Type> parameterTypes,
                 std::unique_ptr<ExpressionNode> body, const SymbolTable* scope);
      void accept(CodeGeneratingVisitor*) const override;
      const std::vector<std::string>& getParameterNames() const;
      const std::vector<Type>& getParameterTypes() const;
      const ExpressionNode* getBody() const;
      const SymbolTable* getSymbolTable() const;
      /** Has the body bind these names to the parts of its one parameter first. */
      void unpackParameter(std::vector<std::string> names);
      /** The names the parameter is unpacked into, none where it is not. */
      const std::vector<std::string>& getUnpackedNames() const;
      std::set<std::string> getSourceIncludes() const override;
      Type getType() const override;
      static constexpr const char* ownSymbol = "lambda";

   private:
      std::vector<std::string> myParameters;
      std::vector<Type> myParameterTypes;
      std::unique_ptr<ExpressionNode> myBody;
      const SymbolTable* myScope;
      std::vector<std::string> myUnpacked;
   };
}

/**
 * A lambda, with a symbol table of its own holding its parameters.
 *
 * The table also holds a symbol named after the keyword, which no python name can be,
 * so that what the lambda captures is kept the way a nested function's is.
 */
class LambdaExpr : public ExpressionNode {
public:
   LambdaExpr(const yy::location&, std::vector<std::string> parameters, std::unique_ptr<ExpressionNode> body,
              SymbolTable* scope);
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::ExpressionNode> cloneAsIr() const override;
   const std::vector<std::string>& getParameterNames() const;
   const ExpressionNode* getBody() const;
   SymbolTable* getSymbolTable() const;
   Type getType() const override;

   /** The name of the symbol in the lambda's own table that holds what it captures. */
   static constexpr const char* ownSymbol = ir::LambdaExpr::ownSymbol;

private:
   std::vector<std::string> myParameters;
   std::unique_ptr<ExpressionNode> myBody;
   SymbolTable* myScope;
};
