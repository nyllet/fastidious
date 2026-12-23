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

#include "ast/expression_node.hpp"
#include "ast/argument_list_node.hpp"
#include "ast/call_expr.hpp"
#include "ast/fastidious_abstract_syntax_node.hpp"
#include "ast/member_access_expr.hpp"
#include "ast/string_expr.hpp"
#include "ast/subscript_expr.hpp"
#include "ast/binary_expr.hpp"
#include "ast/bool_expr.hpp"
#include "ast/name_expr.hpp"
#include "ast/number_expr.hpp"
#include "ast/unary_expr.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "python_exceptions.hpp"
#include "symbol.hpp"
#include "symbol_table.hpp"
#include "location.hh"
#include <cmath>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>

namespace ir {
   bool ExpressionNode::isUsingCommandLineArguments() const {
      return false;
   }
}

//every special member is defined here rather than in the header, which keeps that a
//list of declarations - and keeps the coverage figures about code that was written
//rather than about a constructor the compiler wrote
namespace ir {
   ExpressionNode::ExpressionNode() = default;
}

ExpressionNode::ExpressionNode(const yy::location& loc) : FastidiousAbstractSyntaxNode(loc) {
}

//key functions, so the vtables live here rather than in every translation unit
namespace ir {
   ExpressionNode::~ExpressionNode() = default;
}

ExpressionNode::~ExpressionNode() = default;

NameExpr* ExpressionNode::nameAwaitingASubscript() {
   return nullptr;
}

bool ExpressionNode::isBracketed() const {
   return myIsBracketed;
}

void ExpressionNode::markBracketed() {
   myIsBracketed = true;
}

bool needsEmptinessTest(const Type& type) {
   return type.is(BuiltinType::Str) || type.is(BuiltinType::List) || type.is(BuiltinType::Set)
       || type.is(BuiltinType::Dict);
}

/**
 * @brief Lowers an expression, giving a str literal the std::string the python means.
 *
 * A python str literal carries every str method and may stand anywhere a str may. A
 * c++ string literal is a `const char[]`, which has no members and converts to nothing
 * by itself - so wherever lowering builds c++ that asks something of a str, a literal
 * has to be made one first. A str held in a name already is one and is left alone,
 * wrapping it being a copy for nothing.
 */
bool isACharacter(const ExpressionNode& expression) {
   if (const auto* const subscript = dynamic_cast<const SubscriptExpr*>(&expression); subscript != nullptr) {
      return subscript->getContainer()->getType().is(BuiltinType::Str);
   }
   const auto* const named = dynamic_cast<const NameExpr*>(&expression);
   if (named == nullptr || named->getSymbol() == nullptr) {
      return false;
   }
   return named->getSubscript() == nullptr ? named->getSymbol()->holdsACharacter()
                                           : named->getSymbol()->getType().is(BuiltinType::Str);
}

namespace {
   /** 'std::string(1, c)', the str of one character python answers. */
   std::unique_ptr<ir::ExpressionNode> loweredCharacterAsAString(const ExpressionNode& character) {
      std::unique_ptr<ir::NameExpr> built = std::make_unique<ir::NameExpr>("std::string", BuiltinType::Str);
      built->setRuntimeHeader("<string>");
      std::unique_ptr<ir::ArgumentListNode> arguments = std::make_unique<ir::ArgumentListNode>();
      arguments->append(std::make_unique<ir::NumberExpr>(std::variant<double, int, long long> {1}));
      arguments->append(character.cloneAsIr());
      std::unique_ptr<ir::CallExpr> owned = std::make_unique<ir::CallExpr>(std::move(built), std::move(arguments));
      owned->setOwnsACopy();
      return owned;
   }
}

