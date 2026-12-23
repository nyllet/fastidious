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

#pragma once

#include <optional>
#include <set>
#include <string>
#include "builtin_types.hpp"
#include "ast/fastidious_abstract_syntax_node.hpp"

class NameExpr;

namespace ir {

   class ExpressionNode : public CppAbstractSyntaxNode {
   public:
      ExpressionNode();
      virtual ~ExpressionNode() override;   //a key function, see -Wweak-vtables
      virtual Type getType() const = 0;
      virtual bool isUsingCommandLineArguments() const;
   };
}

class ExpressionNode : public FastidiousAbstractSyntaxNode {
public:
   //every expression comes from somewhere in the source, so there is no such thing as
   //one without a location - and nothing ever built one
   ExpressionNode() = delete;
   explicit ExpressionNode(const yy::location& loc);
   //a node is owned by the tree it sits in, and travels by unique_ptr - so it is
   //neither copied nor moved out of it.
   ExpressionNode(const ExpressionNode&) = delete;
   ExpressionNode& operator=(const ExpressionNode&) = delete;
   ExpressionNode(ExpressionNode&&) = delete;
   ExpressionNode& operator=(ExpressionNode&&) = delete;
   virtual ~ExpressionNode() override;   //a key function, see -Wweak-vtables
   virtual std::unique_ptr<ir::ExpressionNode> cloneAsIr() const = 0;
   virtual Type getType() const = 0;
   /** The name a subscript written after this would be held by, or nullptr where there is none. */
   virtual NameExpr* nameAwaitingASubscript();
   /** Whether the source wrote this between brackets, which python reads as one operand. */
   bool isBracketed() const;
   void markBracketed();

private:
   bool myIsBracketed {false};
};

/**
 * @brief Whether python's idea of true differs from c++'s for this type.
 *
 * python calls an empty container false and a non-empty one true. c++ converts a
 * number, a pointer and a bool and nothing else, so a str, list, set or dict used
 * where a bool is wanted has to become a question about its size instead. A tuple
 * is deliberately not in that set: it has a fixed width, so the answer is known
 * while compiling and std::tuple has no empty() to ask anyway.
 */
bool needsEmptinessTest(const Type& type);

/** Whether an optional can hold a value python calls false: "", 0, False or an empty container. */
bool canBeFalseWhilePresent(const Type& optional);

/**
 * @brief An expression lowered for use where c++ wants a bool.
 *
 * `if text:` becomes `if (!text.empty())`, which is what python means by it. Anything
 * c++ already converts is lowered unchanged.
 */
std::unique_ptr<ir::ExpressionNode> cloneAsIrCondition(const ExpressionNode& expression);

/** `<expression>.empty()` - what `not text` means, and the inverse of the above. */
std::unique_ptr<ir::ExpressionNode> loweredAsAString(const ExpressionNode& expression);

/** A str lowered for a place that stores a std::string, where a view will not convert. */
std::unique_ptr<ir::ExpressionNode> loweredAsAnOwnedString(const ExpressionNode& expression);

/**
 * @brief Whether this reads one character out of a str, as in 'word[0]', or is the
 * character a loop over a str takes.
 *
 * python answers a str of one character, and c++ a char, which no std::string is built
 * from implicitly and which compares with a literal by its address.
 */
bool isACharacter(const ExpressionNode& expression);
/**
 * @brief An exception as python writes it out: the message it carries, nullptr for anything else.
 *
 * c++ answers that from what(), as a C string, so where it is concatenated it is made a
 * std::string first; a stream takes it as it is.
 */
std::unique_ptr<ir::ExpressionNode> loweredAsMessage(const ExpressionNode& expression, bool owned);

/**
 * @brief One of the expressions an 'and', an 'or' or a conditional answers, as the value
 * the whole answers: an optional proven present as what it holds, and a str owning its
 * characters, c++ giving the whole one type.
 */
std::unique_ptr<ir::ExpressionNode> loweredAsTheAnswer(const ExpressionNode& operand, const Type& answer);

/** The value of a declaration, owning its characters unless the declaration is a view. */
std::unique_ptr<ir::ExpressionNode> loweredForDeclaration(const ExpressionNode& value, const Type& declared);
std::unique_ptr<ir::ExpressionNode> cloneAsIrEmptinessTest(const ExpressionNode& expression);

/** `<expression>.value()` - an optional known to hold something, as what it holds. */
std::unique_ptr<ir::ExpressionNode> cloneAsIrValueOf(const ExpressionNode& optional);

/** `<expression>.has_value()` - what `x is not None` asks of an optional. */
std::unique_ptr<ir::ExpressionNode> cloneAsIrPresenceTest(const ExpressionNode& expression);

/**
 * @brief What a whole-number constant expression works out to, and what it cost.
 *
 * python computes with whatever width an answer needs. c++ computes a constant
 * expression of int literals IN int, so the two disagree the moment a step leaves
 * that range - which is what this reports, step by step rather than only at the end:
 * '2000000000 + 2000000000 - 2000000000' ends inside an int having left it on the way.
 */
struct ConstantNumber {
   bool isConstant {false};   //every leaf was a whole number this could work out
   bool exceededInt {false};  //some step did not fit an int, so c++ would not agree
   bool overflowed {false};   //some step left long long, which no c++ integer holds
   long long value {0};
};

ConstantNumber wholeNumberValueOf(const ExpressionNode& expression);

/** A number written out, whole or not, worked out as python works it out; nothing where a run supplies it. */
std::optional<double> numberValueOf(const ExpressionNode& expression);

/**
 * @brief Whether a constant of this type and value can be generated 'constexpr'.
 *
 * An arithmetic type or a bool, holding a value that is written out rather than worked
 * out while the program runs. A str is not one: constexpr std::string is a constant
 * expression only while the characters fit the small string buffer. A bare name is not
 * one either - it may stand for a constant that only a run can supply.
 */
bool isCompileTimeConstant(const Type& type, const ExpressionNode* value);

/** The type a compile time constant is declared with: a written-out str is a view. */
Type constantType(const Type& declared, const ExpressionNode* value);

/**
 * @brief The class this expression builds, or an empty string when it builds none.
 *
 * `Dog("Rex")` is a construction; `make_dog()` answers a Dog without being one, and
 * only the symbol table can tell them apart - so the question is asked while lowering
 * and the answer travels on the node.
 */
std::string constructedClassName(const ExpressionNode* value);
