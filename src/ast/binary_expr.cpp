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

#include "ast/binary_expr.hpp"
#include "ast/conditional_expr.hpp"
#include "ast/argument_list_node.hpp"
#include "ast/bool_expr.hpp"
#include "ast/call_expr.hpp"
#include "ast/name_expr.hpp"
#include "ast/number_expr.hpp"
#include "ast/none_expr.hpp"
#include "ast/string_expr.hpp"
#include "ast/unary_expr.hpp"
#include "ast/expression_node.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"
#include <memory>
#include <optional>
#include <set>
#include <variant>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include <iterator>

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
   BinaryExpr::BinaryExpr(std::unique_ptr<ExpressionNode> enl, BinaryOperation op, std::unique_ptr<ExpressionNode> enr)
      : leftExpression(std::move(enl)), rightExpression(std::move(enr)), myOperation(op) {
   }
}

BinaryExpr::BinaryExpr(const yy::location& loc, std::unique_ptr<ExpressionNode> enl, BinaryOperation op,
                       std::unique_ptr<ExpressionNode> enr)
   : ExpressionNode(loc), leftExpression(std::move(enl)), rightExpression(std::move(enr)), myOperation(op) {
}

namespace ir {
   void BinaryExpr::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void BinaryExpr::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void BinaryExpr::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

/**
 * The value of a constant whole-number expression that does not fit an int, or an
 * empty optional for anything else.
 *
 * Both operands must themselves fit an int, which is what makes the arithmetic below
 * safe: the widest an int can reach by adding or multiplying another is well inside a
 * long long. A wider operand is left alone rather than guessed at.
 */
namespace {
   /** An operand lowered either to own its characters or to go on viewing them. */
   std::unique_ptr<ir::ExpressionNode> loweredOperand(const ExpressionNode& operand, bool owned) {
      return owned ? loweredAsAnOwnedString(operand) : operand.cloneAsIr();
   }

   /**
    * @brief A str literal as a view over its characters, and anything else unchanged.
    *
    * A literal is a const char[N], and that is the wrong thing twice: it has no
    * members for `"a" in "abc"` to ask, and `"a" == "b"` compares two of them by
    * address rather than by what they spell. A view answers contains(), compares
    * characters, owns nothing and is constexpr. It carries its own header: a literal
    * asks for none, so nothing downstream could work out where the name came from.
    */
   std::unique_ptr<ir::ExpressionNode> viewOfTheText(std::unique_ptr<ir::ExpressionNode> text) {
      if (dynamic_cast<const ir::StringExpr*>(text.get()) == nullptr) {
         return text;
      }
      std::unique_ptr<ir::NameExpr> view
         = std::make_unique<ir::NameExpr>("std::string_view", Type::named(BuiltinType::Str, "std::string_view"));
      view->setRuntimeHeader("<string_view>");
      std::unique_ptr<ir::ArgumentListNode> held = std::make_unique<ir::ArgumentListNode>();
      held->append(std::move(text));
      return std::make_unique<ir::CallExpr>(std::move(view), std::move(held));
   }

}

namespace {
   /**
    * Two str literals compared, as the answer, or nothing for anything else.
    *
    * They answer the same thing every run, so the answer is written where the
    * comparison was. That is also what keeps them from being compared as two addresses
    * - a question about where the linker put them rather than about what they spell,
    * which gcc refuses outright (-Waddress).
    */
   std::unique_ptr<ir::ExpressionNode> textsCompared(BinaryOperation operation, const ir::ExpressionNode& left,
                                                     const ir::ExpressionNode& right) {
      if (operation != BinaryOperation::EqEqual && operation != BinaryOperation::NotEqual) {
         return nullptr;
      }
      const auto* const leftText = dynamic_cast<const ir::StringExpr*>(&left);
      const auto* const rightText = dynamic_cast<const ir::StringExpr*>(&right);
      if (leftText == nullptr || rightText == nullptr) {
         return nullptr;
      }
      const bool same = leftText->getString() == rightText->getString();
      return std::make_unique<ir::BoolExpr>(operation == BinaryOperation::EqEqual ? same : !same);
   }
}

namespace {

   /** The c++ type of a whole number, empty for anything else. A literal past an int is a long long. */
   std::string integerTypeOf(const ExpressionNode& operand) {
      if (!operand.getType().is(BuiltinType::Int)) {
         return {};
      }
      if (const ConstantNumber constant = wholeNumberValueOf(operand); constant.isConstant && constant.exceededInt) {
         return "long long";
      }
      const std::string spelled = operand.getType().getCppName();
      if (spelled == "unsigned") {
         return "unsigned int";
      }
      return spelled.empty() ? "int" : spelled;
   }

   /** The function that compares two integers by value, empty for an operation that is not a comparison. */
   std::string comparedByValue(BinaryOperation operation) {
      switch (operation) {
         case BinaryOperation::EqEqual:
            return "std::cmp_equal";
         case BinaryOperation::NotEqual:
            return "std::cmp_not_equal";
         case BinaryOperation::Less:
            return "std::cmp_less";
         case BinaryOperation::LessEqual:
            return "std::cmp_less_equal";
         case BinaryOperation::Greater:
            return "std::cmp_greater";
         case BinaryOperation::GreaterEqual:
            return "std::cmp_greater_equal";
         default:
            return {};
      }
   }

}

/**
 * @brief Two integers of different c++ types compared by value, as python compares them, or nothing.
 *
 * The built-in operators convert one side first: -1 is then larger than an unsigned
 * 1, and an int compared with a literal past an int is a question gcc answers at
 * compile time and refuses.
 */
std::unique_ptr<ir::ExpressionNode> BinaryExpr::loweredIntegerComparison() const {
   const std::string compare = comparedByValue(myOperation);
   const std::string left = integerTypeOf(*leftExpression);
   const std::string right = integerTypeOf(*rightExpression);
   if (compare.empty() || left.empty() || right.empty() || left == right) {
      return nullptr;
   }
   std::unique_ptr<ir::NameExpr> callee = std::make_unique<ir::NameExpr>(compare, BuiltinType::Bool);
   callee->setRuntimeHeader("<utility>");
   std::unique_ptr<ir::ArgumentListNode> arguments = std::make_unique<ir::ArgumentListNode>();
   arguments->append(leftExpression->cloneAsIr());
   arguments->append(rightExpression->cloneAsIr());
   return std::make_unique<ir::CallExpr>(std::move(callee), std::move(arguments));
}

namespace {

