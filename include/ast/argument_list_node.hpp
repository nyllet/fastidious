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

#include <vector>
#include "ast/fastidious_abstract_syntax_node.hpp"
#include "ast/expression_node.hpp"
#include "ast/keyword_argument.hpp"

namespace ir {

   class ArgumentListNode : public CppAbstractSyntaxNode {
   public:
      ArgumentListNode() = default; // empty argument list
      void accept(CodeGeneratingVisitor*) const override;
      void append(std::unique_ptr<ir::ExpressionNode>);
      const std::vector<std::unique_ptr<ExpressionNode>>& getArguments() const;
      std::set<std::string> getSourceIncludes() const override;
      bool isUsingCommandLineArguments() const;

   private:
      std::vector<std::unique_ptr<ExpressionNode>> myArguments;
   };

}

class ArgumentListNode : public FastidiousAbstractSyntaxNode {
public:
   ArgumentListNode() = default; // empty argument list
   ArgumentListNode(const yy::location&, std::unique_ptr<ExpressionNode>);
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   void append(std::unique_ptr<ExpressionNode>);
   std::unique_ptr<ir::ArgumentListNode> cloneAsIr() const;
   const std::vector<std::unique_ptr<ExpressionNode>>& getArguments() const;

private:
   std::vector<std::unique_ptr<ExpressionNode>> myArguments;
};
