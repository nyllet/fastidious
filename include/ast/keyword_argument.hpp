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
#include <string>
#include "ast/expression_node.hpp"

class KeywordArgument : public ExpressionNode {
public:
   KeywordArgument(const yy::location&, std::string, std::unique_ptr<ExpressionNode>);
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::ExpressionNode> cloneAsIr() const override;
   const ExpressionNode* getExpression() const;
   //the name in 'f(key=1)', which is the one thing distinguishing a keyword argument
   //from a positional one. Taking it in the constructor and not keeping it would lose
   //that silently
   const std::string& getKeyword() const;
   Type getType() const override;

private:
   std::string myKeyword;
   std::unique_ptr<ExpressionNode> myExpression;
};
