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

#include "ast/import_statement.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"
#include <memory>
#include <string>

ImportStatement::ImportStatement(const yy::location& loc, const std::string& mod)
   : StatementNode(loc), myModule(mod), myImportedName("") {
}

ImportStatement::ImportStatement(const yy::location& loc, const std::string& mod, const std::string& inm)
   : StatementNode(loc), myModule(mod), myImportedName(inm) {
}

namespace ir {
   void ImportStatement::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void ImportStatement::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void ImportStatement::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

std::unique_ptr<ir::StatementNode> ImportStatement::cloneAsIr() const {
   //the generated includes are derived from getSourceIncludes(), not from this node
   return std::make_unique<ir::ImportStatement>();
}

const std::string& ImportStatement::getImportedName() const {
   return myImportedName;
}

const std::string& ImportStatement::getModuleName() const {
   return myModule;
}

namespace ir {
   bool ImportStatement::needsStatementTerminator() const {
      return false;
   }
}
