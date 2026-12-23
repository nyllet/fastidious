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

#include "ast/fstring_middle_list.hpp"
#include "ast/fastidious_abstract_syntax_node.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"
#include <algorithm>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

FstringMiddleList::FstringMiddleList(const yy::location& loc, std::unique_ptr<FstringMiddleNode> fmn)
   : FastidiousAbstractSyntaxNode(loc), myList(std::vector<std::unique_ptr<FstringMiddleNode>>()) {
   if (fmn != nullptr) {
      myList.push_back(std::move(fmn));
   }
}

namespace ir {
   void FstringMiddleList::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void FstringMiddleList::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void FstringMiddleList::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

namespace ir {
   void FstringMiddleList::append(std::unique_ptr<FstringMiddleNode> fmn) {
      if (fmn == nullptr) {
         return;
      }
      //two pieces of text side by side are two char arrays, which c++ cannot add
      if (fmn->getExpression() == nullptr && !myList.empty() && myList.back()->getExpression() == nullptr) {
         myList.back()->appendText(fmn->getString());
         return;
      }
      myList.push_back(std::move(fmn));
   }
}

void FstringMiddleList::append(std::unique_ptr<FstringMiddleNode> fmn) {
   if (fmn != nullptr) {
      myList.push_back(std::move(fmn));
   }
}

namespace ir {
   const std::vector<std::unique_ptr<FstringMiddleNode>>& FstringMiddleList::getMiddleNodes() const {
      return myList;
   }
}

const std::vector<std::unique_ptr<FstringMiddleNode>>& FstringMiddleList::getMiddleNodes() const {
   return myList;
}

namespace ir {
   std::set<std::string> FstringMiddleList::getSourceIncludes() const {
      std::set<std::string> retVal;
      for (const auto& i : myList) {
         std::set<std::string> iset = i->getSourceIncludes();
         retVal.insert(iset.begin(), iset.end());
      }
      return retVal;
   }

   bool FstringMiddleList::isUsingCommandLineArguments() const {
      return std::ranges::any_of(myList, [](const auto& node) { return node->isUsingCommandLineArguments(); });
   }
}
