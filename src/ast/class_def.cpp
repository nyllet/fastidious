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

#include <algorithm>
#include <array>
#include "ast/assign_statement_node.hpp"
#include "ast/class_def.hpp"
#include "ast/expression_node.hpp"
#include "ast/function_def_node.hpp"
#include "ast/member_access_expr.hpp"
#include "ast/name_expr.hpp"
#include "ast/return_statement.hpp"
#include "ast/statement_list.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "parser.patched.hpp"
#include "semantic_validator.hpp"
#include "symbol.hpp"
#include "symbol_table.hpp"
#include "type_inference_visitor.hpp"
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

std::string ClassBody::takePendingComments() {
   std::string retval;
   for (const auto& i : pendingComments) {
      if (!retval.empty()) {
         retval += '\n';
      }
      retval += i;
   }
   pendingComments.clear();
   return retval;
}

ClassDef::ClassDef(yy::parser* const myparser, const yy::location& loc, const std::string& name, std::string baseName,
                   const yy::location& baseLocation, SymbolTable* st, const std::string& doc,
                   std::unique_ptr<FunctionDefList> fdl, std::unique_ptr<ClassAttributeList> cal)
   : StatementNode(loc), myDocString(doc), myName(name), myBaseName(std::move(baseName)), myFunctions(std::move(fdl)),
     myClassAttributes(std::move(cal)), mySymbolTable(st) {
   if (const std::string problem = SymbolTable::classNameProblem(name); !problem.empty()) {
      myparser->error(loc, problem);
   }
   refuseWhatCannotBeDerivedFrom(myparser, baseLocation);
   markOverrides(myparser);
   if (myClassAttributes) {
      for (const auto& i : *myClassAttributes) {
         const auto* const attribute = dynamic_cast<const NameExpr*>(i.assignment->getLeftExpression());
         if (attribute == nullptr) {
            myparser->error(i.assignment->getLocation(), "A class attribute must be assigned to a plain name");
            continue;
         }
         //what the class body binds is shared by every instance, where 'self.x' in a
         //method belongs to one. Both are in this table, so the mark is the only thing
         //that tells them apart later
         Symbol* const declared = mySymbolTable->lookupInThisScope(attribute->getName());
         if (declared != nullptr) {
            declared->markAsClassAttribute();
         }
      }
   }
   if (myFunctions) {
      for (const auto& i : *myFunctions) {
         i->setClassMember(true);
         //'self' carries no annotation, but its type is not a mystery
         const SymbolTable* const scope = i->getCurrentSymbolTable();
         Symbol* const self = scope == nullptr ? nullptr : scope->lookupInThisScope("self");
         if (self != nullptr) {
            self->setType(Type::instanceOf(name));
         }
      }
   }
   if (mySymbolTable->getParent() != nullptr) {
      mySymbolTable->getParent()->insert(loc, name);
   }
   mySymbolTable->setClass(true);
   if (!mySymbolTable->getName().empty()) {
      myparser->error(
         loc, std::string("SymbolTable for class '") + name + "' already has a name: " + mySymbolTable->getName());
   } else {
      mySymbolTable->setName(name);
   }
}

/**
 * @brief Pairs each method declared again here with the base's version it replaces.
 *
 * A dunder is left out, being an operator, a constructor or a destructor in the c++, and
 * so is a private name, which python spells after the class it is written in, so that
 * a derived class's is a different method altogether. A static method belongs to its
 * class and replaces nothing.
 *
 * An override has to take and answer what the method it replaces does: c++ would
 * otherwise declare a second function beside it, and a call through the base would
 * never reach it. mypy refuses the same thing.
 */
