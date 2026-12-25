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

#include "ast/member_access_expr.hpp"
#include "ast/expression_node.hpp"
#include "ast/name_expr.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "symbol.hpp"
#include "symbol_table.hpp"
#include "type_inference_visitor.hpp"
#include <memory>
#include <set>
#include <string>
#include <utility>

namespace ir {

   MemberAccessExpr::MemberAccessExpr(std::unique_ptr<ExpressionNode> left, std::unique_ptr<ExpressionNode> right,
                                      Type type)
      : leftExpression(std::move(left)), rightExpression(std::move(right)), myType(std::move(type)) {
   }

}

NameExpr* MemberAccessExpr::nameAwaitingASubscript() {
   return rightExpression->isBracketed() ? nullptr : rightExpression->nameAwaitingASubscript();
}

MemberAccessExpr::MemberAccessExpr(const yy::location& loc, std::unique_ptr<ExpressionNode> le,
                                   std::unique_ptr<ExpressionNode> re)
   : ExpressionNode(loc), leftExpression(std::move(le)), rightExpression(std::move(re)) {
   auto* const field = dynamic_cast<NameExpr*>(rightExpression.get());
   if (field != nullptr) {
      field->markAsAttribute();
   }
}

namespace ir {
   void MemberAccessExpr::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void MemberAccessExpr::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void MemberAccessExpr::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

namespace {

   /**
    * @brief The class whose shared attribute this access reaches, or nothing.
    *
    * python reads a class attribute through an instance as readily as through the
    * class; c++ makes it a static member, which is spelled with the class name. Only a
    * plain name on the left qualifies - anything else is an expression, and writing the
    * class in its place would drop whatever computing it does.
    */
   std::string classHoldingTheAttribute(const ExpressionNode* receiver, const ExpressionNode* attribute) {
      const auto* const instance = dynamic_cast<const NameExpr*>(receiver);
      const auto* const member = dynamic_cast<const NameExpr*>(attribute);
      if (instance == nullptr || member == nullptr || instance->getSymbolTable() == nullptr) {
         return {};
      }
      //'self.x' keeps the instance it was written with. A method whose only use of the
      //instance is to read something the class shares would otherwise touch nothing of
      //it, and cppcheck calls such a method static - which is the c++ the rule about a
      //method that never uses 'self' exists to keep fastidious from generating
      if (instance->getName() == "self") {
         return {};
      }
      const Type held = instance->getType();
      if (!held.is(BuiltinType::Instance)) {
         return {};
      }
      const SymbolTable* const declaring = instance->getSymbolTable()->findClass(held.getClassName());
      const Symbol* const declared = declaring == nullptr ? nullptr : declaring->lookupMember(member->getName());
      if (declared == nullptr || !declared->isClassAttribute()) {
         return {};
      }
      return held.getClassName();
   }

