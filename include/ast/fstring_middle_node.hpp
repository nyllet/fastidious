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
#include "ast/fastidious_abstract_syntax_node.hpp"
#include "ast/name_expr.hpp"

namespace ir {

   class FstringMiddleNode : public CppAbstractSyntaxNode {
   public:
      FstringMiddleNode(std::unique_ptr<ir::ExpressionNode>, std::string, std::string formatSpec);
      void accept(CodeGeneratingVisitor*) const override;
      const ExpressionNode* getExpression() const;
      /** The text after the ':' in a placeholder, empty when there was none. */
      const std::string& getFormatSpec() const;
      const std::string& getString() const;
      void appendText(const std::string&);
      std::set<std::string> getSourceIncludes() const override;
      bool isUsingCommandLineArguments() const;

   private:
      std::unique_ptr<ir::ExpressionNode> myExpression;
      std::string myString;
      std::string myFormatSpec;
   };

}

class FstringMiddleNode : public FastidiousAbstractSyntaxNode {
public:
   FstringMiddleNode() = default;
   FstringMiddleNode(const yy::location&, const std::string&);
   FstringMiddleNode(const yy::location&, std::unique_ptr<ExpressionNode>);
   FstringMiddleNode(const yy::location&, std::unique_ptr<ExpressionNode>, std::string formatSpec);
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   /** Lowered for concatenation, or, streamed, for a print that writes each piece in turn. */
   std::unique_ptr<ir::FstringMiddleNode> cloneAsIr(bool streamed = false) const;
   const ExpressionNode* getExpression() const;
   /** The text after the ':' in a placeholder, empty when there was none. */
   std::string loweredFormatSpec() const;
   std::unique_ptr<ir::FstringMiddleNode> loweredAsPaddedFloatText() const;
   const std::string& getFormatSpec() const;
   const std::string& getString() const;
   /** The letter after a '!', as in f"{name!r}", or empty when there was none. */
   const std::string& getConversion() const;
   void setConversion(std::string);
   /** What is wrong with a conversion as written, or empty for '!r', the one understood. */
   static std::string conversionProblem(const std::string& letter);
   /** What str(), or repr(), makes of the expression: the one placeholder of an f-string. */
   static std::unique_ptr<ir::FstringMiddleNode> loweredAsText(const ExpressionNode& expression, bool asRepr);

private:
   std::unique_ptr<ExpressionNode> myExpression;
   std::string myString;
   std::string myFormatSpec;
   std::string myConversion;
};
