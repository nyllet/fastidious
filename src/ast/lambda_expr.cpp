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

#include "ast/lambda_expr.hpp"
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>
#include "ast/expression_node.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "symbol.hpp"
#include "symbol_table.hpp"
#include "type_inference_visitor.hpp"

LambdaExpr::LambdaExpr(const yy::location& loc, std::vector<std::string> parameters,
                       std::unique_ptr<ExpressionNode> body, SymbolTable* scope)
   : ExpressionNode(loc), myParameters(std::move(parameters)), myBody(std::move(body)), myScope(scope) {
}

void LambdaExpr::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void LambdaExpr::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

std::unique_ptr<ir::ExpressionNode> LambdaExpr::cloneAsIr() const {
   std::vector<Type> types;
   types.reserve(myParameters.size());
   for (const std::string& parameter : myParameters) {
      const Symbol* const symbol = myScope->lookupInThisScope(parameter);
      types.push_back(symbol == nullptr ? Type(BuiltinType::Unknown) : symbol->getType());
   }
   return std::make_unique<ir::LambdaExpr>(myParameters, std::move(types), myBody->cloneAsIr(), myScope);
}

const std::vector<std::string>& LambdaExpr::getParameterNames() const {
   return myParameters;
}

const ExpressionNode* LambdaExpr::getBody() const {
   return myBody.get();
}

SymbolTable* LambdaExpr::getSymbolTable() const {
   return myScope;
}

//a lambda has no python type fastidious can name, and nothing asks it for one: it only
//stands where the call it is handed to says what it takes
Type LambdaExpr::getType() const {
   return BuiltinType::Unknown;
}

namespace ir {
   //the false positive described in unary_expr.cpp
   // cppcheck-suppress uninitMemberVar
   LambdaExpr::LambdaExpr(std::vector<std::string> parameters, std::vector<Type> parameterTypes,
                          std::unique_ptr<ExpressionNode> body, const SymbolTable* scope)
      : myParameters(std::move(parameters)), myParameterTypes(std::move(parameterTypes)), myBody(std::move(body)),
        myScope(scope) {
   }

   void LambdaExpr::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }

   const std::vector<std::string>& LambdaExpr::getParameterNames() const {
      return myParameters;
   }

   const std::vector<Type>& LambdaExpr::getParameterTypes() const {
      return myParameterTypes;
   }

   const ExpressionNode* LambdaExpr::getBody() const {
      return myBody.get();
   }

   const SymbolTable* LambdaExpr::getSymbolTable() const {
      return myScope;
   }

   void LambdaExpr::unpackParameter(std::vector<std::string> names) {
      myUnpacked = std::move(names);
   }

   const std::vector<std::string>& LambdaExpr::getUnpackedNames() const {
      return myUnpacked;
   }

   std::set<std::string> LambdaExpr::getSourceIncludes() const {
      return myBody->getSourceIncludes();
   }

   Type LambdaExpr::getType() const {
      return BuiltinType::Unknown;
   }
}
