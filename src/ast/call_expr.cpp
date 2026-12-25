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

#include "ast/call_expr.hpp"
#include "ast/binary_expr.hpp"
#include "ast/bool_expr.hpp"
#include "ast/expression_list.hpp"
#include "ast/expression_node.hpp"
#include "ast/fstring_middle_node.hpp"
#include "ast/generator_expr.hpp"
#include "ast/joined_string_expr.hpp"
#include "ast/keyword_argument.hpp"
#include "ast/lambda_expr.hpp"
#include "ast/list_expr.hpp"
#include "ast/member_access_expr.hpp"
#include "ast/name_expr.hpp"
#include "ast/number_expr.hpp"
#include "ast/set_expr.hpp"
#include "ast/positional_argument.hpp"
#include "ast/string_expr.hpp"
#include "ast/tuple_expr.hpp"
#include "ast/unary_expr.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "symbol.hpp"
#include "symbol_table.hpp"
#include "type_inference_visitor.hpp"
#include <algorithm>
#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <memory>
#include <ranges>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace ir {

   CallExpr::CallExpr(std::unique_ptr<ExpressionNode> expression, std::unique_ptr<ArgumentListNode> arguments)
      : myArguments(std::move(arguments)), myExpression(std::move(expression)) {
   }
}

CallExpr::CallExpr(const yy::location& loc, std::unique_ptr<ExpressionNode> en, std::unique_ptr<ArgumentListNode> args)
   : ExpressionNode(loc), myArguments(std::move(args)), myExpression(std::move(en)) {
}

namespace ir {
   void CallExpr::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void CallExpr::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void CallExpr::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

namespace {

   /**
    * How many arguments a call was written with.
    */
   std::size_t argumentCountOf(const ArgumentListNode* arguments) {
      return arguments == nullptr ? 0 : arguments->getArguments().size();
   }

   /**
    * The single expression a call was given, or nullptr if it did not get exactly
    * one plain positional argument.
    */
   const ExpressionNode* singleArgumentOf(const ArgumentListNode* arguments) {
      if (arguments == nullptr) {
         return nullptr;
      }
      const std::vector<std::unique_ptr<ExpressionNode>>& list = arguments->getArguments();
      if (list.size() != 1) {
         return nullptr;
      }
      const auto* const positional = dynamic_cast<const PositionalArgument*>(list.front().get());
      return positional == nullptr ? nullptr : positional->getArgument();
   }

   /** Appends what each positional argument holds; a keyword one was refused already. */
   void appendPositionalArguments(ir::ArgumentListNode& lowered, const ArgumentListNode* arguments) {
      if (arguments == nullptr) {
         return;
      }
      //a character is a char in c++, where every function here wants a str
      for (const auto& i : arguments->getArguments()) {
         if (const auto* const positional = dynamic_cast<const PositionalArgument*>(i.get()); positional != nullptr) {
            const ExpressionNode& given = *positional->getArgument();
            lowered.append(isACharacter(given) ? loweredAsAString(given) : given.cloneAsIr());
         }
      }
   }

   /** The one positional argument of a call whose others are all keyword arguments, as sorted() takes. */
   const ExpressionNode* walkedArgumentOf(const ArgumentListNode* arguments) {
      if (arguments == nullptr || arguments->getArguments().empty()) {
         return nullptr;
      }
      const auto& all = arguments->getArguments();
      const bool restAreKeywords = std::ranges::all_of(all | std::views::drop(1), [](const auto& argument) {
         return dynamic_cast<const KeywordArgument*>(argument.get()) != nullptr;
      });
      const auto* const positional = dynamic_cast<const PositionalArgument*>(all.front().get());
      return positional != nullptr && restAreKeywords ? positional->getArgument() : nullptr;
   }

   /** The value of the keyword argument of that name, or nullptr where none was passed. */
   const ExpressionNode* keywordArgumentOf(const ArgumentListNode* arguments, const std::string& keyword) {
      if (arguments == nullptr) {
         return nullptr;
      }
      for (const auto& argument : arguments->getArguments()) {
         const auto* const named = dynamic_cast<const KeywordArgument*>(argument.get());
         if (named != nullptr && named->getKeyword() == keyword) {
            return named->getExpression();
         }
      }
      return nullptr;
   }

   bool isCommandLineArguments(const ExpressionNode* expression) {
      const auto* const access = dynamic_cast<const MemberAccessExpr*>(expression);
      if (access == nullptr) {
         return false;
      }
      const auto* const base = dynamic_cast<const NameExpr*>(access->getLeftExpression());
      const auto* const field = dynamic_cast<const NameExpr*>(access->getRightExpression());
      return base != nullptr && field != nullptr && base->getName() == "sys" && field->getName() == "argv"
          && field->getSubscript() == nullptr;
   }

}

namespace {

   /**
    * The std::vector member that does what the python list method does. Empty when
    * there is no equivalent, in which case the name is left alone and the generated
    * code will not compile - a loud failure rather than a silent wrong answer.
    */
   std::string vectorMemberFor(const std::string& listMethod) {
      if (listMethod == "append") {
         return "push_back";
      }
      if (listMethod == "extend") {
         return "append_range";
      }
      return listMethod == "clear" ? "clear" : "";
   }

   /**
    * The std::set member that does what the python set method does, on the same terms
    * as vectorMemberFor above.
    */
   std::string setMemberFor(const std::string& setMethod) {
      if (setMethod == "add") {
         return "insert";
      }
      if (setMethod == "discard") {
         //discard() ignores a missing element, which is what erase(key) does too.
         //python's remove() raises instead, so it is deliberately not mapped here
         return "erase";
      }
      return setMethod == "clear" ? "clear" : "";
   }

   /**
    * The std::string member that does what the python str method does, on the same
    * terms as vectorMemberFor above.
    *
    * A tuple of prefixes becomes one call of the member per prefix. python also takes a
    * start and an end to look between, which c++ has no member for, so that is refused
    * in TypeInferenceVisitor rather than mapped to something that means less.
    */
   std::string stringMemberFor(const std::string& stringMethod) {
      if (stringMethod == "startswith") {
         return "starts_with";   //the same question, spelled the c++ way
      }
      if (stringMethod == "endswith") {
         return "ends_with";
      }
      //find() is deliberately NOT mapped although the name matches: python answers -1
      //for absent and c++ answers npos, so passing it through would compile and be
      //quietly wrong - the one outcome worse than not compiling
      return "";
   }

   /**
    * The member of the c++ container that stands in for a python method on it.
    */
   std::string containerMemberFor(const Type& receiver, const std::string& method) {
      if (receiver.is(BuiltinType::List)) {
         return vectorMemberFor(method);
      }
      if (receiver.is(BuiltinType::Set)) {
         return setMemberFor(method);
      }
      if (receiver.is(BuiltinType::Str)) {
         return stringMemberFor(method);
      }
      return receiver.is(BuiltinType::Dict) && method == "clear" ? "clear" : "";
   }

   /**
    * The fastidious:: function a python str method becomes, for the ones c++ has no
    * member for at all. Empty when there is none.
    *
    * Each has the python method's name. One that answers a str answers a copy, which is
    * what python answers too - a str is immutable there - so the shape is faithful rather
    * than a compromise.
    */
   std::string runtimeStringFunctionFor(const Type& receiver, const std::string& method) {
      static const std::set<std::string, std::less<>> functions {
         "count", "find",  "index",  "isalnum", "isalpha", "isdigit", "islower", "isspace", "isupper",
         "join",  "lower", "lstrip", "replace", "rstrip",  "split",   "strip",   "upper"};
      return receiver.is(BuiltinType::Str) && functions.contains(method) ? "fastidious::" + method : "";
   }

   /** What a str method that becomes a runtime function answers. */
   Type runtimeStringResultFor(const std::string& method) {
      if (method == "count" || method == "find" || method == "index") {
         return BuiltinType::Int;
      }
      if (method.starts_with("is")) {
         return BuiltinType::Bool;
      }
      return method == "split" ? Type::listOf(BuiltinType::Str) : Type(BuiltinType::Str);
   }

   /** The whole number an argument is written out as, counting a leading minus. */
   std::optional<long long> wholeNumberWrittenOut(const ExpressionNode* written) {
      const auto* const negated = dynamic_cast<const UnaryExpr*>(written);
      if (negated != nullptr && negated->getOperation() == UnaryOperation::Minus) {
         const std::optional<long long> magnitude = wholeNumberWrittenOut(negated->getExpression());
         return magnitude.has_value() ? std::optional<long long>(-*magnitude) : std::nullopt;
      }
      const auto* const number = dynamic_cast<const NumberExpr*>(written);
      return number == nullptr ? std::nullopt : number->wholeNumber();
   }

   /**
    * The runtime header function that does what the python list method does, where c++
    * has no member that does the whole of it. Empty when there is none.
    *
    * pop() is all of it: python takes the last element off and answers it, where
    * pop_back() answers nothing, back() removes nothing, and neither of them raises on
    * an empty list.
    */
   std::string runtimeListFunctionFor(const Type& receiver, const std::string& method) {
      if (method == "copy"
          && (receiver.is(BuiltinType::List) || receiver.is(BuiltinType::Set) || receiver.is(BuiltinType::Dict))) {
         return "auto";   //c++23's spelling of a copy, of whatever type it is given
      }
      if (!receiver.is(BuiltinType::List)) {
         return "";
      }
      if (method == "reverse") {
         return "std::ranges::reverse";
      }
      const bool inTheRuntime
         = method == "pop" || method == "insert" || method == "index" || method == "count" || method == "remove";
      return inTheRuntime ? "fastidious::" + method : "";
   }

   /** What a list method that becomes a function answers. */
   Type runtimeListResultFor(const Type& receiver, const std::string& method) {
      if (method == "pop") {
         return elementTypeOf(receiver);   //the element it took off
      }
      if (method == "index" || method == "count") {
         return BuiltinType::Int;
      }
      return method == "copy" ? receiver : Type(BuiltinType::None);
   }