   /** A str literal of one character c++ can write between single quotes. */
   bool isOneCharacterLiteral(const ExpressionNode& operand) {
      const auto* const text = dynamic_cast<const StringExpr*>(&operand);
      return text != nullptr && text->getString().size() == 1 && text->getString() != "\\" && text->getString() != "'"
          && static_cast<unsigned char>(text->getString().front()) < 0x80;
   }

   std::unique_ptr<ir::ExpressionNode> loweredAsACharacter(const ExpressionNode& literal) {
      std::unique_ptr<ir::StringExpr> retval
         = std::make_unique<ir::StringExpr>(dynamic_cast<const StringExpr&>(literal).getString());
      retval->setIsACharacter();
      return retval;
   }

}

/**
 * @brief A comparison with one character of a str, or nothing.
 *
 * c++ reads 'word[0]' as a char. Against a literal of one character that is a char
 * literal; against two characters of a str each, two chars; anything else is compared
 * with the str of one character python means.
 */
std::unique_ptr<ir::ExpressionNode> BinaryExpr::loweredCharacterComparison() const {
   const bool leftIsOne = isACharacter(*leftExpression);
   const bool rightIsOne = isACharacter(*rightExpression);
   if (myOperation == BinaryOperation::In || myOperation == BinaryOperation::NotIn) {
      //a char has no contains(), where a str answers it for a char as well; a list
      //holds strs
      if (rightIsOne) {
         return std::make_unique<ir::BinaryExpr>(loweredOperand(*leftExpression, false), myOperation,
                                                 loweredAsAString(*rightExpression));
      }
      if (!leftIsOne || rightExpression->getType().is(BuiltinType::Str)) {
         return nullptr;
      }
      return std::make_unique<ir::BinaryExpr>(loweredAsAString(*leftExpression), myOperation,
                                              rightExpression->cloneAsIr());
   }
   if (!isAComparison(myOperation) || myOperation == BinaryOperation::Is || myOperation == BinaryOperation::IsNot
       || (!leftIsOne && !rightIsOne) || (leftIsOne && rightIsOne)) {
      return nullptr;
   }
   const ExpressionNode& other = leftIsOne ? *rightExpression : *leftExpression;
   if (isOneCharacterLiteral(other)) {
      return leftIsOne
              ? std::make_unique<ir::BinaryExpr>(leftExpression->cloneAsIr(), myOperation, loweredAsACharacter(other))
              : std::make_unique<ir::BinaryExpr>(loweredAsACharacter(other), myOperation, rightExpression->cloneAsIr());
   }
   return std::make_unique<ir::BinaryExpr>(
      leftIsOne ? loweredAsAString(*leftExpression) : loweredOperand(*leftExpression, false), myOperation,
      rightIsOne ? loweredAsAString(*rightExpression) : loweredOperand(*rightExpression, false));
}

/**
 * @brief Two lists of different element types compared element by element, or nothing.
 *
 * python asks whether [1.0] == [1], and answers True. c++ has no == between a
 * std::vector<double> and a std::vector<int>, and std::ranges::equal compares the
 * elements as python does.
 */
std::unique_ptr<ir::ExpressionNode> BinaryExpr::loweredMixedContainerEquality() const {
   const Type& left = leftExpression->getType();
   const Type& right = rightExpression->getType();
   if ((myOperation != BinaryOperation::EqEqual && myOperation != BinaryOperation::NotEqual)
       || !left.is(BuiltinType::List) || !right.is(BuiltinType::List)
       || left.getParameters() == right.getParameters()) {
      return nullptr;
   }
   std::unique_ptr<ir::NameExpr> callee = std::make_unique<ir::NameExpr>("std::ranges::equal", BuiltinType::Bool);
   callee->setRuntimeHeader("<algorithm>");
   std::unique_ptr<ir::ArgumentListNode> arguments = std::make_unique<ir::ArgumentListNode>();
   arguments->append(leftExpression->cloneAsIr());
   arguments->append(rightExpression->cloneAsIr());
   std::unique_ptr<ir::ExpressionNode> equal = std::make_unique<ir::CallExpr>(std::move(callee), std::move(arguments));
   return myOperation == BinaryOperation::EqEqual
           ? std::move(equal)
           : std::make_unique<ir::UnaryExpr>(UnaryOperation::Not, std::move(equal));
}

/** The arithmetic c++ spells differently from python, or nullptr for the rest. */
std::unique_ptr<ir::ExpressionNode> BinaryExpr::loweredArithmetic() const {
   switch (myOperation) {
      case BinaryOperation::Power:
         return loweredPower();
      case BinaryOperation::Slash:
         return loweredDivision();
      case BinaryOperation::FloorDivide:
      case BinaryOperation::Modulo:
         return loweredFlooredDivision();
      case BinaryOperation::LeftShift:
      case BinaryOperation::RightShift:
         return loweredShift();
      default:
         return nullptr;
   }
}

std::unique_ptr<ir::ExpressionNode> BinaryExpr::cloneAsIr() const {
   if (std::unique_ptr<ir::ExpressionNode> arithmetic = loweredArithmetic(); arithmetic != nullptr) {
      return arithmetic;
   }
   //'||' and '&&' answer a bool where python answers an operand, which is the same
   //thing where both operands are bools. Where only the truth of the answer is asked,
   //cloneAsIrTruth is what is used instead
   if (isBooleanOperation(myOperation)) {
      return getType().is(BuiltinType::Bool) ? cloneAsIrTruth() : loweredAsAValue();
   }
   if (const ExpressionNode* const asked = optionalComparedWithNone(); asked != nullptr) {
      //'x is None' asks whether the optional is empty, which c++ spells has_value().
      //Nothing about addresses applies: None is not an object with storage here, it
      //is the absence of one
      std::unique_ptr<ir::ExpressionNode> present = cloneAsIrPresenceTest(*asked);
      return myOperation == BinaryOperation::IsNot
              ? std::move(present)
              : std::make_unique<ir::UnaryExpr>(UnaryOperation::Not, std::move(present));
   }
   if (std::unique_ptr<ir::ExpressionNode> compared = loweredCharacterComparison(); compared != nullptr) {
      return compared;
   }
   if (std::unique_ptr<ir::ExpressionNode> compared = loweredMixedContainerEquality(); compared != nullptr) {
      return compared;
   }
   //'text == ""' is how python asks whether a str is empty, and empty() is how c++
   //says it. The same question 'if text:' asks, so it goes through the same pair
   if (std::unique_ptr<ir::ExpressionNode> emptiness = loweredEmptinessComparison(); emptiness != nullptr) {
      return emptiness;
   }
   //'+' on a str builds a new one, so an operand that is only a view of its characters
   //has to be made to own them: std::string_view has no operator+ and does not convert
   //to a std::string by itself. Every other operation reads its operands, and a view
   //compares as readily as a std::string does
   const bool joins = myOperation == BinaryOperation::Plus;
   std::unique_ptr<ir::ExpressionNode> left = loweredOperand(*leftExpression, joins || looksUpAKey());
   std::unique_ptr<ir::ExpressionNode> right = loweredOperand(*rightExpression, joins);
   //'x in y' asks y, and a str literal written there has no members to ask
   if (myOperation == BinaryOperation::In || myOperation == BinaryOperation::NotIn) {
      right = viewOfTheText(std::move(right));
   }
   //two literals added together have nothing to add in c++: a 'const char[]' has no
   //operator+, so 'where = "/etc/" + "passwd"' does not compile. python answers one
   //str, and so can the generated code - joining them here leaves a single literal,
   //which is also the shape a 'constexpr std::string_view' would need.
   //
   //The operands are lowered FIRST so that a chain folds whole: in 'a' + 'b' + 'c' the
   //left operand is itself an addition, and it is the lowered node that is a literal
   if (myOperation == BinaryOperation::Plus) {
      const auto* const leftText = dynamic_cast<const ir::StringExpr*>(left.get());
      const auto* const rightText = dynamic_cast<const ir::StringExpr*>(right.get());
      if (leftText != nullptr && rightText != nullptr) {
         return std::make_unique<ir::StringExpr>(leftText->getString() + rightText->getString());
      }
   }
   if (std::unique_ptr<ir::ExpressionNode> repeated = loweredRepetition(); repeated != nullptr) {
      return repeated;
   }
   //c++ has no operator+ for a std::vector, and python's '+' makes a new list
   if (myOperation == BinaryOperation::Plus && getType().is(BuiltinType::List)) {
      std::unique_ptr<ir::NameExpr> called = std::make_unique<ir::NameExpr>("fastidious::concat", getType());
      called->setRuntimeHeader("fastidious/str.hpp");
      std::unique_ptr<ir::ArgumentListNode> arguments = std::make_unique<ir::ArgumentListNode>();
      arguments->append(std::move(left));
      arguments->append(std::move(right));
      return std::make_unique<ir::CallExpr>(std::move(called), std::move(arguments));
   }
   if (std::unique_ptr<ir::ExpressionNode> answered = loweredConstantComparison(); answered != nullptr) {
      return answered;
   }
   if (std::unique_ptr<ir::ExpressionNode> compared = loweredIntegerComparison(); compared != nullptr) {
      return compared;
   }
   //python computes with whatever width the answer needs; c++ computes a constant
   //expression of int literals IN int, so '771295 * 4175' overflows where python
   //answers 3220156625. The value is known here, so one that leaves an int is written
   //as itself - the literal the author could have written instead, which is already
   //widened correctly. One that stays inside an int is left as it was written, the
   //generated code reading better for saying what the author said.
   //
   //The question is asked of the WHOLE expression rather than of this pair: in
   //'9 * 1797149 * 176' the inner product fits an int and so would be left alone, and
   //the outer one would then have no literal to fold against and would overflow
   if (const ConstantNumber answered = wholeNumberValueOf(*this);
       answered.isConstant && answered.exceededInt && !answered.overflowed) {
      return std::make_unique<ir::NumberExpr>(std::variant<double, int, long long> {answered.value});
   }
   if (std::unique_ptr<ir::ExpressionNode> answered = textsCompared(myOperation, *left, *right); answered != nullptr) {
      return answered;
   }
   return std::make_unique<ir::BinaryExpr>(std::move(left), myOperation, std::move(right));
}

std::unique_ptr<ir::ExpressionNode> BinaryExpr::cloneAsIrTruth() const {
   return std::make_unique<ir::BinaryExpr>(cloneAsIrCondition(*leftExpression), myOperation,
                                           cloneAsIrCondition(*rightExpression));
}

namespace {
   /** The operands of a chain of one boolean operation, in the order python reads them. */
   void collectOperands(const ExpressionNode& operand, BinaryOperation operation,
                        std::vector<const ExpressionNode*>& found) {
      const auto* const chained = dynamic_cast<const BinaryExpr*>(&operand);
      if (chained != nullptr && chained->getOperation() == operation) {
         collectOperands(*chained->getLeftExpression(), operation, found);
         collectOperands(*chained->getRightExpression(), operation, found);
         return;
      }
      found.push_back(&operand);
   }
}

/**
 * @brief An 'and' or an 'or' as the operand python would answer.
 *
 *     a or b or c       a ? a : (b ? b : c)        the first that is true, or the last
 *     a and b and c     a ? (b ? c : b) : a        the first that is false, or the last
 *
 * Each condition is the test an if would make. A chain is one operation whichever
 * way it was bracketed, python answering the same for both groupings. Every operand
 * but the last is read twice, which is only allowed where each of those is a name.
 */
std::unique_ptr<ir::ExpressionNode> BinaryExpr::loweredAsAValue() const {
   std::vector<const ExpressionNode*> operands;
   collectOperands(*this, myOperation, operands);
   const Type answer = getType();
   std::unique_ptr<ir::ExpressionNode> lowered = loweredAsTheAnswer(*operands.back(), answer);
   for (auto operand = std::next(operands.rbegin()); operand != operands.rend(); ++operand) {
      std::unique_ptr<ir::ExpressionNode> itself = loweredAsTheAnswer(**operand, answer);
      const bool isOr = myOperation == BinaryOperation::Or;
      lowered = std::make_unique<ir::ConditionalExpr>(cloneAsIrCondition(**operand),
                                                      isOr ? std::move(itself) : std::move(lowered),
                                                      isOr ? std::move(lowered) : std::move(itself), answer);
   }
   return lowered;
}

/**
 * Whether this asks a set or a dict for a key.
 *
 * Both look one up by the type they store and have no heterogeneous lookup to fall
 * back on, so a view standing as the key has to own its characters. A str and a list
 * are compared element by element and take a view as it stands.
 */
bool BinaryExpr::looksUpAKey() const {
   if (myOperation != BinaryOperation::In && myOperation != BinaryOperation::NotIn) {
      return false;
   }
   const Type searched = rightExpression->getType();
   return searched.is(BuiltinType::Set) || searched.is(BuiltinType::Dict);
}

namespace {
   /** Whether an expression is the empty str literal, which is what '== ""' compares against. */
   bool isTheEmptyLiteral(const ExpressionNode& expression) {
      const auto* const text = dynamic_cast<const StringExpr*>(&expression);
      return text != nullptr && text->getString().empty();
   }
}

/**
 * @brief A comparison against the empty str as the emptiness test it is, or nothing.
 *
 * c++ compares a std::string against "" readily enough, so this is about what the code
 * says rather than whether it works. Only a str: an optional compares against "" with a
 * meaning of its own, and the literal on both sides is a comparison of two constants
 * that says nothing about emptiness at all.
 */
std::unique_ptr<ir::ExpressionNode> BinaryExpr::loweredEmptinessComparison() const {
   if (myOperation != BinaryOperation::EqEqual && myOperation != BinaryOperation::NotEqual) {
      return nullptr;
   }
   const bool leftIsTheLiteral = isTheEmptyLiteral(*leftExpression);
   const bool rightIsTheLiteral = isTheEmptyLiteral(*rightExpression);
   if (leftIsTheLiteral == rightIsTheLiteral) {
      return nullptr;
   }
   const ExpressionNode& subject = leftIsTheLiteral ? *rightExpression : *leftExpression;
   if (!subject.getType().is(BuiltinType::Str)) {
      return nullptr;
   }
   return myOperation == BinaryOperation::EqEqual ? cloneAsIrEmptinessTest(subject) : cloneAsIrCondition(subject);
}

namespace {

