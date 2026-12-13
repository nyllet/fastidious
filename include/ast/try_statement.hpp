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
#include <vector>
#include "ast/expression_node.hpp"
#include "ast/statement_list.hpp"
#include "ast/statement_node.hpp"
#include "location.hh"

namespace ir {

   /** 'raise X(...)', which c++ spells 'throw X(...)'. */
   class RaiseStatement : public StatementNode {
   public:
      explicit RaiseStatement(std::unique_ptr<ExpressionNode> raised);
      void accept(CodeGeneratingVisitor*) const override;
      const ExpressionNode* getRaised() const;
      std::set<std::string> getSourceIncludes() const override;
      bool isUsingCommandLineArguments() const override;

   private:
      std::unique_ptr<ExpressionNode> myRaised;
   };

   /** One 'except X as e:', which c++ spells 'catch (const X& e)'. */
   struct ExceptClause {
      std::string className;
      std::string header;
      std::string variable;
      std::unique_ptr<StatementList> statements;
      std::string comment;
   };

   /** 'finally:', which runs from the destructor of a fastidious::finally declared before the try. */
   struct FinallyClause {
      std::unique_ptr<StatementList> statements;
      std::string comment;
   };

   class TryStatement : public StatementNode {
   public:
      TryStatement(std::unique_ptr<StatementList> statements, std::vector<ExceptClause> handlers,
                   std::optional<FinallyClause> cleanup);
      void accept(CodeGeneratingVisitor*) const override;
      const std::optional<FinallyClause>& getFinally() const;
      const std::vector<ExceptClause>& getHandlers() const;
      std::set<std::string> getSourceIncludes() const override;
      const StatementList* getStatements() const;
      bool isUsingCommandLineArguments() const override;
      bool needsStatementTerminator() const override;

   private:
      std::unique_ptr<StatementList> myStatements;
      std::vector<ExceptClause> myHandlers;
      std::optional<FinallyClause> myFinally;
   };

}

/** python's 'raise', of an object of a class derived from Exception. */
class RaiseStatement : public StatementNode {
public:
   RaiseStatement(const yy::location&, std::unique_ptr<ExpressionNode>);
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::StatementNode> cloneAsIr() const override;
   const ExpressionNode* getRaised() const;

private:
   std::unique_ptr<ExpressionNode> myRaised;
};

/** One 'except X as e:' of a try statement. */
class ExceptClause {
public:
   ExceptClause(const yy::location&, std::string className, std::string variable,
                std::unique_ptr<StatementList> statements);
   const std::string& getClassName() const;
   const std::string& getComment() const;
   const yy::location& getLocation() const;
   const StatementList* getStatements() const;
   const std::string& getVariable() const;
   void setComment(std::string);

private:
   yy::location myLocation;
   std::string myClassName;
   std::string myVariable;
   std::unique_ptr<StatementList> myStatements;
   std::string myComment;
};

/** The 'finally:' of a try statement. */
class FinallyClause {
public:
   FinallyClause(const yy::location&, std::unique_ptr<StatementList> statements);
   const std::string& getComment() const;
   const yy::location& getLocation() const;
   const StatementList* getStatements() const;
   void setComment(std::string);

private:
   yy::location myLocation;
   std::unique_ptr<StatementList> myStatements;
   std::string myComment;
};

class TryStatement : public StatementNode {
public:
   TryStatement(const yy::location&, std::unique_ptr<StatementList>, std::vector<std::unique_ptr<ExceptClause>>,
                std::unique_ptr<FinallyClause>);
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::StatementNode> cloneAsIr() const override;
   /** The body, each handler's and the finally block, in the order written. */
   std::vector<const StatementList*> getBlocks() const;
   /** The finally clause, null where there is none. */
   const FinallyClause* getFinally() const;
   const std::vector<std::unique_ptr<ExceptClause>>& getHandlers() const;
   const StatementList* getStatements() const;

private:
   std::unique_ptr<StatementList> myStatements;
   std::vector<std::unique_ptr<ExceptClause>> myHandlers;
   std::unique_ptr<FinallyClause> myFinally;
};