std::unique_ptr<ir::ExpressionNode> loweredAsAString(const ExpressionNode& expression) {
   if (isACharacter(expression)) {
      return loweredCharacterAsAString(expression);
   }
   //a literal is a const char[]; a constant str is a string_view. Neither is a
   //std::string by itself, and both become one the same way
   const bool isALiteral = dynamic_cast<const StringExpr*>(&expression) != nullptr;
   if (!isALiteral && !expression.getType().isAStringView()) {
      return expression.cloneAsIr();
   }
   std::unique_ptr<ir::NameExpr> wrapper = std::make_unique<ir::NameExpr>("std::string", BuiltinType::Str);
   wrapper->setRuntimeHeader("<string>");
   std::unique_ptr<ir::ArgumentListNode> held = std::make_unique<ir::ArgumentListNode>();
   held->append(expression.cloneAsIr());
   std::unique_ptr<ir::CallExpr> owned = std::make_unique<ir::CallExpr>(std::move(wrapper), std::move(held));
   //streaming one needs no copy: std::cout takes a view and a literal as they are
   owned->setOwnsACopy();
   return owned;
}

/**
 * @brief Lowers a str expression for a position that stores a std::string.
 *
 * A literal converts on its own wherever a std::string is built, so this is not the
 * same question as the one above: what will not convert is a **view**, std::string's
 * constructor from one being explicit. So a constant read into a variable, a return,
 * an argument, a container element or a sum has to be made to own its characters,
 * while one that is only looked at stays the view it was declared as.
 *
 * Every position that holds a std::string has to ask. Missing one is not visible
 * until somebody writes that shape, which is why they are written out together in
 * tests/regression/hello_worlds/constant_str_conversions.
 */
std::unique_ptr<ir::ExpressionNode> loweredAsAnOwnedString(const ExpressionNode& expression) {
   return expression.getType().isAStringView() || isACharacter(expression) ? loweredAsAString(expression)
                                                                           : expression.cloneAsIr();
}

std::unique_ptr<ir::ExpressionNode> loweredAsTheAnswer(const ExpressionNode& operand, const Type& answer) {
   if (operand.getType().is(BuiltinType::Optional) && !answer.is(BuiltinType::Optional)) {
      return cloneAsIrValueOf(operand);
   }
   return answer.is(BuiltinType::Str) ? loweredAsAnOwnedString(operand) : operand.cloneAsIr();
}

/**
 * @brief The value a declaration is given, lowered for the type it declares.
 *
 * A variable owns its characters, a view not converting to a std::string by itself. A
 * constant declared as a view is the exception and the whole of it: there is nothing to
 * own, and owning would make the declaration a std::string again. Both the places that
 * declare something - an assignment and a class attribute - ask here, so the two cannot
 * answer differently.
 */
std::unique_ptr<ir::ExpressionNode> loweredForDeclaration(const ExpressionNode& value, const Type& declared) {
   return declared.isAStringView() ? value.cloneAsIr() : loweredAsAnOwnedString(value);
}

namespace {
   /** `<receiver>.<method>()`, a call taking nothing. */
   std::unique_ptr<ir::ExpressionNode> calledOn(std::unique_ptr<ir::ExpressionNode> receiver, const std::string& method,
                                                const Type& answer) {
      std::unique_ptr<ir::ExpressionNode> asked = std::make_unique<ir::MemberAccessExpr>(
         std::move(receiver), std::make_unique<ir::NameExpr>(method, answer), answer);
      return std::make_unique<ir::CallExpr>(std::move(asked), std::make_unique<ir::ArgumentListNode>());
   }
}

std::unique_ptr<ir::ExpressionNode> loweredAsMessage(const ExpressionNode& expression, bool owned) {
   const auto* const named = dynamic_cast<const NameExpr*>(&expression);
   const Type held = expression.getType();
   const SymbolTable* const caught = named == nullptr || !held.is(BuiltinType::Instance)
                                      ? nullptr
                                      : named->getSymbolTable()->findClass(held.getClassName());
   const bool pythonsOwn
      = named != nullptr && held.is(BuiltinType::Instance) && python_exceptions::isUnderstood(held.getClassName());
   if ((caught == nullptr || !caught->derivesFromException()) && !pythonsOwn) {
      return nullptr;
   }
   std::unique_ptr<ir::ExpressionNode> message = calledOn(expression.cloneAsIr(), "what", BuiltinType::Str);
   if (!owned) {
      return message;
   }
   std::unique_ptr<ir::NameExpr> wrapper = std::make_unique<ir::NameExpr>("std::string", BuiltinType::Str);
   wrapper->setRuntimeHeader("<string>");
   std::unique_ptr<ir::ArgumentListNode> arguments = std::make_unique<ir::ArgumentListNode>();
   arguments->append(std::move(message));
   std::unique_ptr<ir::CallExpr> copy = std::make_unique<ir::CallExpr>(std::move(wrapper), std::move(arguments));
   copy->setOwnsACopy();
   return copy;
}

