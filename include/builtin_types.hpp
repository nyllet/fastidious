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

#include <cctype>
#include <cstddef>
#include <set>
#include <string>
#include <utility>
#include <vector>

enum class BuiltinType {
   Bool,
   Callable,
   Dict,
   File,
   Float,
   Instance,
   Int,
   Iterator,
   List,
   None,
   Optional,
   Set,
   Str,
   Tuple,
   Unknown
};

/**
 * The type of an expression, a symbol or an annotation. A kind on its own is not
 * enough: python writes list[tuple[list[float], float]], and c++ needs every one
 * of those levels to declare std::vector<std::tuple<std::vector<double>, double>>.
 *
 * The constructor from BuiltinType is deliberately not explicit, so that the many
 * places that deal in a plain kind keep reading as they did.
 */
class Type {
public:
   Type() = default;
   //cppcheck-suppress noExplicitConstructor  ; implicit on purpose, see above
   Type(BuiltinType kind) : myKind(kind) {  // NOLINT(google-explicit-constructor,hicpp-explicit-conversions)
   }

   static Type listOf(Type element) {
      return Type(BuiltinType::List, {std::move(element)});
   }

   /**
    * python's 'T | None': a value that may be absent. c++ spells it std::optional,
    * which is the faithful match - both hold either a T or nothing, and neither is a
    * pointer. Only 'X | None' becomes one; a union of two real types is a variant and
    * wants narrowing to go with it.
    */
   static Type optionalOf(Type value) {
      return Type(BuiltinType::Optional, {std::move(value)});
   }

   /** What an optional holds, or Unknown when it is not one or holds nothing known. */
   Type getValueType() const {
      return myKind == BuiltinType::Optional && myParameters.size() == 1 ? myParameters.front() : Type();
   }

   /**
    * What a generator function answers: a single pass over values worked out one at a
    * time. c++ spells it std::generator, which is a coroutine's return type.
    */
   static Type iteratorOf(Type element) {
      return Type(BuiltinType::Iterator, {std::move(element)});
   }

   /** python's Callable[[A, B], R]: what it is called with, and what it answers last. */
   static Type callableOf(std::vector<Type> arguments, Type answered) {
      arguments.push_back(std::move(answered));
      return Type(BuiltinType::Callable, std::move(arguments));
   }

   /** What a Callable is called with, or nothing when this is not one. */
   std::vector<Type> getArgumentTypes() const {
      return myKind == BuiltinType::Callable && !myParameters.empty()
              ? std::vector<Type>(myParameters.begin(), myParameters.end() - 1)
              : std::vector<Type>();
   }

   /** What a Callable answers, or Unknown when this is not one. */
   Type getAnsweredType() const {
      return myKind == BuiltinType::Callable && !myParameters.empty() ? myParameters.back() : Type();
   }

   static Type setOf(Type element) {
      return Type(BuiltinType::Set, {std::move(element)});
   }

   static Type tupleOf(std::vector<Type> elements) {
      return Type(BuiltinType::Tuple, std::move(elements));
   }

   static Type dictOf(Type key, Type value) {
      return Type(BuiltinType::Dict, {std::move(key), std::move(value)});
   }

   /**
    * An object of a class defined in the transpiled code. The name is how its
    * attributes are found again, since a class is the one type whose members
    * live in the symbol table rather than in this object.
    */
   static Type instanceOf(std::string className) {
      Type retval;
      retval.myKind = BuiltinType::Instance;
      retval.myClassName = std::move(className);
      return retval;
   }

   const std::string& getClassName() const {
      return myClassName;
   }

   /**
    * An open file. python has one open() and decides what it will do from the mode
    * string; c++ has a different stream per direction, so the mode is what the type
    * has to remember - and it remembers it as the spelling, since the spelling is
    * exactly what differs.
    */
   static Type fileOpenedFor(const std::string& mode) {
      Type retval;
      retval.myKind = BuiltinType::File;
      retval.myCppName = mode == "r" ? "std::ifstream" : "std::ofstream";
      return retval;
   }

   /** Whether this is a file opened to write to rather than to read from. */
   bool isWritableFile() const {
      return myKind == BuiltinType::File && myCppName == "std::ofstream";
   }

   /**
    * A number spelled the way the author asked for - 'unsigned long', 'long double'.
    * The kind is unchanged, so arithmetic, formatting and every type check behave as
    * they would for a plain int or float; only type_to_string looks at the name.
    */
   static Type named(BuiltinType kind, std::string cppName) {
      Type retval;
      retval.myKind = kind;
      retval.myCppName = std::move(cppName);
      return retval;
   }

   /** The spelling to generate, when the author named one. */
   const std::string& getCppName() const {
      return myCppName;
   }

   BuiltinType getKind() const {
      return myKind;
   }

