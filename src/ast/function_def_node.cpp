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
#include "ast/call_expr.hpp"
#include "ast/comment_node.hpp"
#include "ast/expression_statement.hpp"
#include "ast/function_def_node.hpp"
#include "ast/member_access_expr.hpp"
#include "ast/name_expr.hpp"
#include "ast/parameter_list.hpp"
#include "ast/parameter_node.hpp"
#include "ast/statement_list.hpp"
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
#include <optional>
#include <ranges>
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
    * The symbol table cannot answer this by itself: a second parameter of the same name
    * finds the first one there and is adopted rather than refused. Which parameter list a
    * name came from is the question, and only the list knows.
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
    * @brief Whether '@staticmethod' is what stands above this def, reporting what else is.
    *
    * It is the only decorator fastidious reads. python builds the rest by calling
    * something with the function written below it and binding the name to whatever comes
    * back, where the generated c++ holds a member function and there is nothing to
    * rebind - and what '@staticmethod' says is something c++ has a word of its own for.
    *
    * It says it about a method, which is why the second rule is here: at namespace scope
    * c++'s `static` means something else entirely, keeping the name out of every other
    * translation unit.
    */
   bool readsAsAStaticMethod(yy::parser* const parser, const std::string& decorator, const std::string& name,
                             bool insideAClass, const yy::location& loc) {
      if (decorator.empty()) {
         return false;
      }
      if (decorator != "staticmethod") {
         //which decorators are read is the project's state rather than anything the
         //author can act on, so the message names the one in front of them and stops
         parser->error(loc, "unknown decorator '@" + decorator + "'");
         return false;
      }
      if (!insideAClass) {
         //mypy's own words for it, '"staticmethod" used with a non-method'
         parser->error(loc, "'@staticmethod' used with a non-method: write '" + name + "' without it");
         return false;
      }
      return true;
   }

   /**
    * @brief The instance a method is called on, which it declares and a static one does not.
    *
    * python spells it 'self'. mypy refuses a method that does not take one, as '"self"
    * parameter missing for a non-static method' - and a body with no 'self' to use is a
    * function, so the message points at '@staticmethod' rather than at adding a parameter
    * nothing would read. A static method is called with no instance at either end, so the
    * name would promise what nothing passes; pylint says so too, as 'W0211
    * bad-staticmethod-argument'.
    */
   void validateSelfParameter(yy::parser* const parser, const std::string& name, const ParameterList* parameters,
                              bool isStatic, const yy::location& loc) {
      const bool takesSelf
         = parameters != nullptr && !parameters->isEmpty() && parameters->getParameters().front()->getName() == "self";
      if (isStatic && takesSelf) {
         parser->error(loc, "a '@staticmethod' is called without an instance, so it cannot take 'self'");
      } else if (!isStatic && !takesSelf) {
         parser->error(loc, std::string("method '") + name
                               + "' takes no 'self', so it is a function rather than a method. Write it with the "
                                 "'@staticmethod' decorator, or give it 'self' and use it");
      }
   }

   //what a call needs to know about the function, kept on its name's symbol
   void recordOnItsSymbol(Symbol& symbol, const Type& type_hint, const ParameterList* parameterList, bool isNested,
                          bool isStatic) {
      symbol.setType(type_hint);
      symbol.markAsFunction();
      if (isNested) {
         symbol.markAsNestedFunction();
      }
      if (isStatic) {
         //a call reaches it through the class name, which is refused for a method
         symbol.markAsStaticMethod();
      }
      if (parameterList == nullptr) {
         return;
      }
      std::vector<std::string> names;
      names.reserve(parameterList->getParameters().size());
      std::ranges::transform(parameterList->getParameters(), std::back_inserter(names),
                             [](const auto& parameter) { return parameter->getName(); });
      symbol.setParameterNames(std::move(names));
      std::vector<Type> types;
      types.reserve(parameterList->getParameters().size());
      std::ranges::transform(parameterList->getParameters(), std::back_inserter(types),
                             [](const auto& parameter) { return parameter->getType(); });
      symbol.setParameterTypes(std::move(types));
      //a parameter with a default may be left out of a call, so the names say
      //how many arguments a call may pass and this says how few
      symbol.setRequiredParameterCount(
         static_cast<std::size_t>(std::ranges::count_if(parameterList->getParameters(), [](const auto& parameter) {
         return parameter->getDefaultValue() == nullptr;
      })));
   }

}

