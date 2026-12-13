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

#include "ast/positional_argument.hpp"
#include "ast/expression_node.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"
#include <memory>
#include <utility>

PositionalArgument::PositionalArgument(const yy::location& loc, std::unique_ptr<ExpressionNode> en)
   : ExpressionNode(loc), myArg(std::move(en)) {
}

void PositionalArgument::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void PositionalArgument::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

const ExpressionNode* PositionalArgument::getArgument() const {
   return myArg.get();
}

std::unique_ptr<ir::ExpressionNode> PositionalArgument::cloneAsIr() const {
   //being positional is a fact about python's call syntax, and one the argument list
   //has already used: SemanticValidator counts positions to check a keyword argument
   //against them. c++ has only positions, so there is nothing left to record and the
   //value is lowered on its own. An ir wrapper had to forward every question to the
   //expression it held - and the one it wrote by hand for
   //isUsingCommandLineArguments() interrogated the ir tree with dynamic_casts to
   //arrive at exactly what the plain virtual call already answered
   return isACharacter(*myArg) ? loweredAsAString(*myArg) : myArg->cloneAsIr();
}

Type PositionalArgument::getType() const {
   return myArg->getType();
}
