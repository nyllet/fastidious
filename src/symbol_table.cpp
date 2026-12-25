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
#include "builtin_types.hpp"
#include "builtins.hpp"
#include "cpp_keywords.hpp"
#include "diagnostic_colour.hpp"
#include "location.hh"
#include "symbol.hpp"
#include "python_exceptions.hpp"
#include "symbol_table.hpp"
#include <cassert>
#include <cctype> // for std::isalnum
#include <cstddef> // for std::size_t
#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <utility> // for std::move
#include <vector>

bool SymbolTable::has_errors_ = false;

void SymbolTable::addChild(std::unique_ptr<SymbolTable> child) {
   children_.push_back(std::move(child));
}

SymbolTable* SymbolTable::getClosestClass() {
   if (isClass) {
      return this;
   }
   if (parent_ == nullptr) {
      return nullptr;
   }
   return parent_->getClosestClass();
}

const SymbolTable* SymbolTable::getClosestClass() const {
   if (isClass) {
      return this;
   }
   return parent_ == nullptr ? nullptr : parent_->getClosestClass();
}

const std::string& SymbolTable::getName() const {
   return table_name_;
}

const std::string& SymbolTable::getModuleName() const {
   return parent_ == nullptr ? module_name_ : parent_->getModuleName();
}

void SymbolTable::setModuleName(std::string name) {
   module_name_ = std::move(name);
}

/**
 * A module's header, in a directory of its own: python spells a module snake_case and a
 * class PascalCase, so 'counter.py' declaring 'Counter' would otherwise write
 * counter.hpp beside Counter.hpp, which are one file on macOS and on windows.
 */
std::string SymbolTable::headerOf(const std::string& module) {
   return "modules/" + module + ".hpp";
}

const std::string& SymbolTable::getHeaderName() const {
   return parent_ == nullptr ? header_name_ : parent_->getHeaderName();
}

void SymbolTable::setHeaderName(std::string name) {
   header_name_ = std::move(name);
}

SymbolTable* SymbolTable::getParent() const {
   return parent_;
}

bool SymbolTable::has_errors() {
   return has_errors_;
}

void SymbolTable::clear_errors() {
   has_errors_ = false;
}

namespace {

   void report(const yy::location& loc, const std::string& message) {
      std::cerr << loc << " [ERROR] " << diagnostic::red() << message << diagnostic::plain() << '\n';
   }

}

Symbol* SymbolTable::insert(const yy::location& loc, const std::string& name) {
   //'__pin' is only python's way of saying private, and c++ says that with an
   //access specifier instead. So the underscores are dropped from the generated
   //name - which is also what c++ demands, since it reserves every name with two
   //leading underscores for the implementation.
   //NOT a rule about what c++ reserves, although it reserves this too: 'my__name' and
   //'_Version' are reserved just as surely and are accepted. What is refused is asking
   //for privacy where there is nothing to be private from
   const auto isAName = [](const std::string& candidate) {
      return !candidate.empty() && std::isdigit(static_cast<unsigned char>(candidate[0])) == 0;
   };
   if (isPrivateName(name) && !isClass) {
      const std::string unprivate = generatedNameFor(name);
      report(loc, "'" + name + "' asks to be private, which only means something inside a class"
                     + (isAName(unprivate) ? ". Write '" + unprivate + "'" : std::string()));
      has_errors_ = true;
   }
   const std::string generated = isClass ? generatedNameFor(name) : name;
   if (generated != name && !isAName(generated)) {
      report(loc, "'" + name + "' would become '" + generated + "' in c++, which is not a name");
      has_errors_ = true;
   } else if (isCppKeyword(generated)) {
      //reported, but still inserted: the passes that follow should not have to
      //cope with a name that is missing from the table
      if (generated == name) {
         report(loc, "'" + name + "' is a keyword in c++ and cannot be used as a name");
      } else {
         report(loc,
                "'" + name + "' becomes '" + generated + "' in c++, which is a keyword and cannot be used as a name");
      }
      has_errors_ = true;
   }
   //python keeps a private member apart from a public one of the same name by mangling
   //it; fastidious reads the underscores as 'private' instead, so the two would be one
   //member. The message is written for an author who need not know what is generated
   if (isClass) {
      const auto collision = std::ranges::find_if(symbols_, [&name, &generated](const auto& entry) {
         return entry.first != name && generatedNameFor(entry.first) == generated;
      });
      if (collision != symbols_.end()) {
         report(loc, "a class cannot have both '" + name + "' and '" + collision->first
                        + "': leading underscores mark an attribute as private rather than making it a "
                          "different attribute. Rename one of them");
         has_errors_ = true;
      }
   }
   //only a redefinition in this very scope is an error. a name that merely
   //shadows one from an enclosing scope is a new binding of its own, which is
   //what makes 'self.owner = owner' in a constructor work
   const auto iter = symbols_.find(name);
   if (iter != symbols_.end()) {
      report(loc, "Name \"" + name + "\" already defined on line "
                     + std::to_string(iter->second->getFirstLocation().begin.line));
      has_errors_ = true;
      return iter->second.get();
   }
   symbols_[name] = std::make_unique<Symbol>(loc, name);
   return symbols_[name].get();
}

