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

namespace ir {

   /** `container.at(index)`, of a container that is not a name of its own. */
   class SubscriptExpr : public ExpressionNode {
   public:
      SubscriptExpr(std::unique_ptr<ExpressionNode> container, std::unique_ptr<ExpressionNode> index, Type type);
      void accept(CodeGeneratingVisitor*) const override;
      const ExpressionNode* getContainer() const;
      const ExpressionNode* getIndex() const;
      std::set<std::string> getSourceIncludes() const override;
      Type getType() const override;
      bool isUsingCommandLineArguments() const override;
      void setSubscriptCreates();
      bool subscriptCreates() const;

   private:
      std::unique_ptr<ExpressionNode> myContainer;
      std::unique_ptr<ExpressionNode> myIndex;
      Type myType;
      bool myCreates {false};
   };

}

/**
 * @brief A subscript of anything but a name or an attribute: a literal, a call, or
 * another subscript, as in `"abc"[i]`, `line.split()[0]` and `grid[1][0]`.
 *
 * A subscripted name holds its own index instead, which is what everything asking
 * about one reads.
 */
class SubscriptExpr : public ExpressionNode {
public:
   SubscriptExpr(const yy::location&, std::unique_ptr<ExpressionNode> container, std::unique_ptr<ExpressionNode> index);
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::ExpressionNode> cloneAsIr() const override;
   const ExpressionNode* getContainer() const;
   const ExpressionNode* getIndex() const;
   Type getType() const override;
   /** The name or attribute the subscripts are taken of, or nullptr where it is a value with no name. */
   const ExpressionNode* namedContainer() const;

private:
   std::unique_ptr<ExpressionNode> myContainer;
   std::unique_ptr<ExpressionNode> myIndex;
};