   /** The header a function runtimeListFunctionFor names comes from; none for auto, a keyword. */
   std::string runtimeListHeaderFor(const std::string& function) {
      if (function == "auto") {
         return "";
      }
      return function.starts_with("std::") ? "<algorithm>" : "fastidious/element.hpp";
   }

   /**
    * Whether this name was brought into scope by 'from <module> import <name>'.
    *
    * Recognising it by spelling alone would rewrite a function the program declares
    * itself, which is worse than not supporting it.
    */
   bool importedFrom(const NameExpr& callee, const std::string& module) {
      const SymbolTable* const scope = callee.getSymbolTable();
      if (scope == nullptr) {
         return false;
      }
      const Symbol* const symbol = scope->lookup(callee.getName());
      return symbol != nullptr && symbol->getImportedFrom() == module;
   }

   /**
    * The arguments of a runtime call, each owning its characters: these helpers take a
    * std::string, which a view does not become by itself.
    */
   std::unique_ptr<ir::ArgumentListNode> ownedArguments(const ArgumentListNode& given) {
      std::unique_ptr<ir::ArgumentListNode> retval = std::make_unique<ir::ArgumentListNode>();
      for (const auto& argument : given.getArguments()) {
         retval->append(loweredAsAString(*argument));
      }
      return retval;
   }

   /**
    * A name lowering invented, which has to carry the header it lives in - nothing
    * downstream can work it out from the name alone.
    */
   std::unique_ptr<ir::NameExpr> runtimeFunction(const std::string& name, const Type& type, const std::string& header) {
      std::unique_ptr<ir::NameExpr> retval = std::make_unique<ir::NameExpr>(name, type);
      retval->setRuntimeHeader(header);
      return retval;
   }

   /**
    * What a mapped member answers, where that is known. Unknown otherwise, which is
    * what a member returning nothing in particular - push_back, insert - deserves.
    */
   Type memberResultTypeFor(const Type& receiver, const std::string& method) {
      if (receiver.is(BuiltinType::Str) && (method == "startswith" || method == "endswith")) {
         return BuiltinType::Bool;
      }
      //these change the container and answer nothing, in both languages
      if ((receiver.is(BuiltinType::List) && (method == "append" || method == "sort" || method == "extend"))
          || (receiver.is(BuiltinType::Set) && (method == "add" || method == "discard")) || method == "clear") {
         return BuiltinType::None;
      }
      if (!runtimeStringFunctionFor(receiver, method).empty()) {
         return runtimeStringResultFor(method);
      }
      if (!runtimeListFunctionFor(receiver, method).empty()) {
         return runtimeListResultFor(receiver, method);
      }
      return {};
   }

   /**
    * Whether this is '<module>.<function>(...)' for the stdlib module named.
    *
    * 'import os' declares no symbol, the name standing for the module itself, so there is
    * nothing here to ask but the spelling.
    */
   bool isModuleFunction(const MemberAccessExpr& method, const std::string& module, const std::string& function) {
      const auto* const left = dynamic_cast<const NameExpr*>(method.getLeftExpression());
      const auto* const right = dynamic_cast<const NameExpr*>(method.getRightExpression());
      return left != nullptr && right != nullptr && left->getName() == module && right->getName() == function;
   }

   /** Whether this is list.sort(), of a list or of an optional holding one. */
   bool isListSort(const MemberAccessExpr& method) {
      const auto* const name = dynamic_cast<const NameExpr*>(method.getRightExpression());
      return name != nullptr && name->getName() == "sort"
          && heldByAnOptional(method.getLeftExpression()->getType()).is(BuiltinType::List);
   }

   /** Whether this member access is the module function 'random.choice'. */
   bool isRandomChoice(const MemberAccessExpr& method) {
      return isModuleFunction(method, "random", "choice");
   }

   /** What one element of the container this call was handed is, where that is known. */
   Type elementTypeOfTheArgument(const ArgumentListNode* arguments) {
      const ExpressionNode* argument = walkedArgumentOf(arguments);
      return elementTypeOf(argument == nullptr ? Type() : heldByAnOptional(argument->getType()));
   }

   /** What min() or max() answers: one element of the container, or one of the values given side by side. */
   Type minOrMaxType(const ArgumentListNode* arguments) {
      if (walkedArgumentOf(arguments) != nullptr) {
         return elementTypeOfTheArgument(arguments);
      }
      const auto* const first = arguments == nullptr || arguments->getArguments().empty()
                                 ? nullptr
                                 : dynamic_cast<const PositionalArgument*>(arguments->getArguments().front().get());
      if (first == nullptr) {
         return {};
      }
      //each str is lowered as a std::string, a constant's view included, so the answer is one
      const Type given = first->getArgument()->getType();
      return given.is(BuiltinType::Str) ? Type(BuiltinType::Str) : given;
   }

   /**
    * What a receiver holds, which is what its methods belong to: `word.strip()` asks a
    * str for a method whatever the optional around it says.
    */
   Type heldByTheReceiver(const Type& receiver) {
      return receiver.is(BuiltinType::Optional) ? receiver.getValueType() : receiver;
   }

   /**
    * The receiver as c++ spells it, which for an optional is `word.value()`.
    *
    * An optional has no method of its own to call, so the value has to be reached
    * first - and value() throws on the statement python raises AttributeError on. It
    * is an ordinary member call, so nothing new is needed for codegen to print it.
    */
   std::unique_ptr<ir::ExpressionNode> loweredReceiver(const ExpressionNode& receiver) {
      const Type carried = receiver.getType();
      if (!carried.is(BuiltinType::Optional)) {
         //a method called straight on a str literal needs the std::string the python
         //already means, which is the same question asked wherever a literal stands
         return loweredAsAString(receiver);
      }
      const Type held = carried.getValueType();
      std::unique_ptr<ir::ExpressionNode> reached = std::make_unique<ir::MemberAccessExpr>(
         receiver.cloneAsIr(), std::make_unique<ir::NameExpr>("value", held), held);
      return std::make_unique<ir::CallExpr>(std::move(reached), std::make_unique<ir::ArgumentListNode>());
   }

   /**
    * The str a runtime str function is called on. Each takes a std::string_view, which a
    * literal and a constant str already are or convert to, so only a character - a char
    * in c++ - has to be made a str first, and an optional unwrapped.
    */
   std::unique_ptr<ir::ExpressionNode> loweredViewedReceiver(const ExpressionNode& receiver) {
      const bool viewable
         = (dynamic_cast<const StringExpr*>(&receiver) != nullptr || receiver.getType().isAStringView())
        && !isACharacter(receiver);
      return viewable ? receiver.cloneAsIr() : loweredReceiver(receiver);
   }

   /**
    * startswith() given a tuple of prefixes, as an || chain of one test per prefix.
    * TypeInferenceVisitor has made sure the receiver is worked out without a call, so
    * reading it once per prefix does nothing a single reading would not.
    */
   std::unique_ptr<ir::ExpressionNode> loweredTestOfEachPrefix(const ExpressionNode& receiver,
                                                               const std::string& member, const TupleExpr& prefixes) {
      std::unique_ptr<ir::ExpressionNode> chain;
      for (const auto& i : *prefixes.getElements()) {
         std::unique_ptr<ir::ArgumentListNode> prefix = std::make_unique<ir::ArgumentListNode>();
         prefix->append(i->cloneAsIr());
         std::unique_ptr<ir::ExpressionNode> test = std::make_unique<ir::CallExpr>(
            std::make_unique<ir::MemberAccessExpr>(
               loweredReceiver(receiver), std::make_unique<ir::NameExpr>(member, BuiltinType::Bool), BuiltinType::Bool),
            std::move(prefix));
         chain = chain == nullptr
                  ? std::move(test)
                  : std::make_unique<ir::BinaryExpr>(std::move(chain), BinaryOperation::Or, std::move(test));
      }
      return chain;
   }

   /**
    * A pop whose answer is read, as a call to the runtime header. The list is the
    * argument, so it has to be something with an address that outlives the call - which
    * is what TypeInferenceVisitor has already asked.
    */
   std::unique_ptr<ir::ExpressionNode> loweredPop(const ExpressionNode& list, const Type& held,
                                                  const ArgumentListNode* arguments) {
      std::unique_ptr<ir::ArgumentListNode> argumentList = std::make_unique<ir::ArgumentListNode>();
      argumentList->append(loweredReceiver(list));
      const PoppedEnd end = poppedEnd(arguments);
      if (end == PoppedEnd::Between) {
         argumentList->append(singleArgumentOf(arguments)->cloneAsIr());
      }
      //pop(0) takes the front, which a vector has no member for either: erase()
      //answers the element after the one it removed rather than the one removed
      const std::string function = end == PoppedEnd::First ? "fastidious::pop_front" : "fastidious::pop";
      return std::make_unique<ir::CallExpr>(runtimeFunction(function, elementTypeOf(held), "fastidious/element.hpp"),
                                            std::move(argumentList));
   }

   /** Whether two expressions name the same value: one name, or one attribute of one name. */
   bool nameTheSameValue(const ExpressionNode* a, const ExpressionNode* b) {
      const auto* const nameA = dynamic_cast<const NameExpr*>(a);
      const auto* const nameB = dynamic_cast<const NameExpr*>(b);
      if (nameA != nullptr || nameB != nullptr) {
         return nameA != nullptr && nameB != nullptr && nameA->getName() == nameB->getName();
      }
      const auto* const memberA = dynamic_cast<const MemberAccessExpr*>(a);
      const auto* const memberB = dynamic_cast<const MemberAccessExpr*>(b);
      return memberA != nullptr && memberB != nullptr
          && nameTheSameValue(memberA->getLeftExpression(), memberB->getLeftExpression())
          && nameTheSameValue(memberA->getRightExpression(), memberB->getRightExpression());
   }

   /**
    * What append_range() is given. A list extended with itself is copied first, since
    * the range may not overlap the vector, where python reads the list as it was.
    */
   std::unique_ptr<ir::ArgumentListNode> loweredExtension(const ExpressionNode& list, const ExpressionNode& given) {
      std::unique_ptr<ir::ArgumentListNode> lowered = std::make_unique<ir::ArgumentListNode>();
      if (!nameTheSameValue(&list, &given)) {
         lowered->append(given.cloneAsIr());
         return lowered;
      }
      std::unique_ptr<ir::ArgumentListNode> copied = std::make_unique<ir::ArgumentListNode>();
      copied->append(given.cloneAsIr());
      lowered->append(std::make_unique<ir::CallExpr>(runtimeFunction("auto", given.getType(), ""), std::move(copied)));
      return lowered;
   }

