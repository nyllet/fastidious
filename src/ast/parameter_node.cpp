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

#include "ast/parameter_node.hpp"
#include "symbol_table.hpp"
#include "ast/expression_node.hpp"
#include "ast/name_expr.hpp"
#include "ast/none_expr.hpp"
#include "ast/fastidious_abstract_syntax_node.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"
#include <memory>
#include <string>
#include <utility>

ParameterNode::ParameterNode(const yy::location& loc, std::string name, const Type& bt)
   : myLocation(loc), myName(std::move(name)), myType(bt) {
}

ParameterNode::ParameterNode(const yy::location& loc, std::string name, const Type& bt,
                             std::unique_ptr<ExpressionNode> defaultValue)
   : myLocation(loc), myName(std::move(name)), myType(bt), myDefaultValue(std::move(defaultValue)) {
}

ParameterNode::ParameterNode(const yy::location& loc, std::string name)
   : myLocation(loc), myName(std::move(name)), myType(BuiltinType::Unknown) {
   //this is used when there is no type hint, for instance with self
}

namespace ir {
   ParameterNode::ParameterNode(std::string name, const Type& type, std::unique_ptr<ExpressionNode> defaultValue)
      : myName(std::move(name)), myType(type), myDefaultValue(std::move(defaultValue)) {
   }

   const ExpressionNode* ParameterNode::getDefaultValue() const {
      return myDefaultValue.get();
   }

   ParameterNode::ParameterNode(std::string name, const Type& type) : myName(std::move(name)), myType(type) {
   }
}

namespace ir {
   void ParameterNode::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

std::unique_ptr<ir::ParameterNode> ParameterNode::cloneAsIr(const SymbolTable* const scope) const {
   //the declaration has to say the same name every use of it says, and a parameter
   //named after one of the class's own gives way to it
   const std::string generated = SymbolTable::generatedNameFor(myName, scope);
   if (myDefaultValue == nullptr) {
      return std::make_unique<ir::ParameterNode>(generated, myType);
   }
   //'name: str | None = None' becomes '= std::nullopt', which is what a python default
   //of None means once the parameter is a std::optional. Recognised here so that
   //codegen prints an expression it already knows rather than a None it does not
   std::unique_ptr<ir::ExpressionNode> lowered = dynamic_cast<const NoneExpr*>(myDefaultValue.get()) != nullptr
                                                  ? std::make_unique<ir::NameExpr>("std::nullopt", myType)
                                                  : myDefaultValue->cloneAsIr();
   return std::make_unique<ir::ParameterNode>(generated, myType, std::move(lowered));
}

namespace ir {
   const std::string& ParameterNode::getName() const {
      return myName;
   }
}

const ExpressionNode* ParameterNode::getDefaultValue() const {
   return myDefaultValue.get();
}

const yy::location& ParameterNode::getLocation() const {
   return myLocation;
}

const std::string& ParameterNode::getName() const {
   return myName;
}

namespace ir {
   const Type& ParameterNode::getType() const {
      return myType;
   }

   bool ParameterNode::isChangedInPlace() const {
      return myIsChangedInPlace;
   }

   void ParameterNode::setChangedInPlace() {
      myIsChangedInPlace = true;
   }

   bool ParameterNode::isReadOnlyByAsserts() const {
      return myIsReadOnlyByAsserts;
   }

   void ParameterNode::setReadOnlyByAsserts() {
      myIsReadOnlyByAsserts = true;
   }
}

const Type& ParameterNode::getType() const {
   return myType;
}