   /** What a comparison of two whole numbers answers, or nothing for one this cannot do. */
   std::optional<bool> comparedConstants(BinaryOperation operation, long long left, long long right) {
      switch (operation) {
         case BinaryOperation::EqEqual:
            return left == right;
         case BinaryOperation::NotEqual:
            return left != right;
         case BinaryOperation::Less:
            return left < right;
         case BinaryOperation::LessEqual:
            return left <= right;
         case BinaryOperation::Greater:
            return left > right;
         case BinaryOperation::GreaterEqual:
            return left >= right;
         default:
            return std::nullopt;
      }
   }

}

/**
 * The answer to a comparison c++ cannot be left to make, or nothing for any other.
 *
 * A literal past an int is a long long, and the other side may be an int expression
 * whose range cannot reach it - which gcc reports as a comparison that is always
 * false, about the widths rather than about the program. Both values are known here
 * and python answers from the values, so the answer is what is written.
 *
 * A side that is a constant '&' or '|' is the same story told by the bits: gcc reads
 * them and reports '(x | 711) != 3' as always true.
 *
 * Only there: '5 == 5' and a comparison of two wide constants each say what the author
 * said, and c++ reads both of those quite happily. It is the same boundary the
 * arithmetic below draws - worked out where it must be, and left alone everywhere else.
 */
std::unique_ptr<ir::ExpressionNode> BinaryExpr::loweredConstantComparison() const {
   const ConstantNumber left = wholeNumberValueOf(*leftExpression);
   const ConstantNumber right = wholeNumberValueOf(*rightExpression);
   const auto combinesBits = [](const ExpressionNode& side) {
      const auto* const binary = dynamic_cast<const BinaryExpr*>(&side);
      return binary != nullptr
          && (binary->getOperation() == BinaryOperation::BitAnd || binary->getOperation() == BinaryOperation::BitOr);
   };
   if (!left.isConstant || !right.isConstant || left.overflowed || right.overflowed
       || (left.exceededInt == right.exceededInt && !combinesBits(*leftExpression)
           && !combinesBits(*rightExpression))) {
      return nullptr;
   }
   const std::optional<bool> answered = comparedConstants(myOperation, left.value, right.value);
   return answered.has_value() ? std::make_unique<ir::BoolExpr>(*answered) : nullptr;
}

/**
 * Whether this repeats a str or a list rather than multiplying two numbers.
 *
 * Asked by the lowering below and by the question of whether a value is written out:
 * repetition becomes a call, and a call is not something c++ works out while it
 * compiles. Either order - python takes 3 * "ab" as well as "ab" * 3.
 */
bool BinaryExpr::isRepetition() const {
   if (myOperation != BinaryOperation::Star) {
      return false;
   }
   const Type leftHeld = leftExpression->getType();
   const Type rightHeld = rightExpression->getType();
   return ((leftHeld.is(BuiltinType::Str) || leftHeld.is(BuiltinType::List)) && rightHeld.is(BuiltinType::Int))
       || ((rightHeld.is(BuiltinType::Str) || rightHeld.is(BuiltinType::List)) && leftHeld.is(BuiltinType::Int));
}

/**
 * The characters `"-" * 5` stands for, or nothing where they are a run's to work out.
 *
 * Asked by the lowering and by the question of whether a value is written out, so the
 * two cannot disagree about which repetitions are left as a literal. The operands are
 * lowered first, exactly as the fold of '+' is, so that a chain folds whole.
 *
 * The length is capped because repetition is the one construct here where a short line
 * asks for an unbounded amount of c++, where '+' can only ever join what was typed.
 * The limit is the one a source line already has, so a folded constant stays something
 * a person can read on one.
 */
std::optional<std::string> BinaryExpr::repeatedTextWrittenOut() const {
   constexpr unsigned long long longestFolded = 120;

   if (!isRepetition()) {
      return std::nullopt;
   }
   const bool leftRepeats = leftExpression->getType().is(BuiltinType::Str);
   if (!leftRepeats && !rightExpression->getType().is(BuiltinType::Str)) {
      return std::nullopt;
   }
   const std::unique_ptr<ir::ExpressionNode> text
      = leftRepeats ? leftExpression->cloneAsIr() : rightExpression->cloneAsIr();
   const std::unique_ptr<ir::ExpressionNode> count
      = leftRepeats ? rightExpression->cloneAsIr() : leftExpression->cloneAsIr();
   const auto* const once = dynamic_cast<const ir::StringExpr*>(text.get());
   const auto* const times = dynamic_cast<const ir::NumberExpr*>(count.get());
   if (once == nullptr || times == nullptr) {
      return std::nullopt;
   }
   const std::optional<long long> repeats = times->wholeNumber();
   if (!repeats.has_value()) {
      return std::nullopt;
   }
   //python answers an empty str for a count of nothing or less, and for an empty str
   //however often it is asked for
   if (*repeats <= 0 || once->getString().empty()) {
      return std::string();
   }
   const std::string& written = once->getString();
   if (static_cast<unsigned long long>(*repeats) > longestFolded / written.size()) {
      return std::nullopt;
   }
   std::string answer;
   answer.reserve(written.size() * static_cast<std::string::size_type>(*repeats));
   for (long long each = 0; each < *repeats; ++each) {
      answer += written;
   }
   return answer;
}

/**
 * `"-" * 40` as a call to the runtime header, or nothing when this is not one.
 *
 * python repeats a str or a list written in front of a count, and c++ has no
 * operator* for either - so this becomes a call, the same rewrite sorted() and strip()
 * get.
 */
std::unique_ptr<ir::ExpressionNode> BinaryExpr::loweredRepetition() const {
   if (!isRepetition()) {
      return nullptr;
   }
   if (const std::optional<std::string> folded = repeatedTextWrittenOut(); folded.has_value()) {
      return std::make_unique<ir::StringExpr>(*folded);
   }
   const Type leftHeld = leftExpression->getType();
   const Type rightHeld = rightExpression->getType();
   const bool leftRepeats = leftHeld.is(BuiltinType::Str) || leftHeld.is(BuiltinType::List);
   std::unique_ptr<ir::NameExpr> called
      = std::make_unique<ir::NameExpr>("fastidious::repeat", leftRepeats ? leftHeld : rightHeld);
   called->setRuntimeHeader("fastidious/str.hpp");
   std::unique_ptr<ir::ArgumentListNode> arguments = std::make_unique<ir::ArgumentListNode>();
   arguments->append(leftRepeats ? loweredAsAString(*leftExpression) : loweredAsAString(*rightExpression));
   arguments->append(leftRepeats ? rightExpression->cloneAsIr() : leftExpression->cloneAsIr());
   return std::make_unique<ir::CallExpr>(std::move(called), std::move(arguments));
}

const ExpressionNode* BinaryExpr::comparedAgainstNone() const {
   if (myOperation != BinaryOperation::Is && myOperation != BinaryOperation::IsNot) {
      return nullptr;
   }
   if (dynamic_cast<const NoneExpr*>(rightExpression.get()) != nullptr) {
      return leftExpression.get();
   }
   if (dynamic_cast<const NoneExpr*>(leftExpression.get()) != nullptr) {
      return rightExpression.get();
   }
   return nullptr;
}

/**
 * @brief The optional an 'is None' asks about - the one shape of 'is' that is not a
 * question about addresses.
 *
 * **It is the side that is not the None, whichever that is.** `is` is symmetric to
 * python, so `None is a` asks what `a is None` asks; answering only the second would
 * refuse legal python that mypy accepts. The presence test and the narrowing both ask
 * here, so neither can take the question from the wrong side.
 */
const ExpressionNode* BinaryExpr::optionalComparedWithNone() const {
   const ExpressionNode* const asked = comparedAgainstNone();
   return asked != nullptr && asked->getType().is(BuiltinType::Optional) ? asked : nullptr;
}

namespace ir {
   const ExpressionNode* BinaryExpr::getLeftExpression() const {
      return leftExpression.get();
   }
}

const ExpressionNode* BinaryExpr::getLeftExpression() const {
   return leftExpression.get();
}

namespace ir {
   BinaryOperation BinaryExpr::getOperation() const {
      return myOperation;
   }
}

BinaryOperation BinaryExpr::getOperation() const {
   return myOperation;
}

namespace ir {
   const ExpressionNode* BinaryExpr::getRightExpression() const {
      return rightExpression.get();
   }
}

const ExpressionNode* BinaryExpr::getRightExpression() const {
   return rightExpression.get();
}

namespace ir {
   std::set<std::string> BinaryExpr::getSourceIncludes() const {
      std::set<std::string> set0 = leftExpression->getSourceIncludes();
      std::set<std::string> set1 = rightExpression->getSourceIncludes();
      set0.insert(set1.begin(), set1.end());
      //'x in a_list' becomes std::ranges::contains; a dict, a set and a string all
      //answer with a member and need nothing extra
      if ((myOperation == BinaryOperation::In || myOperation == BinaryOperation::NotIn)
          && rightExpression->getType().is(BuiltinType::List)) {
         set0.insert("<algorithm>");
         if (leftExpression->getType().is(BuiltinType::Str)) {
            set0.insert("<string>"); //the value is wrapped in std::string to compare
         }
      }
      return set0;
   }
}

bool isAComparison(BinaryOperation operation) {
   switch (operation) {
      case BinaryOperation::EqEqual:
      case BinaryOperation::Greater:
      case BinaryOperation::GreaterEqual:
      case BinaryOperation::Less:
      case BinaryOperation::LessEqual:
      case BinaryOperation::In:
      case BinaryOperation::Is:
      case BinaryOperation::IsNot:
      case BinaryOperation::NotEqual:
      case BinaryOperation::NotIn:
         return true;
      case BinaryOperation::And:
      case BinaryOperation::BitAnd:
      case BinaryOperation::BitOr:
      case BinaryOperation::BitXor:
      case BinaryOperation::FloorDivide:
      case BinaryOperation::LeftShift:
      case BinaryOperation::Minus:
      case BinaryOperation::Modulo:
      case BinaryOperation::Or:
      case BinaryOperation::RightShift:
      case BinaryOperation::Plus:
      case BinaryOperation::Power:
      case BinaryOperation::Slash:
      case BinaryOperation::Star:
      case BinaryOperation::StreamInsertion:
         return false;
   }
   throw std::logic_error("unknown binary operation");
}

bool isOrdering(BinaryOperation operation) {
   return operation == BinaryOperation::Less || operation == BinaryOperation::LessEqual
       || operation == BinaryOperation::Greater || operation == BinaryOperation::GreaterEqual;
}

bool isBooleanOperation(BinaryOperation operation) {
   return operation == BinaryOperation::And || operation == BinaryOperation::Or;
}

bool isArithmetic(BinaryOperation operation) {
   return operation == BinaryOperation::Plus || operation == BinaryOperation::Minus
       || operation == BinaryOperation::Star || operation == BinaryOperation::Power
       || operation == BinaryOperation::Slash || operation == BinaryOperation::FloorDivide
       || operation == BinaryOperation::Modulo || isBitwise(operation);
}

bool isBitwise(BinaryOperation operation) {
   return operation == BinaryOperation::BitAnd || operation == BinaryOperation::BitOr
       || operation == BinaryOperation::BitXor || operation == BinaryOperation::LeftShift
       || operation == BinaryOperation::RightShift;
}

namespace {

