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

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "ast/argument_list_node.hpp"
#include "ast/parameter_list.hpp"
#include "ast/statement_node.hpp"
#include "ast/statement_list.hpp"

class SymbolTable;

namespace yy {
   class parser;
}

class CallExpr;

namespace ir {
   class FunctionDefNode;
   using FunctionDefList = std::vector<std::unique_ptr<FunctionDefNode>>;

   /** A member a constructor initialises before its body runs, and what it is given. */
   struct MemberInitialiser {
      std::string member;
      bool isPrivate {false};
      /** The assignment python wrote, kept so that the value below has an owner. */
      std::unique_ptr<StatementNode> assignment;
      const ExpressionNode* value {nullptr};
      /** Whatever was written above and beside the assignment. */
      std::string comment;
   };

   class FunctionDefNode : public StatementNode {
   public:
      FunctionDefNode() = delete;
      FunctionDefNode(std::string name, std::unique_ptr<ParameterList> parameters, Type returnType,
                      std::string docString, std::unique_ptr<StatementList> statements);
      void accept(CodeGeneratingVisitor*) const override;
      const std::string& getDocString() const;
      /**
       * The flag the destructor's guard reads, or empty where the class has none.
       *
       * A class that ends is moved rather than copied, and the object a move left
       * behind holds nothing - so its destructor must not run __del__ over it again.
       */
      const std::string& getInertFlag() const;
      void setInertFlag(std::string);
      const std::string& getName() const;
      const ParameterList* getParameters() const;
      const Type& getReturnType() const;
      std::set<std::string> getSignatureIncludes() const;
      std::set<std::string> getSourceIncludes() const override;
      const StatementList* getStatements() const;
      bool isConstructor() const;
      /**
       * The destructor is python's own __del__, or a context manager's __exit__. A class
       * declares at most one of the two: each runs exactly once as the object ends, and
       * c++ has one destructor to run them in.
       */
      bool isDestructor() const;
      bool isMain() const;
      bool isPrivate() const;
      /**
       * Whether this is a '@staticmethod', which c++ writes as a `static` member.
       *
       * It belongs to the class rather than to an object, so it takes no instance and
       * cannot be `const` - there is nothing for either word to be about.
       */
      bool isStatic() const;
      void setStatic(bool);
      /** Whether a derived class overrides it while it overrides nothing itself. */
      bool isVirtual() const;
      bool overrides() const;
      void setDispatch(bool introducesVirtual, bool replacesAnother);
      /**
       * Whether this method writes nothing of its instance, so is written `const`.
       *
       * A class instance is passed by const reference, and a const reference can call
       * only a const method - so without this a function handed an instance can call
       * none of its methods, whatever they do.
       */
      bool onlyReads() const;
      void setOnlyReads(bool);
      /** Whether this is __str__ or __repr__, written as the class's operator<<. */
      bool isStreamOperator() const;
      void setStreamOperator(bool);
      /**
       * @brief Run __enter__'s statements after __init__'s own.
       *
       * Each body is put in a block of its own where both have statements, since
       * python gives each method its own locals and the two may well declare the
       * same name.
       */
      void runAfterwards(std::unique_ptr<StatementList> enter);
      const std::vector<MemberInitialiser>& getMemberInitialisers() const;
      void addMemberInitialiser(MemberInitialiser);
      /** The base a constructor builds before its body runs, or empty. */
      const std::string& getBaseName() const;
      const ArgumentListNode* getBaseArguments() const;
      /** Whatever was written above and beside the call that builds the base. */
      const std::string& getBaseComment() const;
      void setBaseInitialiser(std::string base, std::string header, std::unique_ptr<ArgumentListNode> arguments,
                              std::string comment);
      bool isUsingCommandLineArguments() const override;
      bool needsStatementTerminator() const override;
      void setPrivate(bool);
      /** Whether this is a local of the function around it, written as a lambda. */
      bool isLocal() const;
      void setLocal(bool);

   private:
      bool myIsPrivate {false};
      bool myIsStatic {false};
      bool myIsVirtual {false};
      bool myOverrides {false};
      bool myOnlyReads {false};
      bool myIsStreamOperator {false};
      bool myIsLocal {false};
      std::string myInertFlag;
      std::string myBaseName;
      std::string myBaseHeader;
      std::unique_ptr<ArgumentListNode> myBaseArguments;
      std::string myBaseComment;
      std::vector<MemberInitialiser> myMemberInitialisers;
      std::string name;
      std::unique_ptr<ParameterList> parameterList;
      Type myReturnType;
      std::string docstring;
      std::unique_ptr<StatementList> myStatements;
   };
}

class FunctionDefNode : public StatementNode {
public:
   FunctionDefNode();
   FunctionDefNode(yy::parser* const, const yy::location&, const std::string&, std::unique_ptr<ParameterList>,
                   const Type&, SymbolTable*, const std::string&, std::unique_ptr<StatementList>, const std::string&);
   /** Enters the parameters into the table the body is about to be parsed into. */
   static void declareParameters(SymbolTable* table, const ParameterList& parameters, const yy::location& loc);
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::StatementNode> cloneAsIr() const override;
   std::unique_ptr<ir::FunctionDefNode> cloneAsIrFunctionDef() const;
   /**
    * @brief The 'super().__init__(...)' a derived class's constructor opens with, or nullptr.
    *
    * It is the only place c++ can build a base, its initializer list running before the
    * body, so it is not a statement of the body at all.
    */
   const CallExpr* getBaseInitialiser() const;
   SymbolTable* getCurrentSymbolTable() const;
   const std::string& getDocString() const;
   const std::string& getName() const;
   const ParameterList* getParameters() const;
   const Type& getReturnType() const;

   const StatementList* getStatements() const;
   bool isMain() const;
   bool isMemberFunction() const;
   /** Whether this was declared inside another function, whose local it then is. */
   bool isNested() const;
   /** Whether '@staticmethod' was written above the def. */
   bool isStatic() const;
   void setClassMember(bool);

private:
   /** Where the base initialiser stands among the statements, or none. */
   std::optional<std::size_t> baseInitialiserPosition() const;
   std::size_t memberInitialisers(std::size_t from, const SymbolTable* declaring,
                                  std::vector<ir::MemberInitialiser>& into) const;
   bool isClassMember;
   bool myIsStatic {false};
   bool myIsNested {false};
   std::string name;
   std::unique_ptr<ParameterList> parameterList;
   Type myReturnType;
   SymbolTable* mySymbolTable;
   std::string docstring;
   std::unique_ptr<StatementList> myStatements;
};
