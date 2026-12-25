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

#include "ast/assign_statement_node.hpp"
#include "ast/argument_list_node.hpp"
#include "ast/binary_expr.hpp"
#include "ast/bool_expr.hpp"
#include "ast/call_expr.hpp"
#include "ast/conditional_expr.hpp"
#include "ast/expression_list.hpp"
#include "ast/expression_node.hpp"
#include "ast/expression_statement.hpp"
#include "ast/joined_string_expr.hpp"
#include "ast/list_expr.hpp"
#include "ast/member_access_expr.hpp"
#include "ast/name_expr.hpp"
#include "ast/none_expr.hpp"
#include "ast/number_expr.hpp"
#include "ast/slice_expr.hpp"
#include "ast/string_expr.hpp"
#include "ast/subscript_expr.hpp"
#include "ast/tuple_expr.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "location.hh"
#include "parser.patched.hpp"
#include "semantic_validator.hpp"
#include "symbol.hpp"
#include "symbol_table.hpp"
#include "type_comment.hpp"
#include "type_inference_visitor.hpp"
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
   /** Declares an attribute set on 'self', unless it is a base's, which the derived class reaches as it is. */
   bool declaredUnlessInherited(SymbolTable& classTable, const yy::location& loc, const std::string& name) {
      const SymbolTable* const base = classTable.getBaseClass();
      return (base != nullptr && base->lookupMember(name) != nullptr)
          || classTable.lookup_or_insert(loc, name) != nullptr;
   }

   /** Declares what 'self.x = v' sets; false when the target is not an attribute of self. */
   bool assignsAnAttributeOfSelf(yy::parser* const myparser, SymbolTable* const st, const yy::location& loc,
                                 const MemberAccessExpr& mae) {
      const auto* const owner = dynamic_cast<const NameExpr*>(mae.getLeftExpression());
      const auto* const attribute = dynamic_cast<const NameExpr*>(mae.getRightExpression());
      if (owner == nullptr || attribute == nullptr || owner->getName() != "self") {
         return false;
      }
      const std::string& leftName(owner->getName());
      const std::string& rightName(attribute->getName());
      SymbolTable* class_table = st->getClosestClass();
      if (class_table == nullptr) {
         myparser->error(loc, "'" + leftName + "." + rightName
                                 + "' is set outside a class, and only a method has an object of its class "
                                   "to call 'self'");
         return true;
      }
      //'self.d[k] = v' writes into what the attribute already holds and declares
      //nothing, so inserting the name here would make an attribute out of a typo
      //and leave the rule that asks whether the class has one with nothing to say
      if (attribute->getSubscript() != nullptr) {
         return true;
      }
      if (!declaredUnlessInherited(*class_table, loc, rightName)) {
         myparser->error(loc, std::string("failed to insert ") + rightName + " into symbol table");
      }
      return true;
   }
}

AssignStatementNode::AssignStatementNode(yy::parser* const myparser, SymbolTable* const st, const yy::location& loc,
                                         std::unique_ptr<ExpressionNode> lhs, std::unique_ptr<ExpressionNode> en,
                                         Type annotation)
   : AssignStatementNode(myparser, st, loc, std::move(lhs), std::move(en)) {
   myAnnotation = std::move(annotation);
}

const Type& AssignStatementNode::getAnnotation() const {
   return myAnnotation;
}

const std::set<std::string>& AssignStatementNode::getNamesUnpackedAlongside() const {
   return myNamesUnpackedAlongside;
}

void AssignStatementNode::setNamesUnpackedAlongside(std::set<std::string> names) {
   myNamesUnpackedAlongside = std::move(names);
}

namespace {

