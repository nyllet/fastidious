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

#include "ast/expression_node.hpp"
#include "builtin_types.hpp"
#include "location.hh"
#include <memory>

class SymbolTable;
class ExpressionNode;

namespace ir {

   class ExpressionNode;

   class ParameterNode : public CppAbstractSyntaxNode {
   public:
      ParameterNode() = delete;
      ParameterNode(std::string name, const Type& type);
      ParameterNode(std::string name, const Type& type, std::unique_ptr<ExpressionNode> defaultValue);
      void accept(CodeGeneratingVisitor*) const override;
      /** What the caller gets when it leaves this one out, or nothing. */
      const ExpressionNode* getDefaultValue() const;
      const std::string& getName() const;
      const Type& getType() const;
      /**
       * Whether the body changes what this parameter names, which decides between a
       * const reference and a plain one. Decided while lowering, the ir having no
       * symbol table to ask.
       */
      bool isChangedInPlace() const;
      void setChangedInPlace();
      /** Whether only an assert() reads this parameter, so NDEBUG would leave it unused. */
      bool isReadOnlyByAsserts() const;
      void setReadOnlyByAsserts();

   private:
      std::string myName;
      Type myType;
      std::unique_ptr<ExpressionNode> myDefaultValue;
      bool myIsChangedInPlace {false};
      bool myIsReadOnlyByAsserts {false};
   };
}

/**
 * @brief One parameter of a function signature.
 *
 * **Deliberately not a FastidiousAbstractSyntaxNode.** Inheriting it purely for
 * getLocation() would cost two accept() overrides that nothing dispatches to - both
 * visitors read a parameter directly from
 * visit(FunctionDefNode), which is the only place that knows what the checks need.
 * A parameter is part of a signature rather than a statement or an expression, so it
 * carries its own location and is not visitable at all.
 */
class ParameterNode {
public:
   ParameterNode() = delete;   //a parameter always has a name and a place in the source
   ParameterNode(const yy::location&, std::string, const Type&);
   ParameterNode(const yy::location&, std::string, const Type&, std::unique_ptr<ExpressionNode>);
   ParameterNode(const yy::location&, std::string);
   std::unique_ptr<ir::ParameterNode> cloneAsIr(const SymbolTable* scope) const;
   /** The value a call may leave this parameter out for, or nullptr when it may not. */
   const ExpressionNode* getDefaultValue() const;
   const yy::location& getLocation() const;
   const std::string& getName() const;
   const Type& getType() const;

private:
   yy::location myLocation;
   std::string myName;
   Type myType;
   std::unique_ptr<ExpressionNode> myDefaultValue;
};