std::unique_ptr<ir::ExpressionNode> cloneAsIrEmptinessTest(const ExpressionNode& expression) {
   //x.empty(), built the way len(x) -> x.size() is built: no new node type, just ir
   //that codegen already knows how to print
   return calledOn(loweredAsAString(expression), "empty", BuiltinType::Bool);
}

std::unique_ptr<ir::ExpressionNode> cloneAsIrValueOf(const ExpressionNode& optional) {
   return calledOn(optional.cloneAsIr(), "value", optional.getType().getValueType());
}

bool canBeFalseWhilePresent(const Type& optional) {
   const Type held = optional.getValueType();
   return needsEmptinessTest(held) || held.is(BuiltinType::Int) || held.is(BuiltinType::Float)
       || held.is(BuiltinType::Bool);
}

namespace {
   /**
    * What python's truth test asks of an optional: that it holds a value, and that the
    * value is itself true. `has_value()` alone answers the first half, so a `str | None`
    * holding "" would be true where python calls it false.
    */
   std::unique_ptr<ir::ExpressionNode> optionalTruthTest(const ExpressionNode& expression) {
      std::unique_ptr<ir::ExpressionNode> present = cloneAsIrPresenceTest(expression);
      if (!canBeFalseWhilePresent(expression.getType())) {
         return present;
      }
      const Type held = expression.getType().getValueType();
      std::unique_ptr<ir::ExpressionNode> value = cloneAsIrValueOf(expression);
      std::unique_ptr<ir::ExpressionNode> isTrue;
      if (needsEmptinessTest(held)) {
         isTrue = std::make_unique<ir::UnaryExpr>(UnaryOperation::Not,
                                                  calledOn(std::move(value), "empty", BuiltinType::Bool));
      } else if (held.is(BuiltinType::Bool)) {
         isTrue = std::move(value);
      } else {
         isTrue = std::make_unique<ir::BinaryExpr>(
            std::move(value), BinaryOperation::NotEqual,
            std::make_unique<ir::NumberExpr>(std::variant<double, int, long long> {0}));
      }
      return std::make_unique<ir::BinaryExpr>(std::move(present), BinaryOperation::And, std::move(isTrue));
   }
}

std::unique_ptr<ir::ExpressionNode> cloneAsIrPresenceTest(const ExpressionNode& expression) {
   std::unique_ptr<ir::ExpressionNode> asked = std::make_unique<ir::MemberAccessExpr>(
      expression.cloneAsIr(), std::make_unique<ir::NameExpr>("has_value", BuiltinType::Bool), BuiltinType::Bool);
   return std::make_unique<ir::CallExpr>(std::move(asked), std::make_unique<ir::ArgumentListNode>());
}

std::unique_ptr<ir::ExpressionNode> cloneAsIrCondition(const ExpressionNode& expression) {
   //'a or b' is true when either is, whatever the two of them hold: it is asked about
   //its operands rather than about the one it would answer
   if (const auto* const binary = dynamic_cast<const BinaryExpr*>(&expression);
       binary != nullptr && isBooleanOperation(binary->getOperation())) {
      return binary->cloneAsIrTruth();
   }
   if (expression.getType().is(BuiltinType::Optional)) {
      return optionalTruthTest(expression);
   }
   if (!needsEmptinessTest(expression.getType())) {
      return expression.cloneAsIr();
   }
   return std::make_unique<ir::UnaryExpr>(UnaryOperation::Not, cloneAsIrEmptinessTest(expression));
}