/**
 * The table of the named class, searched for from the root downwards so that a
 * class is visible wherever it was defined.
 */
[[nodiscard]] bool SymbolTable::classEndsWithADestructor(const std::string& name) const {
   const SymbolTable* const body = findClass(name);
   return body != nullptr && (body->lookupMember("__del__") != nullptr || body->lookupMember("__exit__") != nullptr);
}

[[nodiscard]] bool SymbolTable::classDeclares(const std::string& name, const std::string& method) const {
   const SymbolTable* const body = findClass(name);
   return body != nullptr && body->lookupMember(method) != nullptr;
}

[[nodiscard]] std::string SymbolTable::classThatEndsIn(const Type& type) const {
   if (type.is(BuiltinType::Instance)) {
      return classEndsWithADestructor(type.getClassName()) ? type.getClassName() : std::string();
   }
   for (const Type& held : type.getParameters()) {
      const std::string found = classThatEndsIn(held);
      if (!found.empty()) {
         return found;
      }
   }
   return {};
}

namespace {

   /** Whether a value of this type can be changed, and would be changed for both where shared. */
   bool canChange(const Type& type) {
      if (type.is(BuiltinType::List) || type.is(BuiltinType::Dict) || type.is(BuiltinType::Set)
          || type.is(BuiltinType::Instance)) {
         return true;
      }
      return std::ranges::any_of(type.getParameters(), canChange);
   }

}

[[nodiscard]] bool SymbolTable::holdsWhatAShallowCopyShares(const Type& copied) const {
   if (!copied.is(BuiltinType::Instance)) {
      return std::ranges::any_of(copied.getParameters(), canChange);
   }
   for (const SymbolTable* scope = findClass(copied.getClassName()); scope != nullptr; scope = scope->base_class_) {
      for (const auto& [name, symbol] : scope->symbols_) {
         if (symbol != nullptr && !symbol->isFunction() && !symbol->isClassAttribute()
             && canChange(symbol->getType())) {
            return true;
         }
      }
   }
   return false;
}

[[nodiscard]] const SymbolTable* SymbolTable::findClass(const std::string& name) const {
   if (parent_ != nullptr) {
      return parent_->findClass(name); //the search always starts at the root
   }
   if (const SymbolTable* const own = findClassBelow(name); own != nullptr) {
      return own;
   }
   const auto imported = std::ranges::find(imported_classes_, name, &SymbolTable::table_name_);
   return imported == imported_classes_.end() ? nullptr : *imported;
}

void SymbolTable::importClassesOf(const SymbolTable& module) {
   for (const auto& inner : module.children_) {
      if (inner->isClass) {
         importClass(inner.get());
      }
   }
}

void SymbolTable::importClass(const SymbolTable* declared) {
   if (parent_ != nullptr) {
      parent_->importClass(declared);
      return;
   }
   imported_classes_.push_back(declared);
}

[[nodiscard]] const SymbolTable* SymbolTable::findClassBelow(const std::string& name) const {
   if (isClass && table_name_ == name) {
      return this;
   }
   for (const auto& i : children_) {
      const SymbolTable* found = i->findClassBelow(name);
      if (found != nullptr) {
         return found;
      }
   }
   return nullptr;
}

/**
 * An attribute belongs to its class, so looking one up must not fall through to
 * whatever happens to be in scope further out.
 */
[[nodiscard]] bool SymbolTable::declaresAtOrBelow(const std::string& name) const {
   return lookupInThisScope(name) != nullptr
       || std::ranges::any_of(children_, [&name](const auto& inner) { return inner->declaresAtOrBelow(name); });
}

std::string SymbolTable::nameNoScopeDeclares(std::string wanted) const {
   const SymbolTable* module = this;
   while (module->getParent() != nullptr) {
      module = module->getParent();
   }
   while (module->declaresAtOrBelow(wanted)) {
      wanted += "_";
   }
   return wanted;
}

std::string SymbolTable::nameFreeHere(std::string wanted) const {
   const auto taken = [this](const std::string& name) {
      if (isCppKeyword(name) || writesAtOrBelow(name)) {
         return true;
      }
      for (const SymbolTable* scope = parent_; scope != nullptr; scope = scope->parent_) {
         if (scope->writes(name)) {
            return true;
         }
      }
      return false;
   };
   while (taken(wanted)) {
      wanted += '_';
   }
   return wanted;
}

