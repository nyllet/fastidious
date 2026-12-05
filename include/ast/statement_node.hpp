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
#include "ast/fastidious_abstract_syntax_node.hpp"

namespace ir {

   class StatementNode : public CppAbstractSyntaxNode {
   public:
      StatementNode() = default;
      void accept(CodeGeneratingVisitor*) const override = 0;
      virtual const std::string& getComment() const;
      virtual bool isUsingCommandLineArguments() const;
      void setComment(std::string);
      //a statement that ends in a block needs no ';' after it
      virtual bool needsStatementTerminator() const;

   private:
      std::string myComment;
   };

}

class StatementNode : public FastidiousAbstractSyntaxNode {
public:
   StatementNode();
   explicit StatementNode(const yy::location& loc);
   StatementNode(const StatementNode&) = delete;
   StatementNode(StatementNode&&) noexcept = default;
   StatementNode& operator=(const StatementNode&) = delete;
   StatementNode& operator=(StatementNode&&) noexcept = default;  // Move assignment
   virtual ~StatementNode() override = default;

   void accept(SemanticValidator*) const override = 0;
   void accept(TypeInferenceVisitor*) const override = 0;
   virtual void add_comment(std::string);
   virtual std::unique_ptr<ir::StatementNode> cloneAsIr() const = 0;
   virtual const std::string& getComment() const;

private:
   std::string myComment;
};
