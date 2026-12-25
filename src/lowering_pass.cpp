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

#include <cstddef>
#include <iostream>
#include "ast/assign_statement_node.hpp"
#include "ast/class_def.hpp"
#include "ast/comment_node.hpp"
#include "ast/fast_module_node.hpp"
#include "ast/function_def_node.hpp"
#include "ast/import_statement.hpp"
#include "ast/statement_list.hpp"
#include "ast/statement_node.hpp"
#include "known_names.hpp"
#include "lowering_pass.hpp"
#include "symbol.hpp"
#include "symbol_table.hpp"
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace {

   //a fresh list each time: a declaration is a node, and a node cannot be in two files
   //at once. Every function is declared whether or not this file calls it - an unused
   //declaration costs nothing, where working out which ones a body reaches would be a
   //walk that could be wrong
   std::unique_ptr<ir::FunctionDefList> moduleFunctionDeclarations(const FastModuleNode* const fmn) {
      std::unique_ptr<ir::FunctionDefList> declarations = std::make_unique<ir::FunctionDefList>();
      for (const auto& statement : fmn->getStatements()->getStatements()) {
         const auto* const function = dynamic_cast<const FunctionDefNode*>(statement.get());
         if (function != nullptr && !function->isMain()) {
            declarations->push_back(function->cloneAsIrFunctionDef());
         }
      }
      return declarations;
   }

}

namespace {
   /**
    * Where the module's constants stand among its statements, each with the comment
    * lines written directly above it - which describe it, and go where it goes.
    */
   std::set<std::size_t> constantsAndTheirComments(const std::vector<std::unique_ptr<StatementNode>>& written) {
      std::set<std::size_t> found;
      for (std::size_t at = 0; at < written.size(); ++at) {
         if (dynamic_cast<const AssignStatementNode*>(written[at].get()) == nullptr) {
            continue;
         }
         found.insert(at);
         for (std::size_t above = at;
              above > 0 && dynamic_cast<const CommentNode*>(written[above - 1].get()) != nullptr; --above) {
            found.insert(above - 1);
         }
      }
      return found;
   }
}

namespace {
   /** A class the module's own code names, building one or declaring something one. */
   bool namedOutsideAClass(const ClassDef& definition) {
      const SymbolTable* const body = definition.getSymbolTable();
      const Symbol* const declared
         = body->getParent() == nullptr ? nullptr : body->getParent()->lookupInThisScope(definition.getName());
      return declared != nullptr && declared->isNamedOutsideAClass();
   }
}

/**
 * A module's header, in a directory of its own: python spells a module snake_case and a
 * class PascalCase, so 'counter.py' declaring 'Counter' would otherwise write
 * counter.hpp beside Counter.hpp, which are one file on macOS and on windows.
 */
std::string LoweringPass::headerOf(const std::string& module) {
   return "modules/" + module + ".hpp";
}

LoweringPass::LoweringPass(std::string mainFileName, bool isRootModule, const SymbolTable* symbols)
   : hasErrors(false), myMainFileName(std::move(mainFileName)), myIsRootModule(isRootModule), mySymbols(symbols) {
}

bool LoweringPass::has_errors() const {
   return hasErrors;
}

/**
 * An imported module needs a header for whoever imports it, and the root module one for
 * its constants where a class reads them. Its functions need none: nothing includes it,
 * and 'main' is nobody else's business. Otherwise the constants open its source.
 */
void LoweringPass::placeConstants(const FastModuleNode& fmn, bool aClassReadsAConstant,
                                  std::unique_ptr<ir::StatementList> constants,
                                  std::unique_ptr<ir::StatementList>& moduleStatements,
                                  std::set<std::string>& extraIncludes,
                                  std::vector<std::unique_ptr<ir::OutputFile>>& files) const {
   if (myIsRootModule && !aClassReadsAConstant) {
      constants->append(std::move(*moduleStatements));
      moduleStatements = std::move(constants);
      return;
   }
   std::unique_ptr<ir::FunctionDefList> declarations = std::make_unique<ir::FunctionDefList>();
   if (!myIsRootModule) {
      extraIncludes.insert('"' + headerOf(myMainFileName) + '"'); //a definition checked against its own declaration
      declarations = moduleFunctionDeclarations(&fmn);
   }
   files.push_back(std::make_unique<ir::OutputFile>(
      "include/" + headerOf(myMainFileName),
      std::make_unique<ir::ModuleHeader>(fmn.getMainDocString(), std::move(declarations), std::move(constants))));
}

/**
 * What this module imports from the project it must be able to declare. An imported
 * class has a header of its own, which what builds or names one includes.
 */
std::set<std::string> LoweringPass::importedHeaders(const FastModuleNode& fmn) const {
   std::set<std::string> headers;
   for (const auto& statement : fmn.getStatements()->getStatements()) {
      const auto* const imported = dynamic_cast<const ImportStatement*>(statement.get());
      if (imported == nullptr || isStandardLibraryModule(imported->getModuleName())
          || (mySymbols != nullptr && !imported->getImportedName().empty()
              && mySymbols->findClass(imported->getImportedName()) != nullptr)) {
         continue;
      }
      headers.insert('"' + headerOf(imported->getModuleName()) + '"');
   }
   return headers;
}

