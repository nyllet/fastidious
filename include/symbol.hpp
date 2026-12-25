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

#include <cstddef>
#include <optional>
#include <set>
#include <string>

#include <vector>
#include "builtin_types.hpp"
#include "location.hh"

class Symbol {
public:
   Symbol(const yy::location& loc, std::string name)
      : myName(std::move(name)), first_location(loc), myType(BuiltinType::Unknown) {
   }

   const yy::location& getFirstLocation() const {
      return first_location;
   }

   /**
    * @brief Move the first binding back to where a parameter declares it.
    *
    * A function's parameters are entered once its whole body has been parsed, so a
    * body that assigns to a parameter reaches the table first and the name is born at
    * that statement. The parameter is still what declares it, and what reads this is
    * the question of whether an assignment declares its target.
    */
   void markDeclaredAt(const yy::location&);

   /**
    * @brief Whether a function's parameter list declared this name.
    *
    * A parameter that is not a scalar is passed by const reference, so giving it a new
    * value is the one assignment that cannot be generated - and nothing else can tell
    * a parameter from a local, the two living in the same table.
    */
   bool isParameter() const;
   void markAsParameter();

   /**
    * @brief Whether the body changes the container this name holds.
    *
    * python hands a function the caller's own container, so a body that appends to one
    * really does change what the caller holds - which a const reference cannot do. The
    * signature is written long after the body is walked, so what the body does is
    * remembered here and asked for while lowering. A local asks it too: a second name
    * for what nothing changes can be a reference rather than a copy.
    */
   bool isChangedInPlace() const;
   void markChangedInPlace();
   /**
    * @brief Whether a runtime assert is all that reads this name.
    *
    * NDEBUG takes every assert() away, and with it the only read, so the declaration
    * has to say it may go unused.
    */
   bool isReadOnlyByAsserts() const;
   /** Whether anything reads the name at all. */
   bool wasRead() const;
   void noteRead(bool byARuntimeAssert);
   /** Whether the name is declared constexpr, so that a static_assert may read it. */
   bool isCompileTimeConstant() const;
   void markCompileTimeConstant();
   /**
    * Whether the name is a loop's character of a str: a str in python, and a char in c++,
    * as a str's subscript is.
    */
   bool holdsACharacter() const;
   void markHoldsACharacter();
   /**
    * @brief Whether this method writes anything of the instance it was called on.
    *
    * A method that only reads is written `const`, which is what lets a const reference
    * call it - and a class instance is passed by const reference. Reaching a sibling
    * that writes counts, c++ refusing a const method that calls a non-const one.
    */
   bool changesItsInstance() const;
   void markChangesItsInstance();
   /** The methods of the same class this one calls, for settling the answer above. */
   void noteCallsSibling(const std::string& name);
   const std::set<std::string>& getCalledSiblings() const;

   /**
    * @brief Which of a function's parameters its body changes in place, by position.
    *
    * A call has to know, for two reasons: such a parameter is a plain reference, which
    * nothing computed on the spot can be bound to, and an argument passed on to one is
    * changed by that call as surely as by a statement of its own.
    */
   bool changesParameter(std::size_t position) const;
   void setParametersChangedInPlace(std::set<std::size_t> positions);

   /**
    * @brief Whether the body reads this parameter anywhere but where it changes it.
    *
    * A function that changes a container and never looks at it again has done nothing
    * its caller can see except through the container, so a call handed a value built on
    * the spot has thrown the work away. One that reads it has something to show for the
    * call, which is a different thing to tell the author.
    */
   bool isReadBesidesChanging() const;
   void markReadBesidesChanging();

   /**
    * @brief Which of a function's changed parameters its body also reads, by position.
    *
    * Asked only of a parameter 'changesParameter' has already answered for, and counted
    * the same way.
    */
   bool readsParameter(std::size_t position) const;
   void setParametersRead(std::set<std::size_t> positions);

   const std::string& getName() const {
      return myName;
   }

   const Type& getType() const;

   void setType(const Type&);

   /**
    * @brief What the parameters of this function are called, in order.
    *
    * Empty for anything that is not a function. c++ has no keyword arguments, so
    * 'f(b=2)' can only be passed positionally - which is right exactly when the
    * keyword names the parameter already in that position, and this is what lets
    * SemanticValidator tell the two apart.
    */
   const std::vector<std::string>& getParameterNames() const;

   void setParameterNames(std::vector<std::string>);

   /**
    * @brief What those parameters are declared to hold, in the same order.
    *
    * Empty for anything that is not a function. A call's arguments are checked against
    * these, which is a question about the declaration rather than about the call - so
    * the types have to travel with the name the call reaches.
    */
   const std::vector<Type>& getParameterTypes() const;

   void setParameterTypes(std::vector<Type>);

   /**
    * @brief How many of those parameters a call has to supply.
    *
    * The names give the most a call may pass and this gives the fewest: a parameter
    * with a default may be left out. Zero for anything that is not a function, which
    * is also what a function of no parameters answers - ask getParameterNames() to
    * tell those two apart.
    */
   std::size_t getRequiredParameterCount() const;

   void setRequiredParameterCount(std::size_t);