   /**
    * @brief How wide a number is to python, or -1 for something that is not one.
    *
    * python's own order, which c++ promotes along as well: a bool is an int is a float.
    */
   int numericRank(const Type& type) {
      if (type.is(BuiltinType::Float)) {
         return 2;
      }
      if (type.is(BuiltinType::Int)) {
         return 1;
      }
      return type.is(BuiltinType::Bool) ? 0 : -1;
   }

   /**
    * @brief What arithmetic over two numbers answers.
    *
    * **The wider of the two, whichever side it is written on.** Answering the left
    * operand instead makes '1 + 1.0' an int, which prints as '2' where python says '2.0'
    * and declares a vector of int for a literal holding a double.
    *
    * **No arithmetic answers a bool**: 'True + True' is 2 to python and an int to mypy,
    * and calling it a bool refuses an 'int' declaration that both of them accept.
    *
    * The wider operand's own type comes back rather than its bare kind, so a width the
    * author asked for travels with it - c++ reads 'int + long double' as a long double
    * too. Two of a kind answer the left one, which leaves a declared width where it was.
    */
   Type promotedNumber(const Type& left, const Type& right) {
      const int leftRank = numericRank(left);
      const int rightRank = numericRank(right);
      if (leftRank < rightRank) {
         return right;
      }
      if (rightRank < leftRank) {
         return left;
      }
      return leftRank == 0 ? Type(BuiltinType::Int) : left;
   }