std::vector<std::unique_ptr<ir::OutputFile>> LoweringPass::lower(const FastModuleNode* fmn) {
   std::vector<std::unique_ptr<ir::OutputFile>> retval;
   if (fmn == nullptr) {
      hasErrors = true;
      std::cerr << "Internal error: nothing to lower\n";
      return retval;
   }
   std::unique_ptr<ir::StatementList> moduleStatements = std::make_unique<ir::StatementList>();
   std::set<std::string> extraIncludes = importedHeaders(*fmn);
   //an imported module's constants are DEFINED in its header rather than in its source,
   //so that a module reading one can see it, and so are the root module's where one of
   //its classes reads one from a source of its own. 'inline' is what keeps that one
   //definition however many files include it
   std::unique_ptr<ir::StatementList> constants = std::make_unique<ir::StatementList>();
   //the root module's constants come first, in the order they were written, so that a
   //function above one in the python can read it: python finds a module name when the
   //function runs, and c++ where the function is written
   const std::vector<std::unique_ptr<StatementNode>>& written = fmn->getStatements()->getStatements();
   const std::set<std::size_t> hoisted = myIsRootModule ? constantsAndTheirComments(written) : std::set<std::size_t>();
   for (const std::size_t at : hoisted) {
      constants->append(written[at]->cloneAsIr());
   }
   const std::string ownHeader = '"' + headerOf(myMainFileName) + '"';
   bool aClassReadsAConstant = false;
   for (std::size_t at = 0; at < written.size(); ++at) {
      const auto& statement = written[at];
      if (hoisted.contains(at)) {
         continue;
      }
      if (!myIsRootModule && dynamic_cast<const AssignStatementNode*>(statement.get()) != nullptr) {
         constants->append(statement->cloneAsIr());
         continue;
      }
      const ClassDef* cd = dynamic_cast<const ClassDef*>(statement.get());
      if (cd == nullptr) {
         moduleStatements->append(statement->cloneAsIr());
         continue;
      }
      //every class gets a header of its own, which the module then includes, and a
      //source holding the method bodies - which is where they can see what the module
      //declares, the header being included above all of it
      const std::string headerName(cd->getName() + ".hpp");
      std::unique_ptr<ir::StatementNode> header = statement->cloneAsIr();
      aClassReadsAConstant = aClassReadsAConstant || header->getSourceIncludes().contains(ownHeader);
      retval.push_back(std::make_unique<ir::OutputFile>("include/" + headerName, std::move(header)));
      //an imported module's source includes a class where it uses one, as the module
      //importing it does
      if (myIsRootModule && namedOutsideAClass(*cd)) {
         extraIncludes.insert('"' + headerName + '"');
      }
      std::unique_ptr<ir::ClassSource> source = cd->cloneAsIrSource(moduleFunctionDeclarations(fmn));
      aClassReadsAConstant = aClassReadsAConstant || source->getSourceIncludes().contains(ownHeader);
      //a class whose methods are all inlined away - an __enter__ folded into a
      //constructor that has nothing else - would leave an empty translation unit
      if (!source->getMemberFunctions()->empty()) {
         //a directory of its own, because a module is spelled snake_case and a class
         //PascalCase: 'dog.py' declaring 'Dog' would otherwise write src/dog.cpp and
         //src/Dog.cpp, which are one file on macOS and on windows
         retval.push_back(std::make_unique<ir::OutputFile>("src/classes/" + cd->getName() + ".cpp", std::move(source)));
      }
   }
   placeConstants(*fmn, aClassReadsAConstant, std::move(constants), moduleStatements, extraIncludes, retval);
   //the root module declares its own functions above its definitions, so a call may
   //stand above the definition it reaches, as it does in python. An imported module
   //needs none: it includes its own header, which is that list already
   std::unique_ptr<ir::FunctionDefList> ownDeclarations
      = myIsRootModule ? moduleFunctionDeclarations(fmn) : std::make_unique<ir::FunctionDefList>();
   std::unique_ptr<ir::FastModuleNode> moduleNode = std::make_unique<ir::FastModuleNode>(
      fmn->getLeadingComment(), fmn->getMainDocString(), std::move(moduleStatements), std::move(extraIncludes),
      std::move(ownDeclarations), myIsRootModule);
   if (myIsRootModule && !aClassReadsAConstant) {
      moduleNode->setDefinedHere(ownHeader);
   }
   //a module that declares only classes and constants has nothing left to define
   if (myIsRootModule || !moduleFunctionDeclarations(fmn)->empty()) {
      retval.push_back(std::make_unique<ir::OutputFile>("src/" + myMainFileName + ".cpp", std::move(moduleNode)));
   }
   return retval;
}