void ClassDef::markOverrides(yy::parser* const myparser) const {
   const SymbolTable* const base = mySymbolTable->getBaseClass();
   for (const SymbolTable* ancestor = base; ancestor != nullptr; ancestor = ancestor->getBaseClass()) {
      Symbol* const declared
         = ancestor->getParent() == nullptr ? nullptr : ancestor->getParent()->lookupInThisScope(ancestor->getName());
      if (declared != nullptr) {
         declared->markDerivedFrom();
      }
   }
   if (base == nullptr || myFunctions == nullptr) {
      return;
   }
   for (const auto& i : *myFunctions) {
      const std::string& method = i->getName();
      const bool dunder = method.starts_with("__") && method.ends_with("__");
      if (dunder || SymbolTable::isPrivateName(method) || i->isStatic()) {
         continue;
      }
      Symbol* const own = mySymbolTable->lookupInThisScope(method);
      Symbol* const replaced = base->lookupMember(method);
      if (own == nullptr || replaced == nullptr || !replaced->isFunction() || replaced->isStaticMethod()) {
         continue;
      }
      if (own->getParameterTypes() != replaced->getParameterTypes() || own->getType() != replaced->getType()
          || own->getRequiredParameterCount() != replaced->getRequiredParameterCount()) {
         myparser->error(i->getLocation(), "Signature of '" + method + "' incompatible with supertype '"
                                              + base->getName()
                                              + "': an override takes and answers what the method it replaces "
                                                "does, or c++ declares a second function beside it");
         continue;
      }
      own->markOverrides();
      replaced->markOverridden();
   }
}

void ClassDef::refuseWhatCannotBeDerivedFrom(yy::parser* const myparser, const yy::location& baseLocation) const {
   if (!myBaseName.empty() && mySymbolTable->getBaseClass() == nullptr && !mySymbolTable->derivesFromException()) {
      myparser->error(baseLocation, "'" + myBaseName + "' is not a class declared above this one, so '" + myName
                                       + "' has nothing to derive from");
   }
   const auto ends = [](const SymbolTable& body) {
      return std::ranges::any_of(std::array {"__del__", "__enter__", "__exit__"},
                                 [&body](const char* dunder) { return body.lookupMember(dunder) != nullptr; });
   };
   if (mySymbolTable->getBaseClass() != nullptr && ends(*mySymbolTable)) {
      myparser->error(baseLocation, "'" + myName + "' derives from '" + myBaseName
                                       + "', and __del__, __enter__ and __exit__ are not understood in a class "
                                         "that derives or is derived from yet");
   }
}

namespace ir {
   ClassDef::ClassDef(std::string docString, std::string name, std::string baseName,
                      std::unique_ptr<FunctionDefList> functions, std::vector<MemberVariable> memberVariables,
                      std::vector<ClassAttribute> classAttributes, std::string inertFlag)
      : myDocString(std::move(docString)), myName(std::move(name)), myBaseName(std::move(baseName)),
        myFunctions(std::move(functions)), myMemberVariables(std::move(memberVariables)),
        myClassAttributes(std::move(classAttributes)), myInertFlag(std::move(inertFlag)) {
   }

   const std::string& ClassDef::getBaseName() const {
      return myBaseName;
   }

   void ClassDef::setBaseHeader(std::string header) {
      myBaseHeader = std::move(header);
   }

   bool ClassDef::inheritsConstructors() const {
      return myInheritsConstructors;
   }

   void ClassDef::setInheritsConstructors(bool inherits) {
      myInheritsConstructors = inherits;
   }

   const std::string& ClassDef::getInertFlag() const {
      return myInertFlag;
   }

   const std::vector<ClassAttribute>& ClassDef::getClassAttributes() const {
      return myClassAttributes;
   }

   const FunctionDefList* ClassDef::getMemberFunctions() const {
      return myFunctions.get();
   }

   const std::vector<MemberVariable>& ClassDef::getMemberVariables() const {
      return myMemberVariables;
   }

   std::set<std::string> ClassDef::getSourceIncludes() const {
      std::set<std::string> retval;
      if (!myBaseHeader.empty()) {
         retval.insert(myBaseHeader);
      }
      //only what the signatures need: the bodies are written to the class's own source,
      //which asks for what they name
      for (const auto& i : *myFunctions) {
         const std::set<std::string> tmp = i->getSignatureIncludes();
         retval.insert(tmp.begin(), tmp.end());
      }
      for (const auto& i : myMemberVariables) {
         const std::set<std::string> tmp = i.type.getSourceIncludes();
         retval.insert(tmp.begin(), tmp.end());
      }
      for (const auto& i : myClassAttributes) {
         const std::set<std::string> tmp = i.type.getSourceIncludes();
         retval.insert(tmp.begin(), tmp.end());
         //the value is written here too, and may read a module's constant
         if (i.value != nullptr) {
            retval.merge(i.value->getSourceIncludes());
         }
      }
      if (!myInertFlag.empty()) {
         retval.insert("<utility>");   //std::exchange, in the move constructor
      }
      //a method may take or answer its own class, which this header is
      retval.erase('"' + myName + ".hpp\"");
      return retval;
   }
}

