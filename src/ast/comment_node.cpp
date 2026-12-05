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

#include "ast/comment_node.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"
#include <memory>
#include <string>
#include <utility>

CommentNode::CommentNode(const yy::location& loc, const std::string& comment) : myComment(comment) {
   myLocation = loc;
}

namespace ir {
   CommentNode::CommentNode(std::string comment) : myComment(std::move(comment)) {
   }
}

namespace ir {
   void CommentNode::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void CommentNode::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void CommentNode::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

std::unique_ptr<ir::StatementNode> CommentNode::cloneAsIr() const {
   return std::make_unique<ir::CommentNode>(myComment);
}

namespace ir {
   const std::string& CommentNode::getComment() const {
      return myComment;
   }
}

const std::string& CommentNode::getComment() const {
   return myComment;
}

namespace ir {
   bool CommentNode::needsStatementTerminator() const {
      return false;
   }
}
