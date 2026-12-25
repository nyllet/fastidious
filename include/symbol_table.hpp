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
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include "builtin_types.hpp"
#include "symbol.hpp"

class SymbolTable {
public:
   explicit SymbolTable(std::string name, SymbolTable* parent = nullptr)
      : isClass(false), parent_(parent), children_(std::vector<std::unique_ptr<SymbolTable>>()),
        table_name_(std::move(name)), symbols_(std::unordered_map<std::string, std::unique_ptr<Symbol>>()) {};
   void addChild(std::unique_ptr<SymbolTable>);
   SymbolTable* getClosestClass();
   [[nodiscard]] const SymbolTable* getClosestClass() const;
   SymbolTable* getParent() const;
   const std::string& getName() const;
   /** What python calls the module this scope belongs to - its `__name__`. */
   [[nodiscard]] const std::string& getModuleName() const;
   /** Set on a module's own table: `__main__` for the file being run, its name otherwise. */
   void setModuleName(std::string name);
   /** The header a module's constants are defined in, where one is written. */
   [[nodiscard]] const std::string& getHeaderName() const;
   /** Set on a module's own table. */
   void setHeaderName(std::string name);
   /** Where a module's header is included from. */
   static std::string headerOf(const std::string& module);
   static bool has_errors();
   /**
    * @brief Forgets every error reported so far.
    *
    * fastidious never needs it: it transpiles one program and exits. A caller that
    * runs the front end many times in one process does
    */
   static void clear_errors();
   /**
    * @brief Whether the class of this name ends with a destructor.
    *
    * python's own __del__, or a context manager's __exit__: either becomes the one
    * destructor c++ has. Such a class is moved rather than copied, which decides how a
    * container holding one has to be built and what may be done with one afterwards.
    */
   [[nodiscard]] bool classEndsWithADestructor(const std::string& name) const;
   [[nodiscard]] const SymbolTable* findClass(const std::string& name) const;
   /** A class another module declares and this one imports, found as its own classes are. */
   void importClass(const SymbolTable* declared);
   /** Every class another module declares, that module being imported whole. */
   void importClassesOf(const SymbolTable& module);
   /** Whether the class of this name declares a method of that name. */
   [[nodiscard]] bool classDeclares(const std::string& name, const std::string& method) const;

   /**
    * Whether a copy of this type made by python's copy.copy would share something that
    * can change with the original - a list, a dict, a set or an object - where a c++
    * copy copies all of it.
    */
   [[nodiscard]] bool holdsWhatAShallowCopyShares(const Type& copied) const;
   /** The class that ends inside this type, or empty. @see classEndsWithADestructor */
   [[nodiscard]] std::string classThatEndsIn(const Type& type) const;
   Symbol* insert(const yy::location& loc, const std::string& name);
   [[nodiscard]] Symbol* lookup(const std::string& name) const;
   /**
    * The name as read at a place in the source, which a scope inside this one may cover.
    *
    * A generator expression's element is written before the names it is in the scope of:
    * in `x * x for x in values` the first two names are read while the scope around is
    * still the current one. The innermost of its scopes covers the element, and answers
    * for it here.
    */
   [[nodiscard]] Symbol* lookupAt(const std::string& name, const yy::position& at) const;
   /** Makes a scope inside this one answer for the names written in a stretch of this one. */
   void cover(const SymbolTable* inner, const yy::location& written);
   /** Moves the scopes held here whose opener is written in a stretch of this one, into another. */
   void handOver(const yy::location& written, const std::string& opener, SymbolTable* to);
   [[nodiscard]] Symbol* lookupInThisScope(const std::string& name) const;
   /** A member of this class or of a class it derives from, the nearest one first. */
   [[nodiscard]] Symbol* lookupMember(const std::string& name) const;
   [[nodiscard]] const SymbolTable* getBaseClass() const;
   void setBaseClass(const SymbolTable* base);
   /** The name the class line gives as the base, whether or not it is a class of the program. */
   [[nodiscard]] const std::string& getBaseClassName() const;
   void setBaseClassName(std::string name);
   /** Whether python's Exception is where this class's bases end, which makes it one c++ can throw. */
   [[nodiscard]] bool derivesFromException() const;
   /** The name the hierarchy ends at: the base of the class that names no class of the program. */
   [[nodiscard]] std::string rootBaseName() const;
   /** The base as c++ spells it, and the header that declares it. */
   [[nodiscard]] std::string cppBaseName() const;
   [[nodiscard]] std::string baseHeader() const;