   /**
    * Why the target cannot be assigned to: python's SyntaxError where python refuses it,
    * and for an attribute of anything but self, the rule that fastidious adds.
    */
   std::string unassignable(const ExpressionNode& target) {
      if (const auto* const access = dynamic_cast<const MemberAccessExpr*>(&target); access != nullptr) {
         //the class of what is left of the dot is not known while parsing, so an
         //attribute it has cannot be told from one it would be given here
         const auto* const owner = dynamic_cast<const NameExpr*>(access->getLeftExpression());
         const auto* const attribute = dynamic_cast<const NameExpr*>(access->getRightExpression());
         const std::string named = owner != nullptr && attribute != nullptr
                                    ? "'" + owner->getName() + "." + attribute->getName() + "' is set through '"
                                         + owner->getName() + "', and "
                                    : "";
         return named
              + "an attribute is only ever set through 'self', in a method of its class: have such a method set "
                "it, or give the value to the constructor";
      }
      if (dynamic_cast<const TupleExpr*>(&target) != nullptr || dynamic_cast<const ListExpr*>(&target) != nullptr) {
         return "the names a value is unpacked into are written without brackets, as in 'x, y = values'";
      }
      std::string what = "expression";
      if (dynamic_cast<const NoneExpr*>(&target) != nullptr) {
         what = "None";
      } else if (const auto* const truth = dynamic_cast<const BoolExpr*>(&target); truth != nullptr) {
         what = truth->getValue() ? "True" : "False";
      } else if (dynamic_cast<const CallExpr*>(&target) != nullptr) {
         what = "function call";
      } else if (dynamic_cast<const NumberExpr*>(&target) != nullptr
                 || dynamic_cast<const StringExpr*>(&target) != nullptr) {
         what = "literal";
      } else if (dynamic_cast<const ConditionalExpr*>(&target) != nullptr) {
         what = "conditional expression";
      } else if (dynamic_cast<const JoinedStringExpr*>(&target) != nullptr) {
         what = "f-string expression";
      }
      return "cannot assign to " + what + " here. Maybe you meant '==' instead of '='?";
   }

}

AssignStatementNode::AssignStatementNode(yy::parser* const myparser, SymbolTable* const st, const yy::location& loc,
                                         std::unique_ptr<ExpressionNode> lhs, std::unique_ptr<ExpressionNode> en)
   : StatementNode(loc), leftExpression(std::move(lhs)), rightExpression(std::move(en)) {
   if (dynamic_cast<const NameExpr*>(leftExpression.get()) != nullptr) {
      const NameExpr* ne = dynamic_cast<const NameExpr*>(leftExpression.get());
      Symbol* sym = st->lookup_or_insert(loc, ne->getName());
      if (sym == nullptr) {
         myparser->error(loc, std::string("failed to insert ") + ne->getName() + " into symbol table");
         return;
      }
      const auto* const text = dynamic_cast<const StringExpr*>(rightExpression.get());
      sym->bindText(text == nullptr ? nullptr : &text->getString());
      if (st->getParent() == nullptr) {
         sym->markModuleConstant();
      }
      return;
   }
   if (const auto* const mae = dynamic_cast<const MemberAccessExpr*>(leftExpression.get());
       mae != nullptr && assignsAnAttributeOfSelf(myparser, st, loc, *mae)) {
      return;
   }
   if (const auto* const sliced = dynamic_cast<const SliceExpr*>(leftExpression.get()); sliced != nullptr) {
      if (sliced->namedContainer() == nullptr) {
         myparser->error(loc, "this assigns into a value with no name, so nothing can read what it changed");
      }
      return;
   }
   if (const auto* const element = dynamic_cast<const SubscriptExpr*>(leftExpression.get()); element != nullptr) {
      if (element->namedContainer() == nullptr) {
         myparser->error(loc, "this assigns into a value with no name, so nothing can read what it changed");
      }
      return;
   }
   myparser->error(loc, unassignable(*leftExpression));
}

namespace {

   /**
    * An assignment always has both sides. Saying so here keeps the constructor from
    * dereferencing whatever it was handed.
    */
   std::unique_ptr<ir::ExpressionNode> lowered(const ExpressionNode* expression) {
      if (expression == nullptr) {
         throw std::runtime_error("AssignStatementNode:: precondition violated: an assignment needs both sides");
      }
      return expression->cloneAsIr();
   }

   /**
    * Whether one statement is the only thing that binds the name on the left.
    *
    * A name given a new value later is a variable, and a variable cannot be declared
    * constexpr however its first value was written. The whole function is walked to
    * answer it, a block being no place to hide a second assignment.
    */
   bool nameIsBoundOnce(const ExpressionNode* target) {
      const auto* const named = dynamic_cast<const NameExpr*>(target);
      if (named == nullptr || named->getSubscript() != nullptr) {
         return false;
      }
      const Symbol* const symbol = named->getSymbol();
      return symbol != nullptr && symbol->isAssignedOnce();
   }

