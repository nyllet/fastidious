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

#include "ast/fastidious_abstract_syntax_node.hpp"
#include "code_generating_visitor.hpp"
#include <memory>
#include <string>
#include <utility>

namespace ir {

   OutputFile::OutputFile(std::string filePath, std::unique_ptr<CppAbstractSyntaxNode> content)
      : myFilePath(std::move(filePath)), myContent(std::move(content)) {
   }

   void OutputFile::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }

   const CppAbstractSyntaxNode* OutputFile::getContent() const {
      return myContent.get();
   }

   const std::string& OutputFile::getFilePath() const {
      return myFilePath;
   }

}