   /** Whether this expression is the name of a class rather than of a value. */
   bool namesAClass(const ExpressionNode* expression) {
      const auto* const name = dynamic_cast<const NameExpr*>(expression);
      if (name == nullptr || name->getSymbolTable() == nullptr) {
         return false;
      }
      return name->getSymbolTable()->findClass(name->getName()) != nullptr;
   }

}

std::unique_ptr<ir::ExpressionNode> MemberAccessExpr::cloneAsIr() const {
   //'pieces.king' is the 'king' that 'from pieces import king' names: a module's
   //functions, classes and constants have no namespace around them
   const auto* const owner = dynamic_cast<const NameExpr*>(leftExpression.get());
   const auto* const field = dynamic_cast<const NameExpr*>(rightExpression.get());
   if (owner != nullptr && field != nullptr && owner->getSubscript() == nullptr && field->getSubscript() == nullptr
       && owner->getSymbol() != nullptr && owner->getSymbol()->isProjectModule()) {
      auto bare = std::make_unique<ir::NameExpr>(field->getName(), getType());
      bare->setRuntimeHeader(owner->getSymbolTable()->findClass(field->getName()) != nullptr
                                ? field->getName() + ".hpp"
                                : SymbolTable::headerOf(owner->getName()));
      return bare;
   }
   auto lowered
      = std::make_unique<ir::MemberAccessExpr>(leftExpression->cloneAsIr(), rightExpression->cloneAsIr(), getType());
   //'Circle.ratio' reaches an attribute of the class rather than of an object, and c++
   //spells that 'Circle::ratio'. Only the symbol table tells a class name from a
   //variable, and the ir carries none - so the question is asked here, while the table
   //is still in reach, exactly as the resolved type above is
   if (namesAClass(leftExpression.get())) {
      lowered->setThroughClassName();
      return lowered;
   }
   //'circle.ratio' reaches the same shared attribute 'Circle::ratio' does, and c++ has
   //no other spelling for a static member. The receiver keeps its type so the class's
   //header is still asked for - nothing else here names it
   const std::string holder = classHoldingTheAttribute(leftExpression.get(), rightExpression.get());
   if (!holder.empty()) {
      auto throughTheClass = std::make_unique<ir::MemberAccessExpr>(
         std::make_unique<ir::NameExpr>(holder, leftExpression->getType()), rightExpression->cloneAsIr(), getType());
      throughTheClass->setThroughClassName();
      return throughTheClass;
   }
   return lowered;
}

namespace ir {
   bool MemberAccessExpr::isThroughClassName() const {
      return throughClassName;
   }
}

namespace ir {
   /**
    * Says that the field's subscript puts an entry there rather than reading one.
    *
    * Only the statement knows which of the two 'self.d[k]' is, so it is told from
    * there - the same seam the subscript of a plain name is decided at.
    */
   void MemberAccessExpr::setSubscriptCreates() {
      auto* const field = dynamic_cast<NameExpr*>(rightExpression.get());
      if (field != nullptr) {
         field->setSubscriptCreates();
      }
   }

   void MemberAccessExpr::setThroughClassName() {
      throughClassName = true;
   }
}

namespace ir {
   const ExpressionNode* MemberAccessExpr::getLeftExpression() const {
      return leftExpression.get();
   }
}

const ExpressionNode* MemberAccessExpr::getLeftExpression() const {
   return leftExpression.get();
}

namespace ir {
   const ExpressionNode* MemberAccessExpr::getRightExpression() const {
      return rightExpression.get();
   }
}

const ExpressionNode* MemberAccessExpr::getRightExpression() const {
   return rightExpression.get();
}

namespace ir {
   std::set<std::string> withoutTheExitHeader(std::set<std::string> includes) {
      includes.erase("<cstdlib>");
      return includes;
   }