   /**
    * `list.insert(list.end(), {...})`, the elements of a tuple appended. A tuple is no
    * range in c++, and its width is known here, so each element is reached by position.
    */
   std::unique_ptr<ir::ExpressionNode> loweredTupleInsertion(const ExpressionNode& list, const ExpressionNode& tuple) {
      const Type held = heldByTheReceiver(list.getType());
      const Type element = held.getParameters().empty() ? Type() : held.getParameters().front();
      std::unique_ptr<ir::ExpressionList> elements;
      if (const auto* const literal = dynamic_cast<const TupleExpr*>(&tuple); literal != nullptr) {
         elements = literal->getElements()->cloneAsIr(element);
      } else {
         elements = std::make_unique<ir::ExpressionList>();
         const std::vector<Type> parts = tuple.getType().getParameters();
         for (std::size_t at = 0; at < parts.size(); ++at) {
            std::unique_ptr<ir::ArgumentListNode> reached = std::make_unique<ir::ArgumentListNode>();
            reached->append(tuple.cloneAsIr());
            std::unique_ptr<ir::ExpressionNode> part = std::make_unique<ir::CallExpr>(
               std::make_unique<ir::NameExpr>("std::get<" + std::to_string(at) + ">", parts[at]), std::move(reached));
            //a braced list refuses the narrowing an int standing for a double is
            if (element.is(BuiltinType::Float) && parts[at].is(BuiltinType::Int)) {
               const std::string& named = element.getCppName();
               std::unique_ptr<ir::ArgumentListNode> widened = std::make_unique<ir::ArgumentListNode>();
               widened->append(std::move(part));
               part = std::make_unique<ir::CallExpr>(
                  runtimeFunction("static_cast<" + (named.empty() ? std::string("double") : named) + ">", element, ""),
                  std::move(widened));
            }
            elements->append(std::move(part));
         }
      }
      auto braced = std::make_unique<ir::ListExpr>(std::move(elements), element);
      braced->writeAsAnInitializerList();
      std::unique_ptr<ir::ExpressionNode> end = std::make_unique<ir::CallExpr>(
         std::make_unique<ir::MemberAccessExpr>(
            loweredReceiver(list), std::make_unique<ir::NameExpr>("end", BuiltinType::Unknown), BuiltinType::Unknown),
         std::make_unique<ir::ArgumentListNode>());
      std::unique_ptr<ir::ArgumentListNode> arguments = std::make_unique<ir::ArgumentListNode>();
      arguments->append(std::move(end));
      arguments->append(std::move(braced));
      return std::make_unique<ir::CallExpr>(
         std::make_unique<ir::MemberAccessExpr>(loweredReceiver(list),
                                                std::make_unique<ir::NameExpr>("insert", BuiltinType::Unknown),
                                                BuiltinType::Unknown),
         std::move(arguments));
   }

   std::unique_ptr<ir::ArgumentListNode> loweredExtension(const ExpressionNode& list,
                                                          const ArgumentListNode& arguments) {
      const ExpressionNode* const given = singleArgumentOf(&arguments);
      return given == nullptr ? arguments.cloneAsIr() : loweredExtension(list, *given);
   }

   /** A python method as the c++ member that does the same, spelled differently. */
   std::unique_ptr<ir::ExpressionNode> loweredRenamedMember(const MemberAccessExpr& method, const std::string& python,
                                                            const std::string& member,
                                                            const ArgumentListNode* arguments) {
      //only these two take a tuple as any one of several; appended, a tuple is one element
      const auto* const prefixes = python == "startswith" || python == "endswith"
                                    ? dynamic_cast<const TupleExpr*>(singleArgumentOf(arguments))
                                    : nullptr;
      if (prefixes != nullptr) {
         return loweredTestOfEachPrefix(*method.getLeftExpression(), member, *prefixes);
      }
      //codegen asks the *ir* node for its type, and a member of a str resolves to
      //Unknown there, so what the member answers has to be carried across - the
      //same reason d.keys() does it in loweredMethodCall
      const Type answered = memberResultTypeFor(heldByTheReceiver(method.getLeftExpression()->getType()), python);
      std::unique_ptr<ir::ExpressionNode> renamed = std::make_unique<ir::MemberAccessExpr>(
         loweredReceiver(*method.getLeftExpression()), std::make_unique<ir::NameExpr>(member, answered), answered);
      if (arguments == nullptr) {
         return std::make_unique<ir::CallExpr>(std::move(renamed), std::make_unique<ir::ArgumentListNode>());
      }
      if (const ExpressionNode* const given = singleArgumentOf(arguments);
          python == "extend" && given != nullptr && given->getType().is(BuiltinType::Tuple)) {
         return loweredTupleInsertion(*method.getLeftExpression(), *given);
      }
      return std::make_unique<ir::CallExpr>(
         std::move(renamed),
         python == "extend" ? loweredExtension(*method.getLeftExpression(), *arguments) : arguments->cloneAsIr());
   }

   /** The function, constructor or method a call reaches, or nothing when it reaches none of the program's own. */
   const Symbol* calledDefinition(const ExpressionNode& callee) {
      if (const auto* const name = dynamic_cast<const NameExpr*>(&callee); name != nullptr) {
         const SymbolTable* const scope = name->getSymbolTable();
         const Symbol* const declared = scope == nullptr ? nullptr : scope->lookup(name->getName());
         if (declared != nullptr && declared->isFunction()) {
            return declared;
         }
         const SymbolTable* const built = scope == nullptr ? nullptr : scope->findClass(name->getName());
         return built == nullptr ? nullptr : built->lookupMember("__init__");
      }
      const auto* const method = dynamic_cast<const MemberAccessExpr*>(&callee);
      const auto* const field
         = method == nullptr ? nullptr : dynamic_cast<const NameExpr*>(method->getRightExpression());
      const Type receiver = method == nullptr ? Type() : method->getLeftExpression()->getType();
      if (field == nullptr || field->getSymbolTable() == nullptr || !receiver.is(BuiltinType::Instance)) {
         return nullptr;
      }
      const SymbolTable* const owner = field->getSymbolTable()->findClass(receiver.getClassName());
      return owner == nullptr ? nullptr : owner->lookupMember(field->getName());
   }

   /** The types a call's arguments are handed to, in order, leaving out a method's self. */
   std::vector<Type> parametersWanted(const ExpressionNode& callee) {
      const Symbol* const definition = calledDefinition(callee);
      if (definition == nullptr || !definition->isFunction()) {
         return {};
      }
      std::vector<Type> wanted = definition->getParameterTypes();
      const std::vector<std::string>& names = definition->getParameterNames();
      if (!names.empty() && names.front() == "self" && !wanted.empty()) {
         wanted.erase(wanted.begin());
      }
      return wanted;
   }

   /**
    * The arguments as c++ spells them, reaching through value() where an optional
    * stands in front of a plain parameter.
    *
    * TypeInferenceVisitor has already refused an optional that was not checked, so one
    * still here is known to hold a value - this is only the spelling of that.
    */
   std::unique_ptr<ir::ArgumentListNode> loweredArguments(const ExpressionNode& callee,
                                                          const ArgumentListNode* arguments) {
      if (arguments == nullptr) {
         return std::make_unique<ir::ArgumentListNode>();
      }
      const std::vector<Type> wanted = parametersWanted(callee);
      if (wanted.empty()) {
         return arguments->cloneAsIr();
      }
      std::unique_ptr<ir::ArgumentListNode> lowered = std::make_unique<ir::ArgumentListNode>();
      std::size_t position = 0;
      for (const auto& argument : arguments->getArguments()) {
         const bool unwraps = position < wanted.size() && !wanted[position].is(BuiltinType::Optional)
                           && argument->getType().is(BuiltinType::Optional);
         //a constant str is held as a string_view, which binds to no std::string
         //parameter by itself
         const bool asAString = position < wanted.size() && wanted[position].is(BuiltinType::Str)
                             && wanted[position].getCppName().empty()
                             && argument->getType().getCppName() == "std::string_view";
         if (unwraps) {
            lowered->append(loweredReceiver(*argument));
         } else if (asAString) {
            lowered->append(loweredAsAString(*argument));
         } else {
            lowered->append(argument->cloneAsIr());
         }
         ++position;
      }
      return lowered;
   }

   /** 'super().speak()', which is the base's version called on this very object, or nullptr. */
   std::unique_ptr<ir::ExpressionNode> loweredSuperCall(const MemberAccessExpr& method,
                                                        const ArgumentListNode* arguments, const Type& callType) {
      const auto* const super = dynamic_cast<const CallExpr*>(method.getLeftExpression());
      const auto* const callee = super == nullptr ? nullptr : dynamic_cast<const NameExpr*>(super->getExpression());
      const auto* const called = dynamic_cast<const NameExpr*>(method.getRightExpression());
      if (callee == nullptr || callee->getName() != "super" || called == nullptr
          || !super->getType().is(BuiltinType::Instance)) {
         return nullptr;
      }
      const std::string name
         = super->getType().getClassName() + "::" + SymbolTable::generatedNameFor(called->getName());
      return std::make_unique<ir::CallExpr>(
         std::make_unique<ir::NameExpr>(name, callType),
         arguments == nullptr ? std::make_unique<ir::ArgumentListNode>() : arguments->cloneAsIr());
   }

