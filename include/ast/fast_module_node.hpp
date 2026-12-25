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

#include <set>
#include <string>
#include "ast/class_def.hpp"
#include "ast/fastidious_abstract_syntax_node.hpp"
#include "ast/if_statement.hpp"
#include "ast/statement_list.hpp"

namespace ir {

   /**
    * The declarations of a module, so that a module that imports it can call them.
    * ir only: the parser has no such concept, lowering decides that the file exists.
    */
   class ModuleHeader : public CppAbstractSyntaxNode {
   public:
      ModuleHeader(std::string docString, std::unique_ptr<FunctionDefList> functions,
                   std::unique_ptr<StatementList> constants);
      void accept(CodeGeneratingVisitor*) const override;
      const StatementList* getConstants() const;
      const std::string& getDocString() const;
      const FunctionDefList* getFunctions() const;
      std::set<std::string> getSourceIncludes() const override;

   private:
      std::string myDocString;
      std::unique_ptr<FunctionDefList> myFunctions;
      /** A module level name is a constant, and one another module may read. */
      std::unique_ptr<StatementList> myConstants;
   };

   class FastModuleNode : public CppAbstractSyntaxNode {
   public:
      FastModuleNode(std::string leadingComment, std::string docString, std::unique_ptr<StatementList> statements,
                     std::set<std::string> extraIncludes, std::unique_ptr<FunctionDefList> declarations,
                     bool isRootModule);
      void accept(CodeGeneratingVisitor*) const override;
      /** What this file declares before it defines anything, so order stops mattering. */
      const FunctionDefList* getDeclarations() const;
      /** Whatever was written above the module docstring, a licence header typically. */
      const std::string& getLeadingComment() const;
      const std::string& getMainDocString() const;
      std::set<std::string> getSourceIncludes() const override;
      const StatementList* getStatements() const;
      bool hasMainFunction() const;
      bool hasMainIf() const;
      bool isRootModule() const;
      /** A header this source defines what is in, so that reading those is no reason to include it. */
      void setDefinedHere(std::string header);

   private:
      std::string myDefinedHere;
      std::string myLeadingComment;
      std::string myDocString;
      std::unique_ptr<StatementList> myStatements;
      std::set<std::string> myExtraIncludes;
      std::unique_ptr<FunctionDefList> myDeclarations;
      //only the module fastidious was asked to transpile writes the build file
      bool myIsRootModule {false};
   };

}

class FastModuleNode : public FastidiousAbstractSyntaxNode {
public:
   //no default constructor on purpose: the grammar is the only thing that builds one,
   //and it always has the whole module to hand. Without it there is no way to make an
   //empty one that nothing would know what to do with
   FastModuleNode(const yy::location&, std::string leadingComment, const std::string&, std::unique_ptr<StatementList>);
   FastModuleNode(const FastModuleNode&) = delete;
   FastModuleNode& operator=(const FastModuleNode&) = delete;
   virtual ~FastModuleNode() override = default;
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   /** Whatever was written above the module docstring, a licence header typically. */
   const std::string& getLeadingComment() const;
   const std::string& getMainDocString() const;
   std::vector<std::string> getImportedModules() const;
   const StatementList* getStatements() const;
   //There is deliberately no isUsingCommandLineArguments() here.
   //codegen asks the question of the ir:: nodes, never of this one.

private:
   std::string myLeadingComment;
   std::string myDocString;
   std::unique_ptr<StatementList> myStatements;
};