namespace {

   /** A float constant's value, worked out as c++ will; nothing where it cannot be. */
   std::optional<double> floatValueOf(const ExpressionNode& value) {
      if (const auto* const number = dynamic_cast<const NumberExpr*>(&value); number != nullptr) {
         return std::visit([](auto held) { return static_cast<double>(held); }, number->getNumber());
      }
      if (const auto* const unary = dynamic_cast<const UnaryExpr*>(&value);
          unary != nullptr && unary->getOperation() == UnaryOperation::Minus) {
         const std::optional<double> operand = floatValueOf(*unary->getExpression());
         return operand.has_value() ? std::optional<double>(-*operand) : std::nullopt;
      }
      const auto* const binary = dynamic_cast<const BinaryExpr*>(&value);
      if (binary == nullptr) {
         return std::nullopt;
      }
      const std::optional<double> left = floatValueOf(*binary->getLeftExpression());
      const std::optional<double> right = floatValueOf(*binary->getRightExpression());
      if (!left.has_value() || !right.has_value()) {
         return std::nullopt;
      }
      switch (binary->getOperation()) {
         case BinaryOperation::Plus:
            return *left + *right;
         case BinaryOperation::Minus:
            return *left - *right;
         case BinaryOperation::Star:
            return *left * *right;
         case BinaryOperation::Slash:
            return *left / *right;
         default:
            return std::nullopt;
      }
   }

   /** Whether the value is written out rather than worked out while the program runs. */
   bool isWrittenOut(const ExpressionNode* value) {
      if (value == nullptr) {
         return false;
      }
      if (dynamic_cast<const NumberExpr*>(value) != nullptr || dynamic_cast<const BoolExpr*>(value) != nullptr
          || dynamic_cast<const StringExpr*>(value) != nullptr) {
         return true;
      }
      if (const auto* const unary = dynamic_cast<const UnaryExpr*>(value); unary != nullptr) {
         return isWrittenOut(unary->getExpression());
      }
      if (const auto* const binary = dynamic_cast<const BinaryExpr*>(value); binary != nullptr) {
         //a repetition is a call to the runtime header, which runs when the program
         //starts rather than while it compiles - unless its text and its count are
         //both written out and short enough to fold, when lowering leaves a literal
         if (binary->isRepetition()) {
            return binary->repeatedTextWrittenOut().has_value();
         }
         //a float power is std::pow or std::sqrt, and a float % or // is std::fmod, none of
         //which libc++ makes constexpr. gcc will not fold a power where the answer underflows
         const BinaryOperation operation = binary->getOperation();
         if ((operation == BinaryOperation::Power || operation == BinaryOperation::Modulo
              || operation == BinaryOperation::FloorDivide)
             && !binary->getType().is(BuiltinType::Int)) {
            return false;
         }
         //python's float overflows to inf, where a c++ constant expression may not
         if (const std::optional<double> answered = floatValueOf(*binary);
             binary->getType().is(BuiltinType::Float) && answered.has_value() && !std::isfinite(*answered)) {
            return false;
         }
         return isWrittenOut(binary->getLeftExpression()) && isWrittenOut(binary->getRightExpression());
      }
      return false;
   }

   /**
    * @brief Whether the value is a name standing for a str constant written out.
    *
    * The std::string_view spelling is put on a str constant only where its value was
    * written out, so a name carrying it stands for one. Asked of the whole value and
    * never of an operand: a view has no operator+, so 'LABEL + "!"' builds a
    * std::string however its parts were spelled.
    */
   bool namesAConstantStr(const ExpressionNode* value) {
      const auto* const name = dynamic_cast<const NameExpr*>(value);
      return name != nullptr && name->getType().isAStringView();
   }

}  // namespace

namespace {