   bool nameIsReadOnlyByAsserts(const ExpressionNode* target) {
      const auto* const named = dynamic_cast<const NameExpr*>(target);
      return named != nullptr && named->getSubscript() == nullptr && named->getSymbol() != nullptr
          && named->getSymbol()->isReadOnlyByAsserts();
   }

   /** Whether this reads something nothing changes or binds again, sys.argv among them. */
   bool readsWhatStaysPut(const ExpressionNode& value) {
      if (const auto* const access = dynamic_cast<const MemberAccessExpr*>(&value); access != nullptr) {
         const auto* const base = dynamic_cast<const NameExpr*>(access->getLeftExpression());
         const auto* const field = dynamic_cast<const NameExpr*>(access->getRightExpression());
         return base != nullptr && field != nullptr && base->getName() == "sys" && field->getName() == "argv";
      }
      const auto* const named = dynamic_cast<const NameExpr*>(&value);
      const Symbol* const symbol = named == nullptr ? nullptr : named->getSymbol();
      return symbol != nullptr && !isACharacter(value) && symbol->isAssignedOnce() && !symbol->isChangedInPlace();
   }

   /**
    * Whether the target can be a const reference to what it reads rather than a copy.
    *
    * python binds a second name to the same object. A copy is what c++ makes of that,
    * and the only safe one where either side changes; where neither does, which is
    * asked of both names over the whole function, a reference says the same for less.
    * A number costs nothing to copy, and is copied.
    */
   bool canBindAReference(const ExpressionNode* target, const ExpressionNode* value, const Type& declared) {
      const auto* const named = dynamic_cast<const NameExpr*>(target);
      const Symbol* const symbol = named == nullptr ? nullptr : named->getSymbol();
      if (symbol == nullptr || value == nullptr || named->getSubscript() != nullptr || !symbol->isAssignedOnce()
          || symbol->isChangedInPlace()) {
         return false;
      }
      //a constant of a module or a class is a declaration of its own, read from elsewhere
      const SymbolTable* const scope = named->getSymbolTable();
      if (scope == nullptr || scope->getParent() == nullptr || scope->isClassScope()) {
         return false;
      }
      const Type& type = value->getType();
      const bool costsACopy = type.is(BuiltinType::Str) || type.is(BuiltinType::List) || type.is(BuiltinType::Tuple)
                           || type.is(BuiltinType::Set) || type.is(BuiltinType::Dict);
      return costsACopy && (declared.is(BuiltinType::Unknown) || declared == type) && readsWhatStaysPut(*value);
   }

   /**
    * The value, lowered for the variable that is about to hold it. A constant str is
    * a view, which stores nothing and will not convert to the std::string a variable
    * is declared as - so a variable is given the characters to own.
    *
    * What a declaration does about that is decided in one place, which a class
    * attribute asks as well.
    */
   std::unique_ptr<ir::ExpressionNode> storedValue(const ExpressionNode* expression, const Type& declared) {
      if (expression == nullptr) {
         throw std::runtime_error("AssignStatementNode:: precondition violated: an assignment needs both sides");
      }
      return loweredForDeclaration(*expression, declared);
   }

}

namespace ir {