namespace ir {
   void ClassDef::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void ClassDef::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void ClassDef::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

namespace {

   /**
    * An instance attribute is whatever a method assigns to self. Only the
    * statements directly in a method body are considered for now.
    */
   void collectMemberVariables(const StatementList* statements, const SymbolTable* inherited,
                               std::vector<ir::MemberVariable>& members) {
      if (statements == nullptr) {
         return;
      }
      for (const auto& statement : statements->getStatements()) {
         const auto* const assignment = dynamic_cast<const AssignStatementNode*>(statement.get());
         if (assignment == nullptr) {
            continue;
         }
         const auto* const access = dynamic_cast<const MemberAccessExpr*>(assignment->getLeftExpression());
         if (access == nullptr) {
            continue;
         }
         const auto* const base = dynamic_cast<const NameExpr*>(access->getLeftExpression());
         const auto* const field = dynamic_cast<const NameExpr*>(access->getRightExpression());
         if (base == nullptr || field == nullptr || base->getName() != "self") {
            continue;
         }
         const std::string& pythonName = field->getName();
         if (inherited != nullptr && inherited->lookupMember(pythonName) != nullptr) {
            continue; //the base's member, which the derived class reaches as it is
         }
         const std::string name = SymbolTable::generatedNameFor(pythonName);
         if (std::ranges::any_of(members, [&name](const ir::MemberVariable& m) { return m.name == name; })) {
            continue; //assigned more than once, it is still one attribute
         }
         const Type& annotation = assignment->getAnnotation();
         const Type given
            = annotation.is(BuiltinType::Unknown) ? assignment->getRightExpression()->getType() : annotation;
         //a member stores what it is given, where a constant str is a view of text it does not own
         members.push_back(ir::MemberVariable {.name = name,
                                               .type = given.isAStringView() ? Type(BuiltinType::Str) : given,
                                               .isPrivate = SymbolTable::isPrivateName(pythonName)});
      }
   }

}

namespace {

   /** 'return self', which is what an __enter__ says and a constructor cannot. */
   bool isReturnOfSelf(const StatementNode* statement) {
      const auto* const returned = dynamic_cast<const ReturnStatement*>(statement);
      if (returned == nullptr) {
         return false;
      }
      const auto* const name = dynamic_cast<const NameExpr*>(returned->getExpression());
      return name != nullptr && name->getName() == "self";
   }

}

namespace {

   /**
    * @brief The class's __enter__, if it declares one.
    *
    * It is not a method of its own in the generated c++: python runs it when the block is
    * entered, and the block is where c++ constructs the object, so its body belongs to the
    * constructor. __exit__ stays a function and becomes the destructor.
    */
   const FunctionDefNode* enterMethodOf(const FunctionDefList* functions) {
      if (functions == nullptr) {
         return nullptr;
      }
      const auto found
         = std::ranges::find_if(*functions, [](const auto& method) { return method->getName() == "__enter__"; });
      return found == functions->end() ? nullptr : found->get();
   }