   /**
    * '//' or '%', which python floors where c++ truncates. A zero divisor is refused, and
    * the smallest long long divided by -1 is a number long long does not hold.
    */
   bool appliedFloored(BinaryOperation operation, long long a, long long b, long long& answered) {
      if (b == 0 || (a == std::numeric_limits<long long>::min() && b == -1)) {
         return false;
      }
      const bool roundedTowardZero = a % b != 0 && (a < 0) != (b < 0);
      answered = operation == BinaryOperation::Modulo ? a % b + (roundedTowardZero ? b : 0)
                                                      : a / b - (roundedTowardZero ? 1 : 0);
      return true;
   }

   /** '<<' or '>>'. A negative count is refused, and a left shift leaving long long has no value. */
   bool appliedShift(BinaryOperation operation, long long a, long long b, long long& answered) {
      if (b < 0) {
         return false;
      }
      if (operation == BinaryOperation::RightShift) {
         answered = b >= std::numeric_limits<long long>::digits ? (a < 0 ? -1 : 0) : a >> b;
         return true;
      }
      return b < std::numeric_limits<long long>::digits && !__builtin_mul_overflow(a, 1LL << b, &answered);
   }

   /** Works a whole number operation out, saying whether the answer stayed in long long. */
   bool applied(BinaryOperation operation, long long a, long long b, long long& answered) {
      switch (operation) {
         case BinaryOperation::Plus:
            return !__builtin_add_overflow(a, b, &answered);
         case BinaryOperation::Minus:
            return !__builtin_sub_overflow(a, b, &answered);
         case BinaryOperation::Star:
            return !__builtin_mul_overflow(a, b, &answered);
         case BinaryOperation::FloorDivide:
         case BinaryOperation::Modulo:
            return appliedFloored(operation, a, b, answered);
         case BinaryOperation::BitAnd:
            answered = a & b;
            return true;
         case BinaryOperation::BitOr:
            answered = a | b;
            return true;
         case BinaryOperation::BitXor:
            answered = a ^ b;
            return true;
         case BinaryOperation::LeftShift:
         case BinaryOperation::RightShift:
            return appliedShift(operation, a, b, answered);
         case BinaryOperation::Power:
            answered = 1;
            for (long long step = 0; step < b; ++step) {
               if (__builtin_mul_overflow(answered, a, &answered)) {
                  return false;
               }
            }
            return true;
         default:
            return false;
      }
   }

   bool leavesAnInt(long long value) {
      return value < std::numeric_limits<int>::min() || value > std::numeric_limits<int>::max();
   }

   /** '-x' or '~x' of a whole number worked out, or nothing where it is not one. */
   ConstantNumber unaryValueOf(const UnaryExpr& unary) {
      if (unary.getOperation() == UnaryOperation::Not) {
         return {};
      }
      const ConstantNumber held = wholeNumberValueOf(*unary.getExpression());
      if (!held.isConstant) {
         return {};
      }
      if (unary.getOperation() == UnaryOperation::Invert) {
         //~x is -x - 1, which fits wherever x does
         return {
            .isConstant = true, .exceededInt = held.exceededInt, .overflowed = held.overflowed, .value = ~held.value};
      }
      long long negated = 0;
      const bool fits = !__builtin_sub_overflow(0LL, held.value, &negated);
      return {.isConstant = true,
              .exceededInt = held.exceededInt || (fits && leavesAnInt(negated)),
              .overflowed = held.overflowed || !fits,
              .value = fits ? negated : 0};
   }

}

