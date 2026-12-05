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

#include <iterator>
#include <algorithm>
#include "ast/function_def_node.hpp"
#include "ast/member_access_expr.hpp"
#include "ast/parameter_list.hpp"
#include "ast/parameter_node.hpp"
#include "symbol_table.hpp"
#include "builtin_types.hpp"
#include "builtins.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "parser.patched.hpp"
#include "semantic_validator.hpp"
#include "symbol.hpp"
#include "type_inference_visitor.hpp"
#include <cstddef>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace ir {

}

FunctionDefNode::FunctionDefNode() : isClassMember(false), myReturnType(BuiltinType::Unknown), mySymbolTable(nullptr) {
}

namespace {

/**
 * @brief Refuses a parameter list that declares one name twice.
 *
 * python refuses it outright - *duplicate argument 'kind' in function definition* - and
 * the generated c++ would name the same parameter twice in one signature.
 *
 * The symbol table cannot answer this by itself. A body that gives a parameter a new
 * value reaches the table before the parameters are entered, so the name is already
 * there and is adopted rather than refused - and a second parameter of the same name
 * is adopted by that very line. Which parameter list a name came from is the question,
 * and only the list knows.
 */
   void refuseDuplicateParameters(yy::parser* const parser, const ParameterList& parameters, const yy::location& loc) {
      std::set<std::string> declared;
      for (auto const& i : parameters.getParameters()) {
         if (!declared.insert(i->getName()).second) {
            parser->error(loc, "duplicate argument '" + i->getName() + "' in function definition");
         }
      }
   }

/**
 * Enter a function's parameters into the table its body was parsed into.
 *
 * The parameters are entered once the whole function has been parsed, so a body that
 * gives one a new value reached the table first and the name is already there. It is
 * the same binding either way - what the parameter list declares - so the symbol is
 * adopted and moved back to the line that declares it.
 */
   void declareParameters(SymbolTable* const st, const ParameterList& parameters, const yy::location& loc) {
      for (auto const& i : parameters.getParameters()) {
         const Type paramType = i->getType();
         Symbol* symbol = st->lookupInThisScope(i->getName());
         if (symbol == nullptr) {
            symbol = st->insert(loc, i->getName());
         } else {
            symbol->markDeclaredAt(loc);
         }
         symbol->markAsParameter();
         if (!paramType.is(BuiltinType::Unknown)) {
            symbol->setType(paramType);
         }
      }
   }

}

