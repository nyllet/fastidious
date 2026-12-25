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

#pragma once

#include <memory>
#include <set>
#include <string>
#include <vector>

class FastModuleNode;
class SymbolTable;

namespace ir {
   class OutputFile;
   class StatementList;
};

/**
 * Turns a validated python module into the ir that code generation prints, and
 * decides which files that ir is written to: a class becomes a header of its own,
 * an imported module gets a header of declarations, and the rest becomes one
 * source file.
 *
 * Nearly all of the work happens elsewhere. Every node lowers itself through its
 * own cloneAsIr(), so this class only has to make the decisions that need context a
 * node does not have - what goes in which file, and whether this module is the root
 * one. There is no visit() method per node type and no call for one, which is why this
 * is a pass rather than a visitor: the other three walk the tree, this one does not.
 *
 * Errors here are fastidious's own bugs: by this point the input has been validated.
 */
class LoweringPass {
public:
   LoweringPass(std::string mainFileName, bool isRootModule, const SymbolTable* symbols);
   /** Where a module's header is included from. */
   static std::string headerOf(const std::string& module);
   bool has_errors() const;
   std::vector<std::unique_ptr<ir::OutputFile>> lower(const FastModuleNode*);

private:
   std::set<std::string> importedHeaders(const FastModuleNode& fmn) const;
   void placeConstants(const FastModuleNode& fmn, bool aClassReadsAConstant,
                       std::unique_ptr<ir::StatementList> constants,
                       std::unique_ptr<ir::StatementList>& moduleStatements, std::set<std::string>& extraIncludes,
                       std::vector<std::unique_ptr<ir::OutputFile>>& files) const;
   bool hasErrors;
   std::string myMainFileName;
   bool myIsRootModule;
   const SymbolTable* mySymbols;
};