   std::set<std::string> MemberAccessExpr::getSourceIncludes() const {
      //both sides are asked, though today only the left one ever answers: every site
      //that lowers to a member access builds the right side as a plain name - 'empty',
      //'has_value', 'entries', a renamed container member - and none of those carries a
      //header. Asking anyway is what makes a lowering that invents a name on the right
      //work without anyone having to remember this function
      std::set<std::string> retval = leftExpression->getSourceIncludes();
      if (rightExpression != nullptr) {
         const std::set<std::string> tmp = rightExpression->getSourceIncludes();
         retval.insert(tmp.begin(), tmp.end());
      }
      //and whatever the value itself needs: 'sys.argv' is built here as a
      //std::vector<std::string>, which neither side of the access mentions.
      //
      //**Reading an attribute is the exception.** Its type was spelled where the
      //attribute is declared, which is the class's own header - and a file that can
      //name the instance already includes that. Asking for it again adds a header the
      //generated source has no use of, which is what a reader notices first
      const bool readsAnAttribute = leftExpression->getType().is(BuiltinType::Instance);
      //a dict's own members answer what dict.hpp declares them to, and the receiver has
      //already asked for that header - naming the container again adds one the
      //generated source never spells
      const bool comesFromTheDict = leftExpression->getType().is(BuiltinType::Dict);
      if (!readsAnAttribute && !comesFromTheDict) {
         const std::set<std::string> ofTheType = myType.getSourceIncludes();
         retval.insert(ofTheType.begin(), ofTheType.end());
      }
      //one argument is a str, so the type asks for <string> and stops there - but the
      //vector is built either way, an element being read out of it through at()
      const auto* const base = dynamic_cast<const NameExpr*>(leftExpression.get());
      const auto* const attribute = dynamic_cast<const NameExpr*>(rightExpression.get());
      if (base != nullptr && attribute != nullptr && base->getName() == "sys" && attribute->getName() == "argv") {
         retval.insert("<string>");
         retval.insert("<vector>");
      }
      //'sys.exit' outside main is a call to std::exit, which this header declares.
      //Inside main it is a bare return and needs nothing, which is why the ask is not
      //unconditional
      if (base != nullptr && attribute != nullptr && base->getName() == "sys" && attribute->getName() == "exit") {
         retval.insert("<cstdlib>");
      }
      return retval;
   }
}

namespace ir {
   Type MemberAccessExpr::getType() const {
      return myType; //resolved while lowering, where the symbol tables still exist
   }
}

Type MemberAccessExpr::getAttributeType() const {
   const auto* const base = dynamic_cast<const NameExpr*>(leftExpression.get());
   if (base != nullptr && base->getName() == "sys") {
      //sys.argv is the whole list of arguments and one of them is a str, so which of
      //the two this is depends on the subscript. Answering Str for both made
      //'print(sys.argv)' stream a char** - valid c++ that prints a pointer, where
      //python prints the arguments
      const auto* const attribute = dynamic_cast<const NameExpr*>(rightExpression.get());
      if (attribute == nullptr || attribute->getName() != "argv") {
         return BuiltinType::Unknown;   //sys.exit is not a value, and names no type
      }
      return attribute->getSubscript() == nullptr ? Type::listOf(BuiltinType::Str) : Type(BuiltinType::Str);
   }
   const Type baseType = leftExpression->getType();
   const auto* const field = dynamic_cast<const NameExpr*>(rightExpression.get());
   if (field == nullptr || field->getSymbolTable() == nullptr) {
      return BuiltinType::Unknown;
   }
   //'Circle.label' names the class rather than an instance of it, so the left side has
   //no type of its own - the class is found by the name itself, which is also how
   //lowering tells this shape from a read through an object
   const bool throughTheClassName = base != nullptr && field->getSymbolTable()->findClass(base->getName()) != nullptr;
   if (!baseType.is(BuiltinType::Instance) && !throughTheClassName) {
      return BuiltinType::Unknown;
   }
   const SymbolTable* const classScope
      = field->getSymbolTable()->findClass(throughTheClassName ? base->getName() : baseType.getClassName());
   if (classScope == nullptr) {
      return BuiltinType::Unknown;
   }
   const Symbol* const attribute = classScope->lookupMember(field->getName());
   return attribute == nullptr ? Type() : attribute->getType();
}

Type MemberAccessExpr::getType() const {
   const auto* const field = dynamic_cast<const NameExpr*>(rightExpression.get());
   const bool argv = dynamic_cast<const NameExpr*>(leftExpression.get()) != nullptr
                  && dynamic_cast<const NameExpr*>(leftExpression.get())->getName() == "sys";
   //sys.argv answers its element itself, being typed by name rather than by a class
   if (field == nullptr || field->getSubscript() == nullptr || argv) {
      return getAttributeType();
   }
   return elementTypeOf(getAttributeType(), field->getSubscript());
}

namespace ir {
   bool MemberAccessExpr::isUsingCommandLineArguments() const {
      if (dynamic_cast<const NameExpr*>(leftExpression.get()) != nullptr
          && dynamic_cast<const NameExpr*>(rightExpression.get()) != nullptr) {
         const std::string firstName(dynamic_cast<const NameExpr*>(leftExpression.get())->getName());
         const std::string lastName(dynamic_cast<const NameExpr*>(rightExpression.get())->getName());
         if (firstName == "sys" && lastName == "argv") {
            return true;
         }
      }
      //anything else is a member access over something that may itself read argv -
      //'sys.argv[0].empty()', which is what lowering writes for 'sys.argv[0] != ""'.
      //Answering only for the bare 'sys.argv' leaves main without the parameters the
      //body goes on to name
      return leftExpression->isUsingCommandLineArguments() || rightExpression->isUsingCommandLineArguments();
   }
}
