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
#include "ast/argument_list_node.hpp"
#include "ast/call_expr.hpp"
#include "ast/conditional_expr.hpp"
#include "ast/string_expr.hpp"
#include "ast/name_expr.hpp"
#include "ast/number_expr.hpp"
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
#include <variant>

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
   return parts.width == 0 ? format_spec::asWrittenWithoutPadding(parts) : format_spec::asWrittenForANumber(parts);
}

/**
 * @brief A float placeholder whose spec names no type, as python's text for it, padded.
 *
 * Without a type python writes a float the way str() does, a whole one keeping its
 * '.0', and pads that; std::format drops the point. So the runtime header writes the
 * text and the spec is left to pad it - to the right, as a number pads, where a str
 * would pad to the left. A sign, '#', a leading '0' and a precision of 0 still go to
 * std::format as they were written.
 */
std::unique_ptr<ir::FstringMiddleNode> FstringMiddleNode::loweredAsPaddedFloatText() const {
   if (myExpression == nullptr || myFormatSpec.empty() || !myExpression->getType().is(BuiltinType::Float)) {
      return nullptr;
   }
   const format_spec::Parts parts = format_spec::partsOf(myFormatSpec);
   if (!parts.understood || parts.letter != '\0' || parts.sign != '\0' || parts.alternateForm || parts.zeroFlag
       || parts.precision == "0") {
      return nullptr;
   }
   std::unique_ptr<ir::NameExpr> written = std::make_unique<ir::NameExpr>("fastidious::to_string", BuiltinType::Str);
   written->setRuntimeHeader("fastidious/format.hpp");
   std::unique_ptr<ir::ArgumentListNode> arguments = std::make_unique<ir::ArgumentListNode>();
   arguments->append(myExpression->cloneAsIr());
   if (!parts.precision.empty()) {
      arguments->append(
         std::make_unique<ir::NumberExpr>(std::variant<double, int, long long> {std::stoi(parts.precision)}));
   }
   const std::string padding = parts.width == 0
                                ? std::string()
                                : parts.fill + (parts.align.empty() ? ">" : parts.align) + std::to_string(parts.width);
   return std::make_unique<ir::FstringMiddleNode>(
      std::make_unique<ir::CallExpr>(std::move(written), std::move(arguments)), myString, padding);
}

const std::string& FstringMiddleNode::getConversion() const {
   return myConversion;
}

void FstringMiddleNode::setConversion(std::string letter) {
   myConversion = std::move(letter);
}

std::string FstringMiddleNode::conversionProblem(const std::string& letter) {
   if (letter == "r") {
      return {};
   }
   if (letter == "s") {
      return "'!s' asks for what a placeholder writes anyway: drop it";
   }
   if (letter == "a") {
      return "'!a' is not understood yet: fastidious has no c++ meaning for ascii()";
   }
   //python's own words for it
   return "f-string: invalid conversion character '" + letter + "': expected 's', 'r', or 'a'";
}

namespace {
   /** A call to a function of the runtime header that writes its one argument as text. */
   std::unique_ptr<ir::ExpressionNode> writtenBy(const char* function, std::unique_ptr<ir::ExpressionNode> value) {
      std::unique_ptr<ir::NameExpr> written = std::make_unique<ir::NameExpr>(function, BuiltinType::Str);
      written->setRuntimeHeader("fastidious/format.hpp");
      std::unique_ptr<ir::ArgumentListNode> arguments = std::make_unique<ir::ArgumentListNode>();
      arguments->append(std::move(value));
      return std::make_unique<ir::CallExpr>(std::move(written), std::move(arguments));
   }

   /**
    * @brief What repr() writes, where that is not what str() writes, through to_repr.
    *
    * python's repr() and str() agree on a number and a container, so this is only a
    * str, which it quotes, and an object, which it writes with __repr__.
    */
   std::unique_ptr<ir::ExpressionNode> reprOf(const ExpressionNode& expression) {
      const Type type = expression.getType();
      if (type.is(BuiltinType::Str)) {
         //a constant str is a view, which to_repr's std::string overload does not take
         return writtenBy("fastidious::to_repr", loweredAsAnOwnedString(expression));
      }
      return type.is(BuiltinType::Instance) ? writtenBy("fastidious::to_repr", expression.cloneAsIr()) : nullptr;
   }

   /** An object as text, which a string cannot be added to. */
   std::unique_ptr<ir::ExpressionNode> objectAsText(const ExpressionNode& expression) {
      //an object streams through its operator<<, and a string has nothing to add it with
      return expression.getType().is(BuiltinType::Instance) ? writtenBy("fastidious::to_string", expression.cloneAsIr())
                                                            : nullptr;
   }
}