   AssignStatementNode::AssignStatementNode(const ::ExpressionNode* le, const ::ExpressionNode* re, bool declaresTarget,
                                            Type declaredType, bool augmented)
      //rightExpression is declared before myDeclaredType, so the parameter is read
      //here before it is moved from below
      : leftExpression(lowered(le)), rightExpression(storedValue(re, declaredType)), myDeclaresTarget(declaresTarget),
        myDeclaredType(std::move(declaredType)),
        //asked here, while the python-facing value is still in hand
        myIsCompileTimeConstant(::isCompileTimeConstant(
           myDeclaredType.is(BuiltinType::Unknown) && re != nullptr ? re->getType() : myDeclaredType, re)),
        //asked here for the same reason: the symbol is reachable from the python-facing
        //node and from nothing the ir keeps
        myBindsTheNameOnce(nameIsBoundOnce(le)),
        myBindsAReference(declaresTarget && canBindAReference(le, re, myDeclaredType)),
        myIsReadOnlyByAsserts(nameIsReadOnlyByAsserts(le)), myIsAugmented(augmented) {
      //'d[k] += 1' reads the entry before it writes it, and python raises where there is none
      if (myIsAugmented) {
         return;
      }
      //python's 'd[k] = v' puts the entry there when it is absent, where at() raises -
      //so the target of an assignment into a dict is the one subscript still written
      //with '[]'. Everything else reads, and reading a key or an index that is not
      //there is an error in python rather than whatever c++ finds at that address.
      //
      //The question is about the CONTAINER, so it goes to the symbol: a subscripted
      //name answers what the subscript reads, which is an element
      const auto* const named = dynamic_cast<const ::NameExpr*>(le);
      const Symbol* const holder = named == nullptr ? nullptr : named->getSymbol();
      auto* const target = dynamic_cast<NameExpr*>(leftExpression.get());
      if (target != nullptr && named != nullptr && named->getSubscript() != nullptr && holder != nullptr
          && holder->getType().is(BuiltinType::Dict)) {
         target->setSubscriptCreates();
      }
      //'self.d[k] = v' is the same statement with the container reached through an
      //attribute: the subscript sits on the field, and the attribute's own type is what
      //says whether what holds it is a dict
      const auto* const access = dynamic_cast<const ::MemberAccessExpr*>(le);
      const auto* const field
         = access == nullptr ? nullptr : dynamic_cast<const ::NameExpr*>(access->getRightExpression());
      auto* const reached = dynamic_cast<MemberAccessExpr*>(leftExpression.get());
      if (reached != nullptr && field != nullptr && field->getSubscript() != nullptr
          && access->getAttributeType().is(BuiltinType::Dict)) {
         reached->setSubscriptCreates();
      }
      //'grid["a"]["b"] = v' creates the inner entry and reads the outer one
      const auto* const element = dynamic_cast<const ::SubscriptExpr*>(le);
      auto* const written = dynamic_cast<SubscriptExpr*>(leftExpression.get());
      if (written != nullptr && element != nullptr && element->getContainer()->getType().is(BuiltinType::Dict)) {
         written->setSubscriptCreates();
      }
   }

   const Type& AssignStatementNode::getDeclaredType() const {
      return myDeclaredType;
   }

   bool AssignStatementNode::bindsTheNameOnce() const {
      return myBindsTheNameOnce;
   }

   bool AssignStatementNode::isReadOnlyByAsserts() const {
      return myIsReadOnlyByAsserts;
   }

   bool AssignStatementNode::bindsAReference() const {
      return myBindsAReference;
   }

   bool AssignStatementNode::isCompileTimeConstant() const {
      return myIsCompileTimeConstant;
   }

}

namespace ir {
   void AssignStatementNode::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

namespace ir {

   PushedListStatement::PushedListStatement(Type listType, std::string variable,
                                            std::unique_ptr<ExpressionList> elements)
      : myListType(std::move(listType)), myVariable(std::move(variable)), myElements(std::move(elements)) {
   }

   void PushedListStatement::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }

   const ExpressionList* PushedListStatement::getElements() const {
      return myElements.get();
   }

   const Type& PushedListStatement::getListType() const {
      return myListType;
   }

   std::set<std::string> PushedListStatement::getSourceIncludes() const {
      //the class's own header is added by the module, which knows every class it wrote
      std::set<std::string> retval = myListType.getSourceIncludes();
      const std::set<std::string> elements = myElements->getSourceIncludes();
      retval.insert(elements.begin(), elements.end());
      return retval;
   }

   const std::string& PushedListStatement::getVariableName() const {
      return myVariable;
   }

   bool PushedListStatement::isUsingCommandLineArguments() const {
      return myElements->isUsingCommandLineArguments();
   }

   ConstructStatement::ConstructStatement(std::string className, std::string variable,
                                          std::unique_ptr<ArgumentListNode> arguments)
      : myClassName(std::move(className)), myVariable(std::move(variable)), myArguments(std::move(arguments)) {
   }

