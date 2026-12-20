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
#include <vector>
#include "ast/expression_node.hpp"
#include "ast/statement_node.hpp"
#include "location.hh"

class SymbolTable;

namespace yy {
   class parser;
}

namespace ir {

   /** Names declared together from the parts of one value: `auto [low, high] = bounds();` */
   class UnpackingAssignment : public StatementNode {
   public:
      UnpackingAssignment(std::vector<std::string> names, std::unique_ptr<ExpressionNode> value);
      void accept(CodeGeneratingVisitor*) const override;
      const std::vector<std::string>& getNames() const;
      const ExpressionNode* getValue() const;
      std::set<std::string> getSourceIncludes() const override;
      bool isUsingCommandLineArguments() const override;

   private:
      std::vector<std::string> myNames;
      std::unique_ptr<ExpressionNode> myValue;
   };

}

/** One name on the left of 'low, high = bounds()', where it was written. */
struct UnpackedName {
   std::string name;
   yy::location location;
};

/** python's 'low, high = bounds()', each name given one part of a tuple. */
class UnpackingAssignment : public StatementNode {
public:
   UnpackingAssignment(yy::parser* parser, SymbolTable* scope, const yy::location&, std::vector<UnpackedName> targets,
                       std::unique_ptr<ExpressionNode> value);
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::StatementNode> cloneAsIr() const override;
   const std::vector<UnpackedName>& getTargets() const;
   const ExpressionNode* getValue() const;
   /** Whether this is where the name is declared, rather than given a new value. */
   bool declares(const UnpackedName& target) const;

private:
   SymbolTable* myScope;
   std::vector<UnpackedName> myTargets;
   std::unique_ptr<ExpressionNode> myValue;
};
