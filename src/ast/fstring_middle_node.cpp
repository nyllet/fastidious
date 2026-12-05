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

#include "ast/fstring_middle_node.hpp"
#include "format_spec.hpp"
#include "ast/expression_node.hpp"
#include "ast/fastidious_abstract_syntax_node.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"
#include <memory>
#include <set>
#include <string>
#include <utility>

namespace ir {
   FstringMiddleNode::FstringMiddleNode(std::unique_ptr<ir::ExpressionNode> name, std::string str,
                                        std::string formatSpec)
      : myExpression(std::move(name)), myString(std::move(str)), myFormatSpec(std::move(formatSpec)) {
   }
}

FstringMiddleNode::FstringMiddleNode(const yy::location& loc, const std::string& str)
   : FastidiousAbstractSyntaxNode(loc), myExpression(nullptr), myString(str) {
}

FstringMiddleNode::FstringMiddleNode(const yy::location& loc, std::unique_ptr<ExpressionNode> en)
   : FastidiousAbstractSyntaxNode(loc), myExpression(std::move(en)) {
}

FstringMiddleNode::FstringMiddleNode(const yy::location& loc, std::unique_ptr<ExpressionNode> en,
                                     std::string formatSpec)
   : FastidiousAbstractSyntaxNode(loc), myExpression(std::move(en)), myFormatSpec(std::move(formatSpec)) {
}

namespace ir {
   void FstringMiddleNode::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void FstringMiddleNode::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void FstringMiddleNode::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

/**
 * The spec as c++ reads it, which for a str is not always as python writes it.
 *
 * python's '0' in front of a width fills a str with zeros; c++ has that flag for
 * numbers alone and refuses it while compiling. Written as the fill character it
 * already means, the two print the same text. Everything else travels unchanged,
 * the two languages having drawn the spec from one grammar.
 */
std::string FstringMiddleNode::loweredFormatSpec() const {
   if (myExpression == nullptr) {
      return myFormatSpec;
   }
   const format_spec::Parts parts = format_spec::partsOf(myFormatSpec);
   if (!parts.understood) {
      return myFormatSpec;
   }
   if (myExpression->getType().is(BuiltinType::Str)) {
      return format_spec::asWrittenForAStr(parts);
   }
   //a width of nought pads nothing in python and cannot be written in c++ at all, the
   //width being checked while compiling. A spec that names a real width travels as the
   //author wrote it
   return parts.width == 0 ? format_spec::asWrittenWithoutPadding(parts) : myFormatSpec;
}

std::unique_ptr<ir::FstringMiddleNode> FstringMiddleNode::cloneAsIr() const {
   //a literal piece of an f-string has no expression, only text. A placeholder with no
   //spec is concatenated, where a view will not convert; one with a spec is handed to
   //std::format, which reads a view quite happily - the branches writeExpression takes
   std::unique_ptr<ir::ExpressionNode> placeholder;
   if (myExpression != nullptr) {
      placeholder = myFormatSpec.empty() ? loweredAsAnOwnedString(*myExpression) : myExpression->cloneAsIr();
   }
   return std::make_unique<ir::FstringMiddleNode>(std::move(placeholder), myString, loweredFormatSpec());
}

namespace ir {
   const ir::ExpressionNode* FstringMiddleNode::getExpression() const {
      //a literal piece of an f-string has no expression, only text
      return myExpression.get();
   }

   std::set<std::string> FstringMiddleNode::getSourceIncludes() const {
      if (myExpression == nullptr) {
         return {};
      }
      std::set<std::string> retval = myExpression->getSourceIncludes();
      if (!myFormatSpec.empty()) {
         //a spec becomes a std::format call, which answers the std::string itself
         retval.insert("<format>");
         return retval;
      }
      //what a placeholder needs is whatever it is converted WITH, so these are the
      //branches writeExpression() takes for one
      const Type type = myExpression->getType();
      if (needsTheFormatHeader(type)) {
         retval.insert("\"fastidious/format.hpp\"");
      } else if (type.is(BuiltinType::Float)) {
         retval.insert("<format>"); //a float the author named keeps c++'s spelling
      } else if (type.is(BuiltinType::Int) || type.is(BuiltinType::Bool)) {
         retval.insert("<string>"); //std::to_string, a placeholder being concatenated
      }
      return retval;
   }

   bool FstringMiddleNode::isUsingCommandLineArguments() const {
      return myExpression != nullptr && myExpression->isUsingCommandLineArguments();
   }
}

const ExpressionNode* FstringMiddleNode::getExpression() const {
   return myExpression.get();
}

namespace ir {
   const std::string& FstringMiddleNode::getFormatSpec() const {
      return myFormatSpec;
   }
}

const std::string& FstringMiddleNode::getFormatSpec() const {
   return myFormatSpec;
}

namespace ir {
   const std::string& FstringMiddleNode::getString() const {
      return myString;
   }
}

const std::string& FstringMiddleNode::getString() const {
   return myString;
}
