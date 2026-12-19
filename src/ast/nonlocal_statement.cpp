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

#include "ast/nonlocal_statement.hpp"
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include "ast/comment_node.hpp"
#include "ast/statement_node.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"

NonlocalStatement::NonlocalStatement(const yy::location& loc, std::vector<std::string> names)
   : StatementNode(loc), myNames(std::move(names)) {
}

void NonlocalStatement::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void NonlocalStatement::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

//the lambda already captures by reference, which is what 'nonlocal' asks for, so only
//a comment on the line is left to write
std::unique_ptr<ir::StatementNode> NonlocalStatement::cloneAsIr() const {
   return std::make_unique<ir::CommentNode>(getComment());
}

const std::vector<std::string>& NonlocalStatement::getNames() const {
   return myNames;
}