   /** Every method lowered, with __enter__'s body folded into the constructor. */
   std::unique_ptr<ir::FunctionDefList> loweredMethods(const FunctionDefList* functions,
                                                       const FunctionDefNode* enterMethod, const SymbolTable* base,
                                                       std::vector<ir::MemberVariable>& members) {
      std::unique_ptr<ir::FunctionDefList> lowered = std::make_unique<ir::FunctionDefList>();
      if (functions == nullptr) {
         return lowered;
      }
      //__init__ first, whatever is written above it: c++ initialises the members in the
      //order they are declared, and the constructor's initialisers are written in its
      const auto constructor
         = std::ranges::find_if(*functions, [](const auto& method) { return method->getName() == "__init__"; });
      if (constructor != functions->end()) {
         collectMemberVariables((*constructor)->getStatements(), base, members);
      }
      for (const auto& i : *functions) {
         if (i.get() == enterMethod) {
            continue;   //folded into the constructor below
         }
         collectMemberVariables(i->getStatements(), base, members);
         std::unique_ptr<ir::FunctionDefNode> method = i->cloneAsIrFunctionDef();
         if (enterMethod != nullptr && method->isConstructor()) {
            collectMemberVariables(enterMethod->getStatements(), base, members);
            auto entered = std::make_unique<ir::StatementList>();
            entered->setSymbolTable(enterMethod->getStatements()->getSymbolTable());
            for (const auto& statement : enterMethod->getStatements()->getStatements()) {
               if (isReturnOfSelf(statement.get())) {
                  continue;   //a constructor has nothing to return; the object IS self
               }
               entered->append(statement->cloneAsIr());
            }
            method->runAfterwards(std::move(entered));
         }
         lowered->push_back(std::move(method));
      }
      return lowered;
   }

   /**
    * @brief Name the flag a class that ends declares, and tell its destructor about it.
    *
    * A container moves what it holds, and the object a move left behind holds nothing -
    * so its destructor must not run __del__ over it a second time. The name is the one
    * nothing in the class can generate, an attribute or a parameter being free to be
    * called this. A local gives way to a member by gaining underscores, so the flag
    * gives way by number, which no renaming produces.
    */
   std::string inertFlagFor(ir::FunctionDefList& methods, const SymbolTable* classTable) {
      const auto ends = [](const std::unique_ptr<ir::FunctionDefNode>& method) { return method->isDestructor(); };
      const auto destructor = std::ranges::find_if(methods, ends);
      if (destructor == methods.end()) {
         return {};
      }
      std::string flag = "moved_from";
      for (int number = 2; classTable != nullptr && classTable->couldGenerateAtOrBelow(flag); ++number) {
         flag = "moved_from" + std::to_string(number);
      }
      (*destructor)->setInertFlag(flag);
      return flag;
   }

