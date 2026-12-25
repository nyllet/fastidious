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

#include "ast/statement_list.hpp"
#include "ast/statement_node.hpp"
#include "builtin_types.hpp"
#include <cstddef>
#include <optional>
#include <string>

class ExpressionNode;
class CallExpr;

namespace ir {

   class ArgumentListNode;
   class ExpressionNode;

   /**
    * @brief A scope whose resource releases itself when the block is left.
    *
    * That is what python's `with` means, and c++ says it with nothing but a pair of
    * braces: the stream's destructor runs however the block is left, an exception
    * included, which is exactly the guarantee `__exit__` gives. So there is no
    * try/catch here - one would be noise around a block that cannot fail to clean up.
    *
    * ir only in the sense that matters: the parser sees `with open(...) as f`, and
    * lowering has already decided which stream that is and what to throw when it
    * will not open.
    */
   class WithStatement : public StatementNode {
   public:
      WithStatement(std::string variable, Type type, bool appends, std::unique_ptr<ArgumentListNode> arguments,
                    std::unique_ptr<ExpressionNode> errorMessage, std::unique_ptr<StatementList> statements);
      void accept(CodeGeneratingVisitor*) const override;
      /**
       * What to throw when the resource did not open, or nothing when there is
       * nothing to check - a context manager of the author's own cannot fail the
       * way a file can.
       */
      const ExpressionNode* getErrorMessage() const;
      /** What the resource is constructed from - a file name, or a manager's arguments. */
      const ArgumentListNode* getArguments() const;
      std::set<std::string> getSourceIncludes() const override;
      const StatementList* getStatements() const;
      /** The type to declare the variable as, e.g. std::ifstream. */
      const Type& getType() const;
      const std::string& getVariableName() const;
      /** Whether the stream adds to the file rather than replacing it. */
      bool appends() const;
      bool isUsingCommandLineArguments() const override;
      bool needsStatementTerminator() const override;

   private:
      std::string myVariable;
      Type myType;
      bool myAppends;
      std::unique_ptr<ArgumentListNode> myArguments;
      std::unique_ptr<ExpressionNode> myErrorMessage;
      std::unique_ptr<StatementList> myStatements;
   };

}

class WithStatement : public StatementNode {
public:
   WithStatement(const yy::location&, std::unique_ptr<ExpressionNode>, const std::string&,
                 std::unique_ptr<StatementList>);
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::StatementNode> cloneAsIr() const override;
   const ExpressionNode* getExpression() const;

   /**
    * The four accessors below are about open(), not about with, and that is deliberate:
    * a with statement owns the expression it opens, so nothing else can reach that call.
    * Keeping them here is what stops open()'s shape - argument 0 is the file name,
    * argument 1 is the mode, a missing mode means "r" - being spelled out again
    * wherever somebody needs it. SemanticValidator and TypeInferenceVisitor both ask
    * through these names and neither indexes into the argument list itself.
    *
    * So this header is also where fastidious knows what open() looks like, which a
    * reader would not guess from the name of the class. The other half of that
    * knowledge is the name 'open' itself, matched here and in SemanticValidator, which
    * refuses the call anywhere but in a with - see README.md, and
    * tests/negative/files/open_without_with.py.
    */
   /** The file name open() was given, or nothing when this is not a call to open. */
   const ExpressionNode* getFileNameArgument() const;
   /** The mode open() was given, or nothing when it was left out. */
   const ExpressionNode* getModeArgument() const;
   /**
    * @brief The mode as a word, when it can be known while this is transpiled.
    *
    * A literal, or a name bound once to one. Nothing when a mode is written and its
    * value is only a run's to supply, which is no use here: the mode decides the TYPE
    * of the generated variable, a stream opened for reading and one opened for
    * writing being different c++ types, so the declaration cannot wait for it.
    */
   std::optional<std::string> writtenMode() const;
   /** The mode as a word - "r" when none was given, python's own default. */
   std::string getMode() const;
   /** How many positional arguments open() was given. */
   std::size_t getPositionalArgumentCount() const;
   /** The call this with opens, or nothing when it is not a plain call. */
   const CallExpr* getCall() const;
   /**
    * The class of the context manager this constructs, empty when it opens a file.
    * By value: the Type it comes from is built on the spot, so a reference into it
    * would dangle.
    */
   std::string getManagerClassName() const;
   /** The call to open() this with opens, or nothing when it is something else. */
   const CallExpr* getOpenCall() const;
   const StatementList* getStatements() const;
   /** The name after 'as', or empty where the with names nothing. */
   const std::string& getVariableName() const;

private:
   std::string loweredVariableName() const;

   std::unique_ptr<ExpressionNode> myExpression;
   std::unique_ptr<StatementList> myStatements;
   std::string myVariable;
   mutable std::string myInventedVariable;
};