FunctionDefNode::FunctionDefNode(yy::parser* const myparser, const yy::location& loc, const std::string& nm,
                                 std::unique_ptr<ParameterList> pl, const Type& type_hint, SymbolTable* st,
                                 const std::string& doc, std::unique_ptr<StatementList> sl)
   : StatementNode(loc), isClassMember(false), name(nm), parameterList(std::move(pl)), myReturnType(type_hint),
     mySymbolTable(st), docstring(doc), myStatements(std::move(sl)) {
   if (python::builtins::is_builtin_function(name)) {
      myparser->error(loc, std::string("Illegal function name: '") + name + "' is a built-in function");
   }
   if (type_hint.is(BuiltinType::Unknown) && name != "__init__") {
      myparser->error(loc, std::string("Syntax error. Missing type hint for '") + name + "'.");
   }
   //a name beginning with '__' is either private or a dunder, and neither is part
   //of the class's public interface, so neither needs a docstring
   if (docstring.empty() && !name.starts_with("__")) {
      myparser->error(loc, std::string("Syntax error. Missing docstring for '") + name + "'.");
   }
   //a method takes the instance it is called on as its first parameter, which python
   //spells 'self'. mypy refuses one that does not, as '"self" parameter missing for a
   //non-static method' - and a body with no 'self' to use is a function, so the message
   //points at '@staticmethod' rather than at adding a parameter nothing would read.
   //Whether this is a method at all is a question for the enclosing
   //scope: the lexer marks a class's symbol table as it opens the body, well before any
   //member is inserted into it
   if (mySymbolTable != nullptr && mySymbolTable->getParent() != nullptr
       && mySymbolTable->getParent()->isClassScope()) {
      const bool takesSelf = parameterList != nullptr && !parameterList->isEmpty()
                          && parameterList->getParameters().front()->getName() == "self";
      if (!takesSelf) {
         myparser->error(loc,
                         std::string("method '") + name
                             + "' takes no 'self', so it is a function rather than a method. Write it with the "
                               "'@staticmethod' decorator, or give it 'self' and use it");
      }
   }
   //the parameter names and the return type go on the symbol in the ENCLOSING scope,
   //which is where the grammar just inserted the function's name; mySymbolTable is the
   //function's own. A function symbol's type IS what it answers: that is what makes
   //'x = f()' something other than auto, since CallExpr::getType() falls through to
   //the callee's type
   if (mySymbolTable != nullptr && mySymbolTable->getParent() != nullptr) {
      Symbol* const symbol = mySymbolTable->getParent()->lookupInThisScope(name);
      if (symbol != nullptr) {
         symbol->setType(type_hint);
         symbol->markAsFunction();
         if (parameterList != nullptr) {
            std::vector<std::string> names;
            names.reserve(parameterList->getParameters().size());
            std::ranges::transform(parameterList->getParameters(), std::back_inserter(names),
                                   [](const auto& parameter) { return parameter->getName(); });
            symbol->setParameterNames(std::move(names));
            std::vector<Type> types;
            types.reserve(parameterList->getParameters().size());
            std::ranges::transform(parameterList->getParameters(), std::back_inserter(types),
                                   [](const auto& parameter) { return parameter->getType(); });
            symbol->setParameterTypes(std::move(types));
            //a parameter with a default may be left out of a call, so the names say
            //how many arguments a call may pass and this says how few
            symbol->setRequiredParameterCount(static_cast<std::size_t>(
               std::ranges::count_if(parameterList->getParameters(),
                                     [](const auto& parameter) { return parameter->getDefaultValue() == nullptr; })));
         }
      }
   }
   if (name == "main") {
      if (!parameterList->isEmpty()) {
         myparser->error(
            loc,
            "The main function cannot have parameters. However, you may access sys.argv from within the function body");
      }
      if (!type_hint.is(BuiltinType::None)) {
         myparser->error(loc,
                         "The main function must have return type 'None'. If you want to return an exit code, please "
                         "use sys.exit()");
      }
   }
   st->setName(name);
   myStatements->setSymbolTable(st);
   refuseDuplicateParameters(myparser, *parameterList, loc);
   declareParameters(st, *parameterList, loc);
}

namespace ir {
   //cppcheck 2.22 reports uninitMemberVar here although the initialiser list below is
   //complete. It is a false positive from this file declaring **two classes of the same
   //name** - the ir:: one and the python-facing one, which is this project's design -
   //and it confuses cppcheck's symbol database. 2.21 did not report it and the sources
   //had not changed; reproduced in 25 lines of code owing nothing to fastidious, two
   //same-named classes in different namespaces with both constructors complete.
   //
   //**The suppression is broader than the bug.** cppcheck 2.22 ignores symbolName= for
   //this check - measured - so there is no way to silence the false positive without
   //also silencing a member this constructor really did forget. What still covers that
   //is valgrind, which tools/pre-commit.sh runs over every transpile: an indeterminate
   //read is undefined behaviour and memcheck reports it. Remove this when cppcheck is
   //fixed, and check the warning really has gone rather than assuming.
   // cppcheck-suppress uninitMemberVar
   FunctionDefNode::FunctionDefNode(std::string name_, std::unique_ptr<ParameterList> parameters, Type returnType,
                                    std::string docString, std::unique_ptr<StatementList> statements)
      : name(std::move(name_)), parameterList(std::move(parameters)), myReturnType(std::move(returnType)),
        docstring(std::move(docString)), myStatements(std::move(statements)) {
   }
}

namespace ir {
   void FunctionDefNode::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void FunctionDefNode::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void FunctionDefNode::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

std::unique_ptr<ir::StatementNode> FunctionDefNode::cloneAsIr() const {
   return cloneAsIrFunctionDef();
}

std::unique_ptr<ir::FunctionDefNode> FunctionDefNode::cloneAsIrFunctionDef() const {
   std::unique_ptr<ir::FunctionDefNode> retval = std::make_unique<ir::FunctionDefNode>(
      SymbolTable::generatedNameFor(name),
      parameterList == nullptr ? nullptr : parameterList->cloneAsIr(isClassMember, mySymbolTable), myReturnType,
      docstring, myStatements->cloneAsIr());
   retval->setComment(getComment()); //whatever was written above the def
   retval->setPrivate(SymbolTable::isPrivateName(name));
   //whether the body writes anything of the instance is the symbol's to answer: it was
   //settled across the whole class while the types were worked out, and the ir carries
   //no table at all
   const SymbolTable* const declaring = mySymbolTable == nullptr ? nullptr : mySymbolTable->getParent();
   const Symbol* const method
      = declaring != nullptr && declaring->isClassScope() ? declaring->lookupInThisScope(name) : nullptr;
   retval->setOnlyReads(method != nullptr && !method->changesItsInstance());
   return retval;
}

SymbolTable* FunctionDefNode::getCurrentSymbolTable() const {
   return mySymbolTable;
}

namespace ir {
   const std::string& FunctionDefNode::getInertFlag() const {
      return myInertFlag;
   }