   /**
    * Whether this is a list, a str, and so on, regardless of what it is made of or
    * what it is spelled as. **This is almost always the question that is meant.**
    *
    * Not the same question as operator==, which compares every member: list[int] is
    * a List but is not equal to a bare List, and an int the author spelled
    * 'unsigned long' is an Int but is not equal to a bare Int. Comparing a Type
    * against a bare kind is deleted below rather than left to be got right.
    */
   bool is(BuiltinType kind) const {
      return myKind == kind;
   }

   /**
    * Whether a str of this type is spelled as a view rather than as a std::string.
    *
    * A constant str is written out at namespace or class scope, where a std::string
    * cannot be constexpr, so it is a std::string_view instead. That is a different
    * c++ type and not merely a different constness: it owns nothing, and the
    * constructor that makes a std::string of one is explicit.
    */
   bool isAStringView() const {
      return myCppName == "std::string_view";
   }

   /**
    * The types this one is made of: the element of a list or set, the key and the
    * value of a dict, every member of a tuple. Empty when nothing is known about
    * them, which is why a parameter is never assumed to be present.
    */
   const std::vector<Type>& getParameters() const {
      return myParameters;
   }

   /**
    * Whether this is a set of tuples, which is spelled with fastidious::hash: the
    * standard library has no std::hash for a std::tuple, and a program may not add one.
    */
   bool hashesWithTheRuntime() const {
      return myKind == BuiltinType::Set && myParameters.size() == 1 && myParameters.front().is(BuiltinType::Tuple);
   }

   /**
    * The headers needed to spell this type out, its parameters included.
    */
   std::set<std::string> getSourceIncludes() const {
      std::set<std::string> retval;
      switch (myKind) {
         case BuiltinType::Dict:
            retval.insert("\"fastidious/dict.hpp\"");
            break;
         case BuiltinType::File:
            retval.insert("<fstream>");
            break;
         case BuiltinType::Instance:
            //every class is written to a header of its own name
            retval.insert('"' + myClassName + ".hpp\"");
            break;
         case BuiltinType::Iterator:
            retval.insert("<generator>");
            break;
         case BuiltinType::Callable:
            retval.insert("<functional>");
            break;
         case BuiltinType::List:
            retval.insert("<vector>");
            break;
         case BuiltinType::Optional:
            retval.insert("<optional>");
            break;
         case BuiltinType::Set:
            retval.insert("<unordered_set>");
            if (hashesWithTheRuntime()) {
               retval.insert("\"fastidious/hash.hpp\"");
            }
            break;
         case BuiltinType::Str:
            //a constant str is spelled std::string_view, which has a header of its
            //own - including <string> is not required to supply it
            retval.insert(isAStringView() ? "<string_view>" : "<string>");
            break;
         case BuiltinType::Tuple:
            retval.insert("<tuple>");
            break;
         default:
            break;
      }
      for (const auto& i : myParameters) {
         const std::set<std::string> tmp = i.getSourceIncludes();
         retval.insert(tmp.begin(), tmp.end());
      }
      return retval;
   }

   bool operator==(const Type& other) const = default;

   /**
    * @brief What a container literal holding both holds, as python widens them.
    *
    * An int beside a float is a float, and that reaches inside: `[[1], [0.5]]` is a
    * list of lists of float, and a `std::vector<int>` would not convert to one. Any
    * other disagreement keeps the first, for the rule refusing mixed elements to name.
    */
   static Type widened(const Type& first, const Type& second) {
      if (first.is(BuiltinType::Unknown)) {
         return second;
      }
      if (first.is(BuiltinType::Int) && second.is(BuiltinType::Float)) {
         return second;
      }
      const bool aContainer = first.is(BuiltinType::List) || first.is(BuiltinType::Set) || first.is(BuiltinType::Dict)
                           || first.is(BuiltinType::Tuple);
      if (!aContainer || first.myKind != second.myKind || first.myParameters.size() != second.myParameters.size()) {
         return first;
      }
      std::vector<Type> parameters;
      parameters.reserve(first.myParameters.size());
      for (std::size_t at = 0; at < first.myParameters.size(); ++at) {
         parameters.push_back(widened(first.myParameters[at], second.myParameters[at]));
      }
      return {first.myKind, std::move(parameters)};
   }