   void ConstructStatement::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }

   const ArgumentListNode* ConstructStatement::getArguments() const {
      return myArguments.get();
   }

   const std::string& ConstructStatement::getClassName() const {
      return myClassName;
   }

   std::set<std::string> ConstructStatement::getSourceIncludes() const {
      //a class another module declares is included by what builds one, not by its module
      std::set<std::string> includes = myArguments->getSourceIncludes();
      includes.insert('"' + myClassName + ".hpp\"");
      return includes;
   }

   const std::string& ConstructStatement::getVariableName() const {
      return myVariable;
   }

   bool ConstructStatement::isUsingCommandLineArguments() const {
      return myArguments->isUsingCommandLineArguments();
   }

}

void AssignStatementNode::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void AssignStatementNode::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

std::unique_ptr<ir::StatementNode> AssignStatementNode::cloneAsIr() const {
   if (const auto* const sliced = dynamic_cast<const SliceExpr*>(leftExpression.get()); sliced != nullptr) {
      //an empty list put in place of a slice is the slice taken out, which a step aside
      //is all that python does with it
      const auto* const emptied = dynamic_cast<const ListExpr*>(rightExpression.get());
      if (emptied != nullptr && emptied->getElements()->begin() == emptied->getElements()->end()
          && !sliced->isStepped()) {
         return std::make_unique<ir::ExpressionStatement>(sliced->loweredChange("fastidious::erase_slice", nullptr));
      }
      return std::make_unique<ir::ExpressionStatement>(
         sliced->loweredChange("fastidious::assign_slice", rightExpression->cloneAsIr()));
   }
   if (const ExpressionNode* const added = addedToAList(); added != nullptr) {
      return std::make_unique<ir::ExpressionStatement>(loweredListExtension(*leftExpression, *added));
   }
   const std::string built = declaresTarget() ? constructedClassName(rightExpression.get()) : std::string();
   const auto* const target = dynamic_cast<const NameExpr*>(leftExpression.get());
   if (!built.empty()) {
      const auto* const call = dynamic_cast<const CallExpr*>(rightExpression.get());
      return std::make_unique<ir::ConstructStatement>(built, target->getName(), call->loweredArgumentList());
   }
   const auto* const literal = declaresTarget() ? dynamic_cast<const ListExpr*>(rightExpression.get()) : nullptr;
   //a list of what ends is given its elements one at a time rather than braced, and
   //only the symbol table says that a class ends - the ir carries none, so the
   //question is asked here, while the table is still in reach
   if (literal != nullptr && target != nullptr && target->getSymbolTable() != nullptr
       && !target->getSymbolTable()->classThatEndsIn(literal->getType()).empty()) {
      const Type declared = getDeclaredType();
      const Type listType = declared.is(BuiltinType::Unknown) ? literal->getType() : declared;
      return std::make_unique<ir::PushedListStatement>(
         listType, SymbolTable::generatedNameFor(target->getName(), target->getSymbolTable()),
         literal->getElements()->cloneAsIr(listType.getParameters().front()));
   }
   return std::make_unique<ir::AssignStatementNode>(leftExpression.get(), rightExpression.get(), declaresTarget(),
                                                    getDeclaredType(), myIsAugmented);
}

bool AssignStatementNode::isAugmented() const {
   return myIsAugmented;
}

void AssignStatementNode::markAugmented() {
   myIsAugmented = true;
}

const ExpressionNode* AssignStatementNode::addedToAList() const {
   const auto* const sum = dynamic_cast<const BinaryExpr*>(rightExpression.get());
   if (!myIsAugmented || sum == nullptr || sum->getOperation() != BinaryOperation::Plus
       || !leftExpression->getType().is(BuiltinType::List)) {
      return nullptr;
   }
   return sum->getRightExpression();
}

namespace ir {
   bool AssignStatementNode::isAugmented() const {
      return myIsAugmented;
   }
}

/**
 * An assignment introduces its target when it is the very place where the
 * symbol first entered the symbol table. Every later assignment to the same
 * name is a plain assignment.
 */
Type AssignStatementNode::getDirectiveType() const {
   return type_comment::typeForHint(type_comment::hintOf(getComment()));
}

