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
#include "ast/assign_statement_node.hpp"
#include "ast/statement_node.hpp"
#include "ast/function_def_node.hpp"

using FunctionDefList = std::vector<std::unique_ptr<FunctionDefNode>>;

/** A class attribute, with whatever comment was written above it. */
struct ClassAttributeSource {
   std::unique_ptr<AssignStatementNode> assignment;
   std::string leadingComment;
};
using ClassAttributeList = std::vector<ClassAttributeSource>;

/**
 * What the parser collects from a class body. A comment belongs to whatever member
 * comes after it, which is where it will be written in the generated c++.
 */
struct ClassBody {
   std::unique_ptr<FunctionDefList> functions;
   std::unique_ptr<ClassAttributeList> attributes;
   std::vector<std::string> pendingComments;

   /** The comments written since the last member, as one block, and forget them. */
   std::string takePendingComments();
};

namespace ir {

   struct MemberVariable {
      std::string name;
      Type type;
      bool isPrivate {false};
   };

   /**
    * An attribute defined in the class body itself, shared by every instance.
    */
   struct ClassAttribute {
      std::string name;
      Type type;
      std::unique_ptr<ExpressionNode> value;
      std::string leadingComment;
      bool isPrivate {false};
      //decided while lowering, the ir carrying no expression types of its own
      bool isCompileTimeConstant {false};
   };

   class ClassDef : public StatementNode {
   public:
      ClassDef() = delete;
      ClassDef(std::string docString, std::string name, std::string baseName,
               std::unique_ptr<FunctionDefList> functions, std::vector<MemberVariable> memberVariables,
               std::vector<ClassAttribute> classAttributes, std::string inertFlag);
      void accept(CodeGeneratingVisitor*) const override;
      /** The class this one derives from, or empty. */
      const std::string& getBaseName() const;
      void setBaseHeader(std::string);
      /** Whether the class is built by its base's constructor, having none of its own. */
      bool inheritsConstructors() const;
      void setInheritsConstructors(bool);
      const std::vector<ClassAttribute>& getClassAttributes() const;
      const std::string& getDocString() const;
      /** The moved-from flag this class declares, or empty where it does not end. */
      const std::string& getInertFlag() const;
      const FunctionDefList* getMemberFunctions() const;
      const std::vector<MemberVariable>& getMemberVariables() const;
      const std::string& getName() const;
      std::set<std::string> getSourceIncludes() const override;
      bool needsStatementTerminator() const override;

   private:
      std::string myDocString;
      std::string myName;
      std::string myBaseName;
      std::string myBaseHeader;
      bool myInheritsConstructors {false};
      std::unique_ptr<FunctionDefList> myFunctions;
      std::vector<MemberVariable> myMemberVariables;
      std::vector<ClassAttribute> myClassAttributes;
      std::string myInertFlag;
   };

   /**
    * A class's method bodies, which are written to a source file of their own rather
    * than into the header.
    *
    * A body left in the class is compiled where the header is included, which is above
    * everything the module declares - so a method calling a module level function could
    * not see it. Out of line, the body is compiled in a file that declares what it
    * calls. It is also what a c++ author writes once a method is longer than a line.
    */
   class ClassSource : public CppAbstractSyntaxNode {
   public:
      ClassSource() = delete;
      ClassSource(std::string name, std::unique_ptr<FunctionDefList> functions,
                  std::unique_ptr<FunctionDefList> declarations);
      void accept(CodeGeneratingVisitor*) const override;
      /** What the module declares, so a body may call any of it. */
      const FunctionDefList* getDeclarations() const;
      const FunctionDefList* getMemberFunctions() const;
      const std::string& getName() const;
      std::set<std::string> getSourceIncludes() const override;

   private:
      std::string myName;
      std::unique_ptr<FunctionDefList> myFunctions;
      std::unique_ptr<FunctionDefList> myDeclarations;
   };

}

class ClassDef : public StatementNode {
public:
   ClassDef() = delete;
   ClassDef(yy::parser* const, const yy::location&, const std::string&, std::string baseName,
            const yy::location& baseLocation, SymbolTable*, const std::string&, std::unique_ptr<FunctionDefList>,
            std::unique_ptr<ClassAttributeList>);
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::StatementNode> cloneAsIr() const override;
   /** The same methods, lowered for the source file that holds their bodies. */
   std::unique_ptr<ir::ClassSource> cloneAsIrSource(std::unique_ptr<ir::FunctionDefList> declarations) const;
   /** The class this one derives from, or empty. */
   const std::string& getBaseName() const;
   const ClassAttributeList* getClassAttributes() const;
   const std::string& getDocString() const;
   const FunctionDefList* getMemberFunctions() const;
   const std::string& getName() const;
   SymbolTable* getSymbolTable() const;

private:
   void refuseWhatCannotBeDerivedFrom(yy::parser* const, const yy::location& baseLocation) const;
   void markOverrides(yy::parser* const) const;
   std::string myDocString;
   std::string myName;
   std::string myBaseName;
   std::unique_ptr<FunctionDefList> myFunctions;
   std::unique_ptr<ClassAttributeList> myClassAttributes;
   SymbolTable* mySymbolTable;
};
