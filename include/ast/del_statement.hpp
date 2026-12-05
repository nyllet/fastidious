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
#include "ast/expression_node.hpp"
#include "ast/statement_node.hpp"
#include "location.hh"

namespace ir {

   /**
    * Removing an entry from a dict, which c++ spells d.erase(key).
    */
   class DelStatement : public StatementNode {
   public:
      DelStatement(std::unique_ptr<ir::ExpressionNode> container, std::unique_ptr<ir::ExpressionNode> key);
      void accept(CodeGeneratingVisitor*) const override;
      const ExpressionNode* getContainer() const;
      const ExpressionNode* getKey() const;
      std::set<std::string> getSourceIncludes() const override;
      bool isUsingCommandLineArguments() const override;

   private:
      std::unique_ptr<ir::ExpressionNode> myContainer;
      std::unique_ptr<ir::ExpressionNode> myKey;
   };

}

/**
 * python's 'del d[key]'. Only a dict subscript is accepted; see SemanticValidator.
 */
class DelStatement : public StatementNode {
public:
   DelStatement(const yy::location&, std::unique_ptr<ExpressionNode>);
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::StatementNode> cloneAsIr() const override;
   /** The whole 'd[key]' as written, which is a NameExpr carrying a subscript. */
   const ExpressionNode* getTarget() const;

private:
   std::unique_ptr<ExpressionNode> myTarget;
};
