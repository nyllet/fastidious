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

#include <algorithm>
#include "ast/argument_list_node.hpp"
#include "ast/expression_node.hpp"
#include "ast/fastidious_abstract_syntax_node.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

ArgumentListNode::ArgumentListNode(const yy::location& loc, std::unique_ptr<ExpressionNode> en)
   : FastidiousAbstractSyntaxNode(loc) {
   myArguments.push_back(std::move(en));
}

namespace ir {
   void ArgumentListNode::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void ArgumentListNode::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void ArgumentListNode::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

namespace ir {
   void ArgumentListNode::append(std::unique_ptr<ExpressionNode> en) {
      myArguments.push_back(std::move(en));
   }
}

void ArgumentListNode::append(std::unique_ptr<ExpressionNode> en) {
   myArguments.push_back(std::move(en));
}

std::unique_ptr<ir::ArgumentListNode> ArgumentListNode::cloneAsIr() const {
   std::unique_ptr<ir::ArgumentListNode> res = std::make_unique<ir::ArgumentListNode>();
   for (const auto& i : myArguments) {
      res->append(i->cloneAsIr());
   }
   return res;
}

const std::vector<std::unique_ptr<ExpressionNode>>& ArgumentListNode::getArguments() const {
   return myArguments;
}

namespace ir {
   const std::vector<std::unique_ptr<ExpressionNode>>& ArgumentListNode::getArguments() const {
      return myArguments;
   }
}

namespace ir {
   std::set<std::string> ArgumentListNode::getSourceIncludes() const {
      std::set<std::string> retval {};
      for (const auto& i : myArguments) {
         std::set<std::string> tmp = i->getSourceIncludes();
         retval.insert(tmp.begin(), tmp.end());
      }
      return retval;
   }
}

namespace ir {
   bool ArgumentListNode::isUsingCommandLineArguments() const {
      return std::ranges::any_of(myArguments, [](const auto& i) { return i->isUsingCommandLineArguments(); });
   }
}