   /**
    * Deleted so that 'type == BuiltinType::Int' does not compile, and whoever writes
    * it has to say which question they mean.
    *
    * The converting constructor above would otherwise build a bare Type and compare
    * every member, so the answer is false for any type carrying parameters or a
    * spelling - list[int] against List, or a '# fastidious_type: double' against
    * Float. Asking it of a kind would skip the std::format a float is printed through
    * to get python's digits, and would turn a named integer concatenated onto a literal
    * into pointer arithmetic that compiles without a warning. Use is() for the kind, or
    * build the whole Type when full equality really is wanted.
    */
   bool operator==(BuiltinType) const = delete;

private:
   /**
    * Every parameterised type is built here, which is what makes the one rule below
    * impossible to forget: a container **stores** what it is made of, and a view
    * stores nothing. So a str reaching this as a std::string_view - which is how a
    * constant is spelled where it is written out - is held as a std::string, and a
    * list of two constants is a std::vector<std::string> rather than a vector of
    * views into them.
    */
   Type(BuiltinType kind, std::vector<Type> parameters) : myKind(kind), myParameters(std::move(parameters)) {
      for (Type& parameter : myParameters) {
         if (parameter.isAStringView()) {
            parameter.myCppName.clear();
         }
      }
   }

   BuiltinType myKind {BuiltinType::Unknown};
   std::string myClassName;
   std::string myCppName;
   std::vector<Type> myParameters;
};

/**
 * @brief Whether a float is written through the runtime header rather than std::format.
 *
 * python keeps a whole number looking like a float where std::format does not, so the
 * runtime header is what puts the point back. A type the author NAMED is left out: a
 * value written '8' and asked for as a double is an int to python as well, and
 * printing '8.0' would tell the reader otherwise.
 */
inline bool floatWrittenThroughTheRuntime(const Type& type) {
   return type.is(BuiltinType::Float) && type.getCppName().empty();
}

/**
 * @brief Whether a parameter of this type is passed by value rather than by const
 * reference.
 *
 * A scalar is cheaper to copy than to indirect through; a string, a container or a
 * class instance is not, and cppcheck asks for the reference (performance:passedByValue).
 * It is asked twice - once to write the parameter and once to decide whether the body
 * may give it a new value, which only a copy can be given.
 */
inline bool parameterPassedByValue(const Type& type) {
   //a std::function_ref is a pointer and a half, and made to be passed by value
   return type.is(BuiltinType::Bool) || type.is(BuiltinType::Int) || type.is(BuiltinType::Float)
       || type.is(BuiltinType::None) || type.is(BuiltinType::Unknown) || type.is(BuiltinType::Callable);
}

/** @brief What an optional holds, or the type itself where it is not one. */
inline Type heldByAnOptional(const Type& type) {
   return type.is(BuiltinType::Optional) ? type.getValueType() : type;
}

/**
 * @brief What one element of a container is, or Unknown where nothing says.
 *
 * A dict answers its key, which is what walking one hands back in both languages, and
 * a str answers a str: python has no character type, so the elements of 'hello' are
 * four shorter strs. An Unknown answer is also what says a value cannot be walked at
 * all - so lowering and the rule that refuses one ask this single question.
 */
inline Type elementTypeOf(const Type& container) {
   if (container.is(BuiltinType::Str)) {
      return BuiltinType::Str;
   }
   const std::vector<Type>& parameters = container.getParameters();
   if (container.is(BuiltinType::Dict) && parameters.size() == 2) {
      return parameters.front();
   }
   if (container.is(BuiltinType::List) || container.is(BuiltinType::Set) || container.is(BuiltinType::Iterator)) {
      return parameters.size() == 1 ? parameters.front() : Type();
   }
   return {};
}

/**
 * @brief Whether a whole number of this type needs more room than an 'int' has.
 *
 * Anything narrower than an int promotes to one, so only the spellings above it are
 * named. The question is about the spelling rather than the value, because a name is
 * all a loop bound may be - and a bare 'int' means an int everywhere else too.
 */
inline bool widerThanAnInt(const Type& type) {
   const std::string& spelling = type.getCppName();
   return spelling == "unsigned" || spelling == "unsigned int" || spelling == "long" || spelling == "unsigned long"
       || spelling == "long long" || spelling == "unsigned long long";
}

/**
 * @brief Whether a signed counter can hold every value of this type.
 *
 * python counts with a signed number, so a counted loop does too, and a step may be
 * negative. 'long long' holds an 'unsigned int' and everything narrower; the two
 * spellings above it it does not, and no signed counter does.
 */
inline bool fitsASignedCounter(const Type& type) {
   const std::string& spelling = type.getCppName();
   return spelling != "unsigned long" && spelling != "unsigned long long";
}

/**
 * @brief Whether printing this has to name fastidious/format.hpp.
 *
 * The containers have no operator<< of their own and are written by a to_string that
 * lives there; a float is here for the different reason above. A **dict** is not among
 * them: its to_string is in dict.hpp, which the type itself already asks for. A
 * **bool** is not either: it streams as a plain 1 or 0, and needs the header only
 * inside a container, where the container asks.
 *
 * Asking in one place is what keeps the print path and the f-string path from
 * drifting apart, which they would if each carried its own list.
 */
