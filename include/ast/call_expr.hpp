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

#include "ast/expression_node.hpp"
#include "ast/argument_list_node.hpp"

namespace ir {

   class CallExpr : public ir::ExpressionNode {
   public:
      CallExpr(std::unique_ptr<ExpressionNode>, std::unique_ptr<ArgumentListNode>);
      void accept(CodeGeneratingVisitor*) const override;
      const ir::ArgumentListNode* getArguments() const;
      const ir::ExpressionNode* getExpression() const;
      std::set<std::string> getSourceIncludes() const override;
      Type getType() const override;
      bool isUsingCommandLineArguments() const override;
      /** Whether this is the std::string a str was wrapped in so it could be stored. */
      bool ownsACopy() const;
      void setOwnsACopy();
      /**
       * What the call answers, worked out while there was still a symbol table to ask.
       *
       * The ir carries none, so a callee here is a bare name and can say nothing about
       * what calling it gives back - 'Dog("rex")' is a Dog only to the pass that can
       * look Dog up. Unset, getType() falls back to asking the callee, which is right
       * for a name lowering invented.
       */
      void setResolvedType(const Type&);

   private:
      std::unique_ptr<ArgumentListNode> myArguments;
      std::unique_ptr<ExpressionNode> myExpression;
      Type myResolvedType;
      bool myOwnsACopy {false};
   };

}

/**
 * @brief Whether fastidious has a c++ meaning for this method of this type.
 *
 * Answered beside the lowering that acts on it, so the two cannot drift apart.
 */
bool isLoweredMethod(const Type& receiver, const std::string& method);

/**
 * @brief Whether this method changes the container it is called on.
 *
 * Answered beside the same tables, which is what keeps a method added there from
 * being passed over here.
 */
bool changesItsReceiver(const Type& receiver, const std::string& method);

/**
 * @brief Which end of a list a pop() was asked for.
 *
 * python's pop(i) takes any position. The two that name an **end** are the ones c++
 * says in a line - 0 is the front, and -1 is the back, which is what a bare pop()
 * already means - where a position only a run can resolve has no such spelling and is
 * refused. The rule and the lowering ask this one question, so they cannot disagree
 * about which positions are understood.
 */
enum class PoppedEnd {
   Last,
   First,
   Between
};
PoppedEnd poppedEnd(const ArgumentListNode* arguments);

/**
 * @brief Whether this expression is a call to sys.exit, which never comes back.
 *
 * The walk that asks whether a path returns a value, the rule that refuses a
 * statement nothing can reach, and the lowering that drops the 'return' in front of
 * one all ask this - so none of the three can disagree with the others about which
 * calls end a block. Both spellings count, python binding the name either way.
 */
bool callsSysExit(const ExpressionNode* expression);

/** python's `list.extend(added)`, which `list += added` is as well: append_range(). */
std::unique_ptr<ir::ExpressionNode> loweredListExtension(const ExpressionNode& list, const ExpressionNode& added);

/** Whether this is a call of python's own zip(). */
bool isZip(const ExpressionNode& expression);

/** Whether this is a call of python's own enumerate(). */
bool isEnumerate(const ExpressionNode& expression);

/** What enumerate() counts from: its start, given by position or by name, or nothing for 0. */
const ExpressionNode* startOfEnumerate(const ArgumentListNode& arguments);

class CallExpr : public ExpressionNode {
public:
   CallExpr() = delete;   //every expression comes from somewhere in the source
   CallExpr(const yy::location&, std::unique_ptr<ExpressionNode>);
   CallExpr(const yy::location&, std::unique_ptr<ExpressionNode>, std::unique_ptr<ArgumentListNode>);
   CallExpr(const CallExpr&) = delete;
   CallExpr(CallExpr&&) = delete;
   CallExpr& operator=(const CallExpr&) = delete;
   CallExpr& operator=(CallExpr&&) = delete;
   ~CallExpr() override = default;

   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   const ArgumentListNode* getArguments() const;
   /** The arguments, each as the parameter it is handed to takes it, a view made to own its characters among them. */
   std::unique_ptr<ir::ArgumentListNode> loweredArgumentList() const;
   std::unique_ptr<ir::ExpressionNode> cloneAsIr() const override;
   const ExpressionNode* getExpression() const;
   /** "copy" or "deepcopy" where this is python's copy.copy or copy.deepcopy, and empty otherwise. */
   std::string copyFunction() const;
   Type getType() const override;
   /** The Callable this calls, where it calls a value rather than a function: Unknown otherwise. */
   Type getCalledCallable() const;
   /** Whether this is int() or float() converting to a kind of number a declaration can name. */
   bool convertsTo(const Type& declared) const;
   /** Tells int() or float() the c++ type a declaration stores it as, which it then converts to. */
   void noteDeclaredType(const Type& declared) const;

private:
   std::unique_ptr<ArgumentListNode> myArguments;
   std::unique_ptr<ExpressionNode> myExpression;
   mutable Type myDeclaredType;
};