   /**
    * @brief What a binary expression answers, for both sides of the lowering boundary.
    *
    * The rule does not change when a BinaryExpr becomes an ir::BinaryExpr, so it is
    * written once and both sides ask it. Two copies would have to be kept in step by
    * hand: a new operation would mean editing both switches, with only -Werror=switch to
    * notice if one were forgotten.
    */
   Type typeOfBinaryOperation(BinaryOperation operation, const Type& left, const Type& right) {
      switch (operation) {
         case BinaryOperation::EqEqual:
         case BinaryOperation::Greater:
         case BinaryOperation::GreaterEqual:
         case BinaryOperation::In:
         case BinaryOperation::Is:
         case BinaryOperation::IsNot:
         case BinaryOperation::Less:
         case BinaryOperation::LessEqual:
         case BinaryOperation::NotEqual:
         case BinaryOperation::NotIn:
            return BuiltinType::Bool;
         case BinaryOperation::StreamInsertion:
            //python's write() answers how many characters it wrote and c++'s << answers
            //the stream. Neither is worth pretending about, so this answers nothing and
            //using the result fails to compile rather than quietly meaning something
            //else. Only lowering builds one; nothing in python parses to it
            return BuiltinType::None;
         case BinaryOperation::FloorDivide:
         case BinaryOperation::Minus:
         case BinaryOperation::Modulo:
         case BinaryOperation::Plus:
         case BinaryOperation::Power:
         case BinaryOperation::Slash:
         case BinaryOperation::Star: {
            //an optional operand is unwrapped to be added at all, so what comes back is
            //what it held - and saying so is what keeps 'a + 1 + 2' from unwrapping twice
            const Type leftHeld = heldByAnOptional(left);
            const Type rightHeld = heldByAnOptional(right);
            if (numericRank(leftHeld) >= 0 && numericRank(rightHeld) >= 0) {
               return promotedNumber(leftHeld, rightHeld);
            }
            //neither is a number, so the two agree about their kind - but one of them
            //may not be known yet
            const Type& written = leftHeld.is(BuiltinType::Unknown) ? rightHeld : leftHeld;
            //python repeats the str or the list whichever side the count is written
            //on, so '5 * "-"' answers a str exactly as '"-" * 5' does. Without this the
            //answer is the count's, and the declaration disagrees with its own value
            const bool countIsWrittenFirst = operation == BinaryOperation::Star && written.is(BuiltinType::Int)
                                          && (rightHeld.is(BuiltinType::Str) || rightHeld.is(BuiltinType::List));
            const Type& held = countIsWrittenFirst ? rightHeld : written;
            //an operation computes a new value, which owns itself however its operands
            //were spelled: without this 'LABEL + "-" + COPY' converts the left half a
            //second time, the first '+' having answered that it was still a view
            return held.isAStringView() ? Type(BuiltinType::Str) : held;
         }
         case BinaryOperation::And:
         case BinaryOperation::Or:
            return typeOfBooleanOperation(operation, left, right).value_or(Type(BuiltinType::Unknown));
         case BinaryOperation::BitAnd:
         case BinaryOperation::BitOr:
         case BinaryOperation::BitXor:
         case BinaryOperation::LeftShift:
         case BinaryOperation::RightShift: {
            const Type leftHeld = heldByAnOptional(left);
            const Type rightHeld = heldByAnOptional(right);
            //python keeps two bools a bool for '&', '|' and '^', and shifts one as an int
            const bool shifts = operation == BinaryOperation::LeftShift || operation == BinaryOperation::RightShift;
            if (leftHeld.is(BuiltinType::Bool) && rightHeld.is(BuiltinType::Bool) && !shifts) {
               return BuiltinType::Bool;
            }
            if (numericRank(leftHeld) >= 0 && numericRank(rightHeld) >= 0) {
               return promotedNumber(leftHeld, rightHeld);
            }
            return leftHeld.is(BuiltinType::Unknown) ? rightHeld : leftHeld;
         }
      }
      throw std::logic_error("unknown binary operation");
   }

}

namespace {
   /** A str as the one type it is to python, however c++ holds it. */
   Type asPythonSeesIt(const Type& type) {
      return type.isAStringView() ? Type(BuiltinType::Str) : type;
   }
}

std::optional<Type> typeOfBooleanOperation(BinaryOperation operation, const Type& left, const Type& right) {
   const Type answered = asPythonSeesIt(right);
   if (asPythonSeesIt(left) == answered) {
      return answered;
   }
   if (operation == BinaryOperation::Or && left.is(BuiltinType::Optional)
       && asPythonSeesIt(left.getValueType()) == answered) {
      return answered;
   }
   return std::nullopt;
}

namespace {