   /**
    * 'Animal.speak(my_dog)', which is that one function run on the object the first
    * argument is: 'my_dog.Animal::speak()'. nullptr for any other call.
    */
   std::unique_ptr<ir::ExpressionNode> loweredCallThroughTheClass(const MemberAccessExpr& method,
                                                                  const ArgumentListNode* arguments,
                                                                  const Type& callType) {
      const auto* const named = dynamic_cast<const NameExpr*>(method.getLeftExpression());
      const auto* const called = dynamic_cast<const NameExpr*>(method.getRightExpression());
      const SymbolTable* const declaring
         = named == nullptr ? nullptr : named->getSymbolTable()->findClass(named->getName());
      const Symbol* const declared
         = declaring == nullptr || called == nullptr ? nullptr : declaring->lookupMember(called->getName());
      const auto* const object = arguments == nullptr || arguments->getArguments().empty()
                                  ? nullptr
                                  : dynamic_cast<const PositionalArgument*>(arguments->getArguments().front().get());
      if (declared == nullptr || declared->isStaticMethod() || object == nullptr) {
         return nullptr;
      }
      const auto& given = arguments->getArguments();
      std::unique_ptr<ir::ArgumentListNode> rest = std::make_unique<ir::ArgumentListNode>();
      for (const auto& i : given | std::views::drop(1)) {
         rest->append(i->cloneAsIr());
      }
      const std::string name = named->getName() + "::" + SymbolTable::generatedNameFor(called->getName());
      return std::make_unique<ir::CallExpr>(
         std::make_unique<ir::MemberAccessExpr>(object->getArgument()->cloneAsIr(),
                                                std::make_unique<ir::NameExpr>(name, callType), callType),
         std::move(rest));
   }

   /** The key= of a call as a c++ projection, or nullptr where none was passed. */
   std::unique_ptr<ir::ExpressionNode> loweredKey(const ArgumentListNode* arguments) {
      const ExpressionNode* const key = keywordArgumentOf(arguments, "key");
      const auto* const named = dynamic_cast<const NameExpr*>(key);
      if (named != nullptr && named->getName() == "len" && named->getSymbol() == nullptr) {
         return runtimeFunction("std::ranges::size", BuiltinType::Int, "<ranges>");
      }
      if (named != nullptr && named->getName() == "str" && named->getSymbol() == nullptr) {
         return runtimeFunction("fastidious::str", BuiltinType::Str, "fastidious/format.hpp");
      }
      return key == nullptr ? nullptr : key->cloneAsIr();
   }

   /**
    * list.sort(), which c++ has as it is. The comparison comes before the projection
    * there, so a key on its own still names the order; a key asks for stable_sort, the
    * order of equal elements being visible through it, as python's sort is stable.
    */
   std::unique_ptr<ir::ExpressionNode> loweredListSort(const MemberAccessExpr& method,
                                                       const ArgumentListNode* arguments) {
      std::unique_ptr<ir::ExpressionNode> key = loweredKey(arguments);
      const auto* const reverse = dynamic_cast<const BoolExpr*>(keywordArgumentOf(arguments, "reverse"));
      const bool reversed = reverse != nullptr && reverse->getValue();
      std::unique_ptr<ir::ArgumentListNode> lowered = std::make_unique<ir::ArgumentListNode>();
      lowered->append(loweredReceiver(*method.getLeftExpression()));
      if (reversed || key != nullptr) {
         lowered->append(runtimeFunction(reversed ? "std::ranges::greater{}" : "std::ranges::less{}",
                                         BuiltinType::Unknown, "<functional>"));
      }
      const bool stable = key != nullptr;
      if (stable) {
         lowered->append(std::move(key));
      }
      return std::make_unique<ir::CallExpr>(
         runtimeFunction(stable ? "std::ranges::stable_sort" : "std::ranges::sort", BuiltinType::None, "<algorithm>"),
         std::move(lowered));
   }
   /**
    * @brief The c++ shape a method call lowers to, or nullptr when it keeps its own.
    *
    * Recognising which python construct this is belongs here rather than in codegen: a
    * deep chain of casts asking the shape of the ir tree is the tell that lowering is
    * still carrying python. Codegen prints an already-decided shape.
    */
   std::unique_ptr<ir::ExpressionNode> loweredMethodCall(const MemberAccessExpr& method,
                                                         const ArgumentListNode* arguments, const Type& callType) {
      //'random' is a module rather than a value, so there is nothing for codegen to
      //write a member access on - and left alone it reaches the generated c++ as
      //'random.choice', where 'random' is C's random() from <cstdlib>. The runtime
      //header holds the generator python keeps per process, so this becomes a call on
      //that, the same rewrite sorted() gets
      if (isRandomChoice(method)) {
         return std::make_unique<ir::CallExpr>(
            runtimeFunction("fastidious::Random::choice", callType, "fastidious/random.hpp"),
            arguments == nullptr ? std::make_unique<ir::ArgumentListNode>() : arguments->cloneAsIr());
      }
      //left alone, os.remove(path) is a member access on a name c++ never declared
      if (isModuleFunction(method, "os", "remove")) {
         const ExpressionNode* argument = singleArgumentOf(arguments);
         if (argument != nullptr) {
            std::unique_ptr<ir::ArgumentListNode> argumentList = std::make_unique<ir::ArgumentListNode>();
            argumentList->append(loweredAsAString(*argument));
            return std::make_unique<ir::CallExpr>(
               runtimeFunction("fastidious::remove", BuiltinType::None, "fastidious/filesystem.hpp"),
               std::move(argumentList));
         }
      }
      //d.keys() and d.values() keep their names in c++, but the ir has to be told what
      //they return: codegen asks the *ir* node for its type, and an attribute of a dict
      //resolves to Unknown. Carrying it on the member access is what len() does too
      if (method.getLeftExpression()->getType().is(BuiltinType::Dict)) {
         const auto* const memberName = dynamic_cast<const NameExpr*>(method.getRightExpression());
         if (memberName != nullptr && (memberName->getName() == "keys" || memberName->getName() == "values")) {
            std::unique_ptr<ir::ExpressionNode> view = std::make_unique<ir::MemberAccessExpr>(
               method.getLeftExpression()->cloneAsIr(), std::make_unique<ir::NameExpr>(memberName->getName(), callType),
               callType);
            return std::make_unique<ir::CallExpr>(std::move(view), std::make_unique<ir::ArgumentListNode>());
         }
      }
      //f.write(text) is 'f << text': c++ writes to a stream with an operator where python
      //calls a method. Recognised here so that codegen only ever prints the c++ shape
      if (method.getLeftExpression()->getType().isWritableFile()) {
         const auto* const name = dynamic_cast<const NameExpr*>(method.getRightExpression());
         const ExpressionNode* written = singleArgumentOf(arguments);
         if (name != nullptr && name->getName() == "write" && written != nullptr) {
            return std::make_unique<ir::BinaryExpr>(method.getLeftExpression()->cloneAsIr(),
                                                    BinaryOperation::StreamInsertion, written->cloneAsIr());
         }
      }
      //a list or str method c++ has no member for becomes a call to the runtime header
      //instead, the same rewrite sorted() gets - recognition here, a plain call for codegen
      {
         const auto* const name = dynamic_cast<const NameExpr*>(method.getRightExpression());
         const Type held = heldByTheReceiver(method.getLeftExpression()->getType());
         const std::string listFunction
            = name == nullptr ? std::string() : runtimeListFunctionFor(held, name->getName());
         if (listFunction == "fastidious::pop") {
            return loweredPop(*method.getLeftExpression(), held, arguments);
         }
         if (!listFunction.empty()) {
            std::unique_ptr<ir::ArgumentListNode> argumentList = std::make_unique<ir::ArgumentListNode>();
            argumentList->append(loweredReceiver(*method.getLeftExpression()));
            appendPositionalArguments(*argumentList, arguments);
            return std::make_unique<ir::CallExpr>(
               runtimeFunction(listFunction, runtimeListResultFor(held, name->getName()),
                               runtimeListHeaderFor(listFunction)),
               std::move(argumentList));
         }
         const std::string runtime
            = name == nullptr
               ? std::string()
               : runtimeStringFunctionFor(heldByTheReceiver(method.getLeftExpression()->getType()), name->getName());
         if (!runtime.empty()) {
            //the str the method is called on is the function's first argument, and what the
            //method was given follows it in the order it was given
            std::unique_ptr<ir::ArgumentListNode> argumentList = std::make_unique<ir::ArgumentListNode>();
            argumentList->append(loweredViewedReceiver(*method.getLeftExpression()));
            appendPositionalArguments(*argumentList, arguments);
            return std::make_unique<ir::CallExpr>(
               runtimeFunction(runtime, runtimeStringResultFor(name->getName()), "fastidious/str.hpp"),
               std::move(argumentList));
         }
         //the same question of the same method, so it is asked once: a name that is not a
         //runtime function may still be a member c++ spells differently
         const std::string member
            = name == nullptr
               ? std::string()
               : containerMemberFor(heldByTheReceiver(method.getLeftExpression()->getType()), name->getName());
         if (!member.empty()) {
            return loweredRenamedMember(method, name->getName(), member, arguments);
         }
      }
      return nullptr;
   }

   /**
    * sorted()'s key and reverse, as the projection and comparison the runtime header takes.
    *
    * len is std::ranges::size, which is a projection already. A comparison comes after
    * the key, so reversing without one passes std::identity, the projection that changes
    * nothing.
    */
   void appendSortingOrder(ir::ArgumentListNode& lowered, const ArgumentListNode* arguments) {
      std::unique_ptr<ir::ExpressionNode> key = loweredKey(arguments);
      const auto* const reverse = dynamic_cast<const BoolExpr*>(keywordArgumentOf(arguments, "reverse"));
      const bool reversed = reverse != nullptr && reverse->getValue();
      if (key != nullptr) {
         lowered.append(std::move(key));
      } else if (reversed) {
         lowered.append(runtimeFunction("std::identity{}", BuiltinType::Unknown, "<functional>"));
      }
      if (reversed) {
         lowered.append(runtimeFunction("std::ranges::greater{}", BuiltinType::Unknown, "<functional>"));
      }
   }

   /**
    * What len(), sorted(), set() or a loop goes over: an optional's value, which is the
    * container python means, and a str literal as the std::string the python means.
    *
    * A std::optional is a range of its own, of no element or one, so walking one
    * compiles - and walks the optional rather than what it holds.
    */
   std::unique_ptr<ir::ExpressionNode> loweredWalked(const ExpressionNode& argument) {
      return argument.getType().is(BuiltinType::Optional) ? cloneAsIrValueOf(argument) : loweredAsAString(argument);
   }