FunctionDefNode::FunctionDefNode(yy::parser* const myparser, const yy::location& loc, const std::string& nm,
                                 std::unique_ptr<ParameterList> pl, const Type& type_hint, SymbolTable* st,
                                 const std::string& doc, std::unique_ptr<StatementList> sl,
                                 const std::string& decorator)
   : StatementNode(loc), isClassMember(false), name(nm), parameterList(std::move(pl)), myReturnType(type_hint),
     mySymbolTable(st), docstring(doc), myStatements(std::move(sl)) {
   if (python::builtins::is_builtin_function(name)) {
      myparser->error(loc, std::string("Illegal function name: '") + name + "' is a built-in function");
   }
   if (type_hint.is(BuiltinType::Unknown) && name != "__init__") {
      myparser->error(loc, std::string("Syntax error. Missing type hint for '") + name + "'.");
   }
   //every block opens a table, so the one around this function's own is the module's,
   //a class body's, or one inside another function
   const SymbolTable* const enclosing = mySymbolTable == nullptr ? nullptr : mySymbolTable->getParent();
   myIsNested = enclosing != nullptr && enclosing->getParent() != nullptr && !enclosing->isClassScope();
   //a name beginning with '__' is either private or a dunder, and neither is part
   //of the class's public interface, so neither needs a docstring. Nor does a nested
   //function, which pylint does not ask one of
   if (docstring.empty() && !name.starts_with("__") && !myIsNested) {
      myparser->error(loc, std::string("Syntax error. Missing docstring for '") + name + "'.");
   }
   //Whether this is a method at all is a question for the enclosing scope: the lexer
   //marks a class's symbol table as it opens the body, well before any member is
   //inserted into it
   const bool insideAClass
      = mySymbolTable != nullptr && mySymbolTable->getParent() != nullptr && mySymbolTable->getParent()->isClassScope();
   myIsStatic = readsAsAStaticMethod(myparser, decorator, name, insideAClass, loc);
   //a decorator that was written and not read says what the first parameter is, so
   //there is nothing left to ask about it: '@classmethod' takes the class, and
   //reporting a missing 'self' would be a second message about the one mistake
   if (insideAClass && (decorator.empty() || myIsStatic)) {
      validateSelfParameter(myparser, name, parameterList.get(), myIsStatic, loc);
   }
   //the parameter names and the return type go on the symbol in the ENCLOSING scope,
   //which is where the grammar just inserted the function's name; mySymbolTable is the
   //function's own. A function symbol's type IS what it answers: that is what makes
   //'x = f()' something other than auto, since CallExpr::getType() falls through to
   //the callee's type
   if (mySymbolTable != nullptr && mySymbolTable->getParent() != nullptr) {
      Symbol* const symbol = mySymbolTable->getParent()->lookupInThisScope(name);
      if (symbol != nullptr) {
         recordOnItsSymbol(*symbol, type_hint, parameterList.get(), myIsNested, myIsStatic);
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
}

/**
 * The grammar calls this once the parameter list and the indentation that opens the body
 * have been read, and before the body is. An assignment to a parameter anywhere in the
 * body then finds it - in a nested block as much as at the top - rather than declaring
 * a name of its own there that hides the parameter.
 */
void FunctionDefNode::declareParameters(SymbolTable* const table, const ParameterList& parameters,
                                        const yy::location& loc) {
   for (auto const& i : parameters.getParameters()) {
      Symbol* symbol = table->lookupInThisScope(i->getName());
      if (symbol == nullptr) {
         symbol = table->insert(loc, i->getName());
      }
      symbol->markAsParameter();
      if (const Type declared = i->getType(); !declared.is(BuiltinType::Unknown)) {
         symbol->setType(declared);
      }
   }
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

namespace {

   /** 'super().__init__(...)', in a statement of its own. */
   const CallExpr* superInitCall(const StatementNode& statement) {
      const auto* const standalone = dynamic_cast<const ExpressionStatement*>(&statement);
      const auto* const call
         = standalone == nullptr ? nullptr : dynamic_cast<const CallExpr*>(standalone->getExpression());
      const auto* const method
         = call == nullptr ? nullptr : dynamic_cast<const MemberAccessExpr*>(call->getExpression());
      const auto* const super
         = method == nullptr ? nullptr : dynamic_cast<const CallExpr*>(method->getLeftExpression());
      const auto* const callee = super == nullptr ? nullptr : dynamic_cast<const NameExpr*>(super->getExpression());
      const auto* const init
         = method == nullptr ? nullptr : dynamic_cast<const NameExpr*>(method->getRightExpression());
      const bool noArguments
         = super != nullptr && (super->getArguments() == nullptr || super->getArguments()->getArguments().empty());
      return callee != nullptr && callee->getName() == "super" && noArguments && init != nullptr
                && init->getName() == "__init__"
              ? call
              : nullptr;
   }

}

std::optional<std::size_t> FunctionDefNode::baseInitialiserPosition() const {
   const SymbolTable* const declaring = mySymbolTable == nullptr ? nullptr : mySymbolTable->getParent();
   if (!isClassMember || name != "__init__" || declaring == nullptr || declaring->getBaseClassName().empty()
       || myStatements == nullptr) {
      return std::nullopt;
   }
   const auto& statements = myStatements->getStatements();
   const auto opening = std::ranges::find_if(
      statements, [](const auto& statement) { return dynamic_cast<const CommentNode*>(statement.get()) == nullptr; });
   if (opening == statements.end() || superInitCall(**opening) == nullptr) {
      return std::nullopt;
   }
   return static_cast<std::size_t>(std::distance(statements.begin(), opening));
}

const CallExpr* FunctionDefNode::getBaseInitialiser() const {
   const std::optional<std::size_t> position = baseInitialiserPosition();
   return position ? superInitCall(*myStatements->getStatements()[*position]) : nullptr;
}

namespace {
   /** The class a method is declared in, or nothing for a function outside one. */
   const SymbolTable* classDeclaring(const SymbolTable* body, bool isClassMember) {
      const SymbolTable* const declaring = body == nullptr ? nullptr : body->getParent();
      return isClassMember && declaring != nullptr && declaring->isClassScope() ? declaring : nullptr;
   }
}

std::unique_ptr<ir::FunctionDefNode> FunctionDefNode::cloneAsIrFunctionDef() const {
   const std::optional<std::size_t> basePosition = baseInitialiserPosition();
   const SymbolTable* const declaring = classDeclaring(mySymbolTable, isClassMember);
   //__str__ is the operator<< where a class has both, and __repr__ what a container writes
   const bool besideAStr
      = declaring != nullptr && name == "__repr__" && declaring->lookupInThisScope("__str__") != nullptr;
   std::unique_ptr<ir::FunctionDefNode> retval = std::make_unique<ir::FunctionDefNode>(
      besideAStr ? std::string("repr") : SymbolTable::generatedNameFor(name),
      parameterList == nullptr ? nullptr : parameterList->cloneAsIr(isClassMember, mySymbolTable), myReturnType,
      docstring, myStatements->cloneAsIr(basePosition ? *basePosition + 1 : 0));
   if (basePosition) {
      std::string comment;
      for (const auto& i : myStatements->getStatements() | std::views::take(*basePosition + 1)) {
         if (!i->getComment().empty()) {
            comment += (comment.empty() ? "" : "\n") + i->getComment();
         }
      }
      const ArgumentListNode* const arguments = getBaseInitialiser()->getArguments();
      retval->setBaseInitialiser(
         declaring->cppBaseName(), declaring->baseHeader(),
         arguments == nullptr ? std::make_unique<ir::ArgumentListNode>() : arguments->cloneAsIr(), std::move(comment));
   }
   retval->setComment(getComment()); //whatever was written above the def
   retval->setPrivate(SymbolTable::isPrivateName(name));
   retval->setStatic(myIsStatic);
   retval->setLocal(myIsNested);
   retval->setStreamOperator(declaring != nullptr && (name == "__str__" || (name == "__repr__" && !besideAStr)));
   //whether the body writes anything of the instance is the symbol's to answer: it was
   //settled across the whole class while the types were worked out, and the ir carries
   //no table at all
   const Symbol* const method = declaring != nullptr ? declaring->lookupInThisScope(name) : nullptr;
   //a static member function has no instance to promise anything about, so the const
   //that says it writes none of it is not a thing c++ lets it say
   retval->setOnlyReads(!myIsStatic && method != nullptr && !method->changesItsInstance());
   if (method != nullptr) {
      retval->setDispatch(method->isOverridden() && !method->overrides(), method->overrides());
   }
   return retval;
}

SymbolTable* FunctionDefNode::getCurrentSymbolTable() const {
   return mySymbolTable;
}

namespace ir {
   const std::string& FunctionDefNode::getBaseName() const {
      return myBaseName;
   }

   const ArgumentListNode* FunctionDefNode::getBaseArguments() const {
      return myBaseArguments.get();
   }

   const std::string& FunctionDefNode::getBaseComment() const {
      return myBaseComment;
   }

   void FunctionDefNode::setBaseInitialiser(std::string base, std::string header,
                                            std::unique_ptr<ArgumentListNode> arguments, std::string comment) {
      myBaseName = std::move(base);
      myBaseHeader = std::move(header);
      myBaseArguments = std::move(arguments);
      myBaseComment = std::move(comment);
   }

   const std::string& FunctionDefNode::getInertFlag() const {
      return myInertFlag;
   }

   void FunctionDefNode::setInertFlag(std::string flag) {
      myInertFlag = std::move(flag);
   }
}

namespace ir {
   bool FunctionDefNode::isVirtual() const {
      return myIsVirtual;
   }

   bool FunctionDefNode::overrides() const {
      return myOverrides;
   }

   void FunctionDefNode::setDispatch(bool introducesVirtual, bool replacesAnother) {
      myIsVirtual = introducesVirtual;
      myOverrides = replacesAnother;
   }

   bool FunctionDefNode::onlyReads() const {
      return myOnlyReads;
   }

   void FunctionDefNode::setOnlyReads(bool only) {
      myOnlyReads = only;
   }

   bool FunctionDefNode::isStreamOperator() const {
      return myIsStreamOperator;
   }

   void FunctionDefNode::setStreamOperator(bool streams) {
      myIsStreamOperator = streams;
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
      if (myIsStreamOperator) {
         return {"<ostream>"};
      }
      std::set<std::string> retval(myReturnType.getSourceIncludes());
      //a destructor is written with no parameters, whatever __exit__ declared
      if (parameterList != nullptr && !isDestructor()) {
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
      if (myBaseArguments != nullptr) {
         retval.insert(myBaseHeader);
         const std::set<std::string> base_includes = myBaseArguments->getSourceIncludes();
         retval.insert(base_includes.begin(), base_includes.end());
      }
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

   void FunctionDefNode::runAfterwards(std::unique_ptr<StatementList> enter) {
      auto body = std::make_unique<StatementList>();
      body->setSymbolTable(myStatements->getSymbolTable());
      body->append(std::make_unique<Block>(std::move(myStatements)));
      body->append(std::make_unique<Block>(std::move(enter)));
      myStatements = std::move(body);
   }

   bool FunctionDefNode::isPrivate() const {
      return myIsPrivate;
   }

   bool FunctionDefNode::isStatic() const {
      return myIsStatic;
   }

   void FunctionDefNode::setStatic(bool shared) {
      myIsStatic = shared;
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

bool FunctionDefNode::isNested() const {
   return myIsNested;
}

bool FunctionDefNode::isStatic() const {
   return myIsStatic;
}

void FunctionDefNode::setClassMember(bool mem) {
   isClassMember = mem;
}

namespace ir {
   bool FunctionDefNode::needsStatementTerminator() const {
      //a lambda is the value of a declaration, which ends like any other
      return myIsLocal;
   }

   bool FunctionDefNode::isLocal() const {
      return myIsLocal;
   }

   void FunctionDefNode::setLocal(bool local) {
      myIsLocal = local;
   }
}