   /** Every class attribute lowered, each keeping the type the author declared for it. */
   std::vector<ir::ClassAttribute> loweredAttributes(const ClassAttributeList* declared) {
      std::vector<ir::ClassAttribute> attributes;
      if (declared == nullptr) {
         return attributes;
      }
      for (const auto& i : *declared) {
         const auto* const target = dynamic_cast<const NameExpr*>(i.assignment->getLeftExpression());
         if (target == nullptr) {
            continue;   //already reported while parsing
         }
         const ExpressionNode* value = i.assignment->getRightExpression();
         //what the author declared wins over what the literal happens to be, exactly
         //as it does for a local. Asking only value->getType() would make
         //'ratio: float = 2' an int - and 'ratio / 3' integer division in c++ where
         //python divides - and would drop a '# fastidious_type:' directive after
         //reading it, which is the one thing type_comment exists to stop
         const Type type = i.assignment->getDeclaredType();
         const Type attributeType = type.is(BuiltinType::Unknown) ? value->getType() : type;
         const Type declaredAs = constantType(attributeType, value);
         attributes.push_back(
            ir::ClassAttribute {.name = SymbolTable::generatedNameFor(target->getName()),
                                .type = declaredAs,
                                .value = loweredForDeclaration(*value, declaredAs),
                                .leadingComment = i.leadingComment,
                                .isPrivate = SymbolTable::isPrivateName(target->getName()),
                                .isCompileTimeConstant = isCompileTimeConstant(attributeType, value)});
      }
      return attributes;
   }

}

std::unique_ptr<ir::StatementNode> ClassDef::cloneAsIr() const {
   std::vector<ir::MemberVariable> members;
   const FunctionDefNode* const enterMethod = enterMethodOf(myFunctions.get());
   std::unique_ptr<ir::FunctionDefList> functions
      = loweredMethods(myFunctions.get(), enterMethod, mySymbolTable->getBaseClass(), members);
   std::vector<ir::ClassAttribute> attributes = loweredAttributes(myClassAttributes.get());
   std::string inertFlag = inertFlagFor(*functions, mySymbolTable);
   std::unique_ptr<ir::ClassDef> lowered = std::make_unique<ir::ClassDef>(
      myDocString, myName, myBaseName.empty() ? std::string() : mySymbolTable->cppBaseName(), std::move(functions),
      std::move(members), std::move(attributes), std::move(inertFlag));
   if (!myBaseName.empty()) {
      lowered->setBaseHeader(mySymbolTable->baseHeader());
   }
   //a python exception is built from its message, whichever class in between leaves
   //__init__ to the one above it
   const SymbolTable* const base = mySymbolTable->getBaseClass();
   const bool baseIsBuilt = base != nullptr ? base->lookupMember("__init__") != nullptr || base->derivesFromException()
                                            : mySymbolTable->derivesFromException();
   lowered->setInheritsConstructors(baseIsBuilt && mySymbolTable->lookupInThisScope("__init__") == nullptr);
   return lowered;
}

std::unique_ptr<ir::ClassSource> ClassDef::cloneAsIrSource(std::unique_ptr<ir::FunctionDefList> declarations) const {
   //the methods are lowered a second time rather than shared: the header and the source
   //each own what they write, and a node cannot be in two files at once
   std::vector<ir::MemberVariable> members;
   const FunctionDefNode* const enterMethod = enterMethodOf(myFunctions.get());
   std::unique_ptr<ir::FunctionDefList> functions
      = loweredMethods(myFunctions.get(), enterMethod, mySymbolTable->getBaseClass(), members);
   inertFlagFor(*functions, mySymbolTable);
   return std::make_unique<ir::ClassSource>(myName, std::move(functions), std::move(declarations));
}

namespace ir {
   const std::string& ClassDef::getDocString() const {
      return myDocString;
   }
}

const std::string& ClassDef::getDocString() const {
   return myDocString;
}

const std::string& ClassDef::getBaseName() const {
   return myBaseName;
}

const ClassAttributeList* ClassDef::getClassAttributes() const {
   return myClassAttributes.get();
}

const FunctionDefList* ClassDef::getMemberFunctions() const {
   return myFunctions.get();
}

namespace ir {
   const std::string& ClassDef::getName() const {
      return myName;
   }
}

const std::string& ClassDef::getName() const {
   return myName;
}

SymbolTable* ClassDef::getSymbolTable() const {
   return mySymbolTable;
}

namespace ir {
   /**
    * @brief No - and nothing dispatches to this, which is the point worth writing down.
    *
    * `visit(ir::StatementList)` is the only caller, and no StatementList ever holds a
    * class: `class_def` is a `program_statement` and nothing else, so a class cannot be
    * written inside a block, and LoweringPass gives each one an OutputFile of its own
    * rather than putting it among the module's statements.
    *
    * It is kept rather than deleted because it **disagrees** with the base, which
    * answers true. An override that merely repeats its base can go without changing
    * anything; deleting this one would change the answer. If a class ever becomes
    * writable inside a block, this is already right - check this file first.
    */
   bool ClassDef::needsStatementTerminator() const {
      return false;
   }
}

namespace ir {
   ClassSource::ClassSource(std::string name, std::unique_ptr<FunctionDefList> functions,
                            std::unique_ptr<FunctionDefList> declarations)
      : myName(std::move(name)), myFunctions(std::move(functions)), myDeclarations(std::move(declarations)) {
   }

   void ClassSource::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }

   const FunctionDefList* ClassSource::getDeclarations() const {
      return myDeclarations.get();
   }

   const FunctionDefList* ClassSource::getMemberFunctions() const {
      return myFunctions.get();
   }

   const std::string& ClassSource::getName() const {
      return myName;
   }

   std::set<std::string> ClassSource::getSourceIncludes() const {
      //the class's own header first: a definition is checked against its declaration
      std::set<std::string> retval {'"' + myName + ".hpp\""};
      for (const auto& i : *myFunctions) {
         const std::set<std::string> tmp = i->getSourceIncludes();
         retval.insert(tmp.begin(), tmp.end());
      }
      //a declaration spells a signature, which may name a type with a header of its own
      for (const auto& i : *myDeclarations) {
         const std::set<std::string> tmp = i->getSignatureIncludes();
         retval.insert(tmp.begin(), tmp.end());
      }
      return retval;
   }
}