   /**
    * min() or max(). Of one container it is the runtime header's, which raises on an empty
    * one where std::ranges::min has undefined behaviour; of values side by side it is
    * the standard library's over an initializer list, which answers a copy rather than
    * a reference to what may be a temporary.
    */
   std::unique_ptr<ir::ExpressionNode> loweredMinOrMax(const std::string& which, const ArgumentListNode* arguments,
                                                       const Type& callType) {
      std::unique_ptr<ir::ExpressionNode> key = loweredKey(arguments);
      std::unique_ptr<ir::ArgumentListNode> lowered = std::make_unique<ir::ArgumentListNode>();
      if (const ExpressionNode* const container = walkedArgumentOf(arguments); container != nullptr) {
         lowered->append(loweredWalked(*container));
         if (key != nullptr) {
            lowered->append(std::move(key));
         }
         return std::make_unique<ir::CallExpr>(
            runtimeFunction("fastidious::" + which, callType, "fastidious/element.hpp"), std::move(lowered));
      }
      std::unique_ptr<ir::ExpressionList> values = std::make_unique<ir::ExpressionList>();
      for (const auto& argument : arguments->getArguments()) {
         if (const auto* const positional = dynamic_cast<const PositionalArgument*>(argument.get())) {
            values->append(loweredAsAString(*positional->getArgument()));
         }
      }
      std::unique_ptr<ir::ListExpr> braced = std::make_unique<ir::ListExpr>(std::move(values), callType);
      braced->writeAsAnInitializerList();
      lowered->append(std::move(braced));
      if (key == nullptr) {
         return std::make_unique<ir::CallExpr>(runtimeFunction("std::" + which, callType, "<algorithm>"),
                                               std::move(lowered));
      }
      lowered->append(runtimeFunction("std::ranges::less{}", BuiltinType::Unknown, "<functional>"));
      lowered->append(std::move(key));
      return std::make_unique<ir::CallExpr>(runtimeFunction("std::ranges::" + which, callType, "<algorithm>"),
                                            std::move(lowered));
   }

   /** The argument of len(), in the form std::ssize counts the way python does. */
   std::unique_ptr<ir::ExpressionNode> countableText(const ExpressionNode& argument) {
      //the argument is lowered first and the result inspected, as the fold of two literals
      //is what leaves a single one behind: 'a' + 'b' is an addition until then
      if (isACharacter(argument)) {
         return loweredAsAString(argument);
      }
      std::unique_ptr<ir::ExpressionNode> lowered
         = argument.getType().is(BuiltinType::Optional) ? cloneAsIrValueOf(argument) : argument.cloneAsIr();
      if (dynamic_cast<const ir::StringExpr*>(lowered.get()) == nullptr) {
         return lowered;
      }
      //a str literal is a const char[N], and std::ssize answers N - the terminating zero
      //included. A view over the same literal counts the characters python counts
      std::unique_ptr<ir::NameExpr> view
         = std::make_unique<ir::NameExpr>("std::string_view", Type::named(BuiltinType::Str, "std::string_view"));
      view->setRuntimeHeader("<string_view>");
      std::unique_ptr<ir::ArgumentListNode> held = std::make_unique<ir::ArgumentListNode>();
      held->append(std::move(lowered));
      return std::make_unique<ir::CallExpr>(std::move(view), std::move(held));
   }

   /**
    * The count a call to len() lowers to, spelled as the Int fastidious types it.
    *
    * `size()` answers an unsigned type, so `counted != len(scores)` would compare an int
    * against a size_t - a warning about a conversion the author never wrote. `std::ssize`
    * answers a signed count, and a `ptrdiff_t` is still wider than the `int` an Int is
    * spelled as, so a count standing where the declared type is asked for - every element
    * of a list or set literal - would be a narrowing conversion the generated project
    * refuses. The cast is what makes the type the inference pass promised true of the c++.
    */
   std::unique_ptr<ir::ExpressionNode> loweredCount(const ExpressionNode& argument) {
      std::unique_ptr<ir::ArgumentListNode> walked = std::make_unique<ir::ArgumentListNode>();
      walked->append(countableText(argument));
      std::unique_ptr<ir::ArgumentListNode> counted = std::make_unique<ir::ArgumentListNode>();
      counted->append(std::make_unique<ir::CallExpr>(runtimeFunction("std::ssize", BuiltinType::Int, "<iterator>"),
                                                     std::move(walked)));
      return std::make_unique<ir::CallExpr>(std::make_unique<ir::NameExpr>("static_cast<int>", BuiltinType::Int),
                                            std::move(counted));
   }

   /**
    * Whether naming this twice reaches the same object, which an iterator pair needs.
    *
    * `std::unordered_set(c.begin(), c.end())` over a value computed on the spot builds
    * the container twice and hands the constructor iterators into two of them, which
    * reads off the end of one. A name and an attribute both stand for something that
    * outlives the statement; `sys.argv` reads like an attribute and is built here.
    */
   bool reachedTwiceOver(const ExpressionNode& argument) {
      if (isCommandLineArguments(&argument)) {
         return false;
      }
      return dynamic_cast<const NameExpr*>(&argument) != nullptr
          || dynamic_cast<const MemberAccessExpr*>(&argument) != nullptr;
   }

   /** One end of a walk over the argument, as `c.begin()` or `c.end()`. */
   std::unique_ptr<ir::ExpressionNode> walkEnd(const ExpressionNode& argument, const std::string& which) {
      std::unique_ptr<ir::ExpressionNode> reached = std::make_unique<ir::MemberAccessExpr>(
         loweredWalked(argument), std::make_unique<ir::NameExpr>(which, Type()), Type());
      return std::make_unique<ir::CallExpr>(std::move(reached), std::make_unique<ir::ArgumentListNode>());
   }

   /**
    * The c++ a call to set() over a container lowers to.
    *
    * A str holds no characters as far as python is concerned, only shorter strs, so it
    * goes through the runtime header exactly as sorted() does - and so does anything
    * computed here, which cannot be walked twice.
    */
   std::unique_ptr<ir::ExpressionNode> loweredSetOf(const ExpressionNode& argument, const Type& callType) {
      //a set of tuples names its hash, which the deduced type would not
      if (heldByAnOptional(argument.getType()).is(BuiltinType::Str) || !reachedTwiceOver(argument)
          || callType.hashesWithTheRuntime()) {
         std::unique_ptr<ir::ArgumentListNode> held = std::make_unique<ir::ArgumentListNode>();
         held->append(loweredWalked(argument));
         return std::make_unique<ir::CallExpr>(runtimeFunction("fastidious::to_set", callType, "fastidious/format.hpp"),
                                               std::move(held));
      }
      std::unique_ptr<ir::ArgumentListNode> ends = std::make_unique<ir::ArgumentListNode>();
      ends->append(walkEnd(argument, "begin"));
      ends->append(walkEnd(argument, "end"));
      //the element type is deduced from the iterators, so the name needs no parameters
      //spelled after it - which is as well, the ir having no way to spell a type
      return std::make_unique<ir::CallExpr>(runtimeFunction("std::unordered_set", callType, "<unordered_set>"),
                                            std::move(ends));
   }

   /** len() of one argument. */
   std::unique_ptr<ir::ExpressionNode> loweredLength(const ExpressionNode& argument) {
      if (isCommandLineArguments(&argument)) {
         //the number of command line arguments is what main() was handed
         std::unique_ptr<ir::NameExpr> count = std::make_unique<ir::NameExpr>("argc", BuiltinType::Int);
         count->setUsesCommandLineArguments();
         return count;
      }
      //a tuple's width is part of its type
      if (argument.getType().is(BuiltinType::Tuple)) {
         return std::make_unique<ir::NumberExpr>(
            std::variant<double, int, long long> {static_cast<int>(argument.getType().getParameters().size())});
      }
      return loweredCount(argument);
   }

   /**
    * sum(), any() or all() as the runtime header's, or nullptr for anything else. The
    * values are walked, and sum()'s start follows them.
    */
   std::unique_ptr<ir::ExpressionNode> loweredFold(const NameExpr& callee, const ArgumentListNode* arguments,
                                                   const Type& callType) {
      const std::string& name = callee.getName();
      if ((name != "sum" && name != "any" && name != "all") || argumentCountOf(arguments) == 0) {
         return nullptr;
      }
      const auto* const values = dynamic_cast<const PositionalArgument*>(arguments->getArguments().front().get());
      if (values == nullptr) {
         return nullptr;
      }
      std::unique_ptr<ir::ArgumentListNode> argumentList = std::make_unique<ir::ArgumentListNode>();
      argumentList->append(loweredWalked(*values->getArgument()));
      if (name == "sum" && argumentCountOf(arguments) == 2) {
         argumentList->append(arguments->getArguments().back()->cloneAsIr());
      }
      return std::make_unique<ir::CallExpr>(
         runtimeFunction("fastidious::" + name, callType,
                         name == "sum" ? "fastidious/arithmetic.hpp" : "fastidious/element.hpp"),
         std::move(argumentList));
   }

   /** The value as the c++ type named, written as the cast c++ spells a conversion with. */
   std::unique_ptr<ir::ExpressionNode> castTo(const std::string& cppType, std::unique_ptr<ir::ExpressionNode> value,
                                              const Type& answered) {
      std::unique_ptr<ir::ArgumentListNode> argumentList = std::make_unique<ir::ArgumentListNode>();
      argumentList->append(std::move(value));
      return std::make_unique<ir::CallExpr>(runtimeFunction("static_cast<" + cppType + ">", answered, ""),
                                            std::move(argumentList));
   }

   /** A call of one argument to the function named, from the header named. */
   std::unique_ptr<ir::ExpressionNode> calledWith(const std::string& function, const std::string& header,
                                                  std::unique_ptr<ir::ExpressionNode> argument, const Type& answered) {
      std::unique_ptr<ir::ArgumentListNode> argumentList = std::make_unique<ir::ArgumentListNode>();
      argumentList->append(std::move(argument));
      return std::make_unique<ir::CallExpr>(runtimeFunction(function, answered, header), std::move(argumentList));
   }