Type AssignStatementNode::getDeclaredType() const {
   Type hinted = getDirectiveType();
   //a '# fastidious_type:' comment is the more specific of the two: python's int
   //does not say which c++ integer is meant, and that is the whole point of it
   if (hinted.getKind() != BuiltinType::Unknown) {
      return hinted;  //moved out, which a const local could not be
   }
   //'answer = ""' is a str in python, but auto deduces const char* from a literal and
   //the name can then never hold anything else. Every other literal auto deduces
   //correctly, so this is the one place the inferred type has to be spelled out
   const bool valueIsAStr = rightExpression != nullptr && rightExpression->getType().is(BuiltinType::Str);
   const Type declared = myAnnotation.getKind() != BuiltinType::Unknown ? myAnnotation
                       : valueIsAStr                                    ? Type(BuiltinType::Str)
                                                                        : myAnnotation;
   if (!declared.is(BuiltinType::Str)) {
      return declared;
   }
   //a name bound once to written-out text never changes, which is what a string_view
   //over the literal says. One the body assigns again is a variable and keeps its
   //std::string, which can be given a new value and added to
   const auto* const target = dynamic_cast<const NameExpr*>(leftExpression.get());
   const Symbol* const symbol = target == nullptr ? nullptr : target->getSymbol();
   const SymbolTable* const scope = target == nullptr ? nullptr : target->getSymbolTable();
   //module level holds constants and no variables, so the value alone decides there.
   //A class body is decided in ClassDef, which is what writes the attribute
   const bool isModuleLevel = scope != nullptr && scope->getParent() == nullptr;
   const bool isALocal = scope != nullptr && scope->getParent() != nullptr && !scope->isClassScope();
   if (isModuleLevel || (isALocal && symbol != nullptr && symbol->isAssignedOnce())) {
      return constantType(declared, rightExpression.get());
   }
   return declared;
}

bool AssignStatementNode::declaresACompileTimeConstant() const {
   //the scope a class attribute lives in is not where a bare name is looked for
   const auto* const target = dynamic_cast<const NameExpr*>(leftExpression.get());
   if (target == nullptr || target->getSymbolTable() == nullptr || target->getSymbolTable()->isClassScope()
       || !declaresTarget() || myIsAugmented) {
      return false;
   }
   const Type declared = getDeclaredType();
   return ::isCompileTimeConstant(declared.is(BuiltinType::Unknown) ? rightExpression->getType() : declared,
                                  rightExpression.get())
       && nameIsBoundOnce(target);
}

bool AssignStatementNode::declaresTarget() const {
   const NameExpr* ne = dynamic_cast<const NameExpr*>(leftExpression.get());
   if (ne == nullptr) {
      return false;
   }
   const Symbol* sym = ne->getSymbol();
   if (sym == nullptr) {
      return false;
   }
   return sym->getFirstLocation().begin.line == ne->getLocation().begin.line;
}

namespace ir {
   const ExpressionNode* AssignStatementNode::getLeftExpression() const {
      return leftExpression.get();
   }
}

const ExpressionNode* AssignStatementNode::getLeftExpression() const {
   return leftExpression.get();
}

namespace ir {
   const ExpressionNode* AssignStatementNode::getRightExpression() const {
      return rightExpression.get();
   }
}

const ExpressionNode* AssignStatementNode::getRightExpression() const {
   return rightExpression.get();
}

namespace ir {
   /**
    * An assignment carries the question through to its right hand side: lowering
    * has already rewritten len(sys.argv) into the bare name argc, so this is the
    * only thing left that can tell main() it needs its parameters.
    */
   bool AssignStatementNode::isUsingCommandLineArguments() const {
      return (leftExpression != nullptr && leftExpression->isUsingCommandLineArguments())
          || (rightExpression != nullptr && rightExpression->isUsingCommandLineArguments());
   }
}

namespace ir {
   std::set<std::string> AssignStatementNode::getSourceIncludes() const {
      std::set<std::string> set0 = leftExpression->getSourceIncludes();
      const std::set<std::string> set1 = rightExpression->getSourceIncludes();
      set0.insert(set1.begin(), set1.end());
      //the DECLARED type is asked as well, because it is what gets written: a str
      //literal needs no header of its own, being a 'const char[]', while the
      //'std::string' the declaration spells for it certainly does. Nothing else answers
      //for that - the value says what it is, not what it is being stored in
      if (myDeclaresTarget) {
         const std::set<std::string> set2 = myDeclaredType.getSourceIncludes();
         set0.insert(set2.begin(), set2.end());
      }
      return set0;
   }
}

namespace ir {
   bool AssignStatementNode::hasTypeDeclaration() const {
      return myDeclaresTarget;
   }
}