   /** Whether one statement is the only thing that ever assigns this name. */
   bool isAssignedOnce() const;
   void markAssignedAgain();
   //a name the class body binds, rather than one a method binds through 'self'. The
   //two are told apart only here: both live in the class's table
   bool isClassAttribute() const;
   void markAsClassAttribute();
   //a class the module's own code names, building one or declaring something one. A
   //base that only its derived classes name is reached through their headers
   bool isNamedOutsideAClass() const;
   void markNamedOutsideAClass();
   //a name the module binds, which is a constant: the module's header defines it where
   //a class's methods, written apart from the module's own source, read it
   bool isModuleConstant() const;
   void markModuleConstant();
   //a module of the project imported whole, whose functions and classes c++ reaches
   //without its name, there being no namespace around them
   bool isProjectModule() const;
   void markProjectModule();
   //a method a derived class declares again, which c++ makes virtual, and a method that
   //is such a redeclaration, which c++ marks override
   bool isOverridden() const;
   void markOverridden();
   bool overrides() const;
   void markOverrides();
   //a class another derives from, whose object reached through a reference may be one
   //of the derived classes
   bool isDerivedFrom() const;
   void markDerivedFrom();
   /**
    * @brief Whether a function or a method declared this name.
    *
    * An empty parameter list reads the same as no parameter list at all, so this is
    * what tells 'def f() -> None' from a variable - and it is what says a call may be
    * counted against a declaration in the first place.
    */
   bool isFunction() const;

   void markAsFunction();
   /** Whether the function was declared inside another one, which makes it a local of that one. */
   bool isNestedFunction() const;
   void markAsNestedFunction();
   /** The names of the functions around it that a nested function uses, in the order it first uses them. */
   const std::vector<std::string>& getCaptures() const;
   void addCapture(const std::string& name);
   /** Whether a nested function uses this name of the function around it. */
   bool isCaptured() const;
   void markAsCaptured();
   /** Whether this nested function or lambda is returned, and so captures by copy. */
   bool outlivesItsFunction() const;
   void markAsOutlivingItsFunction();
   /**
    * Whether a comprehension walks with this name. The view a later 'for' builds
    * outlives the call that binds it, so a lambda there copies it when it is cheap to.
    */
   bool isWalkedByAComprehension() const;
   void markWalkedByAComprehension();
   /**
    * Whether '@staticmethod' declared this method.
    *
    * It is reached through the class name, where a method is reached through an
    * object - so the rule that refuses the one has to let the other past.
    */
   bool isStaticMethod() const;
   void markAsStaticMethod();

   /**
    * @brief The module 'from <module> import <this name>' brought it in from.
    *
    * Empty for everything else. It is what lets a lowering recognise os.remove by
    * where the name came from rather than by how it is spelled - a program is free
    * to define a function of its own called 'remove', and rewriting that one into a
    * call on the runtime header would be a silent wrong answer.
    */
   const std::string& getImportedFrom() const;

   void setImportedFrom(std::string);

   /**
    * @brief The text this name stands for, when one statement bound it to a literal.
    *
    * Nothing for a name bound to something only a run can work out, and nothing for
    * one bound more than once - neither has a single value to answer with. It is what
    * lets a constant stand where a literal is needed.
    */
   const std::optional<std::string>& getBoundText() const;

   /**
    * @brief Whether every read of this name was one a lowering took.
    *
    * An open mode decides the TYPE of the stream and then vanishes, so a name that
    * carried one and nothing else is declared in the generated c++ for no reader at
    * all. Both halves have to be counted: the python may read the name somewhere a
    * lowering did not take, and then the declaration is wanted after all.
    */
   bool everyReadWasConsumed() const;
   void noteRead();
   void markTextConsumed();

   //asked as each assignment to the name is parsed, so that a second one takes the
   //answer away again rather than leaving the first value standing
   void bindText(const std::string* text);

private:
   std::string myName;
   yy::location first_location;
   Type myType;
   std::vector<std::string> myParameterNames;
   std::vector<Type> myParameterTypes;
   std::set<std::size_t> myParametersChangedInPlace;
   std::set<std::size_t> myParametersRead;
   std::size_t myRequiredParameterCount {0};
   bool myIsFunction {false};
   bool myIsNestedFunction {false};
   std::vector<std::string> myCaptures;
   bool myIsCaptured {false};
   bool myOutlivesItsFunction {false};
   bool myIsWalkedByAComprehension {false};
   bool myIsStaticMethod {false};
   bool myIsClassAttribute {false};
   bool myIsNamedOutsideAClass {false};
   bool myIsModuleConstant {false};
   bool myIsProjectModule {false};
   bool myIsOverridden {false};
   bool myOverrides {false};
   bool myIsDerivedFrom {false};
   bool myChangesItsInstance {false};
   std::set<std::string> myCalledSiblings;
   bool myIsAssignedOnce {true};
   std::string myImportedFrom;
   std::optional<std::string> myBoundText;
   bool myIsParameter {false};
   bool myIsChangedInPlace {false};
   bool myIsCompileTimeConstant {false};
   bool myHoldsACharacter {false};
   bool myIsReadByAnAssert {false};
   bool myIsReadElsewhere {false};
   bool myIsReadBesidesChanging {false};
   bool mySawAnAssignment {false};
   std::size_t myReads {0};
   std::size_t myTextConsumptions {0};
};