   /**
    * @brief The kinds python joins to another of their own kind, and repeats by a count.
    */
   bool isASequence(const Type& type) {
      return type.is(BuiltinType::Str) || type.is(BuiltinType::List) || type.is(BuiltinType::Tuple);
   }

   /**
    * @brief What may stand as a repetition count. A float is python's TypeError.
    */
   bool isAWholeNumber(const Type& type) {
      return type.is(BuiltinType::Int) || type.is(BuiltinType::Bool);
   }

}

namespace {

   /**
    * Whole numbers take every bitwise operator, and nothing else takes a shift. A float
    * is python's TypeError. '&', '|' and '^' between two sets are intersection, union
    * and symmetric difference, and '|' between two dicts a merge, none of which has a
    * c++ operator to be written as.
    */
   OperandFit bitwiseOperandsFit(BinaryOperation operation, const Type& left, const Type& right) {
      if (isAWholeNumber(left) && isAWholeNumber(right)) {
         return OperandFit::Works;
      }
      const bool shifts = operation == BinaryOperation::LeftShift || operation == BinaryOperation::RightShift;
      const bool setsMeet = left.is(BuiltinType::Set) && right.is(BuiltinType::Set);
      const bool dictsMerge
         = operation == BinaryOperation::BitOr && left.is(BuiltinType::Dict) && right.is(BuiltinType::Dict);
      return !shifts && (setsMeet || dictsMerge) ? OperandFit::NoCppMeaningYet : OperandFit::RefusedByPython;
   }

}

namespace {