   /**
    * round() of one number. A float rounds as std::nearbyint does, which rounds a tie to
    * the even number as python's round() does where std::round would round it away
    * from zero. To a number of digits it is the runtime header's.
    */
   std::unique_ptr<ir::ExpressionNode> loweredRound(const ExpressionNode& value, const ArgumentListNode& arguments) {
      if (argumentCountOf(&arguments) == 2) {
         std::unique_ptr<ir::ArgumentListNode> argumentList = std::make_unique<ir::ArgumentListNode>();
         appendPositionalArguments(*argumentList, &arguments);
         return std::make_unique<ir::CallExpr>(
            runtimeFunction("fastidious::round", BuiltinType::Float, "fastidious/arithmetic.hpp"),
            std::move(argumentList));
      }
      if (value.getType().is(BuiltinType::Float)) {
         return castTo("int", calledWith("std::nearbyint", "<cmath>", value.cloneAsIr(), BuiltinType::Float),
                       BuiltinType::Int);
      }
      return value.getType().is(BuiltinType::Bool) ? castTo("int", value.cloneAsIr(), BuiltinType::Int)
                                                   : value.cloneAsIr();
   }

   /**
    * int(), float(), round(), ord() or chr(), or nullptr for anything else. A number becomes the other
    * kind by c++'s cast, which truncates a float as python's int() does; a str is read
    * by the runtime header, which raises where python does.
    */
   std::unique_ptr<ir::ExpressionNode> loweredConversion(const NameExpr& callee, const ArgumentListNode* arguments,
                                                         const Type& callType) {
      const std::string& name = callee.getName();
      if ((name == "ord" || name == "chr") && singleArgumentOf(arguments) != nullptr) {
         //a character of a str is a char, which ord() takes as it stands
         return calledWith("fastidious::" + name, "fastidious/str.hpp", singleArgumentOf(arguments)->cloneAsIr(),
                           name == "ord" ? BuiltinType::Int : BuiltinType::Str);
      }
      if ((name != "int" && name != "float" && name != "round") || argumentCountOf(arguments) == 0) {
         return nullptr;
      }
      const auto* const positional = dynamic_cast<const PositionalArgument*>(arguments->getArguments().front().get());
      if (positional == nullptr) {
         return nullptr;
      }
      const ExpressionNode& value = *positional->getArgument();
      if (name == "round") {
         return loweredRound(value, *arguments);
      }
      const bool toInt = name == "int";
      const Type answered = toInt ? BuiltinType::Int : BuiltinType::Float;
      if (value.getType().is(BuiltinType::Str)) {
         std::unique_ptr<ir::ExpressionNode> text = isACharacter(value) ? loweredAsAString(value) : value.cloneAsIr();
         return calledWith(toInt ? "fastidious::to_int" : "fastidious::to_float", "fastidious/str.hpp", std::move(text),
                           answered);
      }
      if (value.getType().is(answered.getKind())) {
         return value.cloneAsIr();
      }
      //the type a declaration stores it as, where one names it
      const std::string& named = callType.getCppName();
      return castTo(named.empty() ? (toInt ? "int" : "double") : named, value.cloneAsIr(),
                    named.empty() ? answered : callType);
   }

   /** sum(), any(), all(), int(), float(), round(), ord() or chr(), or nullptr for anything else. */
   std::unique_ptr<ir::ExpressionNode> loweredNumericBuiltin(const NameExpr& callee, const ArgumentListNode* arguments,
                                                             const Type& callType) {
      std::unique_ptr<ir::ExpressionNode> folded = loweredFold(callee, arguments, callType);
      return folded != nullptr ? std::move(folded) : loweredConversion(callee, arguments, callType);
   }

   /** What sum() answers: a float where the elements or the start are, an int otherwise. */
   Type sumType(const ArgumentListNode* arguments) {
      if (argumentCountOf(arguments) == 0) {
         return BuiltinType::Unknown;
      }
      bool aFloat = false;
      for (const auto& i : arguments->getArguments()) {
         const Type given = heldByAnOptional(i->getType());
         aFloat = aFloat || given.is(BuiltinType::Float) || elementTypeOf(given).is(BuiltinType::Float);
      }
      return aFloat ? BuiltinType::Float : BuiltinType::Int;
   }

   /** The c++ shape a call to a builtin lowers to, or nullptr for one it does not know. */
   /** enumerate(), as the list zipped with a count from where it starts. */
   std::unique_ptr<ir::ExpressionNode> loweredEnumerate(const ArgumentListNode& arguments, const Type& callType) {
      const auto* const walked = dynamic_cast<const PositionalArgument*>(arguments.getArguments().front().get());
      const ExpressionNode* const start = startOfEnumerate(arguments);
      std::unique_ptr<ir::ArgumentListNode> counted = std::make_unique<ir::ArgumentListNode>();
      counted->append(start == nullptr ? std::make_unique<ir::NumberExpr>(0) : start->cloneAsIr());
      std::unique_ptr<ir::ArgumentListNode> sides = std::make_unique<ir::ArgumentListNode>();
      sides->append(
         std::make_unique<ir::CallExpr>(runtimeFunction("std::views::iota", Type(), "<ranges>"), std::move(counted)));
      sides->append(walked->getArgument()->cloneAsIr());
      return std::make_unique<ir::CallExpr>(runtimeFunction("std::views::zip", callType, "<ranges>"), std::move(sides));
   }

   /** sorted(), zip() or enumerate(), or nullptr for anything else. */
   std::unique_ptr<ir::ExpressionNode> loweredWalkingBuiltin(const NameExpr& callee, const ArgumentListNode* arguments,
                                                             const Type& callType) {
      if (callee.getName() == "enumerate" && arguments != nullptr && !arguments->getArguments().empty()
          && dynamic_cast<const PositionalArgument*>(arguments->getArguments().front().get()) != nullptr) {
         return loweredEnumerate(*arguments, callType);
      }
      if (callee.getName() == "zip" && arguments != nullptr) {
         return std::make_unique<ir::CallExpr>(runtimeFunction("std::views::zip", callType, "<ranges>"),
                                               ownedArguments(*arguments));
      }
      const ExpressionNode* const argument = walkedArgumentOf(arguments);
      if (callee.getName() != "sorted" || argument == nullptr) {
         return nullptr;
      }
      //c++ cannot sort a set in place and has no expression that returns a sorted
      //copy, so this goes through the runtime header - as python's sorted() does
      //too, always returning a new list rather than ordering what it was given
      std::unique_ptr<ir::ArgumentListNode> argumentList = std::make_unique<ir::ArgumentListNode>();
      argumentList->append(loweredWalked(*argument));
      appendSortingOrder(*argumentList, arguments);
      return std::make_unique<ir::CallExpr>(runtimeFunction("fastidious::sorted", callType, "fastidious/format.hpp"),
                                            std::move(argumentList));
   }

