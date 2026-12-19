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

#include "ast/unary_expr.hpp"
#include "ast/binary_expr.hpp"
#include "ast/expression_node.hpp"
#include "ast/number_expr.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>

UnaryExpr::UnaryExpr(const yy::location& loc, UnaryOperation op, std::unique_ptr<ExpressionNode> en)
   : ExpressionNode(loc), myExpression(std::move(en)), myOperation(op) {
}

namespace ir {
   //cppcheck 2.22 reports uninitMemberVar here although the initialiser list below is
   //complete. It is a false positive from this file declaring **two classes of the same
   //name** - the ir:: one and the python-facing one, which is this project's design -
   //and it confuses cppcheck's symbol database. 2.21 did not report it and the sources
   //had not changed; reproduced in 25 lines of code owing nothing to fastidious, two
   //same-named classes in different namespaces with both constructors complete.
   //
   //**The suppression is broader than the bug.** cppcheck 2.22 ignores symbolName= for
   //this check - measured - so there is no way to silence the false positive without
   //also silencing a member this constructor really did forget. What still covers that
   //is valgrind, which tools/pre-commit.sh runs over every transpile: an indeterminate
   //read is undefined behaviour and memcheck reports it. Remove this when cppcheck is
   //fixed, and check the warning really has gone rather than assuming.
   // cppcheck-suppress uninitMemberVar
   UnaryExpr::UnaryExpr(UnaryOperation op, std::unique_ptr<ExpressionNode> expr)
      : myExpression(std::move(expr)), myOperation(op) {
   }
}

namespace ir {
   void UnaryExpr::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void UnaryExpr::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void UnaryExpr::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

namespace ir {
   const ExpressionNode* UnaryExpr::getExpression() const {
      return myExpression.get();
   }
}

const ExpressionNode* UnaryExpr::getExpression() const {
   return myExpression.get();
}

namespace ir {
   UnaryOperation UnaryExpr::getOperation() const {
      return myOperation;
   }
}

UnaryOperation UnaryExpr::getOperation() const {
   return myOperation;
}

namespace ir {
   std::set<std::string> UnaryExpr::getSourceIncludes() const {
      return myExpression->getSourceIncludes();
   }
}

std::unique_ptr<ir::ExpressionNode> UnaryExpr::cloneAsIr() const {
   const auto* const binary = dynamic_cast<const BinaryExpr*>(myExpression.get());
   const bool combined = binary != nullptr && isBooleanOperation(binary->getOperation());
   const Type tested = myExpression->getType();
   const bool optionalCanBeFalse = tested.is(BuiltinType::Optional) && canBeFalseWhilePresent(tested);
   if (myOperation == UnaryOperation::Not && (combined || optionalCanBeFalse)) {
      //'not (a or b)' negates the truth of the two, never an emptiness test of one, and
      //'not text' for an optional asks about what it holds as well as whether it holds it
      return std::make_unique<ir::UnaryExpr>(myOperation, cloneAsIrCondition(*myExpression));
   }
   if (myOperation == UnaryOperation::Not && needsEmptinessTest(myExpression->getType())) {
      //'not text' asks whether it is empty, which is the whole of what python means.
      //Recognising it here rather than in codegen is what lets codegen print a plain
      //'!' for every other operand
      return cloneAsIrEmptinessTest(*myExpression);
   }
   //'not n' asks whether a number is zero, which is what python means by it and what
   //c++ says in those words. A bool is left to '!', already being the question. The
   //shape also keeps arithmetic out of a boolean context, where '!(a * b)' reads to a
   //c++ compiler as a likely mistake for '!(a && b)'
   const Type operand = myExpression->getType();
   if (myOperation == UnaryOperation::Not && (operand.is(BuiltinType::Int) || operand.is(BuiltinType::Float))) {
      return std::make_unique<ir::BinaryExpr>(
         myExpression->cloneAsIr(), BinaryOperation::EqEqual,
         std::make_unique<ir::NumberExpr>(std::variant<double, int, long long> {0}));
   }
   return std::make_unique<ir::UnaryExpr>(myOperation, myExpression->cloneAsIr());
}

Type UnaryExpr::getType() const {
   switch (myOperation) {
      case UnaryOperation::Invert:
         return BuiltinType::Int;   //'~' inverts the bits of an int, a bool's included
      case UnaryOperation::Minus: {
         //the operand is unwrapped to be negated at all, so what comes back is what it
         //held
         const Type held = myExpression->getType();
         const Type negated = held.is(BuiltinType::Optional) ? held.getValueType() : held;
         //python answers -1 for '-True', an int rather than a bool, and so must this:
         //a container built from one would otherwise be told it holds bools and refuse
         //to narrow the -1 into them
         return negated.is(BuiltinType::Bool) ? Type(BuiltinType::Int) : negated;
      }
      case UnaryOperation::Not:
         return BuiltinType::Bool;
   }
   throw std::logic_error("not yet implemented");
}

namespace ir {
   Type UnaryExpr::getType() const {
      switch (myOperation) {
         case UnaryOperation::Invert:
            return BuiltinType::Int;
         case UnaryOperation::Minus: {
            //the operand is unwrapped to be negated at all, so what comes back is what
            //it held
            const Type held = myExpression->getType();
            const Type negated = held.is(BuiltinType::Optional) ? held.getValueType() : held;
            //as on the python side: '-flag' is a number rather than a bool, and this
            //is the answer codegen spells a container's element type from
            return negated.is(BuiltinType::Bool) ? Type(BuiltinType::Int) : negated;
         }
         case UnaryOperation::Not:
            return BuiltinType::Bool;
      }
      throw std::logic_error("not yet implemented");
   }
}

namespace ir {
   bool UnaryExpr::isUsingCommandLineArguments() const {
      return myExpression->isUsingCommandLineArguments();
   }
}
