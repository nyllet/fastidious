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

#include "ast/unpacking_assignment.hpp"
#include "ast/expression_list.hpp"
#include "ast/expression_node.hpp"
#include "ast/name_expr.hpp"
#include "ast/tuple_expr.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "parser.patched.hpp"
#include "semantic_validator.hpp"
#include "symbol.hpp"
#include "symbol_table.hpp"
#include "type_inference_visitor.hpp"
#include <algorithm>
#include <iterator>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

UnpackingAssignment::UnpackingAssignment(yy::parser* const parser, SymbolTable* const scope, const yy::location& loc,
                                         std::vector<UnpackedName> targets, std::unique_ptr<ExpressionNode> value)
   : StatementNode(loc), myScope(scope), myTargets(std::move(targets)), myValue(std::move(value)) {
   for (const UnpackedName& target : myTargets) {
      if (scope->lookup_or_insert(target.location, target.name) == nullptr) {
         parser->error(target.location, "failed to insert " + target.name + " into symbol table");
      }
   }
}

void UnpackingAssignment::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void UnpackingAssignment::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

std::unique_ptr<ir::StatementNode> UnpackingAssignment::cloneAsIr() const {
   std::vector<std::string> names(myTargets.size());
   std::ranges::transform(myTargets, names.begin(), &UnpackedName::name);
   if (isSwap()) {
      return std::make_unique<ir::UnpackingAssignment>(std::move(names), nullptr, ir::Unpacking::Swap);
   }
   const ir::Unpacking how = declares(myTargets.front()) ? ir::Unpacking::Declare : ir::Unpacking::Tie;
   return std::make_unique<ir::UnpackingAssignment>(std::move(names), myValue->cloneAsIr(), how);
}

const std::vector<UnpackedName>& UnpackingAssignment::getTargets() const {
   return myTargets;
}

const ExpressionNode* UnpackingAssignment::getValue() const {
   return myValue.get();
}

bool UnpackingAssignment::declares(const UnpackedName& target) const {
   const Symbol* const symbol = myScope->lookup(target.name);
   return symbol != nullptr && symbol->getFirstLocation().begin.line == target.location.begin.line;
}

bool UnpackingAssignment::isSwap() const {
   const auto* const tuple = dynamic_cast<const TupleExpr*>(myValue.get());
   if (myTargets.size() != 2 || tuple == nullptr || std::ranges::distance(*tuple->getElements()) != 2
       || declares(myTargets.front())) {
      return false;
   }
   const auto named = [](const std::unique_ptr<ExpressionNode>& element, const UnpackedName& target) {
      const auto* const name = dynamic_cast<const NameExpr*>(element.get());
      return name != nullptr && name->getSubscript() == nullptr && name->getName() == target.name;
   };
   const auto first = tuple->getElements()->begin();
   return named(*first, myTargets.back()) && named(*std::next(first), myTargets.front());
}

namespace ir {
   UnpackingAssignment::UnpackingAssignment(std::vector<std::string> names, std::unique_ptr<ExpressionNode> value,
                                            Unpacking how)
      : myNames(std::move(names)), myValue(std::move(value)), myHow(how) {
   }

   Unpacking UnpackingAssignment::getHow() const {
      return myHow;
   }

   void UnpackingAssignment::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }

   const std::vector<std::string>& UnpackingAssignment::getNames() const {
      return myNames;
   }

   const ExpressionNode* UnpackingAssignment::getValue() const {
      return myValue.get();
   }

   std::set<std::string> UnpackingAssignment::getSourceIncludes() const {
      std::set<std::string> includes = myValue == nullptr ? std::set<std::string>() : myValue->getSourceIncludes();
      if (myHow == Unpacking::Tie) {
         includes.insert("<tuple>");
      } else if (myHow == Unpacking::Swap) {
         includes.insert("<utility>");
      }
      return includes;
   }

   bool UnpackingAssignment::isUsingCommandLineArguments() const {
      return myValue != nullptr && myValue->isUsingCommandLineArguments();
   }
}
