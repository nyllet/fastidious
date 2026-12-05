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
#include "ast/expression_node.hpp"
#include "ast/statement_node.hpp"

namespace ir {

   /**
    * A call to python's print(). It only exists in the ir: the parser sees an
    * ordinary call, and lowering turns it into this so that code generation
    * does not have to recognise it.
    */
   class PrintStatement : public StatementNode {
   public:
      explicit PrintStatement(std::vector<std::unique_ptr<ExpressionNode>> expressions);
      void accept(CodeGeneratingVisitor*) const override;
      const std::vector<std::unique_ptr<ExpressionNode>>& getExpressions() const;
      std::set<std::string> getSourceIncludes() const override;
      bool isUsingCommandLineArguments() const override;

   private:
      std::vector<std::unique_ptr<ExpressionNode>> myExpressions;
   };

}