bool SymbolTable::writes(std::string_view generated) const {
   return isClass ? declaresGeneratedName(generated)
                  : std::ranges::any_of(symbols_, [this, generated](const auto& entry) {
      return generatedNameFor(entry.first, this) == generated;
   });
}

bool SymbolTable::writesAtOrBelow(std::string_view generated) const {
   return writes(generated)
       || std::ranges::any_of(children_, [generated](const auto& inner) { return inner->writesAtOrBelow(generated); });
}

Symbol* SymbolTable::lookupInThisScope(const std::string& name) const {
   const auto iter = symbols_.find(name);
   return iter == symbols_.end() ? nullptr : iter->second.get();
}

Symbol* SymbolTable::lookupMember(const std::string& name) const {
   Symbol* const own = lookupInThisScope(name);
   return own != nullptr || base_class_ == nullptr ? own : base_class_->lookupMember(name);
}

const SymbolTable* SymbolTable::getBaseClass() const {
   return base_class_;
}

void SymbolTable::setBaseClass(const SymbolTable* base) {
   base_class_ = base;
}

const std::string& SymbolTable::getBaseClassName() const {
   return base_class_name_;
}

void SymbolTable::setBaseClassName(std::string name) {
   base_class_name_ = std::move(name);
}

bool SymbolTable::derivesFromException() const {
   return base_class_ != nullptr ? base_class_->derivesFromException()
                                 : python_exceptions::isUnderstood(base_class_name_);
}

std::string SymbolTable::rootBaseName() const {
   return base_class_ != nullptr ? base_class_->rootBaseName() : base_class_name_;
}

std::string SymbolTable::cppBaseName() const {
   //a python exception carries the message it was raised with, which is what each of
   //these is: an exception that answers a string from what()
   return base_class_ == nullptr && python_exceptions::isUnderstood(base_class_name_)
           ? python_exceptions::thrownAs(base_class_name_)
           : base_class_name_;
}

std::string SymbolTable::baseHeader() const {
   return base_class_ == nullptr && python_exceptions::isUnderstood(base_class_name_)
           ? "<stdexcept>"
           : '"' + base_class_name_ + ".hpp\"";
}

namespace {

   bool notAfter(const yy::position& first, const yy::position& second) {
      return first.line < second.line || (first.line == second.line && first.column <= second.column);
   }

}

[[nodiscard]] Symbol* SymbolTable::lookupAt(const std::string& name, const yy::position& at) const {
   //the covering scope written closest round the place, should one stand inside another
   const std::pair<yy::location, const SymbolTable*>* closest = nullptr;
   for (const auto& covering : coverings_) {
      const auto& [span, inner] = covering;
      bool declares = false;
      for (const SymbolTable* scope = inner; scope != this && scope != nullptr && !declares;
           scope = scope->getParent()) {
         declares = scope->lookupInThisScope(name) != nullptr;
      }
      if (declares && notAfter(span.begin, at) && notAfter(at, span.end)
          && (closest == nullptr || notAfter(closest->first.begin, span.begin))) {
         closest = &covering;
      }
   }
   return closest != nullptr ? closest->second->lookup(name) : lookup(name);
}

void SymbolTable::cover(const SymbolTable* inner, const yy::location& written) {
   coverings_.emplace_back(written, inner);
}

void SymbolTable::handOver(const yy::location& written, const std::string& opener, SymbolTable* to) {
   std::vector<std::unique_ptr<SymbolTable>> kept;
   for (std::unique_ptr<SymbolTable>& child : children_) {
      const Symbol* const opened = child->lookupInThisScope(opener);
      if (opened != nullptr && notAfter(written.begin, opened->getFirstLocation().begin)
          && notAfter(opened->getFirstLocation().begin, written.end)) {
         child->parent_ = to;
         to->children_.push_back(std::move(child));
      } else {
         kept.push_back(std::move(child));
      }
   }
   children_ = std::move(kept);
}

[[nodiscard]] Symbol* SymbolTable::lookup(const std::string& name) const {
   auto iter = symbols_.find(name);
   if (iter != symbols_.end()) {
      return iter->second.get();
   }
   //python resolves a name local -> enclosing function scopes -> module, and never
   //looks in a class body: a method reaches an attribute as 'self.x'. So a class scope
   //answers for the statements written in it - which is the search above, where the
   //lookup starts - and is skipped on the way out of anything nested inside it.
   //
   //Skipped rather than stopped at, because a method calling a function the module
   //declares resolves method -> class -> module and has to keep working.
   for (const SymbolTable* scope = parent_; scope != nullptr; scope = scope->parent_) {
      if (scope->isClass) {
         continue;
      }
      const auto found = scope->symbols_.find(name);
      if (found != scope->symbols_.end()) {
         return found->second.get();
      }
   }
   return nullptr;
}

