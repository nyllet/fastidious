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
#include "ast/fastidious_abstract_syntax_node.hpp"
#include "ast/fstring_middle_node.hpp"

namespace ir {

   class FstringMiddleList : public CppAbstractSyntaxNode {
   public:
      void accept(CodeGeneratingVisitor*) const override;
      void append(std::unique_ptr<FstringMiddleNode>);
      const std::vector<std::unique_ptr<FstringMiddleNode>>& getMiddleNodes() const;
      std::set<std::string> getSourceIncludes() const override;
      bool isUsingCommandLineArguments() const;

   private:
      std::vector<std::unique_ptr<FstringMiddleNode>> myList;
   };

}

class FstringMiddleList : public FastidiousAbstractSyntaxNode {
public:
   FstringMiddleList() = default;
   FstringMiddleList(const yy::location&, std::unique_ptr<FstringMiddleNode>);
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   void append(std::unique_ptr<FstringMiddleNode>);
   auto begin() noexcept {
      return myList.begin();
   }
   auto end() noexcept {
      return myList.end();
   }
   const std::vector<std::unique_ptr<FstringMiddleNode>>& getMiddleNodes() const;

private:
   std::vector<std::unique_ptr<FstringMiddleNode>> myList;
};
