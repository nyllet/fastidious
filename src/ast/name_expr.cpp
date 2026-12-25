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

#include "ast/name_expr.hpp"
#include <optional>
#include <functional>
#include <cstddef>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>
#include "ast/number_expr.hpp"
#include "ast/call_expr.hpp"
#include "ast/unary_expr.hpp"
#include "ast/argument_list_node.hpp"
#include "ast/expression_node.hpp"
#include "ast/string_expr.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "symbol.hpp"
#include "symbol_table.hpp"
#include "type_inference_visitor.hpp"

namespace ir {

   NameExpr::NameExpr(std::string name, const Type& type)
      : myName(std::move(name)), mySubscription(nullptr), myType(type) {
   }

   NameExpr::NameExpr(std::string name, const Type& type, std::unique_ptr<ExpressionNode> subscript)
      : myName(std::move(name)), mySubscription(std::move(subscript)), myType(type) {
   }

}

NameExpr::NameExpr(const yy::location& loc, const SymbolTable* st, const std::string& nm)
   : ExpressionNode(loc), mySymbolTable(st), myName(nm), mySubscription(nullptr) {
}

NameExpr::NameExpr(const yy::location& loc, const SymbolTable* st, const std::string& nm,
                   std::unique_ptr<ExpressionNode> en)
   : ExpressionNode(loc), mySymbolTable(st), myName(nm), mySubscription(std::move(en)) {
}

namespace ir {
   void NameExpr::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void NameExpr::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void NameExpr::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

namespace {

   /**
    * Whether a subscript is a written-out index counted from the end. '-0' is not one:
    * python reads it as 0, and so does the ordinary path.
    */
   bool countsFromTheEnd(const ExpressionNode* subscript) {
      const auto* const negated = dynamic_cast<const UnaryExpr*>(subscript);
      if (negated == nullptr || negated->getOperation() != UnaryOperation::Minus) {
         return false;
      }
      const auto* const number = dynamic_cast<const NumberExpr*>(negated->getExpression());
      const std::optional<long long> value = number == nullptr ? std::nullopt : number->wholeNumber();
      return value.has_value() && *value > 0;
   }

}

std::unique_ptr<ir::ExpressionNode> NameExpr::cloneAsIr() const {
   //which module this is, and so its name, is known while transpiling: the literal is
   //what an author would have written, and two of them joined fold into one
   if (isTheModuleName()) {
      return std::make_unique<ir::StringExpr>(mySymbolTable->getModuleName());
   }
   //a private member is written without its leading underscores in c++; a '__x'
   //anywhere else was rejected while it was declared, so this needs no context.
   //A name a function scope declares gives way to the class's own besides, c++ putting
   //members in scope inside a member function where python does not
   const std::string generated
      = myIsAttribute ? SymbolTable::generatedNameFor(myName) : SymbolTable::generatedNameFor(myName, mySymbolTable);
   //getType() answers what a subscript READS. Everything below asks what is being read
   //FROM, which is the container the symbol holds
   const Symbol* const holder = getSymbol();
   const Type container = holder == nullptr ? Type(BuiltinType::Unknown) : holder->getType();
   //a constant read in a function or a method, which may be written in a file of its own
   const std::string definedIn
      = holder != nullptr && holder->isModuleConstant() && mySymbolTable->getParent() != nullptr
         ? mySymbolTable->getHeaderName()
         : std::string();
   const auto withHeader = [&definedIn](std::unique_ptr<ir::NameExpr> name) {
      if (!definedIn.empty()) {
         name->setRuntimeHeader(definedIn);
      }
      return name;
   };
   if (mySubscription != nullptr) {
      std::unique_ptr<ir::ExpressionNode> special
         = loweredReadByPosition(container, *mySubscription, getType(), [&generated, &container, &withHeader] {
         return withHeader(std::make_unique<ir::NameExpr>(generated, container));
      });
      if (special != nullptr) {
         return special;
      }
      //a dict is asked for its key by the type it stores, so a view standing as one
      //has to own its characters. An index is a number and passes through untouched
      return withHeader(std::make_unique<ir::NameExpr>(generated, getType(), loweredAsAnOwnedString(*mySubscription)));
   }
   return withHeader(std::make_unique<ir::NameExpr>(generated, getType()));
}

namespace ir {
   const std::string& NameExpr::getName() const {
      return myName;
   }
}

const std::string& NameExpr::getName() const {
   return myName;
}

namespace ir {
   std::set<std::string> NameExpr::getSourceIncludes() const {
      if (!myRuntimeHeader.empty()) {
         //a standard header arrives already spelled with its angle brackets; anything
         //else is one of the runtime headers, which is quoted because it is copied in
         //beside the generated source rather than found on the include path
         if (myRuntimeHeader.starts_with('<')) {
            return {myRuntimeHeader};
         }
         return {"\"" + myRuntimeHeader + "\""};
      }
      if (myName == "print") {
         return {"<iostream>"};
      }
      return {};
   }

