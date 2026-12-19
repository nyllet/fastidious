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
#include "symbol_table.hpp"

namespace ir {

   class NameExpr : public ExpressionNode {
   public:
      NameExpr(std::string name, const Type& type);
      NameExpr(std::string name, const Type& type, std::unique_ptr<ExpressionNode> subscript);
      void accept(CodeGeneratingVisitor*) const override;
      const std::string& getName() const;
      std::set<std::string> getSourceIncludes() const override;
      const ExpressionNode* getSubscript() const;
      Type getType() const override;
      bool isUsingCommandLineArguments() const override;
      /**
       * The runtime header this name lives in, for a name lowering invented rather
       * than read - fastidious::sorted and friends. Carrying it on the node is what
       * keeps the include and the name from drifting apart: whoever writes the one
       * writes the other, in the same place.
       */
      void setRuntimeHeader(std::string header);
      /**
       * Whether writing through this subscript creates the entry when there is none,
       * which is what python's 'd[k] = v' does and what at() refuses to do. Decided
       * while lowering, the ir carrying no symbol table to ask afterwards.
       */
      void setSubscriptCreates();
      bool subscriptCreates() const;
      void setUsesCommandLineArguments();

   private:
      std::string myName;
      std::unique_ptr<ExpressionNode> mySubscription;
      Type myType;
      std::string myRuntimeHeader;
      bool mySubscriptCreates {false};
      bool myUsesCommandLineArguments {false};
   };

}

/** An index written out in full, '2' or '-1', or nothing where it is anything else. */
std::optional<long long> writtenOutIndex(const ExpressionNode* index);

/**
 * The element of a tuple of that width a written-out index names, counting from the end
 * for a negative one as python does. Nothing where it names none.
 */
std::optional<std::size_t> tuplePositionOf(const ExpressionNode* index, std::size_t width);

class NameExpr : public ExpressionNode {
public:
   NameExpr(const yy::location&, const SymbolTable*, const std::string&);
   NameExpr(const yy::location&, const SymbolTable*, const std::string&, std::unique_ptr<ExpressionNode>);
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::ExpressionNode> cloneAsIr() const override;
   const std::string& getName() const;
   const Symbol* getSymbol() const;
   /**
    * Says this name is the attribute half of a member access, which keeps the name
    * the class declared - 'self.x' has to reach 'this->x'. Only the access knows it,
    * the name itself reading the same either way.
    */
   void markAsAttribute();
   bool isAttribute() const;
   const SymbolTable* getSymbolTable() const;
   const ExpressionNode* getSubscript() const;
   Type getType() const override;

private:
   bool isTheModuleName() const;

   const SymbolTable* mySymbolTable;
   bool myIsAttribute {false};
   std::string myName;
   std::unique_ptr<ExpressionNode> mySubscription;
};