   /** python joins two of a kind with '+', and nothing else. */
   OperandFit joinedOperandsFit(const Type& left, const Type& right) {
      if (left.getKind() != right.getKind() || !isASequence(left)) {
         return OperandFit::RefusedByPython;
      }
      //an element type not known yet is an empty list's, refused where it stands
      const auto heldNothingKnown = [](const Type& list) {
         return list.getParameters().empty() || list.getParameters().front().is(BuiltinType::Unknown);
      };
      //a list is joined by fastidious::concat, into a list of the one element type
      //both hold; a tuple keeps a type per position, so joining two makes a wider type
      const bool listsOfOneType
         = left.is(BuiltinType::List)
        && (heldNothingKnown(left) || heldNothingKnown(right) || describe(left, true) == describe(right, true));
      return left.is(BuiltinType::Str) || listsOfOneType ? OperandFit::Works : OperandFit::NoCppMeaningYet;
   }

}

OperandFit operandsFit(BinaryOperation operation, const Type& left, const Type& right) {
   if (!isArithmetic(operation)) {
      return OperandFit::Works;
   }
   const Type leftHeld = heldByAnOptional(left);
   const Type rightHeld = heldByAnOptional(right);
   if (leftHeld.is(BuiltinType::Unknown) || rightHeld.is(BuiltinType::Unknown)) {
      return OperandFit::Works;
   }
   if (isBitwise(operation)) {
      return bitwiseOperandsFit(operation, leftHeld, rightHeld);
   }
   //a bool is an int is a float, and all three of them add, subtract and multiply
   if (numericRank(leftHeld) >= 0 && numericRank(rightHeld) >= 0) {
      return OperandFit::Works;
   }
   if (operation == BinaryOperation::Power || operation == BinaryOperation::Slash
       || operation == BinaryOperation::FloorDivide || operation == BinaryOperation::Modulo) {
      return OperandFit::RefusedByPython;   //python raises and divides only numbers
   }
   if (operation == BinaryOperation::Star) {
      //a sequence repeated a whole number of times, whichever side the count is on
      const bool repeated
         = (isASequence(leftHeld) && isAWholeNumber(rightHeld)) || (isASequence(rightHeld) && isAWholeNumber(leftHeld));
      if (!repeated) {
         return OperandFit::RefusedByPython;
      }
      //a str goes through fastidious::repeat and a list is built by hand; a tuple keeps
      //a type per position, so repeating one makes a WIDER type rather than a longer value
      return leftHeld.is(BuiltinType::Tuple) || rightHeld.is(BuiltinType::Tuple) ? OperandFit::NoCppMeaningYet
                                                                                 : OperandFit::Works;
   }
   if (operation == BinaryOperation::Plus) {
      return joinedOperandsFit(leftHeld, rightHeld);
   }
   //subtraction, where set difference is all python has left
   return leftHeld.is(BuiltinType::Set) && rightHeld.is(BuiltinType::Set) ? OperandFit::NoCppMeaningYet
                                                                          : OperandFit::RefusedByPython;
}

namespace ir {

