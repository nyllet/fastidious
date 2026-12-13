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

#include "ast/keyword_argument.hpp"
#include "ast/expression_node.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"
#include <memory>
#include <string>
#include <utility>

KeywordArgument::KeywordArgument(const yy::location& loc, std::string keyword, std::unique_ptr<ExpressionNode> en)
   : ExpressionNode(loc), myKeyword(std::move(keyword)), myExpression(std::move(en)) {
}

const ExpressionNode* KeywordArgument::getExpression() const {
   return myExpression.get();
}

const std::string& KeywordArgument::getKeyword() const {
   return myKeyword;
}

void KeywordArgument::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void KeywordArgument::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

std::unique_ptr<ir::ExpressionNode> KeywordArgument::cloneAsIr() const {
   //the keyword does not survive lowering, and should not: c++ has no keyword
   //arguments, so codegen wrote only the value anyway. SemanticValidator has already
   //checked that the keyword names the parameter it stands in front of, which is what
   //makes dropping it safe - and dropping it HERE rather than in codegen means the
   //value answers every later question itself. An ir wrapper had to forward each one,
   //and forgot isUsingCommandLineArguments(): 'f(n=len(sys.argv))' generated 'f(argc)'
   //in a main() that never declared argc
   return isACharacter(*myExpression) ? loweredAsAString(*myExpression) : myExpression->cloneAsIr();
}

Type KeywordArgument::getType() const {
   return myExpression->getType();
}
