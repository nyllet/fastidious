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
#include <vector>
#include "ast/parameter_list.hpp"
#include "ast/statement_node.hpp"
#include "ast/statement_list.hpp"

class SymbolTable;

namespace yy {
   class parser;
}

namespace ir {
   class FunctionDefNode;
   using FunctionDefList = std::vector<std::unique_ptr<FunctionDefNode>>;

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
      /**
       * Whether this method writes nothing of its instance, so is written `const`.
       *
       * A class instance is passed by const reference, and a const reference can call
       * only a const method - so without this a function handed an instance can call
       * none of its methods, whatever they do.
       */
      bool onlyReads() const;
      void setOnlyReads(bool);
      /** Statements from __enter__, run by the constructor after __init__'s own. */
      void appendToBody(std::unique_ptr<StatementNode>);
      bool isUsingCommandLineArguments() const override;
      bool needsStatementTerminator() const override;
      void setPrivate(bool);

   private:
      bool myIsPrivate {false};
      bool myIsStatic {false};
      bool myOnlyReads {false};
      std::string myInertFlag;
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
   SymbolTable* getCurrentSymbolTable() const;
   const std::string& getDocString() const;
   const std::string& getName() const;
   const ParameterList* getParameters() const;
   const Type& getReturnType() const;

   const StatementList* getStatements() const;
   bool isMain() const;
   bool isMemberFunction() const;
   /** Whether '@staticmethod' was written above the def. */
   bool isStatic() const;
   void setClassMember(bool);

private:
   bool isClassMember;
   bool myIsStatic {false};
   std::string name;
   std::unique_ptr<ParameterList> parameterList;
   Type myReturnType;
   SymbolTable* mySymbolTable;
   std::string docstring;
   std::unique_ptr<StatementList> myStatements;
};