   /**
    * @brief A name no scope in this module declares, starting from the one wanted.
    *
    * Codegen invents a name of its own for the arguments vector, and the program may
    * already have one spelled the same - as a local of main, as a name a block inside
    * it binds, or at module level, where a shadowing declaration is an error in a
    * project built with -Wshadow. An underscore is appended until nothing answers,
    * which is how a class attribute makes room for a method's local.
    */
   [[nodiscard]] std::string nameNoScopeDeclares(std::string wanted) const;
   /**
    * @brief A name to declare in this scope that nothing around it or inside it is written as.
    *
    * Narrower than the one above, so two blocks side by side may both use it: -Wshadow
    * asks only that a name hide nothing in scope and that nothing inside hide it.
    */
   [[nodiscard]] std::string nameFreeHere(std::string wanted) const;
   /**
    * @brief Whether a member of this scope, or of a class it derives from, is written under this name in the c++.
    *
    * The question is about the GENERATED name rather than the python one: a private
    * '__pin' is written 'pin', which is what a parameter called 'pin' would shadow.
    */
   [[nodiscard]] bool declaresGeneratedName(std::string_view generated) const;
   /**
    * @brief Whether anything this scope, a class it derives from or a scope inside it
    * declares could be written under this name in the c++.
    *
    * A method's local gives way to a member by gaining underscores, so 'x' may be
    * written 'x', 'x_' or 'x__' - each of which is taken.
    */
   [[nodiscard]] bool couldGenerateAtOrBelow(std::string_view generated) const;

   [[nodiscard]] Symbol* lookup_or_insert(const yy::location&, std::string name);

   static std::string generatedNameFor(std::string_view name);
   /**
    * @brief The name to generate for something a function scope declares.
    *
    * c++ puts a class's members in scope inside a member function where python does
    * not, so a parameter named after the attribute it sets would shadow it although
    * the python keeps the two apart. The member keeps the python name, 'self.x' having
    * to reach it, so it is the local that gives way. One of __enter__'s gives way to
    * __init__'s parameters as well, the constructor holding both bodies.
    */
   static std::string generatedNameFor(std::string_view name, const SymbolTable* scope);
   static bool isPrivateName(std::string_view name);
   /**
    * @brief What is wrong with this class name, empty when nothing is.
    *
    * It answers the complaint rather than printing one, so that the caller reports it
    * with a location the way every other diagnostic is reported.
    */
   static std::string classNameProblem(std::string_view name);
   void setClass(bool);
   /** Whether this scope is a class body, which the lexer marks when it opens one. */
   bool isClassScope() const;
   void setName(std::string);

private:
   [[nodiscard]] const SymbolTable* findClassBelow(const std::string& name) const;
   /** __init__'s scope where this one is __enter__'s or inside it, since the constructor runs both. */
   [[nodiscard]] const SymbolTable* constructorBesideEnter() const;
   /** Whether something this scope declares is written under this name in the c++. */
   [[nodiscard]] bool writes(std::string_view generated) const;
   [[nodiscard]] bool writesAtOrBelow(std::string_view generated) const;
   /** Whether one of this scope's parameters is written under this name in the c++. */
   [[nodiscard]] bool declaresGeneratedParameter(std::string_view generated) const;
   static bool has_errors_;
   /** Whether this scope, or any scope inside it, declares the name. */
   [[nodiscard]] bool declaresAtOrBelow(const std::string& name) const;

   bool isClass;
   SymbolTable* parent_ {};
   const SymbolTable* base_class_ {};
   std::string base_class_name_;
   std::vector<std::unique_ptr<SymbolTable>> children_;
   std::vector<const SymbolTable*> imported_classes_;
   std::vector<std::pair<yy::location, const SymbolTable*>> coverings_;
   std::string table_name_;
   std::string module_name_;
   std::string header_name_;
   std::unordered_map<std::string, std::unique_ptr<Symbol> > symbols_;
};