   void FunctionDefNode::setInertFlag(std::string flag) {
      myInertFlag = std::move(flag);
   }
}

namespace ir {
   bool FunctionDefNode::onlyReads() const {
      return myOnlyReads;
   }

   void FunctionDefNode::setOnlyReads(bool only) {
      myOnlyReads = only;
   }
}

namespace ir {
   const std::string& FunctionDefNode::getDocString() const {
      return docstring;
   }
}

const std::string& FunctionDefNode::getDocString() const {
   return docstring;
}

namespace ir {
   const std::string& FunctionDefNode::getName() const {
      return name;
   }
}

const std::string& FunctionDefNode::getName() const {
   return name;
}

namespace ir {
   const ParameterList* FunctionDefNode::getParameters() const {
      return parameterList.get();
   }
}

const ParameterList* FunctionDefNode::getParameters() const {
   return parameterList.get();
}

namespace ir {
   const Type& FunctionDefNode::getReturnType() const {
      return myReturnType;
   }
}

const Type& FunctionDefNode::getReturnType() const {
   return myReturnType;
}

namespace ir {
   //a declaration spells the signature and nothing else, so a header holding one needs
   //only this. The definition adds what the body names, which is the whole of
   //getSourceIncludes below - the two answers come from here so they cannot disagree
   //about where a type's header belongs
   std::set<std::string> FunctionDefNode::getSignatureIncludes() const {
      std::set<std::string> retval(myReturnType.getSourceIncludes());
      if (parameterList != nullptr) {
         for (const auto& i : parameterList->getParameters()) {
            const std::set<std::string> tmp = i->getType().getSourceIncludes();
            retval.insert(tmp.begin(), tmp.end());
         }
      }
      return retval;
   }

   std::set<std::string> FunctionDefNode::getSourceIncludes() const {
      std::set<std::string> retval(getSignatureIncludes());
      //inside main a 'sys.exit' is a bare return, so the header it asks for is not
      //one this body spells
      const std::set<std::string> stat_includes(isMain() ? withoutTheExitHeader(myStatements->getSourceIncludes())
                                                         : myStatements->getSourceIncludes());
      retval.insert(stat_includes.begin(), stat_includes.end());
      return retval;
   }
}

namespace ir {
   const StatementList* FunctionDefNode::getStatements() const {
      return myStatements.get();
   }
}

const StatementList* FunctionDefNode::getStatements() const {
   return myStatements.get();
}

namespace ir {
   bool FunctionDefNode::isConstructor() const {
      return name == "__init__";
   }

   bool FunctionDefNode::isDestructor() const {
      return name == "__exit__" || name == "__del__";
   }

   void FunctionDefNode::appendToBody(std::unique_ptr<StatementNode> statement) {
      myStatements->append(std::move(statement));
   }

   bool FunctionDefNode::isPrivate() const {
      return myIsPrivate;
   }

   /**
    * Whether anything in the body reached for the command line. main() is the only
    * function that can answer it - it is the one that would be given argc and argv.
    */
   bool FunctionDefNode::isUsingCommandLineArguments() const {
      return myStatements != nullptr && myStatements->isUsingCommandLineArguments();
   }

   void FunctionDefNode::setPrivate(bool priv) {
      myIsPrivate = priv;
   }
}

namespace ir {
   bool FunctionDefNode::isMain() const {
      return name == "main";
   }
}

bool FunctionDefNode::isMain() const {
   return name == "main";
}

bool FunctionDefNode::isMemberFunction() const {
   return isClassMember;
}

void FunctionDefNode::setClassMember(bool mem) {
   isClassMember = mem;
}

namespace ir {
   bool FunctionDefNode::needsStatementTerminator() const {
      return false;
   }
}