   Type BinaryExpr::getType() const {
      return typeOfBinaryOperation(myOperation, leftExpression->getType(), rightExpression->getType());
   }

}

Type BinaryExpr::getType() const {
   //python raises an int to an int it can see is not negative as an int, and to any
   //other as a float - 2 ** -1 is 0.5
   if (myOperation == BinaryOperation::Power && !raisesToAWrittenOutWholeNumber()) {
      return BuiltinType::Float;
   }
   //'/' is true division, and answers a float whatever it divides
   if (myOperation == BinaryOperation::Slash) {
      return BuiltinType::Float;
   }
   return typeOfBinaryOperation(myOperation, leftExpression->getType(), rightExpression->getType());
}

bool BinaryExpr::raisesToAWrittenOutWholeNumber() const {
   const auto isWhole = [](const Type& type) {
      const Type held = heldByAnOptional(type);
      return held.is(BuiltinType::Int) || held.is(BuiltinType::Bool);
   };
   if (myOperation != BinaryOperation::Power || !isWhole(leftExpression->getType())
       || !isWhole(rightExpression->getType())) {
      return false;
   }
   const ConstantNumber exponent = wholeNumberValueOf(*rightExpression);
   return exponent.isConstant && !exponent.overflowed && exponent.value >= 0;
}

/**
 * @brief '/' as python means it, which is true division.
 *
 * Two written-out numbers are divided here. Between two ints c++'s '/' truncates, so
 * the left one is made a double first; a float on either side divides as it stands.
 */
std::unique_ptr<ir::ExpressionNode> BinaryExpr::loweredDivision() const {
   const auto* const dividend = dynamic_cast<const NumberExpr*>(leftExpression.get());
   const auto* const divisor = dynamic_cast<const NumberExpr*>(rightExpression.get());
   if (dividend != nullptr && divisor != nullptr) {
      const auto asDouble = [](const NumberExpr& number) {
         return std::visit([](auto value) { return static_cast<double>(value); }, number.getNumber());
      };
      return std::make_unique<ir::NumberExpr>(
         std::variant<double, int, long long> {asDouble(*dividend) / asDouble(*divisor)});
   }
   const auto isWhole = [](const Type& type) {
      const Type held = heldByAnOptional(type);
      return held.is(BuiltinType::Int) || held.is(BuiltinType::Bool);
   };
   std::unique_ptr<ir::ExpressionNode> left = leftExpression->cloneAsIr();
   if (isWhole(leftExpression->getType()) && isWhole(rightExpression->getType())) {
      std::unique_ptr<ir::ArgumentListNode> converted = std::make_unique<ir::ArgumentListNode>();
      converted->append(leftExpression->getType().is(BuiltinType::Optional) ? cloneAsIrValueOf(*leftExpression)
                                                                            : std::move(left));
      left = std::make_unique<ir::CallExpr>(std::make_unique<ir::NameExpr>("static_cast<double>", BuiltinType::Float),
                                            std::move(converted));
   }
   return std::make_unique<ir::BinaryExpr>(std::move(left), BinaryOperation::Slash, rightExpression->cloneAsIr());
}

/**
 * @brief '//' and '%' as python means them, which floor where c++ truncates.
 *
 * Two whole numbers written out are worked out here. Anything else goes through the
 * runtime header, the sign of an operand being something only a run knows.
 */
std::unique_ptr<ir::ExpressionNode> BinaryExpr::loweredFlooredDivision() const {
   if (const ConstantNumber answered = wholeNumberValueOf(*this); answered.isConstant && !answered.overflowed) {
      return std::make_unique<ir::NumberExpr>(std::variant<double, int, long long> {answered.value});
   }
   const auto operand = [](const ExpressionNode& side) {
      return side.getType().is(BuiltinType::Optional) ? cloneAsIrValueOf(side) : side.cloneAsIr();
   };
   std::unique_ptr<ir::ArgumentListNode> arguments = std::make_unique<ir::ArgumentListNode>();
   arguments->append(operand(*leftExpression));
   arguments->append(operand(*rightExpression));
   std::unique_ptr<ir::NameExpr> callee = std::make_unique<ir::NameExpr>(
      myOperation == BinaryOperation::Modulo ? "fastidious::modulo" : "fastidious::floor_divide", getType());
   callee->setRuntimeHeader("fastidious/arithmetic.hpp");
   return std::make_unique<ir::CallExpr>(std::move(callee), std::move(arguments));
}

/**
 * @brief '<<' and '>>' as python means them.
 *
 * c++ has the same operators, and they agree with python's for any count from zero to
 * one less than the width - c++20 shifts a negative number as python does. A count
 * outside that is undefined behaviour in c++, where python raises for a negative one
 * and keeps going for a wide one, so a count only a run knows goes through the runtime
 * header. A count written out is shifted by as it stands, and two whole numbers written
 * out are worked out here.
 */
std::unique_ptr<ir::ExpressionNode> BinaryExpr::loweredShift() const {
   if (const ConstantNumber answered = wholeNumberValueOf(*this); answered.isConstant && !answered.overflowed) {
      return std::make_unique<ir::NumberExpr>(std::variant<double, int, long long> {answered.value});
   }
   const auto operand = [](const ExpressionNode& side) {
      return side.getType().is(BuiltinType::Optional) ? cloneAsIrValueOf(side) : side.cloneAsIr();
   };
   //an int is at least 32 bits wide wherever fastidious runs
   constexpr long long narrowestWidth = 32;
   const ConstantNumber count = wholeNumberValueOf(*rightExpression);
   if (count.isConstant && count.value >= 0 && count.value < narrowestWidth) {
      return std::make_unique<ir::BinaryExpr>(operand(*leftExpression), myOperation, operand(*rightExpression));
   }
   std::unique_ptr<ir::ArgumentListNode> arguments = std::make_unique<ir::ArgumentListNode>();
   arguments->append(operand(*leftExpression));
   arguments->append(operand(*rightExpression));
   std::unique_ptr<ir::NameExpr> callee = std::make_unique<ir::NameExpr>(
      myOperation == BinaryOperation::LeftShift ? "fastidious::shift_left" : "fastidious::shift_right", getType());
   callee->setRuntimeHeader("fastidious/arithmetic.hpp");
   return std::make_unique<ir::CallExpr>(std::move(callee), std::move(arguments));
}

/**
 * @brief '**' as c++ writes it, there being no operator for it.
 *
 * Two numbers written out are worked out here, as the other operators' are. A float
 * result is std::pow, or std::sqrt where the exponent is 0.5; an int one goes through
 * the runtime header, c++ having no integer power.
 */
std::unique_ptr<ir::ExpressionNode> BinaryExpr::loweredPower() const {
   if (const ConstantNumber answered = wholeNumberValueOf(*this); answered.isConstant && !answered.overflowed) {
      return std::make_unique<ir::NumberExpr>(std::variant<double, int, long long> {answered.value});
   }
   const auto operand = [](const ExpressionNode& side) {
      return side.getType().is(BuiltinType::Optional) ? cloneAsIrValueOf(side) : side.cloneAsIr();
   };
   const auto* const exponent = dynamic_cast<const NumberExpr*>(rightExpression.get());
   const std::variant<double, int, long long> written
      = exponent == nullptr ? std::variant<double, int, long long> {0} : exponent->getNumber();
   const bool isAnInt = raisesToAWrittenOutWholeNumber();
   const bool isASquareRoot = !isAnInt && std::holds_alternative<double>(written) && std::get<double>(written) == 0.5;
   std::unique_ptr<ir::ArgumentListNode> arguments = std::make_unique<ir::ArgumentListNode>();
   arguments->append(operand(*leftExpression));
   if (!isASquareRoot) {
      arguments->append(operand(*rightExpression));
   }
   std::unique_ptr<ir::NameExpr> callee = std::make_unique<ir::NameExpr>(
      isAnInt ? "fastidious::power" : (isASquareRoot ? "std::sqrt" : "std::pow"), getType());
   callee->setRuntimeHeader(isAnInt ? "fastidious/arithmetic.hpp" : "<cmath>");
   return std::make_unique<ir::CallExpr>(std::move(callee), std::move(arguments));
}

namespace ir {
   bool BinaryExpr::isUsingCommandLineArguments() const {
      return leftExpression->isUsingCommandLineArguments() || rightExpression->isUsingCommandLineArguments();
   }
}
