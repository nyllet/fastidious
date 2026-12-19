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

#include <memory>
#include <optional>
#include <string>
#include "ast/expression_node.hpp"

enum class BinaryOperation {
   And,
   BitAnd,
   BitOr,
   BitXor,
   EqEqual,
   FloorDivide,
   Greater,
   GreaterEqual,
   //ir only: nothing in python parses to this. Lowering builds it for f.write(x),
   //c++ writing to a stream with << where python calls a method
   StreamInsertion,
   In,
   Is,
   IsNot,
   LeftShift,
   Less,
   LessEqual,
   Minus,
   Modulo,
   NotEqual,
   NotIn,
   Or,
   Plus,
   Power,
   RightShift,
   Slash,
   Star
};

/**
 * @brief Whether this operation asks a question rather than working a value out.
 *
 * These are the operations python lets an author chain, which is why the question is
 * worth asking: a switch keeps -Werror=switch enumerating a new operation here.
 */
bool isAComparison(BinaryOperation operation);

/** Whether this is python's 'and' or 'or', which answer one of their operands. */
bool isBooleanOperation(BinaryOperation operation);

/** Whether this works a number out, bitwise operators included. */
bool isArithmetic(BinaryOperation operation);

/** Whether this is one of python's bitwise operators: '&', '|', '^', '<<' or '>>'. */
bool isBitwise(BinaryOperation operation);

/** Whether this is '<', '<=', '>' or '>='. */
bool isOrdering(BinaryOperation operation);

/**
 * @brief What two operand kinds mean together, for arithmetic and joining.
 *
 * python answers all three of these and fastidious has to tell them apart, because the
 * generated c++ fails differently for each: `"alpha" + 1` is pointer arithmetic that
 * compiles and answers `lpha`, where two lists are refused by the c++ compiler.
 */
enum class OperandFit {
   //the two kinds mean something together, and fastidious writes it
   Works,
   //python refuses the pair itself, and so does mypy
   RefusedByPython,
   //python answers it and fastidious has no c++ for it yet
   NoCppMeaningYet
};

/**
 * @brief Which of those three an operation's operands are.
 *
 * This is what lets `typeOfBinaryOperation` assume two non-numeric operands agree
 * about their kind: without it that assumption is simply false, and `'alpha' - 'beta'`
 * is typed Str and written out as a subtraction of two string literals.
 *
 * An Unknown operand answers Works, an imported function's return type not being
 * resolved here - refusing it would trade a build failure for a false refusal.
 */
OperandFit operandsFit(BinaryOperation operation, const Type& left, const Type& right);

/**
 * @brief What an 'and' or an 'or' answers as a value, or nothing where python's answer
 * would be one of two types.
 *
 * python answers one of the operands, so they have to agree. The one exception is an
 * optional on the left of an 'or', which answers what it holds or the right operand -
 * the shape `name or "stranger"` takes when `name` may be None.
 */
std::optional<Type> typeOfBooleanOperation(BinaryOperation operation, const Type& left, const Type& right);

namespace ir {

   /**
    * @brief `condition ? whenTrue : whenFalse`.
    *
    * ir only: nothing in python parses to it. An 'and' or an 'or' whose answer is used
    * as a value lowers to it, python answering one of the operands where '||' answers
    * a bool.
    */
   class ConditionalExpr : public ExpressionNode {
   public:
      ConditionalExpr(std::unique_ptr<ExpressionNode> condition, std::unique_ptr<ExpressionNode> whenTrue,
                      std::unique_ptr<ExpressionNode> whenFalse, Type answer);
      void accept(CodeGeneratingVisitor*) const override;
      const ExpressionNode* getCondition() const;
      const ExpressionNode* getWhenTrue() const;
      const ExpressionNode* getWhenFalse() const;
      std::set<std::string> getSourceIncludes() const override;
      Type getType() const override;
      bool isUsingCommandLineArguments() const override;

   private:
      std::unique_ptr<ExpressionNode> myCondition;
      std::unique_ptr<ExpressionNode> myWhenTrue;
      std::unique_ptr<ExpressionNode> myWhenFalse;
      Type myType;
   };

   class BinaryExpr : public ExpressionNode {
   public:
      BinaryExpr(std::unique_ptr<ExpressionNode>, BinaryOperation, std::unique_ptr<ExpressionNode>);
      void accept(CodeGeneratingVisitor*) const override;
      const ir::ExpressionNode* getLeftExpression() const;
      BinaryOperation getOperation() const;
      const ir::ExpressionNode* getRightExpression() const;
      std::set<std::string> getSourceIncludes() const override;
      Type getType() const override;
      bool isUsingCommandLineArguments() const override;

   private:
      std::unique_ptr<ExpressionNode> leftExpression;
      std::unique_ptr<ExpressionNode> rightExpression;
      BinaryOperation myOperation;
   };

}

class BinaryExpr : public ExpressionNode {
public:
   BinaryExpr(const yy::location&, std::unique_ptr<ExpressionNode>, BinaryOperation, std::unique_ptr<ExpressionNode>);

   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::ExpressionNode> cloneAsIr() const override;
   /** The side a None is compared against with 'is', or nothing where neither side is one. */
   const ExpressionNode* comparedAgainstNone() const;
   const ExpressionNode* getLeftExpression() const;
   BinaryOperation getOperation() const;
   const ExpressionNode* getRightExpression() const;
   bool isRepetition() const;
   bool looksUpAKey() const;
   std::unique_ptr<ir::ExpressionNode> loweredCharacterComparison() const;
   std::unique_ptr<ir::ExpressionNode> loweredMixedContainerEquality() const;
   std::unique_ptr<ir::ExpressionNode> loweredConstantComparison() const;
   std::unique_ptr<ir::ExpressionNode> loweredIntegerComparison() const;
   std::unique_ptr<ir::ExpressionNode> loweredEmptinessComparison() const;
   std::unique_ptr<ir::ExpressionNode> loweredRepetition() const;
   /** The optional an 'is None' asks about, whichever side of it was written first. */
   const ExpressionNode* optionalComparedWithNone() const;
   /** The characters a repetition stands for, where they can be worked out here. */
   std::optional<std::string> repeatedTextWrittenOut() const;
   /** Whether '**' raises an int to an int written out, the one way it answers an int. */
   bool raisesToAWrittenOutWholeNumber() const;
   /** An 'and' or an 'or' as '&&' or '||', for where only its truth is asked. */
   std::unique_ptr<ir::ExpressionNode> cloneAsIrTruth() const;

   Type getType() const override;

private:
   std::unique_ptr<ExpressionNode> leftExpression;
   std::unique_ptr<ExpressionNode> rightExpression;
   BinaryOperation myOperation;

   std::unique_ptr<ir::ExpressionNode> loweredAsAValue() const;
   std::unique_ptr<ir::ExpressionNode> loweredPower() const;
   std::unique_ptr<ir::ExpressionNode> loweredDivision() const;
   std::unique_ptr<ir::ExpressionNode> loweredFlooredDivision() const;
   std::unique_ptr<ir::ExpressionNode> loweredShift() const;
   std::unique_ptr<ir::ExpressionNode> loweredArithmetic() const;
};
