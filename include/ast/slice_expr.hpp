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
#include <set>
#include <string>
#include "ast/argument_list_node.hpp"
#include "ast/expression_node.hpp"
#include "builtin_types.hpp"

namespace ir {

   /**
    * @brief A copy of some of a container's elements, as the range of them it is built from.
    *
    * `std::views::drop` and `std::views::take` stop at the end rather than running past
    * it, which is what python's slice does with a bound beyond the end.
    */
   class SliceExpr : public ExpressionNode {
   public:
      SliceExpr(std::unique_ptr<ExpressionNode> container, std::optional<long long> dropped,
                std::optional<long long> taken, Type type, bool reversed);
      void accept(CodeGeneratingVisitor*) const override;
      const ExpressionNode* getContainer() const;
      /** How many elements are left out at the front, or nothing where none are. */
      const std::optional<long long>& getDropped() const;
      /** How many elements are kept after those, or nothing where the rest all are. */
      const std::optional<long long>& getTaken() const;
      /** Whether what is kept is read back to front, which is python's `[::-1]`. */
      bool isReversed() const;
      std::set<std::string> getSourceIncludes() const override;
      Type getType() const override;
      bool isUsingCommandLineArguments() const override;

   private:
      std::unique_ptr<ExpressionNode> myContainer;
      std::optional<long long> myDropped;
      std::optional<long long> myTaken;
      Type myType;
      bool myReversed;
   };

}

/**
 * @brief `container[start:stop:step]`, any of the three left out.
 *
 * The grammar builds the bounds first and hands the container over afterwards, the
 * container being what was written in front of the bracket.
 */
class SliceExpr : public ExpressionNode {
public:
   SliceExpr(const yy::location&, std::unique_ptr<ExpressionNode> start, std::unique_ptr<ExpressionNode> stop,
             std::unique_ptr<ExpressionNode> step);
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::ExpressionNode> cloneAsIr() const override;
   const ExpressionNode* getContainer() const;
   const ExpressionNode* getStart() const;
   const ExpressionNode* getStop() const;
   const ExpressionNode* getStep() const;
   /** A slice of a list is a list and one of a str a str. */
   Type getType() const override;
   void setContainer(std::unique_ptr<ExpressionNode> container, const yy::location& whole);
   /** Whether a step other than one is written, which the runtime walks rather than counts. */
   bool isStepped() const;
   /** The name or the attribute a slice of it changes, and nothing where there is none. */
   const ExpressionNode* namedContainer() const;
   /**
    * A call of the runtime function that changes the slice in place - erase_slice for a
    * del, and assign_slice, given the value, for an assignment.
    */
   std::unique_ptr<ir::ExpressionNode> loweredChange(const std::string& function,
                                                     std::unique_ptr<ir::ExpressionNode> value) const;

private:
   /** The container and the bounds, as the runtime's slice functions take them. */
   std::unique_ptr<ir::ArgumentListNode> loweredArguments(std::unique_ptr<ir::ExpressionNode> container,
                                                          bool stopWrittenOut) const;

   std::unique_ptr<ExpressionNode> myContainer;
   std::unique_ptr<ExpressionNode> myStart;
   std::unique_ptr<ExpressionNode> myStop;
   std::unique_ptr<ExpressionNode> myStep;
};