inline bool needsTheFormatHeader(const Type& type) {
   return type.is(BuiltinType::List) || type.is(BuiltinType::Set) || type.is(BuiltinType::Tuple)
       || floatWrittenThroughTheRuntime(type);
}

/**
 * @brief The name of a type as the author would recognise it, for saying what is wrong.
 *
 * python's spelling, not c++'s - a diagnostic is about the program that was written.
 * type_to_string() in the code generator answers the other question. In full, a
 * container names what it holds, as mypy writes 'list[float]'.
 */
inline std::string describe(const Type& type, bool inFull = false) {
   const bool holds = type.is(BuiltinType::List) || type.is(BuiltinType::Set) || type.is(BuiltinType::Dict)
                   || type.is(BuiltinType::Tuple);
   if (inFull && holds && !type.getParameters().empty()) {
      std::string held;
      for (const Type& parameter : type.getParameters()) {
         held += (held.empty() ? "" : ", ") + describe(parameter, true);
      }
      return describe(type) + "[" + held + "]";
   }
   if (inFull && type.is(BuiltinType::Optional)) {
      return describe(type.getValueType(), true) + " | None";
   }
   switch (type.getKind()) {
      case BuiltinType::Bool:
         return "bool";
      case BuiltinType::Callable: {
         std::string arguments;
         for (const Type& argument : type.getArgumentTypes()) {
            arguments += (arguments.empty() ? "" : ", ") + describe(argument);
         }
         return "Callable[[" + arguments + "], " + describe(type.getAnsweredType()) + "]";
      }
      case BuiltinType::Dict:
         return "dict";
      case BuiltinType::File:
         return "file";
      case BuiltinType::Float:
         return "float";
      case BuiltinType::Instance:
         return type.getClassName();
      case BuiltinType::Int:
         return "int";
      case BuiltinType::Iterator:
         return "Iterator";
      case BuiltinType::List:
         return "list";
      case BuiltinType::None:
         return "None";
      case BuiltinType::Optional:
         return describe(type.getValueType()) + " | None";
      case BuiltinType::Set:
         return "set";
      case BuiltinType::Str:
         return "str";
      case BuiltinType::Tuple:
         return "tuple";
      case BuiltinType::Unknown:
         return "unknown";
   }
   return "unknown";
}

/**
 * @brief What to say when one place inside a container holds the wrong kind.
 *
 * mypy's sentence, borrowed. Two passes ask for it: the one comparing a literal with
 * the type its statement declares, and the one comparing a dict's entries with it.
 */
inline std::string incompatibleInside(const Type& container, std::size_t at, const Type& given, const Type& declared) {
   const std::string position
      = container.is(BuiltinType::Dict) ? (at == 0 ? "dict key" : "dict value") : describe(container) + " item";
   return position + " has incompatible type '" + describe(given) + "'; expected '" + describe(declared) + "'";
}

/**
 * @brief Why a set or a dict cannot hold an instance of a class; empty for the rest.
 *
 * A list and a tuple move what they are given, which a class allows. The other two
 * cannot: a set hashes its element, and there is nothing in a c++ value to hash; and a
 * dict makes an entry by building an empty value and assigning over it, which a class
 * with a constructor of its own has no form for. Two passes ask - the one reading a
 * container's type, and the one asking what set() is being built out of.
 */
inline std::string cannotStoreAClass(BuiltinType storedBy, const std::string& className) {
   if (storedBy == BuiltinType::Set) {
      return "a set cannot hold a '" + className + "': nothing can hash one";
   }
   if (storedBy == BuiltinType::Dict) {
      return "a dict cannot hold a '" + className + "': its keys are hashed and its values are built empty first";
   }
   return {};
}

/** Whether two types have to be described in full to be told apart, 'list' against 'list'. */
inline bool describedAlike(const Type& one, const Type& other) {
   return describe(one) == describe(other) && describe(one, true) != describe(other, true);
}

/**
 * @brief describe(), with the indefinite article that belongs in front of it.
 *
 * "an 'int'", "a 'str'". A bare "a" is wrong for every spelling beginning with a vowel
 * - 'int', 'unknown', and any optional, since describe() spells one as 'int | None' -
 * so the article is decided here rather than written into each message. A class name
 * can begin with either, which is why the test is on the text and not on the kind.
 */
inline std::string describeWithArticle(const Type& type, bool inFull = false) {
   const std::string name = describe(type, inFull);
   const char initial = name.empty() ? '\0' : static_cast<char>(std::tolower(static_cast<unsigned char>(name.front())));
   const bool startsWithAVowel = initial == 'a' || initial == 'e' || initial == 'i' || initial == 'o' || initial == 'u';
   return (startsWithAVowel ? "an '" : "a '") + name + "'";
}
