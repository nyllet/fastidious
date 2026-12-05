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
#include <set>
#include "location.hh"

class CodeGeneratingVisitor;
class SemanticValidator;
class TypeInferenceVisitor;

namespace ir {

   class StatementList;

   class CppAbstractSyntaxNode {
   public:
      //declared here and defined in the .cpp so the class has a key function:
      //without one its vtable is emitted in every translation unit (-Wweak-vtables)
      virtual ~CppAbstractSyntaxNode();
      virtual void accept(CodeGeneratingVisitor*) const = 0;
      virtual std::set<std::string> getSourceIncludes() const {
         return {};
      };
   };

   class OutputFile : public CppAbstractSyntaxNode {
   public:
      OutputFile(std::string filePath, std::unique_ptr<CppAbstractSyntaxNode> content);
      void accept(CodeGeneratingVisitor*) const override;
      const CppAbstractSyntaxNode* getContent() const;
      //the path of the generated file, relative to the output directory
      const std::string& getFilePath() const;

   private:
      std::string myFilePath;
      std::unique_ptr<CppAbstractSyntaxNode> myContent;
   };

}

class FastidiousAbstractSyntaxNode {
public:
   FastidiousAbstractSyntaxNode() = default;
   explicit FastidiousAbstractSyntaxNode(const yy::location& loc) : myLocation(loc) {};
   FastidiousAbstractSyntaxNode(FastidiousAbstractSyntaxNode&&) = default;
   FastidiousAbstractSyntaxNode(const FastidiousAbstractSyntaxNode&) = delete;
   FastidiousAbstractSyntaxNode& operator=(const FastidiousAbstractSyntaxNode&) = delete;
   FastidiousAbstractSyntaxNode& operator=(FastidiousAbstractSyntaxNode&&) noexcept = default;  // Move assignment

   virtual void accept(SemanticValidator*) const = 0;
   virtual void accept(TypeInferenceVisitor*) const = 0;
   //out of line for the same reason as ir::CppAbstractSyntaxNode above
   virtual ~FastidiousAbstractSyntaxNode();
   const yy::location& getLocation() const {
      return myLocation;
   }

   void setLocation(const yy::location& loc) {
      myLocation = loc;
   }

protected:
   yy::location myLocation;
};
