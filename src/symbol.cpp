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

#include "symbol.hpp"
#include <algorithm>
#include <cstddef>
#include <optional>
#include <set>
#include <string>

#include <utility>
#include <vector>
#include "builtin_types.hpp"
#include "location.hh"

const Type& Symbol::getType() const {
   return myType;
}

void Symbol::setType(const Type& bt) {
   myType = bt;
}

const std::vector<std::string>& Symbol::getParameterNames() const {
   return myParameterNames;
}

const std::optional<std::string>& Symbol::getBoundText() const {
   return myBoundText;
}

void Symbol::bindText(const std::string* text) {
   if (mySawAnAssignment) {
      myBoundText.reset();
      return;
   }
   mySawAnAssignment = true;
   if (text != nullptr) {
      myBoundText = *text;
   }
}

bool Symbol::everyReadWasConsumed() const {
   return myTextConsumptions > 0 && myReads == myTextConsumptions;
}

void Symbol::noteRead() {
   ++myReads;
}

bool Symbol::wasRead() const {
   return myReads > 0;
}

void Symbol::markTextConsumed() {
   ++myTextConsumptions;
}

bool Symbol::isAssignedOnce() const {
   return myIsAssignedOnce;
}

void Symbol::markAssignedAgain() {
   myIsAssignedOnce = false;
}

bool Symbol::changesItsInstance() const {
   return myChangesItsInstance;
}

void Symbol::markChangesItsInstance() {
   myChangesItsInstance = true;
}

void Symbol::noteCallsSibling(const std::string& name) {
   myCalledSiblings.insert(name);
}

const std::set<std::string>& Symbol::getCalledSiblings() const {
   return myCalledSiblings;
}

bool Symbol::isClassAttribute() const {
   return myIsClassAttribute;
}

void Symbol::markAsClassAttribute() {
   myIsClassAttribute = true;
}

bool Symbol::isNamedOutsideAClass() const {
   return myIsNamedOutsideAClass;
}

void Symbol::markNamedOutsideAClass() {
   myIsNamedOutsideAClass = true;
}

bool Symbol::isModuleConstant() const {
   return myIsModuleConstant;
}

void Symbol::markModuleConstant() {
   myIsModuleConstant = true;
}

bool Symbol::isProjectModule() const {
   return myIsProjectModule;
}

void Symbol::markProjectModule() {
   myIsProjectModule = true;
}

bool Symbol::isOverridden() const {
   return myIsOverridden;
}

void Symbol::markOverridden() {
   myIsOverridden = true;
}

bool Symbol::overrides() const {
   return myOverrides;
}

void Symbol::markOverrides() {
   myOverrides = true;
}

bool Symbol::isDerivedFrom() const {
   return myIsDerivedFrom;
}

void Symbol::markDerivedFrom() {
   myIsDerivedFrom = true;
}

void Symbol::markDeclaredAt(const yy::location& loc) {
   first_location = loc;
}

bool Symbol::isParameter() const {
   return myIsParameter;
}

void Symbol::markAsParameter() {
   myIsParameter = true;
}

bool Symbol::isChangedInPlace() const {
   return myIsChangedInPlace;
}

void Symbol::markChangedInPlace() {
   myIsChangedInPlace = true;
}

bool Symbol::isReadOnlyByAsserts() const {
   return myIsReadByAnAssert && !myIsReadElsewhere;
}

void Symbol::noteRead(bool byARuntimeAssert) {
   (byARuntimeAssert ? myIsReadByAnAssert : myIsReadElsewhere) = true;
}

bool Symbol::isCompileTimeConstant() const {
   return myIsCompileTimeConstant;
}

void Symbol::markCompileTimeConstant() {
   myIsCompileTimeConstant = true;
}

bool Symbol::holdsACharacter() const {
   return myHoldsACharacter;
}

void Symbol::markHoldsACharacter() {
   myHoldsACharacter = true;
}

bool Symbol::changesParameter(std::size_t position) const {
   return myParametersChangedInPlace.contains(position);
}

void Symbol::setParametersChangedInPlace(std::set<std::size_t> positions) {
   myParametersChangedInPlace = std::move(positions);
}

bool Symbol::isReadBesidesChanging() const {
   return myIsReadBesidesChanging;
}

void Symbol::markReadBesidesChanging() {
   myIsReadBesidesChanging = true;
}

bool Symbol::readsParameter(std::size_t position) const {
   return myParametersRead.contains(position);
}

void Symbol::setParametersRead(std::set<std::size_t> positions) {
   myParametersRead = std::move(positions);
}

bool Symbol::isFunction() const {
   return myIsFunction;
}

void Symbol::markAsFunction() {
   myIsFunction = true;
}

bool Symbol::isNestedFunction() const {
   return myIsNestedFunction;
}

void Symbol::markAsNestedFunction() {
   myIsNestedFunction = true;
}

const std::vector<std::string>& Symbol::getCaptures() const {
   return myCaptures;
}

void Symbol::addCapture(const std::string& name) {
   if (std::ranges::find(myCaptures, name) == myCaptures.end()) {
      myCaptures.push_back(name);
   }
}

bool Symbol::isCaptured() const {
   return myIsCaptured;
}

void Symbol::markAsCaptured() {
   myIsCaptured = true;
}

bool Symbol::isWalkedByAComprehension() const {
   return myIsWalkedByAComprehension;
}

void Symbol::markWalkedByAComprehension() {
   myIsWalkedByAComprehension = true;
}

bool Symbol::outlivesItsFunction() const {
   return myOutlivesItsFunction;
}

void Symbol::markAsOutlivingItsFunction() {
   myOutlivesItsFunction = true;
}

bool Symbol::isStaticMethod() const {
   return myIsStaticMethod;
}

void Symbol::markAsStaticMethod() {
   myIsStaticMethod = true;
}

std::size_t Symbol::getRequiredParameterCount() const {
   return myRequiredParameterCount;
}

void Symbol::setRequiredParameterCount(std::size_t count) {
   myRequiredParameterCount = count;
}

void Symbol::setParameterNames(std::vector<std::string> names) {
   myParameterNames = std::move(names);
}

const std::vector<Type>& Symbol::getParameterTypes() const {
   return myParameterTypes;
}

void Symbol::setParameterTypes(std::vector<Type> types) {
   myParameterTypes = std::move(types);
}

const std::string& Symbol::getImportedFrom() const {
   return myImportedFrom;
}

void Symbol::setImportedFrom(std::string module) {
   myImportedFrom = std::move(module);
}
