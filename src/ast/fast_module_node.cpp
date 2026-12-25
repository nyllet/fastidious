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

#include "ast/fast_module_node.hpp"
#include "ast/assign_statement_node.hpp"
#include "ast/function_def_node.hpp"
#include "ast/import_statement.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

FastModuleNode::FastModuleNode(const yy::location& loc, std::string leadingComment, const std::string& doc_string,
                               std::unique_ptr<StatementList> sl)
   : myLeadingComment(std::move(leadingComment)), myDocString(doc_string), myStatements(std::move(sl)) {
   setLocation(loc);
}

namespace ir {
   FastModuleNode::FastModuleNode(std::string leadingComment, std::string docString,
                                  std::unique_ptr<StatementList> statements, std::set<std::string> extraIncludes,
                                  std::unique_ptr<FunctionDefList> declarations, bool isRoot)
      : myLeadingComment(std::move(leadingComment)), myDocString(std::move(docString)),
        myStatements(std::move(statements)), myExtraIncludes(std::move(extraIncludes)),
        myDeclarations(std::move(declarations)), myIsRootModule(isRoot) {
   }

   const FunctionDefList* FastModuleNode::getDeclarations() const {
      return myDeclarations.get();
   }

   bool FastModuleNode::isRootModule() const {
      return myIsRootModule;
   }

   ModuleHeader::ModuleHeader(std::string docString, std::unique_ptr<FunctionDefList> functions,
                              std::unique_ptr<StatementList> constants)
      : myDocString(std::move(docString)), myFunctions(std::move(functions)), myConstants(std::move(constants)) {
   }

   const StatementList* ModuleHeader::getConstants() const {
      return myConstants.get();
   }

   void ModuleHeader::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }

   const std::string& ModuleHeader::getDocString() const {
      return myDocString;
   }

   const FunctionDefList* ModuleHeader::getFunctions() const {
      return myFunctions.get();
   }

   std::set<std::string> ModuleHeader::getSourceIncludes() const {
      std::set<std::string> retval;
      if (myConstants != nullptr) {
         //a constant is DEFINED here rather than declared, so whatever its value needs
         //is needed by this file and not only by the source
         for (const auto& i : myConstants->getStatements()) {
            const auto* const constant = dynamic_cast<const ir::AssignStatementNode*>(i.get());
            //a str this file can work out is spelled std::string_view, which has a
            //header of its own - <string> is for one only a run can supply
            if (constant != nullptr && constant->isCompileTimeConstant()
                && constant->getDeclaredType().is(BuiltinType::Str)) {
               retval.insert("<string_view>");
               continue;
            }
            const std::set<std::string> tmp = i->getSourceIncludes();
            retval.insert(tmp.begin(), tmp.end());
         }
      }
      for (const auto& i : *myFunctions) {
         //only what the signatures need, the bodies stay in the source file
         const std::set<std::string> tmp = i->getSignatureIncludes();
         retval.insert(tmp.begin(), tmp.end());
      }
      return retval;
   }
}

namespace ir {
   void FastModuleNode::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void FastModuleNode::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void FastModuleNode::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

namespace ir {
   const std::string& FastModuleNode::getLeadingComment() const {
      return myLeadingComment;
   }
}

namespace ir {
   const std::string& FastModuleNode::getMainDocString() const {
      return myDocString;
   }
}

const std::string& FastModuleNode::getLeadingComment() const {
   return myLeadingComment;
}

const std::string& FastModuleNode::getMainDocString() const {
   return myDocString;
}

std::vector<std::string> FastModuleNode::getImportedModules() const {
   std::vector<std::string> retval;
   for (const auto& i : myStatements->getStatements()) {
      const auto* const import = dynamic_cast<const ImportStatement*>(i.get());
      if (import != nullptr) {
         retval.push_back(import->getModuleName());
      }
   }
   return retval;
}

namespace ir {
   std::set<std::string> FastModuleNode::getSourceIncludes() const {
      std::set<std::string> retval = myStatements->getSourceIncludes();
      retval.insert(myExtraIncludes.begin(), myExtraIncludes.end());
      retval.erase(myDefinedHere);
      return retval;
   }

   void FastModuleNode::setDefinedHere(std::string header) {
      myDefinedHere = std::move(header);
   }
}

namespace ir {
   const StatementList* FastModuleNode::getStatements() const {
      return myStatements.get();
   }
}

const StatementList* FastModuleNode::getStatements() const {
   return myStatements.get();
}

namespace ir {
   bool FastModuleNode::hasMainFunction() const {
      return myStatements->hasMainFunction();
   }
}

namespace ir {
   bool FastModuleNode::hasMainIf() const {
      return myStatements->hasMainIf();
   }
}
