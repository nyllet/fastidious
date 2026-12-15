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

#include "ast/parameter_list.hpp"
#include "ast/fastidious_abstract_syntax_node.hpp"
#include "ast/parameter_node.hpp"
#include "code_generating_visitor.hpp"
#include "symbol.hpp"
#include "symbol_table.hpp"
#include <memory>

#include <utility>
#include <vector>

ParameterList::ParameterList(std::unique_ptr<ParameterNode> pn) {
   myParameters.push_back(std::move(pn));
}

namespace ir {
   void ParameterList::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

namespace ir {
   void ParameterList::append(std::unique_ptr<ParameterNode> pn) {
      myParameters.push_back(std::move(pn));
   }
}

void ParameterList::append(std::unique_ptr<ParameterNode> pn) {
   myParameters.push_back(std::move(pn));
}

std::unique_ptr<ir::ParameterList> ParameterList::cloneAsIr(bool dropSelfParameter, const SymbolTable* scope) const {
   std::unique_ptr<ir::ParameterList> res = std::make_unique<ir::ParameterList>();
   bool isFirst = true;
   for (const auto& i : myParameters) {
      //'self' is implicit in c++, the member function is already bound to an object
      const bool isSelf = isFirst && dropSelfParameter && i->getName() == "self";
      isFirst = false;
      if (isSelf) {
         continue;
      }
      std::unique_ptr<ir::ParameterNode> lowered = i->cloneAsIr(scope);
      //whether the body changes the container is the symbol's to answer: a parameter
      //and a local live in one table, and the ir carries no table at all
      const Symbol* const symbol = scope == nullptr ? nullptr : scope->lookupInThisScope(i->getName());
      if (symbol != nullptr && symbol->isChangedInPlace()) {
         lowered->setChangedInPlace();
      }
      if (symbol != nullptr && symbol->isReadOnlyByAsserts()) {
         lowered->setReadOnlyByAsserts();
      }
      res->append(std::move(lowered));
   }
   return res;
}

namespace ir {
   const std::vector<std::unique_ptr<ParameterNode>>& ParameterList::getParameters() const {
      return myParameters;
   }
}

const std::vector<std::unique_ptr<ParameterNode>>& ParameterList::getParameters() const {
   return myParameters;
}

bool ParameterList::isEmpty() const {
   return myParameters.empty();
}
