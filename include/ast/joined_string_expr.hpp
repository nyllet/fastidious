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
#include "ast/fstring_middle_list.hpp"

namespace ir {

   class JoinedStringExpr : public ExpressionNode {
   public:
      JoinedStringExpr() = default;
      void accept(CodeGeneratingVisitor*) const override;
      void append(std::unique_ptr<FstringMiddleNode>);
      const FstringMiddleList* getMiddleList() const;
      std::set<std::string> getSourceIncludes() const override;
      bool isUsingCommandLineArguments() const override;
      Type getType() const override;

   private:
      std::unique_ptr<FstringMiddleList> myMiddleList {std::make_unique<FstringMiddleList>()};
   };
}

class JoinedStringExpr : public ExpressionNode {
public:
   JoinedStringExpr() = delete;   //every expression comes from somewhere in the source
   JoinedStringExpr(const yy::location&, std::unique_ptr<FstringMiddleList>);
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::ExpressionNode> cloneAsIr() const override;
   /** Lowered for a print, which writes each piece to the stream rather than joining them. */
   std::unique_ptr<ir::ExpressionNode> cloneAsIrStreamed() const;
   const FstringMiddleList* getMiddleList() const;
   Type getType() const override;

private:
   std::unique_ptr<FstringMiddleList> myMiddleList;
};