   std::unique_ptr<ir::ExpressionNode> loweredBuiltinCall(const NameExpr& callee, const ArgumentListNode* arguments,
                                                          const Type& callType) {
      if (callee.getName() == "abs" && singleArgumentOf(arguments) != nullptr) {
         //every overload is declared in <cmath>, the whole number ones included
         std::unique_ptr<ir::ArgumentListNode> argumentList = std::make_unique<ir::ArgumentListNode>();
         argumentList->append(singleArgumentOf(arguments)->cloneAsIr());
         return std::make_unique<ir::CallExpr>(runtimeFunction("std::abs", callType, "<cmath>"),
                                               std::move(argumentList));
      }
      if (callee.getName() == "len" && singleArgumentOf(arguments) != nullptr) {
         return loweredLength(*singleArgumentOf(arguments));
      }
      if ((callee.getName() == "str" || callee.getName() == "repr") && singleArgumentOf(arguments) != nullptr) {
         //the text f"{x}" or f"{x!r}" makes of it, which is what python defines them as
         std::unique_ptr<ir::JoinedStringExpr> text = std::make_unique<ir::JoinedStringExpr>();
         text->append(FstringMiddleNode::loweredAsText(*singleArgumentOf(arguments), callee.getName() == "repr"));
         return text;
      }
      if (callee.getName() == "getenv" && argumentCountOf(arguments) != 0 && importedFrom(callee, "os")) {
         //c++ answers a null pointer for a variable that is not set, and streaming one
         //is undefined behaviour - so this goes through the runtime header, which hands
         //back a std::optional the way python hands back None. The two argument form
         //picks the overload that supplies the fallback instead
         const bool hasFallback = argumentCountOf(arguments) == 2;
         return std::make_unique<ir::CallExpr>(
            runtimeFunction("fastidious::getenv",
                            hasFallback ? Type(BuiltinType::Str) : Type::optionalOf(BuiltinType::Str),
                            "fastidious/env.hpp"),
            arguments == nullptr ? std::make_unique<ir::ArgumentListNode>() : ownedArguments(*arguments));
      }
      if (callee.getName() == "remove" && importedFrom(callee, "os")) {
         const ExpressionNode* argument = singleArgumentOf(arguments);
         if (argument != nullptr) {
            //python raises where the plain c++ call would quietly do nothing, so this
            //goes through the runtime header instead
            std::unique_ptr<ir::ArgumentListNode> argumentList = std::make_unique<ir::ArgumentListNode>();
            argumentList->append(loweredAsAString(*argument));
            return std::make_unique<ir::CallExpr>(
               runtimeFunction("fastidious::remove", BuiltinType::None, "fastidious/filesystem.hpp"),
               std::move(argumentList));
         }
      }
      if (std::unique_ptr<ir::ExpressionNode> walking = loweredWalkingBuiltin(callee, arguments, callType)) {
         return walking;
      }
      if (callee.getName() == "min" || callee.getName() == "max") {
         return loweredMinOrMax(callee.getName(), arguments, callType);
      }
      if (callee.getName() == "set") {
         const ExpressionNode* argument = singleArgumentOf(arguments);
         //set() is the only way to write an empty set in python, {} being a dict. It
         //lowers to an empty ir::SetExpr, which codegen writes as a bare {} - the
         //declared type supplies the element type, which the call itself cannot
         if (argument == nullptr) {
            return std::make_unique<ir::SetExpr>(std::make_unique<ir::ExpressionList>(), Type());
         }
         return loweredSetOf(*argument, callType);
      }
      return loweredNumericBuiltin(callee, arguments, callType);
   }

}

/**
 * @brief Whether this method changes the container it is called on.
 *
 * A parameter one of these is called on cannot be a const reference, python handing a
 * function the caller's own container. The whole of it is a list and a set: a str is
 * immutable in python as well, and a dict's three views only read.
 */
bool changesItsReceiver(const Type& receiver, const std::string& method) {
   //a method of an optional is a method of what it holds, and changes that
   const Type held = heldByAnOptional(receiver);
   if (method == "clear") {
      return held.is(BuiltinType::List) || held.is(BuiltinType::Set) || held.is(BuiltinType::Dict);
   }
   if (held.is(BuiltinType::List)) {
      return method == "append" || method == "pop" || method == "sort" || method == "extend" || method == "insert"
          || method == "remove" || method == "reverse";
   }
   if (held.is(BuiltinType::Set)) {
      return method == "add" || method == "discard";
   }
   return false;
}

PoppedEnd poppedEnd(const ArgumentListNode* const arguments) {
   if (argumentCountOf(arguments) == 0) {
      return PoppedEnd::Last;
   }
   const std::optional<long long> position = wholeNumberWrittenOut(singleArgumentOf(arguments));
   if (!position.has_value()) {
      return PoppedEnd::Between;
   }
   //-1 is the back, which is what a bare pop() already means
   if (*position == 0) {
      return PoppedEnd::First;
   }
   return *position == -1 ? PoppedEnd::Last : PoppedEnd::Between;
}

bool callsSysExit(const ExpressionNode* expression) {
   const auto* const call = dynamic_cast<const CallExpr*>(expression);
   if (call == nullptr) {
      return false;
   }
   if (const auto* const access = dynamic_cast<const MemberAccessExpr*>(call->getExpression()); access != nullptr) {
      const auto* const base = dynamic_cast<const NameExpr*>(access->getLeftExpression());
      const auto* const field = dynamic_cast<const NameExpr*>(access->getRightExpression());
      return base != nullptr && field != nullptr && base->getName() == "sys" && field->getName() == "exit";
   }
   //'from sys import exit' binds the bare name, so what says this is the exit is
   //the module the symbol came from rather than how it is spelled here
   const auto* const named = dynamic_cast<const NameExpr*>(call->getExpression());
   if (named == nullptr || named->getName() != "exit" || named->getSymbolTable() == nullptr) {
      return false;
   }
   const Symbol* const symbol = named->getSymbol();
   return symbol != nullptr && symbol->getImportedFrom() == "sys";
}

/**
 * @brief Whether fastidious has a c++ meaning for this method of this type.
 *
 * The answer lives beside the lowering that acts on it rather than in a list of its
 * own, which is the drift this project has fixed twice before. A method it does not
 * know is passed through verbatim and reaches the c++ compiler as a member that does
 * not exist, so TypeInferenceVisitor asks this before letting one through.
 */
bool isLoweredMethod(const Type& receiver, const std::string& method) {
   if (!containerMemberFor(receiver, method).empty() || !runtimeStringFunctionFor(receiver, method).empty()
       || !runtimeListFunctionFor(receiver, method).empty()) {
      return true;
   }
   if (receiver.is(BuiltinType::Dict)) {
      return method == "keys" || method == "values" || method == "items";
   }
   if (receiver.is(BuiltinType::List) && method == "sort") {
      return true;
   }
   //a file's methods are refused by name, with a message about the shape rather than
   //about the member, so they are left to that rule
   return receiver.is(BuiltinType::File) || receiver.isWritableFile();
}

namespace {

   /**
    * The builtin a generator expression is handed to, which SemanticValidator lets it
    * stand nowhere else than. `sum(1 for x in values if c)` counts, which c++ says itself.
    */
   ir::Consumer consumerOf(const ExpressionNode& callee, const GeneratorExpr& generator) {
      const auto* const named = dynamic_cast<const NameExpr*>(&callee);
      if (named == nullptr) {
         return ir::Consumer::Join;
      }
      const std::string& name = named->getName();
      const auto* const number = dynamic_cast<const NumberExpr*>(generator.getElement());
      if (name == "sum") {
         //a later 'for''s 'if' may read an earlier name, which a predicate of the flattened view cannot
         const std::vector<ForClause>& clauses = generator.getClauses();
         const bool countsOne = number != nullptr && number->wholeNumber() == 1 && clauses.size() == 1;
         return countsOne && !clauses.front().conditions.empty() ? ir::Consumer::Count : ir::Consumer::Sum;
      }
      static const std::map<std::string, ir::Consumer> consumers {{"all", ir::Consumer::All},
                                                                  {"any", ir::Consumer::Any},
                                                                  {"max", ir::Consumer::Max},
                                                                  {"min", ir::Consumer::Min}};
      return consumers.at(name);
   }

   std::unique_ptr<ir::ExpressionNode> loweredGenerator(const ExpressionNode& callee, const ArgumentListNode* arguments,
                                                        const Type& callType) {
      const ExpressionNode* const only
         = arguments == nullptr || arguments->getArguments().size() != 1 ? nullptr : walkedArgumentOf(arguments);
      const auto* const generator = dynamic_cast<const GeneratorExpr*>(only);
      if (generator == nullptr || generator->isAComprehension()) {
         return nullptr;
      }
      const auto* const method = dynamic_cast<const MemberAccessExpr*>(&callee);
      return generator->loweredFor(consumerOf(callee, *generator),
                                   method == nullptr ? nullptr : method->getLeftExpression(), callType);
   }

}

std::string CallExpr::copyFunction() const {
   const auto* const name = dynamic_cast<const NameExpr*>(myExpression.get());
   const auto* const method = dynamic_cast<const MemberAccessExpr*>(myExpression.get());
   for (const std::string function : {"copy", "deepcopy"}) {
      if ((name != nullptr && name->getName() == function && importedFrom(*name, "copy"))
          || (method != nullptr && isModuleFunction(*method, "copy", function))) {
         return function;
      }
   }
   return {};
}

std::unique_ptr<ir::ExpressionNode> CallExpr::cloneAsIr() const {
   //a c++ object is copied by naming it where a new one is made; TypeInferenceVisitor
   //has refused the copies that would differ from python's
   if (const ExpressionNode* const copied = walkedArgumentOf(myArguments.get());
       copied != nullptr && !copyFunction().empty()) {
      const auto* const self = dynamic_cast<const NameExpr*>(copied);
      return self != nullptr && self->getName() == "self" ? std::make_unique<ir::NameExpr>("*this", getType())
                                                          : copied->cloneAsIr();
   }
   if (std::unique_ptr<ir::ExpressionNode> generator = loweredGenerator(*myExpression, myArguments.get(), getType())) {
      return generator;
   }
   const auto* const method = dynamic_cast<const MemberAccessExpr*>(myExpression.get());
   if (method != nullptr && isListSort(*method)) {
      return loweredListSort(*method, myArguments.get());
   }
   if (method != nullptr) {
      std::unique_ptr<ir::ExpressionNode> rewritten = loweredSuperCall(*method, myArguments.get(), getType());
      if (rewritten == nullptr) {
         rewritten = loweredCallThroughTheClass(*method, myArguments.get(), getType());
      }
      if (rewritten == nullptr) {
         rewritten = loweredMethodCall(*method, myArguments.get(), getType());
      }
      if (rewritten != nullptr) {
         return rewritten;
      }
   }
   const auto* const callee = dynamic_cast<const NameExpr*>(myExpression.get());
   if (callee != nullptr) {
      std::unique_ptr<ir::ExpressionNode> rewritten = loweredBuiltinCall(*callee, myArguments.get(), getType());
      if (rewritten != nullptr) {
         return rewritten;
      }
   }
   std::unique_ptr<ir::CallExpr> lowered
      = std::make_unique<ir::CallExpr>(myExpression->cloneAsIr(), loweredArgumentList());
   lowered->setResolvedType(getType());
   return lowered;
}

std::unique_ptr<ir::ArgumentListNode> CallExpr::loweredArgumentList() const {
   return loweredArguments(*myExpression, myArguments.get());
}

namespace ir {
   const ArgumentListNode* CallExpr::getArguments() const {
      return myArguments.get();
   }
}

const ArgumentListNode* CallExpr::getArguments() const {
   return myArguments.get();
}

namespace ir {
   const ExpressionNode* CallExpr::getExpression() const {
      if (myExpression == nullptr) {
         throw std::runtime_error("CallExpr:: precondition violated: myExpression is nullptr");
      }
      return myExpression.get();
   }
}

const ExpressionNode* CallExpr::getExpression() const {
   if (myExpression == nullptr) {
      throw std::runtime_error("CallExpr:: precondition violated: myExpression is nullptr");
   }
   return myExpression.get();
}

namespace ir {
   std::set<std::string> CallExpr::getSourceIncludes() const {
      std::set<std::string> set0 = myExpression->getSourceIncludes();
      //building an object needs its class, which a method of another class may not have
      const Type built = getType();
      if (const auto* const callee = dynamic_cast<const NameExpr*>(myExpression.get());
          callee != nullptr && built.is(BuiltinType::Instance) && callee->getName() == built.getClassName()) {
         set0.merge(built.getSourceIncludes());
      }
      if (myArguments != nullptr) {
         const std::set<std::string> set1 = myArguments->getSourceIncludes();
         set0.insert(set1.begin(), set1.end());
      }
      return set0;
   }
}

namespace ir {

   Type CallExpr::getType() const {
      return myResolvedType.is(BuiltinType::Unknown) ? myExpression->getType() : myResolvedType;
   }

   void CallExpr::setResolvedType(const Type& answered) {
      myResolvedType = answered;
   }

}

namespace {

