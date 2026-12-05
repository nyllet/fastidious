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

#include <cassert>
#include "ast/fastidious_abstract_syntax_node.hpp"
#include "ast/statement_node.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include <utility>

StatementNode::StatementNode() : myComment("") {};

StatementNode::StatementNode(const yy::location& loc) : FastidiousAbstractSyntaxNode(loc), myComment("") {};

void StatementNode::add_comment(std::string com) {
   myComment = std::move(com);
}

namespace ir {
   const std::string& StatementNode::getComment() const {
      return myComment;
   }
}

const std::string& StatementNode::getComment() const {
   return myComment;
}

namespace ir {
   bool StatementNode::isUsingCommandLineArguments() const {
      return false;
   }
}

namespace ir {
   bool StatementNode::needsStatementTerminator() const {
      return true;
   }
}

namespace ir {
   void StatementNode::setComment(std::string comment) {
      myComment = std::move(comment);
   }
}