[[nodiscard]] Symbol* SymbolTable::lookup_or_insert(const yy::location& loc, std::string name) {
   const std::string tmp_name(std::move(name));
   Symbol* sym = lookup(tmp_name);
   if (sym != nullptr) {
      return sym;
   }
   return insert(loc, tmp_name);
}

/**
 * Python's own name mangling rule: at least two leading underscores and at most
 * one trailing one. That is what makes '__pin' private while leaving the dunders
 * ('__init__', '__name__') alone.
 */
bool SymbolTable::isPrivateName(std::string_view name) {
   return name.starts_with("__") && !name.ends_with("__");
}

/**
 * The name this one is written as in the generated c++: a private member loses its
 * leading underscores, since the privacy is carried by an access specifier there.
 */
std::string SymbolTable::generatedNameFor(std::string_view name) {
   if (!isPrivateName(name)) {
      return std::string(name);
   }
   return std::string(name.substr(name.find_first_not_of('_')));
}

bool SymbolTable::declaresGeneratedName(std::string_view generated) const {
   return std::ranges::any_of(symbols_, [generated](const auto& entry) {
      return generatedNameFor(entry.first) == generated;
   }) || (base_class_ != nullptr && base_class_->declaresGeneratedName(generated));
}

bool SymbolTable::couldGenerateAtOrBelow(std::string_view generated) const {
   const auto becomes = [generated](const auto& entry) {
      const std::string own = generatedNameFor(entry.first);
      return generated.starts_with(own) && generated.find_first_not_of('_', own.size()) == std::string_view::npos;
   };
   return std::ranges::any_of(symbols_, becomes) || declaresGeneratedName(generated)
       || std::ranges::any_of(children_,
                              [generated](const auto& inner) { return inner->couldGenerateAtOrBelow(generated); });
}

std::string SymbolTable::generatedNameFor(std::string_view name, const SymbolTable* const scope) {
   std::string generated = generatedNameFor(name);
   //a class body's own statements are the members, so nothing there gives way; outside
   //a class there is nothing to collide with
   const SymbolTable* const body = scope == nullptr || scope->isClassScope() ? nullptr : scope->getClosestClass();
   if (body == nullptr) {
      return generated;
   }
   const SymbolTable* const constructor = scope->constructorBesideEnter();
   while (body->declaresGeneratedName(generated)
          || (constructor != nullptr && constructor->declaresGeneratedParameter(generated))) {
      generated += '_';
   }
   return generated;
}

const SymbolTable* SymbolTable::constructorBesideEnter() const {
   const SymbolTable* method = this;
   while (method->parent_ != nullptr && !method->parent_->isClass) {
      method = method->parent_;
   }
   if (method->parent_ == nullptr || method->table_name_ != "__enter__") {
      return nullptr;
   }
   const auto& methods = method->parent_->children_;
   const auto found = std::ranges::find_if(methods, [](const auto& inner) { return inner->table_name_ == "__init__"; });
   return found == methods.end() ? nullptr : found->get();
}

bool SymbolTable::declaresGeneratedParameter(std::string_view generated) const {
   return std::ranges::any_of(symbols_, [this, generated](const auto& entry) {
      //self is written as this, not as a parameter
      return entry.second->isParameter() && entry.first != "self" && generatedNameFor(entry.first, this) == generated;
   });
}

std::string SymbolTable::classNameProblem(std::string_view name) {
   //the lexer will not hand over a nameless class, so this is a precondition rather
   //than something an author can write
   if (name.empty()) {
      return "a class has to be given a name";
   }
   if (python::builtins::is_builtin_exception(name)) {
      return "'" + std::string(name) + "' is a built-in exception, which a class cannot redefine";
   }
   //pylint calls the shape PascalCase and names it in C0103, which is the word an
   //author can look up - so saying the same thing says more than spelling the two
   //rules out would: a capital or an underscore first, and letters and digits after
   const bool startsRight = std::isupper(name[0]) != 0 || name[0] == '_';
   //NOT an algorithm, which cppcheck suggests here: this asks the whole name one
   //question and the loop is the plainest way to say so
   bool restIsAlnum = true;
   for (std::size_t i = 1; i < name.size(); ++i) {
      //cppcheck-suppress useStlAlgorithm
      if (std::isalnum(name[i]) == 0) {
         restIsAlnum = false;
      }
   }
   if (!startsRight || !restIsAlnum) {
      return "class name '" + std::string(name) + "' does not conform to PascalCase naming style";
   }
   return {};
}

bool SymbolTable::isClassScope() const {
   return isClass;
}

void SymbolTable::setClass(bool isc) {
   isClass = isc;
}

void SymbolTable::setName(std::string new_table_name) {
   assert(table_name_.empty());
   table_name_ = std::move(new_table_name);
}