   void NameExpr::setRuntimeHeader(std::string header) {
      myRuntimeHeader = std::move(header);
   }
}

namespace ir {
   const ExpressionNode* NameExpr::getSubscript() const {
      return mySubscription.get();
   }
}

void NameExpr::markAsAttribute() {
   myIsAttribute = true;
}

bool NameExpr::isAttribute() const {
   return myIsAttribute;
}

const Symbol* NameExpr::getSymbol() const {
   return mySymbolTable->lookupAt(myName, getLocation().begin);
}

const SymbolTable* NameExpr::getSymbolTable() const {
   return mySymbolTable;
}

const ExpressionNode* NameExpr::getSubscript() const {
   return mySubscription.get();
}

void NameExpr::setSubscript(std::unique_ptr<ExpressionNode> subscript) {
   mySubscription = std::move(subscript);
}

NameExpr* NameExpr::nameAwaitingASubscript() {
   return mySubscription == nullptr ? this : nullptr;
}

/**
 * @brief What a subscript reads out of a container, which is not the container.
 *
 * `words[0]` is a str where `words` is a list of them, and saying otherwise makes
 * every rule that asks - a return, an annotated assignment, a comparison - complain
 * about something the author did not write.
 *
 * A str answers a str: python has no character type. A tuple answers the element the
 * index names, so only a written-out index can be answered at all - which is the same
 * thing `std::get<N>` needs, and a tuple read any other way is refused already.
 */
Type elementTypeOf(const Type& container, const ExpressionNode* index) {
   const std::vector<Type>& parameters = container.getParameters();
   if (container.is(BuiltinType::Str)) {
      return BuiltinType::Str;
   }
   if (container.is(BuiltinType::Dict)) {
      return parameters.size() == 2 ? parameters[1] : Type(BuiltinType::Unknown);
   }
   if (container.is(BuiltinType::List) || container.is(BuiltinType::Set)) {
      return parameters.empty() ? Type(BuiltinType::Unknown) : parameters[0];
   }
   if (container.is(BuiltinType::Tuple)) {
      const std::optional<std::size_t> at = tuplePositionOf(index, parameters.size());
      return at.has_value() ? parameters[*at] : Type(BuiltinType::Unknown);
   }
   return container;
}

std::unique_ptr<ir::ExpressionNode> loweredReadByPosition(
   const Type& container, const ExpressionNode& index, const Type& element,
   const std::function<std::unique_ptr<ir::ExpressionNode>()>& lowerContainer) {
   if (container.is(BuiltinType::Tuple)) {
      //a tuple is heterogeneous, so t[0] is std::get<0>(t) rather than an index into
      //uniform storage, and its width is part of its type, so t[-1] is std::get<width - 1>.
      //TypeInferenceVisitor has already refused an index naming no element
      const std::size_t at = tuplePositionOf(&index, container.getParameters().size()).value_or(0);
      std::unique_ptr<ir::ArgumentListNode> arguments = std::make_unique<ir::ArgumentListNode>();
      arguments->append(lowerContainer());
      return std::make_unique<ir::CallExpr>(
         std::make_unique<ir::NameExpr>("std::get<" + std::to_string(at) + ">", element), std::move(arguments));
   }
   if (countsFromTheEnd(&index) && (container.is(BuiltinType::List) || container.is(BuiltinType::Str))) {
      //c++ counts forwards only, so an index written from the end is handed to the
      //runtime header, which knows the size. A dict is left alone: a negative key is
      //a key rather than a position
      std::unique_ptr<ir::ArgumentListNode> arguments = std::make_unique<ir::ArgumentListNode>();
      arguments->append(lowerContainer());
      arguments->append(index.cloneAsIr());
      std::unique_ptr<ir::NameExpr> callee = std::make_unique<ir::NameExpr>("fastidious::at", element);
      callee->setRuntimeHeader("fastidious/element.hpp");
      return std::make_unique<ir::CallExpr>(std::move(callee), std::move(arguments));
   }
   return nullptr;
}

std::optional<long long> writtenOutIndex(const ExpressionNode* index) {
   //'-1' is a unary minus applied to 1, not a literal of its own
   const auto* const negated = dynamic_cast<const UnaryExpr*>(index);
   const bool minus = negated != nullptr && negated->getOperation() == UnaryOperation::Minus;
   const auto* const number = dynamic_cast<const NumberExpr*>(minus ? negated->getExpression() : index);
   const std::optional<long long> written = number == nullptr ? std::nullopt : number->wholeNumber();
   if (!written.has_value()) {
      return std::nullopt;
   }
   return minus ? -*written : *written;
}

std::optional<std::size_t> tuplePositionOf(const ExpressionNode* index, std::size_t width) {
   const std::optional<long long> written = writtenOutIndex(index);
   if (!written.has_value()) {
      return std::nullopt;
   }
   const long long position = *written < 0 ? static_cast<long long>(width) + *written : *written;
   if (position < 0 || static_cast<std::size_t>(position) >= width) {
      return std::nullopt;
   }
   return static_cast<std::size_t>(position);
}

/** Whether this is python's `__name__`, rather than a name the program declares. */
bool NameExpr::isTheModuleName() const {
   return myName == "__name__" && mySubscription == nullptr && getSymbol() == nullptr;
}

Type NameExpr::getType() const {
   if (isTheModuleName()) {
      return BuiltinType::Str;
   }
   const Symbol* sym = getSymbol();
   if (sym == nullptr) {
      //names that never enter the symbol table, such as builtins
      return BuiltinType::Unknown;
   }
   const Type held = sym->getType();
   return mySubscription == nullptr ? held : elementTypeOf(held, mySubscription.get());
}

namespace ir {
   Type NameExpr::getType() const {
      return myType;
   }
}

namespace ir {
   bool NameExpr::isUsingCommandLineArguments() const {
      //the subscript is read as surely as the name is, and 'len(sys.argv)' is lowered
      //to a name of its own - so 'values[len(sys.argv)]' asks for argc through it
      return myUsesCommandLineArguments || (mySubscription != nullptr && mySubscription->isUsingCommandLineArguments());
   }
}

namespace ir {
   void NameExpr::setSubscriptCreates() {
      mySubscriptCreates = true;
   }

   bool NameExpr::subscriptCreates() const {
      return mySubscriptCreates;
   }

   void NameExpr::setUsesCommandLineArguments() {
      myUsesCommandLineArguments = true;
   }
}