ConstantNumber wholeNumberValueOf(const ExpressionNode& expression) {
   if (const auto* const number = dynamic_cast<const NumberExpr*>(&expression); number != nullptr) {
      const std::optional<long long> held = number->wholeNumber();
      if (!held.has_value()) {
         return {};
      }
      return {.isConstant = true, .exceededInt = leavesAnInt(*held), .overflowed = false, .value = *held};
   }
   if (const auto* const unary = dynamic_cast<const UnaryExpr*>(&expression); unary != nullptr) {
      return unaryValueOf(*unary);
   }
   const auto* const binary = dynamic_cast<const BinaryExpr*>(&expression);
   if (binary == nullptr) {
      return {};
   }
   const ConstantNumber left = wholeNumberValueOf(*binary->getLeftExpression());
   const ConstantNumber right = wholeNumberValueOf(*binary->getRightExpression());
   if (!left.isConstant || !right.isConstant) {
      return {};
   }
   long long answered = 0;
   //an operation this cannot work out - a comparison, a repetition - is not arithmetic
   //and so not a constant number, whatever its operands are
   if (!isArithmetic(binary->getOperation())) {
      return {};
   }
   //a negative exponent answers a float, and so does every division
   if ((binary->getOperation() == BinaryOperation::Power && right.value < 0)
       || binary->getOperation() == BinaryOperation::Slash) {
      return {};
   }
   //a step that already left long long has no value to go on computing with
   const bool fits
      = !left.overflowed && !right.overflowed && applied(binary->getOperation(), left.value, right.value, answered);
   return {.isConstant = true,
           .exceededInt = left.exceededInt || right.exceededInt || (fits && leavesAnInt(answered)),
           .overflowed = left.overflowed || right.overflowed || !fits,
           .value = fits ? answered : 0};
}

std::optional<double> numberValueOf(const ExpressionNode& expression) {
   if (const auto* const number = dynamic_cast<const NumberExpr*>(&expression); number != nullptr) {
      return std::visit([](auto held) { return static_cast<double>(held); }, number->getNumber());
   }
   if (const auto* const unary = dynamic_cast<const UnaryExpr*>(&expression); unary != nullptr) {
      const std::optional<double> held = numberValueOf(*unary->getExpression());
      return unary->getOperation() == UnaryOperation::Minus && held.has_value() ? std::optional(-*held) : std::nullopt;
   }
   const auto* const binary = dynamic_cast<const BinaryExpr*>(&expression);
   if (binary == nullptr) {
      return std::nullopt;
   }
   const std::optional<double> left = numberValueOf(*binary->getLeftExpression());
   const std::optional<double> right = numberValueOf(*binary->getRightExpression());
   if (!left.has_value() || !right.has_value()) {
      return std::nullopt;
   }
   switch (binary->getOperation()) {
      case BinaryOperation::Plus:
         return *left + *right;
      case BinaryOperation::Minus:
         return *left - *right;
      case BinaryOperation::Star:
         return *left * *right;
      case BinaryOperation::Slash:
         //python raises ZeroDivisionError, which is no value
         return *right == 0 ? std::nullopt : std::optional(*left / *right);
      default:
         return std::nullopt;
   }
}

bool isCompileTimeConstant(const Type& type, const ExpressionNode* value) {
   const bool arithmetic = type.is(BuiltinType::Int) || type.is(BuiltinType::Float) || type.is(BuiltinType::Bool);
   //a name is enough for a str and for nothing else: an int constant is spelled 'auto'
   //whichever it is, so nothing there tells a value written out from one only a run can
   //supply - getenv("USER") being the ordinary case, and a constexpr built on one of
   //those does not compile
   return (arithmetic || type.is(BuiltinType::Str)) && (isWrittenOut(value) || namesAConstantStr(value));
}

/**
 * @brief The type a compile time constant is declared with.
 *
 * A str written out is `std::string_view` rather than `std::string`: a constexpr
 * std::string is a constant expression only while the characters fit the small string
 * buffer, whose size belongs to the standard library rather than to the program - so
 * the same text would compile short and be refused long, and differently per platform.
 * A string_view over a literal has no such limit.
 */
Type constantType(const Type& declared, const ExpressionNode* value) {
   return isCompileTimeConstant(declared, value) && declared.is(BuiltinType::Str)
           ? Type::named(BuiltinType::Str, "std::string_view")
           : declared;
}

std::string constructedClassName(const ExpressionNode* value) {
   const auto* const call = dynamic_cast<const CallExpr*>(value);
   //a method call builds nothing, whatever its receiver is
   if (call == nullptr) {
      return {};
   }
   const auto* const callee = dynamic_cast<const NameExpr*>(call->getExpression());
   if (callee == nullptr || callee->getSymbolTable() == nullptr) {
      return {};
   }
   if (callee->getSymbolTable()->findClass(callee->getName()) == nullptr) {
      return {};
   }
   return callee->getName();
}