std::unique_ptr<ir::FstringMiddleNode> FstringMiddleNode::loweredAsText(const ExpressionNode& expression, bool asRepr) {
   std::unique_ptr<ir::ExpressionNode> text = asRepr ? reprOf(expression) : nullptr;
   if (text == nullptr) {
      text = loweredAsMessage(expression, true);
   }
   if (text == nullptr) {
      text = objectAsText(expression);
   }
   if (text == nullptr) {
      text = loweredAsAnOwnedString(expression);
   }
   return std::make_unique<ir::FstringMiddleNode>(std::move(text), "", "");
}

namespace {
   /** Whether every value the expression can answer is a str literal, which c++ holds as a char array. */
   bool answersOnlyLiterals(const ExpressionNode& expression) {
      if (dynamic_cast<const StringExpr*>(&expression) != nullptr) {
         return true;
      }
      const auto* const conditional = dynamic_cast<const ConditionalExpr*>(&expression);
      return conditional != nullptr && answersOnlyLiterals(*conditional->getWhenTrue())
          && answersOnlyLiterals(*conditional->getWhenFalse());
   }
}

std::unique_ptr<ir::FstringMiddleNode> FstringMiddleNode::cloneAsIr(bool streamed) const {
   //a str literal in a placeholder is text like the text around it
   if (const auto* const literal = dynamic_cast<const StringExpr*>(myExpression.get());
       literal != nullptr && myFormatSpec.empty() && myConversion.empty() && !literal->getString().empty()) {
      return std::make_unique<ir::FstringMiddleNode>(nullptr, literal->getString(), "");
   }
   if (std::unique_ptr<ir::ExpressionNode> repr
       = myExpression == nullptr || myConversion != "r" ? nullptr : reprOf(*myExpression)) {
      //what is formatted is the text repr() answers, so a spec applies as it does to a str
      const format_spec::Parts parts = format_spec::partsOf(myFormatSpec);
      return std::make_unique<ir::FstringMiddleNode>(
         std::move(repr), myString, parts.understood ? format_spec::asWrittenForAStr(parts) : myFormatSpec);
   }
   if (std::unique_ptr<ir::FstringMiddleNode> padded = loweredAsPaddedFloatText(); padded != nullptr) {
      return padded;
   }
   //a literal piece of an f-string has no expression, only text. A placeholder with no
   //spec is concatenated, where a view will not convert; one with a spec is handed to
   //std::format, which reads a view quite happily - the branches writeExpression takes
   std::unique_ptr<ir::ExpressionNode> placeholder;
   if (myExpression != nullptr) {
      placeholder = loweredAsMessage(*myExpression, !streamed);
   }
   if (myExpression != nullptr && placeholder == nullptr && !streamed) {
      placeholder = objectAsText(*myExpression);
   }
   if (myExpression != nullptr && placeholder == nullptr) {
      placeholder = myFormatSpec.empty() ? loweredAsAnOwnedString(*myExpression) : myExpression->cloneAsIr();
   }
   if (!streamed && myFormatSpec.empty() && myExpression != nullptr && answersOnlyLiterals(*myExpression)) {
      std::unique_ptr<ir::ArgumentListNode> held = std::make_unique<ir::ArgumentListNode>();
      held->append(std::move(placeholder));
      std::unique_ptr<ir::NameExpr> owning = std::make_unique<ir::NameExpr>("std::string", BuiltinType::Str);
      owning->setRuntimeHeader("<string>");
      placeholder = std::make_unique<ir::CallExpr>(std::move(owning), std::move(held));
   }
   //python formats a bool given a spec as the number it is, where std::format writes
   //'true'
   if (!myFormatSpec.empty() && myExpression != nullptr && myExpression->getType().is(BuiltinType::Bool)) {
      std::unique_ptr<ir::ArgumentListNode> number = std::make_unique<ir::ArgumentListNode>();
      number->append(std::move(placeholder));
      placeholder = std::make_unique<ir::CallExpr>(std::make_unique<ir::NameExpr>("static_cast<int>", BuiltinType::Int),
                                                   std::move(number));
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
      const Type written = myExpression->getType();
      const Type type = written.is(BuiltinType::Optional) ? written.getValueType() : written;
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

   void FstringMiddleNode::appendText(const std::string& text) {
      myString += text;
   }
}

const std::string& FstringMiddleNode::getString() const {
   return myString;
}