   /** What a call to a builtin answers, or Unknown when the callee is not one. */
   /** What abs(), sum(), any(), all(), int(), float(), round(), ord() or chr() answers; Unknown for anything else. */
   Type numericBuiltinType(const NameExpr& callee, const ArgumentListNode* arguments) {
      const std::string& name = callee.getName();
      if (name == "abs" && singleArgumentOf(arguments) != nullptr) {
         return singleArgumentOf(arguments)->getType();
      }
      if (name == "sum") {
         return sumType(arguments);
      }
      if (name == "any" || name == "all") {
         return BuiltinType::Bool;
      }
      if (name == "chr") {
         return BuiltinType::Str;
      }
      if (name == "int" || name == "ord" || (name == "round" && argumentCountOf(arguments) != 2)) {
         return BuiltinType::Int;
      }
      if (name == "float" || name == "round") {
         return BuiltinType::Float;   //round() to a number of digits answers a float, as python's does
      }
      return BuiltinType::Unknown;
   }

   /** What enumerate() answers: each element of the list, after the int that counts it. */
   Type enumerateType(const ArgumentListNode* arguments) {
      const auto* const walked = arguments == nullptr || arguments->getArguments().empty()
                                  ? nullptr
                                  : dynamic_cast<const PositionalArgument*>(arguments->getArguments().front().get());
      const Type element = walked == nullptr ? Type() : elementTypeOf(walked->getArgument()->getType());
      return Type::listOf(Type::tupleOf({Type(BuiltinType::Int), element}));
   }

   /** What zip() answers: the tuples of an element of each list, side by side. */
   Type zipType(const ArgumentListNode* arguments) {
      if (arguments == nullptr) {
         return BuiltinType::Unknown;
      }
      std::vector<Type> sides;
      for (const auto& argument : arguments->getArguments()) {
         const auto* const positional = dynamic_cast<const PositionalArgument*>(argument.get());
         sides.push_back(positional == nullptr ? Type() : elementTypeOf(positional->getArgument()->getType()));
      }
      return Type::listOf(Type::tupleOf(std::move(sides)));
   }

   Type builtinCallType(const NameExpr& callee, const ArgumentListNode* arguments) {
      if (callee.getSymbolTable()->findClass(callee.getName()) != nullptr) {
         //Dog("Rex", 3) is not a call to something called Dog, it is a Dog
         return Type::instanceOf(callee.getName());
      }
      if (callee.getName() == "super") {
         //the instance seen as what its class derives from
         const SymbolTable* const scope = callee.getSymbolTable()->getClosestClass();
         const SymbolTable* const base = scope == nullptr ? nullptr : scope->getBaseClass();
         return base == nullptr ? Type() : Type::instanceOf(base->getName());
      }
      if ((callee.getName() == "str" || callee.getName() == "repr")) {
         return BuiltinType::Str;
      }
      if (callee.getName() == "len") {
         //len() counts, so it is an int. The lowered 'argc'/'.size()' has said so all
         //along; the python-facing side never did, so 'n = len(x)' was auto and a
         //container built from it had an element type of auto, which is not a type
         return BuiltinType::Int;
      }
      if (callee.getName() == "getenv" && importedFrom(callee, "os")) {
         //os.getenv(name) is 'str | None' in python, and saying so is what makes the
         //generated code safe: an unchecked optional is refused where a char* that may
         //be null would have been streamed. With a fallback it always answers a str
         return argumentCountOf(arguments) == 2 ? Type(BuiltinType::Str) : Type::optionalOf(BuiltinType::Str);
      }
      if (callee.getName() == "remove" && importedFrom(callee, "os")) {
         //None, so a value taken from it is refused by the rule that covers any such call
         return BuiltinType::None;
      }
      if (callee.getName() == "sorted") {
         //sorted() always returns a new list, whatever it was handed
         return Type::listOf(elementTypeOfTheArgument(arguments));
      }
      if (callee.getName() == "min" || callee.getName() == "max") {
         return minOrMaxType(arguments);
      }
      if (callee.getName() == "zip") {
         return zipType(arguments);
      }
      if (callee.getName() == "enumerate") {
         return enumerateType(arguments);
      }
      if (callee.getName() == "set") {
         //and set() a set of the same elements, the empty call included - which has no
         //argument to ask, so it answers a set of nothing in particular and the
         //declaration beside it supplies what it holds
         return Type::setOf(elementTypeOfTheArgument(arguments));
      }
      return numericBuiltinType(callee, arguments);
   }

   /** What a call through a member access answers, or Unknown when nothing says. */
   Type methodCallType(const MemberAccessExpr& method, const ArgumentListNode* arguments) {
      //random.choice answers one element of what it was handed, exactly as sorted()
      //answers a list of what it was handed
      if (isRandomChoice(method)) {
         return elementTypeOfTheArgument(arguments);
      }
      //os.remove() answers None, exactly as the imported spelling does
      if (isModuleFunction(method, "os", "remove")) {
         return BuiltinType::None;
      }
      //d.keys() and d.values() are lists of the dict's key and value type. Saying so is
      //what lets everything else compose: 'x in d.keys()' picks std::ranges::contains,
      //printing routes through fastidious::to_string, and sorted() knows what it holds
      {
         const Type receiver = method.getLeftExpression()->getType();
         const auto* const memberName = dynamic_cast<const NameExpr*>(method.getRightExpression());
         if (receiver.is(BuiltinType::Dict) && memberName != nullptr && receiver.getParameters().size() == 2) {
            if (memberName->getName() == "keys") {
               return Type::listOf(receiver.getParameters().front());
            }
            if (memberName->getName() == "values") {
               return Type::listOf(receiver.getParameters().back());
            }
         }
         if (memberName != nullptr) {
            const Type answered = memberResultTypeFor(receiver, memberName->getName());
            if (!answered.is(BuiltinType::Unknown)) {
               return answered;
            }
         }
      }
      return BuiltinType::Unknown;
   }

}

namespace {

   bool callsTheBuiltin(const ExpressionNode& expression, const std::string& name) {
      const auto* const call = dynamic_cast<const CallExpr*>(&expression);
      const auto* const callee = call == nullptr ? nullptr : dynamic_cast<const NameExpr*>(call->getExpression());
      return callee != nullptr && callee->getName() == name && callee->getSymbol() == nullptr;
   }

}

bool isZip(const ExpressionNode& expression) {
   return callsTheBuiltin(expression, "zip");
}

bool isEnumerate(const ExpressionNode& expression) {
   return callsTheBuiltin(expression, "enumerate");
}

const ExpressionNode* startOfEnumerate(const ArgumentListNode& arguments) {
   const auto& given = arguments.getArguments();
   if (given.size() < 2) {
      return nullptr;
   }
   if (const auto* const keyword = dynamic_cast<const KeywordArgument*>(given[1].get()); keyword != nullptr) {
      return keyword->getExpression();
   }
   const auto* const positional = dynamic_cast<const PositionalArgument*>(given[1].get());
   return positional == nullptr ? nullptr : positional->getArgument();
}

bool CallExpr::convertsTo(const Type& declared) const {
   const auto* const callee = dynamic_cast<const NameExpr*>(myExpression.get());
   if (callee == nullptr || callee->getSymbol() != nullptr || declared.getCppName().empty()) {
      return false;
   }
   return (callee->getName() == "int" && declared.is(BuiltinType::Int))
       || (callee->getName() == "float" && declared.is(BuiltinType::Float));
}

void CallExpr::noteDeclaredType(const Type& declared) const {
   myDeclaredType = declared;
}

Type CallExpr::getType() const {
   if (!myDeclaredType.is(BuiltinType::Unknown)) {
      return myDeclaredType;
   }
   if (!copyFunction().empty()) {
      const ExpressionNode* const copied = walkedArgumentOf(myArguments.get());
      return copied == nullptr ? Type() : copied->getType();
   }
   const auto* const callee = dynamic_cast<const NameExpr*>(myExpression.get());
   if (callee != nullptr) {
      const Type answered = builtinCallType(*callee, myArguments.get());
      if (!answered.is(BuiltinType::Unknown)) {
         return answered;
      }
   }
   const auto* const method = dynamic_cast<const MemberAccessExpr*>(myExpression.get());
   if (method != nullptr) {
      const Type answered = methodCallType(*method, myArguments.get());
      if (!answered.is(BuiltinType::Unknown)) {
         return answered;
      }
   }
   const Type callable = getCalledCallable();
   return callable.is(BuiltinType::Callable) ? callable.getAnsweredType() : myExpression->getType();
}

/**
 * A name of a function is typed by what the function answers, which may be a Callable
 * itself; a parameter, a local or what a call answered is typed by what it holds.
 */
Type CallExpr::getCalledCallable() const {
   const auto* const named = dynamic_cast<const NameExpr*>(myExpression.get());
   const bool aValue = (named != nullptr && (named->getSymbol() == nullptr || !named->getSymbol()->isFunction()))
                    || dynamic_cast<const CallExpr*>(myExpression.get()) != nullptr;
   const Type called = aValue ? myExpression->getType() : Type();
   return called.is(BuiltinType::Callable) ? called : Type();
}

namespace ir {
   bool CallExpr::ownsACopy() const {
      return myOwnsACopy;
   }

   void CallExpr::setOwnsACopy() {
      myOwnsACopy = true;
   }

   bool CallExpr::isUsingCommandLineArguments() const {
      //an author cannot call sys.argv, but LOWERING invents calls over it: a str
      //compared against '' becomes '<the str>.empty()', whose callee is the argv
      //access itself. So the callee carries the question as surely as an argument does
      return (myExpression != nullptr && myExpression->isUsingCommandLineArguments())
          || (myArguments != nullptr && myArguments->isUsingCommandLineArguments());
   }
}

std::unique_ptr<ir::ExpressionNode> loweredListExtension(const ExpressionNode& list, const ExpressionNode& added) {
   if (added.getType().is(BuiltinType::Tuple)) {
      return loweredTupleInsertion(list, added);
   }
   std::unique_ptr<ir::ExpressionNode> member = std::make_unique<ir::MemberAccessExpr>(
      list.cloneAsIr(), std::make_unique<ir::NameExpr>("append_range", BuiltinType::Unknown), BuiltinType::Unknown);
   return std::make_unique<ir::CallExpr>(std::move(member), loweredExtension(list, added));
}
