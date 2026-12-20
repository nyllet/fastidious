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

class ExpressionNode;

namespace ir {

   class ExpressionNode;

   /**
    * Walking a container, which c++ writes the same way python does.
    */
   class ForStatementNode : public StatementNode {
   public:
      ForStatementNode(std::string loopVariable, std::unique_ptr<ExpressionNode> iterable,
                       std::unique_ptr<StatementList> statements);
      /** A loop unpacking each element into names: 'for key, value in ...'. */
      ForStatementNode(std::vector<std::string> unpackedVariables, std::unique_ptr<ExpressionNode> iterable,
                       std::unique_ptr<StatementList> statements);
      void accept(CodeGeneratingVisitor*) const override;
      const ExpressionNode* getIterable() const;
      const std::string& getLoopVariableName() const;
      /** Every name each element is unpacked into, empty when there is only one name. */
      const std::vector<std::string>& getUnpackedVariables() const;
      std::set<std::string> getSourceIncludes() const override;
      bool isUsingCommandLineArguments() const override;
      const StatementList* getStatements() const;
      bool needsStatementTerminator() const override;
      /** Whether only an assert() reads the loop's variables, so NDEBUG would leave them unused. */
      bool areVariablesReadOnlyByAsserts() const;
      void setVariablesReadOnlyByAsserts();

   private:
      std::string myLoopVariable;
      std::vector<std::string> myUnpackedVariables;
      std::unique_ptr<ExpressionNode> myIterable;
      std::unique_ptr<StatementList> myStatements;
      bool myVariablesAreReadOnlyByAsserts {false};
   };

   /**
    * Counting from one value to another, which is what python's range() means.
    * ir only: the parser sees a call to range, and lowering recognises it.
    */
   class CountedForStatement : public StatementNode {
   public:
      CountedForStatement(std::string loopVariable, Type counter, std::unique_ptr<ExpressionNode> start,
                          std::unique_ptr<ExpressionNode> stop, std::unique_ptr<ExpressionNode> step,
                          std::unique_ptr<StatementList> statements);
      /**
       * What the counter is declared as. python counts without a width, so the one c++
       * has to name is worked out from the bounds while lowering and remembered here.
       */
      const Type& getCounterType() const;
      void accept(CodeGeneratingVisitor*) const override;
      const std::string& getLoopVariableName() const;
      std::set<std::string> getSourceIncludes() const override;
      bool isUsingCommandLineArguments() const override;
      const ExpressionNode* getStart() const;
      const StatementList* getStatements() const;
      const ExpressionNode* getStep() const;
      const ExpressionNode* getStop() const;
      bool needsStatementTerminator() const override;

   private:
      std::string myLoopVariable;
      Type myCounterType;
      std::unique_ptr<ExpressionNode> myStart;
      std::unique_ptr<ExpressionNode> myStop;
      std::unique_ptr<ExpressionNode> myStep;
      std::unique_ptr<StatementList> myStatements;
   };

   /**
    * Reading a file a line at a time, which is what 'for line in f' means when f is
    * an open file. c++ has no iterator over a stream's lines, so the loop is the
    * std::getline idiom instead of a range-for.
    *
    * ir only, like CountedForStatement: the parser sees an ordinary for, and lowering
    * recognises that what is being walked is a file.
    */
   class LineForStatement : public StatementNode {
   public:
      LineForStatement(std::string loopVariable, std::unique_ptr<ExpressionNode> file,
                       std::unique_ptr<StatementList> statements);
      void accept(CodeGeneratingVisitor*) const override;
      const ExpressionNode* getFile() const;
      const std::string& getLoopVariableName() const;
      std::set<std::string> getSourceIncludes() const override;
      const StatementList* getStatements() const;
      bool isUsingCommandLineArguments() const override;
      bool needsStatementTerminator() const override;

   private:
      std::string myLoopVariable;
      std::unique_ptr<ExpressionNode> myFile;
      std::unique_ptr<StatementList> myStatements;
   };
}

class ForStatementNode : public StatementNode {
public:
   ForStatementNode(const yy::location&, const std::string&, std::unique_ptr<ExpressionNode>,
                    std::unique_ptr<StatementList>);
   ForStatementNode(const yy::location&, std::vector<std::string> unpackedVariables, std::unique_ptr<ExpressionNode>,
                    std::unique_ptr<StatementList>);
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::StatementNode> cloneAsIr() const override;
   /** The type each turn of the loop binds the loop variable to. */
   Type getLoopVariableType() const;
   const ExpressionNode* getExpression() const;
   const std::string& getLoopVariableName() const;
   const StatementList* getStatements() const;
   /** Every name of 'for key, value in d.items()', empty when there is only one. */
   const std::vector<std::string>& getUnpackedVariables() const;
   /** What the name at this place among them is bound to. */
   Type getUnpackedVariableType(std::size_t place) const;
   /** Whether the iterable is a call to .items() on a dict. */
   bool isIteratingDictItems() const;
   /** What each turn is handed before any of it is unpacked, where that is known. */
   Type getElementType() const;
   /** Whether the names unpack the elements, each a tuple of as many parts as there are names. */
   bool isUnpackingTuples() const;

private:
   std::unique_ptr<ir::ForStatementNode> markedReadOnlyByAsserts(std::unique_ptr<ir::ForStatementNode>) const;

   std::string myLoopVariable;
   std::vector<std::string> myUnpackedVariables;
   std::unique_ptr<ExpressionNode> myExpression;
   std::unique_ptr<StatementList> myStatements;
};
