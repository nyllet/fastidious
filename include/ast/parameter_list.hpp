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
#include <vector>
#include "ast/parameter_node.hpp"

class SymbolTable;

namespace ir {

   class ParameterList : public CppAbstractSyntaxNode {
   public:
      void accept(CodeGeneratingVisitor*) const override;
      void append(std::unique_ptr<ParameterNode>);
      const std::vector<std::unique_ptr<ParameterNode>>& getParameters() const;

   private:
      std::vector<std::unique_ptr<ParameterNode>> myParameters;
   };
}

/**
 * @brief The parameters of a function signature, in order.
 *
 * **Deliberately not a FastidiousAbstractSyntaxNode**, for the same reason as
 * ParameterNode - nothing ever visits one, both passes reading the parameters
 * directly from visit(FunctionDefNode).
 */
class ParameterList {
public:
   ParameterList() = default;
   explicit ParameterList(std::unique_ptr<ParameterNode>);
   void append(std::unique_ptr<ParameterNode>);
   std::unique_ptr<ir::ParameterList> cloneAsIr(bool dropSelfParameter, const SymbolTable* scope) const;

   const std::vector<std::unique_ptr<ParameterNode>>& getParameters() const;
   bool isEmpty() const;

private:
   std::vector<std::unique_ptr<ParameterNode>> myParameters;
};
