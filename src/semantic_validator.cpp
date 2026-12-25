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

#include "builtin_types.hpp"
#include "ast/argument_list_node.hpp"
#include "ast/assert_statement.hpp"
#include "ast/assign_statement_node.hpp"
#include "ast/binary_expr.hpp"
#include "ast/bool_expr.hpp"
#include "ast/break_statement.hpp"
#include "ast/call_expr.hpp"
#include "ast/class_def.hpp"
#include "ast/comment_node.hpp"
#include "ast/conditional_expr.hpp"
#include "ast/del_statement.hpp"
#include "dict_entry.hpp"
#include "ast/dict_expr.hpp"
#include "ast/continue_statement.hpp"
#include "ast/expression_node.hpp"
#include "ast/expression_statement.hpp"
#include "ast/fast_module_node.hpp"
#include "ast/for_statement_node.hpp"
#include "ast/function_def_node.hpp"
#include "ast/if_statement.hpp"
#include "ast/import_statement.hpp"
#include "ast/joined_string_expr.hpp"
#include "ast/keyword_argument.hpp"
#include "ast/lambda_expr.hpp"
#include "ast/list_expr.hpp"
#include "ast/member_access_expr.hpp"
#include "ast/none_expr.hpp"
#include "ast/number_expr.hpp"
#include "ast/parameter_list.hpp"
#include "ast/nonlocal_statement.hpp"
#include "ast/pass_statement.hpp"
#include "ast/positional_argument.hpp"
#include "ast/return_statement.hpp"
#include "ast/set_expr.hpp"
#include "ast/statement_list.hpp"
#include "ast/slice_expr.hpp"
#include "ast/string_expr.hpp"
#include "ast/tuple_expr.hpp"
#include "ast/subscript_expr.hpp"
#include "ast/unary_expr.hpp"
#include "ast/unpacking_assignment.hpp"
#include "ast/generator_expr.hpp"
#include "ast/try_statement.hpp"
#include "ast/while_statement.hpp"
#include "ast/with_statement.hpp"
#include "builtins.hpp"
#include "c_library_names.hpp"
#include "diagnostic_colour.hpp"
#include "known_names.hpp"
#include "location.hh"
#include "python_exceptions.hpp"
#include "semantic_validator.hpp"
#include "symbol.hpp"
#include "type_comment.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <filesystem>
#include <iostream>
#include <iterator>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <set>
#include <string>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

using FunctionDefList = std::vector<std::unique_ptr<FunctionDefNode>>;

SemanticValidator::SemanticValidator(SymbolTable* root_st, const std::string& main_file)
   : current_symbol_table(root_st), hasErrors(false), hasProperMainFunction(false), isInsideMain(false),
     main_file_name(std::filesystem::path(main_file)) {
}

bool SemanticValidator::has_errors() const {
   return hasErrors;
}

void SemanticValidator::report_error(const yy::location& loc, const std::string& msg) {
   std::cerr << loc << " [ERROR] " << diagnostic::red() << msg << diagnostic::plain() << '\n';
   hasErrors = true;
}

/**
 * @brief pylint's C0325 superfluous-parens: brackets round the whole of what a keyword
 * is followed by, which say nothing.
 *
 * Brackets over more than one line are how a long line is wrapped, and pylint leaves
 * them alone too, as it does brackets round an 'and', an 'or' or a conditional
 * expression, which after a 'not' are needed.
 */
void SemanticValidator::refuseSuperfluousParens(const ExpressionNode* bracketed, const std::string& keyword) {
   if (bracketed == nullptr || !bracketed->isBracketed()
       || dynamic_cast<const ConditionalExpr*>(bracketed) != nullptr) {
      return;
   }
   if (const auto* const binary = dynamic_cast<const BinaryExpr*>(bracketed);
       binary != nullptr
       && (binary->getOperation() == BinaryOperation::And || binary->getOperation() == BinaryOperation::Or)) {
      return;
   }
   const yy::location& at = bracketed->getLocation();
   if (at.begin.line == at.end.line) {
      report_error(at, "Unnecessary parens after '" + keyword + "' keyword");
   }
}

/** Notes an expression nothing follows, and what it ends with, which nothing follows either. */
void SemanticValidator::noteNothingFollows(const ExpressionNode* expression) {
   while (expression != nullptr) {
      nothingFollows.insert(expression);
      if (const auto* const binary = dynamic_cast<const BinaryExpr*>(expression)) {
         expression = binary->getRightExpression();
      } else if (const auto* const unary = dynamic_cast<const UnaryExpr*>(expression)) {
         expression = unary->getExpression();
      } else if (const auto* const conditional = dynamic_cast<const ConditionalExpr*>(expression)) {
         expression = conditional->getWhenFalse();
      } else if (const auto* const positional = dynamic_cast<const PositionalArgument*>(expression)) {
         expression = positional->getArgument();
      } else if (const auto* const keyword = dynamic_cast<const KeywordArgument*>(expression)) {
         expression = keyword->getExpression();
      } else {
         return;
      }
   }
}

void SemanticValidator::visit(const ArgumentListNode* aln) {
   if (!aln->getArguments().empty()) {
      noteNothingFollows(aln->getArguments().back().get());
   }
   for (const auto& item : aln->getArguments()) {
      item->accept(this);
   }
}

namespace {

   /**
    * @brief The scope that declares a name, or nothing where none of them does.
    *
    * `lookup` answers the symbol and not where it was found, and where it was found is
    * the question here: a name the module declares is readable from a function written
    * above it, which python resolves when the function is called rather than when it is
    * read. Only a local is read in the order it is written.
    */
   const SymbolTable* scopeDeclaring(const SymbolTable* from, const std::string& name) {
      for (const SymbolTable* scope = from; scope != nullptr; scope = scope->getParent()) {
         if (scope->lookupInThisScope(name) != nullptr) {
            return scope;
         }
      }
      return nullptr;
   }

   /** Count a read of this symbol, there being none to count for a name nothing declares. */
   void noteReadOf(Symbol* symbol) {
      if (symbol != nullptr) {
         symbol->noteRead();
      }
   }

   /** The names this statement declares, its own and those of the line it was unpacked from. */
   std::set<std::string> namesDeclaredBy(const AssignStatementNode& assignment) {
      const auto* const target = dynamic_cast<const NameExpr*>(assignment.getLeftExpression());
      if (target == nullptr || target->getSubscript() != nullptr || !assignment.declaresTarget()) {
         return {};
      }
      std::set<std::string> declared = assignment.getNamesUnpackedAlongside();
      declared.insert(target->getName());
      return declared;
   }

   /** How the deprecated comment on this statement would be written as an annotation. */
   std::string asAnAnnotation(const StatementNode& statement, const std::string& comment) {
      const auto* const assignment = dynamic_cast<const AssignStatementNode*>(&statement);
      const auto* const target
         = assignment == nullptr ? nullptr : dynamic_cast<const NameExpr*>(assignment->getLeftExpression());
      const std::string name(target == nullptr ? "x" : target->getName());
      return name + ": " + type_comment::deprecatedType(comment) + " = <value>";
   }

}

/**
 * A comment at the end of a statement may say something about its type. Python's
 * own '# type:' style is deprecated and rejected; '# fastidious_type:' supplies a
 * c++ type that cannot be worked out from the python code.
 */
void SemanticValidator::validateTrailingComment(const StatementNode& statement) {
   const std::string& comment = statement.getComment();
   if (type_comment::isDeprecated(comment)) {
      report_error(statement.getLocation(), std::string("'# ") + comment
                                               + "' is a deprecated python type comment. Write '"
                                               + asAnAnnotation(statement, comment) + "' instead");
      return;
   }
   const std::string hint = type_comment::hintOf(comment);
   if (!hint.empty() && type_comment::typeForHint(hint).getKind() == BuiltinType::Unknown) {
      report_error(statement.getLocation(), std::string("'") + hint + "' is not a type fastidious knows. Use one of: "
                                               + type_comment::supportedHints());
   }
}

namespace {

   /**
    * Whether the value is known at compile time: a literal, or an expression built from
    * literals and other module constants. Those are the ones a future fastidious can
    * generate as 'constexpr'; a value a call answers is settled while the program runs,
    * and 'const' is as far as it can go.
    */
   bool isConstantExpression(const ExpressionNode* value) {
      if (value == nullptr) {
         return false;
      }
      if (dynamic_cast<const NumberExpr*>(value) != nullptr || dynamic_cast<const StringExpr*>(value) != nullptr
          || dynamic_cast<const BoolExpr*>(value) != nullptr || dynamic_cast<const NoneExpr*>(value) != nullptr) {
         return true;
      }
      //a bare name at module level can only be another constant, fastidious having no
      //global variables. A subscripted one reads an element and is not one
      if (const auto* const name = dynamic_cast<const NameExpr*>(value); name != nullptr) {
         return name->getSubscript() == nullptr;
      }
      if (const auto* const unary = dynamic_cast<const UnaryExpr*>(value); unary != nullptr) {
         return isConstantExpression(unary->getExpression());
      }
      if (const auto* const binary = dynamic_cast<const BinaryExpr*>(value); binary != nullptr) {
         return isConstantExpression(binary->getLeftExpression()) && isConstantExpression(binary->getRightExpression());
      }
      //a container is built at run time whatever it holds, and an f-string is formatted
      return false;
   }

   /** Whether this call is os.remove, written either as the import or through the module. */
   bool namesOsRemove(const CallExpr& call, const NameExpr* callee) {
      if (callee != nullptr && callee->getName() == "remove" && callee->getSymbolTable() != nullptr) {
         const Symbol* const symbol = callee->getSymbol();
         return symbol != nullptr && symbol->getImportedFrom() == "os";
      }
      //'import os' declares no symbol, the name standing for the module itself, so the
      //module form is recognised by its spelling instead
      const auto* const through = dynamic_cast<const MemberAccessExpr*>(call.getExpression());
      if (through == nullptr) {
         return false;
      }
      const auto* const module = dynamic_cast<const NameExpr*>(through->getLeftExpression());
      const auto* const function = dynamic_cast<const NameExpr*>(through->getRightExpression());
      return module != nullptr && function != nullptr && module->getName() == "os" && function->getName() == "remove";
   }

   /** "'f()'" for a plain call, or a general phrase when it is something else. */
   std::string nameOfCallee(const ExpressionNode* expression) {
      const auto* const call = dynamic_cast<const CallExpr*>(expression);
      if (call == nullptr) {
         return "this call";
      }
      const auto* const callee = dynamic_cast<const NameExpr*>(call->getExpression());
      if (callee != nullptr) {
         return "'" + callee->getName() + "()'";
      }
      //a call written through something - os.remove(), dog.bark() - keeps both halves,
      //since the member alone would not be the name the author would search for
      const auto* const member = dynamic_cast<const MemberAccessExpr*>(call->getExpression());
      const auto* const receiver
         = member == nullptr ? nullptr : dynamic_cast<const NameExpr*>(member->getLeftExpression());
      const auto* const method
         = member == nullptr ? nullptr : dynamic_cast<const NameExpr*>(member->getRightExpression());
      if (receiver != nullptr && method != nullptr) {
         return "'" + receiver->getName() + "." + method->getName() + "()'";
      }
      return "this call";
   }

}

/**
 * @brief Checks what a subscripted assignment target reads.
 *
 * Both the key and the container are reads. A plain target is skipped because it may be
 * the name the statement declares; a subscripted one never is.
 */
void SemanticValidator::validateSubscriptedTarget(const AssignStatementNode& assignment) {
   //'grid[0][1] = v' reads grid[0] on the way to the element it writes, and a slice
   //reads its bounds
   if (const auto* const sliced = dynamic_cast<const SliceExpr*>(assignment.getLeftExpression()); sliced != nullptr) {
      sliced->accept(this);
      return;
   }
   if (const auto* const element = dynamic_cast<const SubscriptExpr*>(assignment.getLeftExpression());
       element != nullptr) {
      element->accept(this);
      return;
   }
   if (const auto* const attribute = dynamic_cast<const MemberAccessExpr*>(assignment.getLeftExpression());
       attribute != nullptr) {
      const auto* const field = dynamic_cast<const NameExpr*>(attribute->getRightExpression());
      if (field != nullptr && field->getSubscript() != nullptr) {
         field->getSubscript()->accept(this);
      }
      return;
   }
   const auto* const subscripted = dynamic_cast<const NameExpr*>(assignment.getLeftExpression());
   if (subscripted == nullptr || subscripted->getSubscript() == nullptr) {
      return;
   }
   subscripted->getSubscript()->accept(this);
   //writing into a container reads the name that holds it, and the left of an
   //assignment is never walked - so without this a parameter a function only writes
   //into is refused for being one that nothing uses
   namesUsed.insert(subscripted->getName());
   namesUsedAnywhere.insert(subscripted->getName());
   //a lookup cannot answer whether the container existed: the grammar inserts an
   //assignment's target as it parses. Whether this statement declares it can
   if (assignment.declaresTarget()) {
      report_error(subscripted->getLocation(),
                   "'" + subscripted->getName() + "' has not been declared, so there is nothing to assign into");
      namesReportedUndeclared.insert(subscripted->getName());
      hasErrors = true;
   }
}

namespace {

   /** Whether a value is a container written out, which is what an annotation describes. */
   bool isAContainerLiteral(const ExpressionNode* value) {
      return dynamic_cast<const DictExpr*>(value) != nullptr || dynamic_cast<const ListExpr*>(value) != nullptr
          || dynamic_cast<const SetExpr*>(value) != nullptr;
   }

}

/**
 * @brief Refuses a name bound over an object of a class that ends with a destructor.
 *
 * Such a class has its copies deleted, so c++ has nothing to assign over the first
 * object with - and python ends that object on this very line, its last reference
 * having gone, where a destructor runs when the block does. Both halves say the same
 * thing: the second object wants a name of its own.
 *
 * A subscripted target is an element rather than the name, which is a container's
 * question and is answered where a container is spelled.
 */
void SemanticValidator::refuseInstanceBoundOverAnother(const AssignStatementNode& assignment, const NameExpr* target) {
   if (target == nullptr || target->getSubscript() != nullptr || assignment.declaresTarget()) {
      return;
   }
   const Type assigned = assignment.getRightExpression()->getType();
   if (!assigned.is(BuiltinType::Instance)
       || !current_symbol_table->classEndsWithADestructor(assigned.getClassName())) {
      return;
   }
   report_error(assignment.getLocation(), "'" + target->getName() + "' already holds a '" + assigned.getClassName()
                                             + "', and an object that ends with a destructor may not be reassigned. "
                                               "Give the second object a name of its own");
}

void SemanticValidator::visit(const AssignStatementNode* asn) {
   validateTrailingComment(*asn);
   if (!asn->isAugmented()) {
      refuseSuperfluousParens(asn->getRightExpression(), "=");
   }
   noteNothingFollows(asn->getRightExpression());
   if (dynamic_cast<const LambdaExpr*>(asn->getRightExpression()) != nullptr) {
      //**pylint says the same** - C3001 unnecessary-lambda-assignment, and a def is a nested function
      lambdasRefusedWhereTheyStand.insert(asn->getRightExpression());
      report_error(asn->getRightExpression()->getLocation(),
                   "Lambda expression assigned to a variable. Define a function using the \"def\" keyword instead");
   }
   const Type& annotation = asn->getAnnotation();
   validateType(annotation, asn->getLocation());
   //a module level name whose value is known at compile time is spelled as a constant.
   //This is pylint's C0103, and the reason to follow it is what the two spellings are
   //for in c++: an upper case name can be 'constexpr', where a name whose value only a
   //run can supply is 'const' at best. Both are constants here - fastidious has no
   //global variables - so it is when the value is known that the spelling reports.
   //
   //The root symbol table is the only one with no parent, which is what says this is
   //module level rather than a class body or a function. A module dunder is exempt:
   //PEP 8 spells __version__ and __all__ in lower case and pylint exempts them.
   const auto* const target = dynamic_cast<const NameExpr*>(asn->getLeftExpression());
   noteTargetInFinally(asn->getLeftExpression());
   noteLocalDeclared(*asn, target);
   if (target != nullptr) {
      captureNameOfTheEnclosingFunction(target->getName(), target->getLocation(), true);
   }
   if (target != nullptr && current_symbol_table != nullptr && current_symbol_table->getParent() == nullptr) {
      const std::string& declared = target->getName();
      const bool isModuleDunder = declared.starts_with("__") && declared.ends_with("__");
      const bool hasLowerCase
         = std::ranges::any_of(declared, [](unsigned char letter) { return std::islower(letter) != 0; });
      if (!isModuleDunder && hasLowerCase && isConstantExpression(asn->getRightExpression())) {
         std::string shouted(declared);
         std::ranges::transform(shouted, shouted.begin(),
                                [](unsigned char letter) { return static_cast<char>(std::toupper(letter)); });
         report_error(asn->getLocation(),
                      "'" + declared + "' is a compile time constant, so it is spelled '" + shouted + "'");
      }
   }
   //a literal None is TypeInferenceVisitor's to judge - what it may be assigned to
   //depends on the type of the name, which is not known in this pass
   if (dynamic_cast<const NoneExpr*>(asn->getRightExpression()) == nullptr
       && asn->getRightExpression()->getType().is(BuiltinType::None) && !annotation.is(BuiltinType::Optional)) {
      //a call to a '-> None' function answers nothing, so there is nothing to bind.
      //**mypy and pylint both say so** - func-returns-value and E1111
      //assignment-from-no-return - and it is only knowable at all because a function's
      //return type is recorded on the symbol in the enclosing scope
      report_error(asn->getLocation(), nameOfCallee(asn->getRightExpression())
                                          + " does not return a value: it is declared '-> None', so there is "
                                            "nothing to assign");
   }
   refuseInstanceBoundOverAnother(*asn, target);
   //the right hand side has to be walked, or nothing validates the expression a value
   //comes from: without it, open() with no encoding is caught in 'print(open("x"))'
   //and missed in 'handle = open("x")'. The left side is
   //deliberately left alone: it may be a name this very statement declares, and the
   //undeclared-name check would fire on it
   //only a literal written out AS the value is the one the annotation describes: one
   //nested inside a call standing there is a different container, and measuring it
   //against this statement's type would report a mismatch that is not one
   const Type enclosingDeclared = declaredForTheLiteral;
   declaredForTheLiteral = isAContainerLiteral(asn->getRightExpression()) ? annotation : Type();
   std::set<std::string> enclosingDeclaredNames = namesBeingDeclared;
   namesBeingDeclared = namesDeclaredBy(*asn);
   asn->getRightExpression()->accept(this);
   namesBeingDeclared = std::move(enclosingDeclaredNames);
   declaredForTheLiteral = enclosingDeclared;
   validateSubscriptedTarget(*asn);
   //'self.x = ...' is a use of the instance, and the left of an assignment is never
   //walked - so without this a plain setter is refused for never using 'self'. Whether
   //the class has 'x' is settled while parsing, which is where an attribute is declared
   const auto* const attribute = dynamic_cast<const MemberAccessExpr*>(asn->getLeftExpression());
   const auto* const object
      = attribute == nullptr ? nullptr : dynamic_cast<const NameExpr*>(attribute->getLeftExpression());
   if (object != nullptr && object->getName() == "self") {
      selfWasUsed = true;
   }
   //'self.__items[0] = v' reads the list it changes an element of
   const auto* const field
      = attribute == nullptr ? nullptr : dynamic_cast<const NameExpr*>(attribute->getRightExpression());
   if (field != nullptr && field->getSubscript() != nullptr && SymbolTable::isPrivateName(field->getName())) {
      privateAttributesRead.insert(field->getName());
   }
}

namespace {

   /** Whether this value is written out in full, which is what pylint calls a constant. */
   bool isWrittenOutInFull(const ExpressionNode* value) {
      return dynamic_cast<const NumberExpr*>(value) != nullptr || dynamic_cast<const StringExpr*>(value) != nullptr
          || dynamic_cast<const BoolExpr*>(value) != nullptr || dynamic_cast<const NoneExpr*>(value) != nullptr;
   }

}

/**
 * @brief Refuses a comparison between two values written out, which answers the same
 * thing every run.
 *
 * **pylint says so** - R0133 comparison-of-constants, and R0124 as well where the two
 * are written identically - and mypy reports a non-overlapping comparison for two
 * different strs. It covers `in` as much as `==`: `'a' in 'abc'` is as settled as
 * `5 == 5`.
 *
 * 'is' is left to the rule beside it, which already asks what may have an address -
 * one mistake deserves one message.
 */
void SemanticValidator::refuseComparisonOfConstants(const BinaryExpr& be) {
   if (!isAComparison(be.getOperation()) || be.getOperation() == BinaryOperation::Is
       || be.getOperation() == BinaryOperation::IsNot) {
      return;
   }
   if (!isWrittenOutInFull(be.getLeftExpression()) || !isWrittenOutInFull(be.getRightExpression())) {
      return;
   }
   report_error(be.getLocation(), "both sides of this comparison are written out, so it has the same answer every run");
}

/**
 * @brief Refuses comparing a name with itself, which answers the same thing every run.
 *
 * pylint says R0124 comparison-with-itself, and gcc refuses it for a number
 * (-Wtautological-compare).
 */
void SemanticValidator::refuseComparisonWithItself(const BinaryExpr& be) {
   if (!isAComparison(be.getOperation()) || be.getOperation() == BinaryOperation::Is
       || be.getOperation() == BinaryOperation::IsNot) {
      return;
   }
   const auto* const left = dynamic_cast<const NameExpr*>(be.getLeftExpression());
   const auto* const right = dynamic_cast<const NameExpr*>(be.getRightExpression());
   if (left == nullptr || right == nullptr || left->getName() != right->getName() || left->getSubscript() != nullptr
       || right->getSubscript() != nullptr) {
      return;
   }
   report_error(be.getLocation(), "Redundant comparison - " + left->getName() + " compared with itself");
}

void SemanticValidator::visit(const BinaryExpr* be) {
   if (be->isBracketed()) {
      noteNothingFollows(be);
   }
   //the rule about what 'is' may compare lives in TypeInferenceVisitor: it has to let
   //'x is None' through when x is an optional, and a name has no type until that pass
   refuseComparisonOfConstants(*be);
   refuseComparisonWithItself(*be);
   refuseArithmeticNoIntegerCanHold(*be);
   be->getLeftExpression()->accept(this);
   be->getRightExpression()->accept(this);
}

/**
 * @brief Refuses constant arithmetic whose answer leaves every c++ integer type.
 *
 * python widens without limit, so it answers these and the generated program cannot:
 * the widest c++ has is 'long long', and a constant expression past it does not even
 * compile. Reported at the step that first leaves the range, so one expression draws
 * one diagnostic however deep the chain that overflowed is.
 */
void SemanticValidator::refuseArithmeticNoIntegerCanHold(const BinaryExpr& arithmetic) {
   const ConstantNumber answered = wholeNumberValueOf(arithmetic);
   if (!answered.overflowed) {
      return;
   }
   if (wholeNumberValueOf(*arithmetic.getLeftExpression()).overflowed
       || wholeNumberValueOf(*arithmetic.getRightExpression()).overflowed) {
      return;
   }
   report_error(arithmetic.getLocation(),
                "this works out to a number too large for any c++ integer type. "
                "Write it so the answer fits a 'long long'");
}

void SemanticValidator::visit([[maybe_unused]] const BoolExpr* node) {
   //nothing much to do, a bool is a bool...
}

void SemanticValidator::visit(const CallExpr* ce) {
   permitSuperMethodCall(*ce);
   if (!ce->copyFunction().empty() && ce->getArguments() != nullptr && ce->getArguments()->getArguments().size() == 1) {
      const auto* const positional
         = dynamic_cast<const PositionalArgument*>(ce->getArguments()->getArguments().front().get());
      const auto* const copied
         = positional == nullptr ? nullptr : dynamic_cast<const NameExpr*>(positional->getArgument());
      if (copied != nullptr && copied->getName() == "self") {
         selvesCopied.insert(copied);
         selfWasUsed = true;
      }
   }
   //the callee is walked whichever shape it has. A member access was skipped here once,
   //and skipping it means the receiver is never seen: 'self.helper()' is a use of self
   //that nothing would notice, so a method whose only use of the instance is a call on
   //it would be reported as never using one. visit(MemberAccessExpr) walks the left
   //side alone and does not check the attribute name, which is what makes this safe -
   //the method being called is not a name in the current scope
   if (const auto* const access = dynamic_cast<const MemberAccessExpr*>(ce->getExpression())) {
      const auto* const method = dynamic_cast<const NameExpr*>(access->getRightExpression());
      if (method != nullptr && (method->getName() == "__str__" || method->getName() == "__repr__")) {
         //**pylint says the same** - C2801 unnecessary-dunder-call. Neither becomes a method
         const std::string builtin = method->getName() == "__str__" ? "str" : "repr";
         report_error(ce->getLocation(),
                      "Unnecessary dunder call to " + method->getName() + ". Use " + builtin + " built-in function.");
      }
   }
   if (dynamic_cast<const LambdaExpr*>(ce->getExpression()) != nullptr) {
      //**pylint says the same** - C3002 unnecessary-direct-lambda-call
      lambdasRefusedWhereTheyStand.insert(ce->getExpression());
      report_error(ce->getLocation(), "Lambda expression called directly. Execute the expression inline instead");
   }
   calleeBeingWalked = dynamic_cast<const NameExpr*>(ce->getExpression());
   const MemberAccessExpr* const enclosingReached = reachedCalleeBeingWalked;
   reachedCalleeBeingWalked = dynamic_cast<const MemberAccessExpr*>(ce->getExpression());
   ce->getExpression()->accept(this);
   reachedCalleeBeingWalked = enclosingReached;
   calleeBeingWalked = nullptr;
   if (ce->getArguments() != nullptr) {
      validateCall(*ce);
      welcomeGenerator(*ce);
      ce->getArguments()->accept(this);
   }
}

/**
 * @brief Refuses a lambda's parameter spelled like a name declared before it.
 *
 * python gives a lambda and a generator expression a scope of their own, where c++ has
 * the parameter hide the outer name, which -Wshadow refuses. A function is not hidden.
 */
void SemanticValidator::refuseHidingAnOuterName(const std::string& name, const yy::location& where,
                                                const std::string& what) {
   const Symbol* const outer = current_symbol_table->lookup(name);
   if (outer != nullptr && !outer->isFunction() && outer->getFirstLocation().begin.line <= where.begin.line
       && current_symbol_table->findClass(name) == nullptr) {
      report_error(where, "Redefining name '" + name + "' from outer scope (line "
                             + std::to_string(outer->getFirstLocation().begin.line) + "): c++ would have the " + what
                             + "'s hide it");
   }
}

/** Notes a generator expression handed to a builtin that lowers one, the only place one may stand. */
void SemanticValidator::welcomeGenerator(const CallExpr& call) {
   const std::vector<std::unique_ptr<ExpressionNode>>& arguments = call.getArguments()->getArguments();
   const auto* const positional
      = arguments.size() == 1 ? dynamic_cast<const PositionalArgument*>(arguments.front().get()) : nullptr;
   const auto* const generator
      = positional == nullptr ? nullptr : dynamic_cast<const GeneratorExpr*>(positional->getArgument());
   if (generator == nullptr) {
      return;
   }
   const auto* const callee = dynamic_cast<const NameExpr*>(call.getExpression());
   const auto* const access = dynamic_cast<const MemberAccessExpr*>(call.getExpression());
   const auto* const method = access == nullptr ? nullptr : dynamic_cast<const NameExpr*>(access->getRightExpression());
   static const std::set<std::string> consumers {"all", "any", "max", "min", "sum"};
   const bool consumes = callee != nullptr && consumers.contains(callee->getName())
                      && current_symbol_table->lookup(callee->getName()) == nullptr;
   if (generator->getKind() == Comprehension::List) {
      //**pylint says the same** - R1729 use-a-generator and R1728 consider-using-generator.
      //A list is built only to be walked once
      if (consumes) {
         const bool asks = callee->getName() == "any" || callee->getName() == "all";
         report_error(generator->getLocation(), std::string(asks ? "Use" : "Consider using")
                                                   + " a generator instead: drop the brackets round the comprehension "
                                                     "handed to "
                                                   + callee->getName() + "()");
      }
   } else if (!generator->isAComprehension() && (consumes || (method != nullptr && method->getName() == "join"))) {
      welcomedGenerators.insert(generator);
   }
}

/**
 * @brief Refuses a list or set comprehension that hands back what it walks, as it is.
 *
 * **pylint says the same** - R1721 unnecessary-comprehension - and points at list(),
 * which has no c++ meaning yet, where a list's copy() does, or at set(), which has.
 */
void SemanticValidator::refuseUnnecessaryComprehension(const GeneratorExpr& comprehension) {
   const auto* const element = dynamic_cast<const NameExpr*>(comprehension.getElement());
   const bool builds = comprehension.getKind() == Comprehension::List || comprehension.getKind() == Comprehension::Set;
   const std::vector<ForClause>& clauses = comprehension.getClauses();
   if (!builds || clauses.size() != 1 || !clauses.front().conditions.empty() || element == nullptr
       || clauses.front().names != std::vector {element->getName()} || element->getSubscript() != nullptr) {
      return;
   }
   const auto* const walked = dynamic_cast<const NameExpr*>(clauses.front().walked.get());
   const bool named = walked != nullptr && walked->getSubscript() == nullptr;
   if (comprehension.getKind() == Comprehension::Set) {
      report_error(comprehension.getLocation(),
                   named ? "Unnecessary use of a comprehension, use set(" + walked->getName() + ") instead."
                         : "Unnecessary use of a comprehension, use set() instead.");
      return;
   }
   report_error(comprehension.getLocation(),
                named ? "Unnecessary use of a comprehension, use " + walked->getName() + ".copy() instead."
                      : "Unnecessary use of a comprehension: it copies what it walks");
}

void SemanticValidator::visit(const GeneratorExpr* ge) {
   refuseUnnecessaryComprehension(*ge);
   if (!ge->isAComprehension() && !welcomedGenerators.contains(ge)) {
      report_error(ge->getLocation(),
                   "a generator expression is understood only as what sum(), any(), all(), "
                   "min(), max() or str.join() is handed so far");
   }
   validateForClause(*ge, 0);
}

/**
 * @brief A 'for' of a generator expression, and everything after it.
 *
 * What comes after it and its 'if' each become a lambda, which captures what it reads
 * as a nested function does, so a later 'for' is inside the lambda of the one before.
 */
void SemanticValidator::validateForClause(const GeneratorExpr& ge, std::size_t at) {
   const ForClause& clause = ge.getClauses()[at];
   for (const std::string& name : clause.names) {
      refuseHidingAnOuterName(name, ge.getLocation(), ge.isAComprehension() ? "comprehension" : "generator");
   }
   //range() is lowered as what is walked, as a for loop lowers it
   const bool enclosingFor = std::exchange(walkingWhatAForWalks, true);
   clause.walked->accept(this);
   walkingWhatAForWalks = enclosingFor;
   SymbolTable* const around = current_symbol_table;
   const auto inside = [this, &ge, around](SymbolTable* scope, const auto& walk) {
      nestedFunctions.push_back(NestedFunction {.scope = scope,
                                                .symbol = scope->lookupInThisScope(LambdaExpr::ownSymbol),
                                                .name = LambdaExpr::ownSymbol,
                                                .where = ge.getLocation(),
                                                .nonlocals = {}});
      current_symbol_table = scope;
      walk();
      current_symbol_table = around;
      leaveNestedFunction();
   };
   for (const std::unique_ptr<ExpressionNode>& condition : clause.conditions) {
      inside(clause.conditionScope, [this, &condition] { condition->accept(this); });
   }
   inside(clause.body, [this, &ge, at] {
      if (at + 1 < ge.getClauses().size()) {
         validateForClause(ge, at + 1);
         return;
      }
      ge.getElement()->accept(this);
      if (ge.getValue() != nullptr) {
         ge.getValue()->accept(this);
      }
   });
}

/**
 * @brief Lets 'super().method(...)' through in a method of a derived class.
 *
 * It is the base's version of the method, which c++ names 'Base::method(...)'.
 * '__init__' is the base's constructor, which is answered for where a constructor opens.
 */
void SemanticValidator::permitSuperMethodCall(const CallExpr& call) {
   const auto* const method = dynamic_cast<const MemberAccessExpr*>(call.getExpression());
   const auto* const super = method == nullptr ? nullptr : dynamic_cast<const CallExpr*>(method->getLeftExpression());
   const auto* const callee = super == nullptr ? nullptr : dynamic_cast<const NameExpr*>(super->getExpression());
   const auto* const name = method == nullptr ? nullptr : dynamic_cast<const NameExpr*>(method->getRightExpression());
   const SymbolTable* const writtenIn
      = current_symbol_table == nullptr ? nullptr : current_symbol_table->getClosestClass();
   const bool noArguments
      = super != nullptr && (super->getArguments() == nullptr || super->getArguments()->getArguments().empty());
   if (callee == nullptr || callee->getName() != "super" || !noArguments || name == nullptr
       || name->getName() == "__init__" || writtenIn == nullptr || writtenIn->getBaseClass() == nullptr) {
      return;
   }
   supersOfABaseMethodCall.insert(callee);
   //the base's version runs on this very object
   selfWasUsed = true;
}

namespace {
   /** A call's first argument when it is written without a keyword, or nullptr. */
   const PositionalArgument* firstPositionalArgument(const CallExpr& call) {
      const ArgumentListNode* const arguments = call.getArguments();
      if (arguments == nullptr || arguments->getArguments().empty()) {
         return nullptr;
      }
      return dynamic_cast<const PositionalArgument*>(arguments->getArguments().front().get());
   }
}

/**
 * @brief Refuses a method called on the class that declares it, with no object to run on.
 *
 * python's unbound form leaves 'self' with nothing to bind to - mypy answers 'Missing
 * positional argument "self"' and pylint E1120 no-value-for-parameter - and c++ has no
 * call of that shape at all, a member function needing an object to act on.
 *
 * Given an argument, the first one may be that object: 'Animal.speak(my_dog)' is the
 * method as 'Animal' declares it, which c++ writes 'my_dog.Animal::speak()'. Whether
 * it is one is a question about its type, which TypeInferenceVisitor answers.
 */
void SemanticValidator::refuseMethodCalledOnTheClass(const CallExpr& call) {
   const auto* const throughSomething = dynamic_cast<const MemberAccessExpr*>(call.getExpression());
   if (throughSomething != nullptr) {
      const auto* const receiver = dynamic_cast<const NameExpr*>(throughSomething->getLeftExpression());
      const SymbolTable* const declaring = receiver == nullptr || current_symbol_table == nullptr
                                            ? nullptr
                                            : current_symbol_table->findClass(receiver->getName());
      //a '@staticmethod' belongs to the class rather than to an object, so the class
      //name is how it is reached - in python as much as in the c++ this generates
      const auto* const field = dynamic_cast<const NameExpr*>(throughSomething->getRightExpression());
      const Symbol* const member
         = declaring == nullptr || field == nullptr ? nullptr : declaring->lookupMember(field->getName());
      const PositionalArgument* const object = firstPositionalArgument(call);
      if (declaring != nullptr && member != nullptr && member->isFunction() && !member->isStaticMethod()
          && object != nullptr) {
         //'self' is the object here, which is written 'this'
         if (const auto* const self = dynamic_cast<const NameExpr*>(object->getArgument());
             self != nullptr && self->getName() == "self") {
            selvesRunOnThroughTheClass.insert(self);
            selfWasUsed = true;
         }
         return;
      }
      if (declaring != nullptr && (member == nullptr || !member->isStaticMethod())) {
         report_error(call.getLocation(),
                      "'" + receiver->getName()
                          + "' is a class, and a method is called on an instance of one rather than on the class "
                            "itself. Build one first, as in 'thing = "
                          + receiver->getName() + "(...)', and call the method on that");
      }
   }
}

/**
 * @brief The keyword arguments sorted(), list.sort(), min() and max() take, as far as c++ can say them.
 *
 * The key is what c++ calls a projection, which a lambda, a function or len can be,
 * a function being one as it is. reverse picks the comparison, which c++ does while
 * compiling, so it has to be written out.
 */
void SemanticValidator::validateKeyKeyword(const KeywordArgument& keyword, const std::string& function) {
   const bool sorts = function == "sorted" || function == "sort";
   const ExpressionNode* const value = keyword.getExpression();
   if (keyword.getKeyword() == "key") {
      const auto* const named = dynamic_cast<const NameExpr*>(value);
      const Symbol* const declared = named == nullptr ? nullptr : current_symbol_table->lookup(named->getName());
      if (dynamic_cast<const LambdaExpr*>(value) != nullptr) {
         welcomedLambdas.emplace(value, function);
      } else if ((named != nullptr && (named->getName() == "len" || named->getName() == "str") && declared == nullptr)
                 || (declared != nullptr && declared->isFunction())) {
         namesWelcomedAsValues.insert(value);
      } else {
         report_error(value->getLocation(),
                      "the key of " + function + "() can only be a lambda, a function, len or str so far");
      }
   } else if (keyword.getKeyword() == "reverse" && sorts) {
      if (dynamic_cast<const BoolExpr*>(value) == nullptr) {
         report_error(value->getLocation(),
                      "'reverse=' has to be written True or False, since c++ picks the comparison while compiling");
      }
   } else if (keyword.getKeyword() == "default" && !sorts) {
      report_error(keyword.getLocation(), function + "()'s 'default=' is not supported yet");
   } else {
      report_error(keyword.getLocation(), (sorts ? std::string("sort") : function)
                                             + "() got an unexpected keyword argument '" + keyword.getKeyword() + "'");
   }
}

/**
 * @brief The keyword arguments print() takes: end and sep, which are streamed as they are.
 *
 * file and flush are python's too, and have no translation yet.
 */
void SemanticValidator::validatePrintKeyword(const KeywordArgument& keyword) {
   const std::string& named = keyword.getKeyword();
   if (named == "file" || named == "flush") {
      report_error(keyword.getLocation(), "print()'s '" + named + "=' is not supported yet");
   } else if (named != "end" && named != "sep") {
      report_error(keyword.getLocation(), "print() got an unexpected keyword argument '" + named + "'");
   }
}

/** Refuses a print() of nothing that ends with nothing, which c++ would write as a bare 'std::cout'. */
void SemanticValidator::refusePrintingNothing(const CallExpr& call) {
   bool printsAnything = false;
   bool endsInNothing = false;
   for (const auto& argument : call.getArguments()->getArguments()) {
      const auto* const keyword = dynamic_cast<const KeywordArgument*>(argument.get());
      if (keyword == nullptr) {
         printsAnything = true;
      } else if (keyword->getKeyword() == "end") {
         const auto* const text = dynamic_cast<const StringExpr*>(keyword->getExpression());
         endsInNothing = text != nullptr && text->getString().empty();
      }
   }
   if (!printsAnything && endsInNothing) {
      report_error(call.getLocation(), "this print() writes nothing at all, and can go");
   }
}

namespace {

   /**
    * sorted, min, max or sort, where the call is one whose key= is checked, and empty
    * otherwise. A sort() is taken for list.sort() whatever it is called on, which only
    * TypeInferenceVisitor can type.
    */
   std::string functionTakingAKey(const CallExpr& call, const std::string& calleeName, const Symbol* calleeSymbol) {
      if (calleeSymbol == nullptr && (calleeName == "sorted" || calleeName == "min" || calleeName == "max")) {
         return calleeName;
      }
      const auto* const method = dynamic_cast<const MemberAccessExpr*>(call.getExpression());
      const auto* const name
         = method == nullptr ? nullptr : dynamic_cast<const NameExpr*>(method->getRightExpression());
      return name != nullptr && name->getName() == "sort" ? "sort" : "";
   }

}

namespace {

   /** Whether this is the start= of python's own enumerate(), the one keyword it takes. */
   bool isEnumerateStart(const std::string& calleeName, const Symbol* calleeSymbol, const KeywordArgument& keyword) {
      return calleeName == "enumerate" && calleeSymbol == nullptr && keyword.getKeyword() == "start";
   }

}

/**
 * @brief The rules about keyword arguments, which depend on what is being called.
 *
 * Answers whether open() was given its encoding, which is asked of the same walk.
 */
bool SemanticValidator::validateKeywordArguments(const CallExpr& call, const std::string& calleeName) {
   const Symbol* const calleeSymbol = calleeName.empty() ? nullptr : current_symbol_table->lookup(calleeName);
   static const std::vector<std::string> noParameters;
   const std::vector<std::string>& parameters
      = calleeSymbol == nullptr ? noParameters : calleeSymbol->getParameterNames();
   const std::string keyed = functionTakingAKey(call, calleeName, calleeSymbol);
   std::size_t position = 0;
   bool hasEncoding = false;
   for (const auto& argument : call.getArguments()->getArguments()) {
      const auto* const keyword = dynamic_cast<const KeywordArgument*>(argument.get());
      if (keyword == nullptr) {
         ++position;
         continue;
      }
      if (!keyed.empty()) {
         validateKeyKeyword(*keyword, keyed);
         ++position;
         continue;
      }
      if (calleeName == "print" && calleeSymbol == nullptr) {
         validatePrintKeyword(*keyword);
         ++position;
         continue;
      }
      if (isEnumerateStart(calleeName, calleeSymbol, *keyword)) {
         ++position;
         continue;
      }
      if (calleeName == "open") {
         if (keyword->getKeyword() == "encoding") {
            hasEncoding = true;
            validateEncoding(*keyword);
         }
         ++position;
         continue;
      }
      //asked first because it is a different question from the two below: those compare
      //a position against the parameters, and this one says there are none to compare
      //against - a builtin, or a method, whose parameter names were never recorded
      if (parameters.empty()) {
         report_error(keyword->getLocation(), keywordNamingNoKnownParameter(keyword->getKeyword()));
         ++position;
         continue;
      }
      if (position < parameters.size() && parameters[position] == keyword->getKeyword()) {
         ++position;   //it names the parameter it is already standing in front of
         continue;
      }
      if (position >= parameters.size()) {
         report_error(keyword->getLocation(), "'" + keyword->getKeyword() + "=' is argument "
                                                 + std::to_string(position + 1) + ", and the function declares only "
                                                 + std::to_string(parameters.size()));
      } else {
         report_error(keyword->getLocation(), "'" + keyword->getKeyword() + "=' is in the position of '"
                                                 + parameters[position]
                                                 + "' - pass them in the order the function declares them");
      }
      ++position;
   }
   return hasEncoding;
}

/**
 * @brief Refuses print(None).
 *
 * python writes the word None; c++ has no value to stream and no honest translation of
 * one. Printing a variable that MAY be absent is a different thing and works - see
 * tests/regression/keywords/optional_parameter.py.
 */
void SemanticValidator::refusePrintingNone(const CallExpr& call) {
   for (const auto& argument : call.getArguments()->getArguments()) {
      const auto* const positional = dynamic_cast<const PositionalArgument*>(argument.get());
      if (positional == nullptr) {
         continue;
      }
      if (dynamic_cast<const NoneExpr*>(positional->getArgument()) != nullptr) {
         //python writes the word None; c++ has no value to stream and no honest
         //translation of one. A variable that may be absent is the same question one
         //step along, and is refused unless it has been checked
         report_error(positional->getLocation(),
                      "None cannot be printed. A variable declared 'T | None' may be printed once "
                      "it has been checked with 'is not None'");
         continue;
      }
      //a call that answers nothing cannot be printed. Asked only of a call that names
      //something, the message being about what that was declared
      const auto* const inner = dynamic_cast<const CallExpr*>(positional->getArgument());
      const bool namesItsCallee = inner != nullptr
                               && (dynamic_cast<const NameExpr*>(inner->getExpression()) != nullptr
                                   || dynamic_cast<const MemberAccessExpr*>(inner->getExpression()) != nullptr);
      if (namesItsCallee && positional->getArgument()->getType().is(BuiltinType::None)) {
         report_error(positional->getLocation(), nameOfCallee(positional->getArgument())
                                                    + " does not return a value: it is declared '-> None', so there "
                                                      "is nothing to print");
      }
   }
}

/**
 * @brief Refuses str() around what a print is already given.
 *
 * print writes what it is handed as text, so the conversion does nothing - in python as
 * much as in the c++ it becomes, where a stream writes a number without being asked.
 * Only a direct argument is asked about: `print("n=" + str(count))` is a real
 * conversion, python having no way to join a str and an int without one.
 */
void SemanticValidator::refuseUnnecessaryStr(const CallExpr& call) {
   for (const auto& argument : call.getArguments()->getArguments()) {
      const auto* const positional = dynamic_cast<const PositionalArgument*>(argument.get());
      if (positional == nullptr) {
         continue;
      }
      const auto* const inner = dynamic_cast<const CallExpr*>(positional->getArgument());
      const auto* const named = inner == nullptr ? nullptr : dynamic_cast<const NameExpr*>(inner->getExpression());
      if (named == nullptr || named->getName() != "str" || current_symbol_table->lookup("str") != nullptr) {
         continue;
      }
      unnecessaryStrNames.insert(named);
      report_error(named->getLocation(), "str() is unnecessary here: print() writes what it is given as text");
   }
}

/**
 * @brief os.remove() takes the one path it is to delete.
 *
 * Only that form is lowered, so any other count would reach the generated c++ as a
 * call to something declared nowhere. Refused here, where the message is about python.
 */
void SemanticValidator::refuseWrongArityForRemove(const CallExpr& call, const NameExpr* callee) {
   if (!namesOsRemove(call, callee)) {
      return;
   }
   const ArgumentListNode* const arguments = call.getArguments();
   if (arguments != nullptr && arguments->getArguments().size() == 1) {
      return;
   }
   report_error(call.getLocation(), "os.remove() deletes one file, so write 'remove(<the path>)'");
}

namespace {

   /**
    * @brief Names what was written in front of a call's brackets, for the message.
    *
    * By shape rather than by type: this pass runs before type inference.
    */
   std::string whatStandsBeforeTheBrackets(const ExpressionNode& callee) {
      if (dynamic_cast<const NumberExpr*>(&callee) != nullptr) {
         return "a number";
      }
      if (dynamic_cast<const StringExpr*>(&callee) != nullptr
          || dynamic_cast<const JoinedStringExpr*>(&callee) != nullptr) {
         return "a str";
      }
      if (dynamic_cast<const BoolExpr*>(&callee) != nullptr) {
         return "a bool";
      }
      if (dynamic_cast<const NoneExpr*>(&callee) != nullptr) {
         return "None";
      }
      if (dynamic_cast<const ListExpr*>(&callee) != nullptr || dynamic_cast<const SetExpr*>(&callee) != nullptr
          || dynamic_cast<const DictExpr*>(&callee) != nullptr || dynamic_cast<const TupleExpr*>(&callee) != nullptr) {
         return "a container";
      }
      return "a value worked out here";
   }

}   // namespace

/**
 * @brief Refuses a call of something that is not a function.
 *
 * Only a name or a member access can be called. Brackets round a name are not this:
 * the grammar hands back what they held, so '(helper)(x)' arrives as the plain name.
 */
void SemanticValidator::refuseCallOfSomethingThatIsNotAFunction(const CallExpr& call) {
   const ExpressionNode* const callee = call.getExpression();
   //what a call answered may be a Callable, which only TypeInferenceVisitor can tell
   if (callee == nullptr || dynamic_cast<const NameExpr*>(callee) != nullptr
       || dynamic_cast<const MemberAccessExpr*>(callee) != nullptr || dynamic_cast<const CallExpr*>(callee) != nullptr
       || lambdasRefusedWhereTheyStand.contains(callee)) {
      return;
   }
   report_error(call.getLocation(),
                whatStandsBeforeTheBrackets(*callee) + " is not a function, so it cannot be called");
}

void SemanticValidator::validateCall(const CallExpr& call) {
   refuseCallOfSomethingThatIsNotAFunction(call);
   refuseMethodCalledOnTheClass(call);
   const auto* const callee = dynamic_cast<const NameExpr*>(call.getExpression());
   const std::string calleeName = callee == nullptr ? std::string() : callee->getName();
   //c++ says a program may not call its own main ([basic.start.main]), and fastidious
   //makes main the entry point whether or not the '__main__' guard is written - so a
   //call to it is a call to that. Inside the guard is the exception: codegen does not
   //generate that one, python needing it and c++ already having run main by then
   if (calleeName == "main" && !insideTheMainGuard) {
      report_error(call.getLocation(),
                   "'main' is where the program starts, so it cannot be called - move what you want to run "
                   "again into a function of its own and call that");
   }
   refuseWrongArityForRemove(call, callee);
   const bool hasEncoding = validateKeywordArguments(call, calleeName);
   welcomeCallableArguments(call, calleeName.empty() ? nullptr : current_symbol_table->lookup(calleeName));
   if (calleeName == "print") {
      refusePrintingNone(call);
      refuseUnnecessaryStr(call);
      refusePrintingNothing(call);
   }
   //python's print answers None, so a program may bind or return what it gave back -
   //and c++ has nothing to bind: lowering writes a stream of '<<' for a print that is
   //a statement and leaves the name alone anywhere else, where it reaches the c++
   //compiler as 'print was not declared'
   if (calleeName == "print" && &call != printAsAStatement) {
      report_error(call.getLocation(),
                   "print() writes to the output and answers nothing, so it cannot stand "
                   "where a value is wanted. Put it on a line of its own");
   }
   if (calleeName == "open" && &call != withResourceCall) {
      //nothing closes the file again: c++ would close it when the handle goes out of
      //scope, python only when the collector gets to it, and neither is what the
      //author asked for. pylint says the same as R1732 consider-using-with
      report_error(call.getLocation(),
                   "open() has to be opened by a with statement, as in 'with open(name, "
                   "encoding=\"utf-8\") as f:'. That is what closes the file again");
   }
   if (calleeName == "open" && !hasEncoding) {
      //python guesses an encoding from the locale when none is given, so the same file
      //reads differently on two machines. pylint says the same thing as W1514
      //unspecified-encoding
      report_error(call.getLocation(), "open() must be given an encoding, as in open(name, encoding=\"utf-8\")");
   }
}

/**
 * @brief The encoding open() was given, which a c++ stream has no way to be told.
 *
 * A std::ifstream reads bytes. utf-8 passes through it unchanged, so a program that
 * asks for utf-8 gets what it asked for; any other encoding would be quietly ignored,
 * and a file read as the wrong encoding is a silent wrong answer rather than a loud
 * one. So it is refused instead.
 */
void SemanticValidator::validateEncoding(const KeywordArgument& encoding) {
   const auto* const value = dynamic_cast<const StringExpr*>(encoding.getExpression());
   std::string spelling = value == nullptr ? std::string() : value->getString();
   std::ranges::transform(spelling, spelling.begin(),
                          [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
   if (spelling == "utf-8" || spelling == "utf8") {
      return;
   }
   report_error(encoding.getLocation(),
                "the encoding has to be the literal \"utf-8\". A c++ stream reads bytes and has "
                "nowhere to be told anything else, so any other encoding would be accepted here "
                "and then quietly ignored while the file was read");
}

/**
 * @brief A with statement over a context manager of the author's own.
 *
 * The object is the resource, so the block declares one and its destructor is the
 * __exit__. That only works when the with *constructs* it: 'g = Guard(x)' followed by
 * 'with g:' runs __init__ and __enter__ at two different moments, and c++ has one.
 */
void SemanticValidator::validateManagedWith(const WithStatement& ws) {
   const std::string className = ws.getManagerClassName();
   //a call of no known type builds something nothing declared, which is reported as such
   if (className.empty() && ws.getCall() != nullptr && ws.getCall()->getType().is(BuiltinType::Unknown)) {
      return;
   }
   if (className.empty()) {
      report_error(ws.getLocation(),
                   "a with statement opens either a file - 'with open(name, encoding=\"utf-8\") "
                   "as f:' - or a context manager it builds on the spot, as in 'with Guard(x) as "
                   "g:'. Entering something built earlier is not understood yet, because the "
                   "object's construction is what becomes its __enter__ here");
      return;
   }
   const SymbolTable* const classTable = current_symbol_table->findClass(className);
   if (classTable == nullptr) {
      return;   //the name was reported as undeclared already
   }
   const bool hasEnter = classTable->lookupInThisScope("__enter__") != nullptr;
   const bool hasExit = classTable->lookupInThisScope("__exit__") != nullptr;
   if (hasEnter != hasExit) {
      //half a pair, which the class itself was already refused for - one mistake, one message
      return;
   }
   for (const char* const required : {"__enter__", "__exit__"}) {
      if (classTable->lookupInThisScope(required) == nullptr) {
         report_error(ws.getLocation(), "'" + className + "' is used as a context manager but has no " + required
                                           + ". python needs both __enter__ and __exit__ for a with statement");
      }
   }
}

namespace {

   /**
    * The attribute a 'self.x = ...' statement sets, or empty when it is not one.
    *
    * 'self.scores[key] = v' is not one: it changes what the attribute already holds,
    * and reading it as a declaration tells an author to set in '__init__' something
    * they have set already.
    */
   std::string attributeSetBy(const StatementNode* statement) {
      const auto* const assignment = dynamic_cast<const AssignStatementNode*>(statement);
      const auto* const access
         = assignment == nullptr ? nullptr : dynamic_cast<const MemberAccessExpr*>(assignment->getLeftExpression());
      if (access == nullptr) {
         return {};
      }
      const auto* const base = dynamic_cast<const NameExpr*>(access->getLeftExpression());
      const auto* const field = dynamic_cast<const NameExpr*>(access->getRightExpression());
      if (base == nullptr || field == nullptr || base->getName() != "self" || field->getSubscript() != nullptr) {
         return {};
      }
      return field->getName();
   }

   using AttributeAssignment = std::pair<std::string, yy::location>;

   void collectAttributeAssignments(const StatementList* statements, std::vector<AttributeAssignment>& found);

   /** Every 'self.x = ...' this statement contains, however deeply it is nested. */
   void collectAttributeAssignments(const StatementNode* statement, std::vector<AttributeAssignment>& found) {
      if (statement == nullptr) {
         return;
      }
      const std::string attribute = attributeSetBy(statement);
      if (!attribute.empty()) {
         found.emplace_back(attribute, statement->getLocation());
      }
      if (const auto* const conditional = dynamic_cast<const IfStatement*>(statement); conditional != nullptr) {
         collectAttributeAssignments(conditional->getThenStatements(), found);
         collectAttributeAssignments(conditional->getElseStatements(), found);
         collectAttributeAssignments(conditional->getElseIf(), found);
         return;
      }
      if (const auto* const loop = dynamic_cast<const ForStatementNode*>(statement); loop != nullptr) {
         collectAttributeAssignments(loop->getStatements(), found);
         return;
      }
      if (const auto* const loop = dynamic_cast<const WhileStatement*>(statement); loop != nullptr) {
         collectAttributeAssignments(loop->getStatements(), found);
         return;
      }
      if (const auto* const block = dynamic_cast<const WithStatement*>(statement); block != nullptr) {
         collectAttributeAssignments(block->getStatements(), found);
         return;
      }
      if (const auto* const attempt = dynamic_cast<const TryStatement*>(statement); attempt != nullptr) {
         for (const StatementList* const block : attempt->getBlocks()) {
            collectAttributeAssignments(block, found);
         }
      }
   }

   void collectAttributeAssignments(const StatementList* statements, std::vector<AttributeAssignment>& found) {
      if (statements == nullptr) {
         return;
      }
      for (const auto& statement : statements->getStatements()) {
         collectAttributeAssignments(statement.get(), found);
      }
   }

   void collectLocalDeclarations(const StatementList* statements, std::vector<AttributeAssignment>& found);

   /** The name an assignment declares, where it declares a plain local. */
   void collectFromStatement(const StatementNode* statement, std::vector<AttributeAssignment>& found) {
      if (const auto* const unpacking = dynamic_cast<const UnpackingAssignment*>(statement); unpacking != nullptr) {
         std::ranges::transform(unpacking->getTargets(), std::back_inserter(found), [](const UnpackedName& target) {
            return AttributeAssignment {target.name, target.location};
         });
         return;
      }
      if (const auto* const assignment = dynamic_cast<const AssignStatementNode*>(statement); assignment != nullptr) {
         //a subscripted target sets an element, and 'self.x' sets an attribute; neither
         //declares a local
         const auto* const target = dynamic_cast<const NameExpr*>(assignment->getLeftExpression());
         if (target != nullptr && target->getSubscript() == nullptr) {
            found.emplace_back(target->getName(), assignment->getLocation());
         }
         return;
      }
      if (const auto* const conditional = dynamic_cast<const IfStatement*>(statement); conditional != nullptr) {
         collectLocalDeclarations(conditional->getThenStatements(), found);
         collectLocalDeclarations(conditional->getElseStatements(), found);
         collectFromStatement(conditional->getElseIf(), found);
         return;
      }
      if (const auto* const loop = dynamic_cast<const ForStatementNode*>(statement); loop != nullptr) {
         collectLocalDeclarations(loop->getStatements(), found);
         return;
      }
      if (const auto* const loop = dynamic_cast<const WhileStatement*>(statement); loop != nullptr) {
         collectLocalDeclarations(loop->getStatements(), found);
         return;
      }
      if (const auto* const block = dynamic_cast<const WithStatement*>(statement); block != nullptr) {
         collectLocalDeclarations(block->getStatements(), found);
         return;
      }
      if (const auto* const attempt = dynamic_cast<const TryStatement*>(statement); attempt != nullptr) {
         for (const StatementList* const block : attempt->getBlocks()) {
            collectLocalDeclarations(block, found);
         }
      }
   }

   void collectLocalDeclarations(const StatementList* statements, std::vector<AttributeAssignment>& found) {
      if (statements == nullptr) {
         return;
      }
      for (const auto& statement : statements->getStatements()) {
         collectFromStatement(statement.get(), found);
      }
   }

   /**
    * The names this block itself declares, which is not the same list as above.
    *
    * It stops at the block rather than walking into the ones nested in it, each of
    * those declaring its own; and it asks whether the assignment DECLARES the name,
    * where a statement writing to one an enclosing block declared is reaching out
    * rather than making a name of its own.
    */
   void collectDeclarationsInThisBlock(const StatementList& block,
                                       std::vector<SemanticValidator::DeclaredName>& found) {
      for (const auto& statement : block.getStatements()) {
         if (const auto* const unpacking = dynamic_cast<const UnpackingAssignment*>(statement.get())) {
            for (const UnpackedName& target : unpacking->getTargets()) {
               if (unpacking->declares(target)) {
                  found.emplace_back(target.name, target.location, false);
               }
            }
            continue;
         }
         const auto* const assignment = dynamic_cast<const AssignStatementNode*>(statement.get());
         if (assignment == nullptr || !assignment->declaresTarget()) {
            continue;
         }
         const auto* const target = dynamic_cast<const NameExpr*>(assignment->getLeftExpression());
         if (target != nullptr && target->getSubscript() == nullptr) {
            found.emplace_back(target->getName(), assignment->getLocation(),
                               isConstantExpression(assignment->getRightExpression()));
         }
      }
   }

   /**
    * Writes onto a symbol whether one statement is the only thing that assigns it.
    *
    * The whole function is walked, nested blocks included: a name declared here and
    * given a new value inside an 'if' is a variable, and the declaration it is written
    * with depends on knowing that - a str bound once is a view over the literal.
    */
   void markNamesAssignedMoreThanOnce(const StatementList& body) {
      std::vector<AttributeAssignment> declared;
      collectLocalDeclarations(&body, declared);
      std::set<std::string> seen;
      for (const auto& [name, where] : declared) {
         if (!seen.insert(name).second) {
            if (Symbol* const symbol = body.getSymbolTable()->lookup(name); symbol != nullptr) {
               symbol->markAssignedAgain();
            }
         }
      }
   }

   /** The attributes '__init__' sets directly, which are the ones every object has. */
   std::set<std::string> attributesTheConstructorSets(const FunctionDefList& methods) {
      std::set<std::string> declared;
      for (const auto& method : methods) {
         //__enter__ counts too: its body is folded into the constructor during lowering
         if (method->getName() != "__init__" && method->getName() != "__enter__") {
            continue;
         }
         if (method->getStatements() == nullptr) {
            continue;
         }
         for (const auto& statement : method->getStatements()->getStatements()) {
            const std::string attribute = attributeSetBy(statement.get());
            if (!attribute.empty()) {
               declared.insert(attribute);
            }
         }
      }
      return declared;
   }

}

/**
 * @brief Refuses an attribute that '__init__' does not set directly.
 *
 * **Every object of a c++ class has the same members**, so an attribute set only inside
 * an 'if', or first set by some other method, would be one that an object may or may not
 * have. The generated class simply does not declare it, and the c++ compiler then
 * complains about a name the author never wrote. pylint says the same of the second
 * shape - W0201 attribute-defined-outside-init - and says nothing about the first.
 */
void SemanticValidator::refuseAttributesNotSetInTheConstructor(const ClassDef& definition) {
   const FunctionDefList* const methods = definition.getMemberFunctions();
   if (methods == nullptr) {
      return;
   }
   const std::set<std::string> declared = attributesTheConstructorSets(*methods);
   std::vector<AttributeAssignment> assigned;
   for (const auto& method : *methods) {
      collectAttributeAssignments(method->getStatements(), assigned);
   }
   //what a base sets, its own constructor has already given every object
   const SymbolTable* const base = definition.getSymbolTable()->getBaseClass();
   std::set<std::string> reported;
   for (const auto& [attribute, where] : assigned) {
      if (declared.contains(attribute) || (base != nullptr && base->lookupMember(attribute) != nullptr)
          || !reported.insert(attribute).second) {
         continue;
      }
      report_error(where, "'" + attribute
                             + "' has to be set at the top level of '__init__', because every object of a class has "
                               "the same attributes - one set only on some paths would be missing from the others");
   }
}

/**
 * @brief Refuses a private attribute nothing in the class reads.
 *
 * pylint says W0238 unused-private-member, and clang refuses the field it becomes
 * (-Wunused-private-field). Only the class can read it, so the class is all there is
 * to look through.
 */
void SemanticValidator::refuseUnusedPrivateAttributes(const ClassDef& definition) {
   const FunctionDefList* const methods = definition.getMemberFunctions();
   if (methods == nullptr) {
      return;
   }
   std::vector<AttributeAssignment> assigned;
   for (const auto& method : *methods) {
      collectAttributeAssignments(method->getStatements(), assigned);
   }
   std::set<std::string> reported;
   for (const auto& [attribute, where] : assigned) {
      if (!SymbolTable::isPrivateName(attribute) || privateAttributesRead.contains(attribute)
          || !reported.insert(attribute).second) {
         continue;
      }
      report_error(where, "Unused private member '" + definition.getName() + "." + attribute
                             + "': nothing in the class reads it - drop it, or make it public");
   }
}

/**
 * @brief Refuses a class declaring one of '__enter__' and '__exit__' without the other.
 *
 * The pair is what python means by a context manager, and it is the pair that makes the
 * translation honest: '__enter__' is folded into the constructor and '__exit__' becomes
 * the destructor, so c++ runs them whenever an object is built and ends where python
 * calls them from a 'with' and from nowhere else. A class holding only one of them is
 * accepted by python, mypy --strict and pylint alike, and gets a constructor or a
 * destructor that runs where python ran nothing at all.
 */
void SemanticValidator::refuseHalfAContextManager(const ClassDef& definition) {
   const FunctionDefList* const methods = definition.getMemberFunctions();
   if (methods == nullptr) {
      return;
   }
   const FunctionDefNode* enterMethod = nullptr;
   const FunctionDefNode* exitMethod = nullptr;
   for (const auto& method : *methods) {
      if (method->getName() == "__enter__") {
         enterMethod = method.get();
      } else if (method->getName() == "__exit__") {
         exitMethod = method.get();
      }
   }
   if ((enterMethod == nullptr) == (exitMethod == nullptr)) {
      return;   //both of them, or neither, and neither of those is a mistake
   }
   const bool exitWasWritten = enterMethod == nullptr;
   const FunctionDefNode& written = exitWasWritten ? *exitMethod : *enterMethod;
   const std::string missing(exitWasWritten ? "__enter__" : "__exit__");
   report_error(written.getLocation(), "'" + definition.getName() + "' has an '" + written.getName() + "' and no '"
                                          + missing + "'. It needs both or none");
}

/**
 * @brief Refuses a class declaring both '__del__' and '__exit__'.
 *
 * Each becomes the destructor, and a class has one of those. python runs them at two
 * different moments - '__exit__' when the block is left, '__del__' when the last name
 * for the object goes - which c++ has no way to tell apart here, the object being the
 * block.
 */
void SemanticValidator::refuseTwoDestructors(const ClassDef& definition) {
   const FunctionDefList* const methods = definition.getMemberFunctions();
   if (methods == nullptr) {
      return;
   }
   const FunctionDefNode* delMethod = nullptr;
   bool hasExit = false;
   for (const auto& method : *methods) {
      if (method->getName() == "__del__") {
         delMethod = method.get();
      } else if (method->getName() == "__exit__") {
         hasExit = true;
      }
   }
   if (delMethod == nullptr || !hasExit) {
      return;
   }
   report_error(delMethod->getLocation(),
                "'" + definition.getName()
                   + "' has both a '__del__' and an '__exit__', and each of them is the destructor here, "
                     "which a class has one of. Keep whichever should run as the object ends");
}

/**
 * @brief Refuses a '__str__' or '__repr__' that an operator<< cannot stand in for.
 *
 * __str__, or a __repr__ on its own, becomes the class's operator<<, which is a friend
 * function rather than a member and so is not virtual: one replacing a base's would
 * not be the one a base prints with. An exception is printed as the message it carries instead.
 */
void SemanticValidator::refuseUnwritableTextForm(const ClassDef& definition) {
   const FunctionDefList* const methods = definition.getMemberFunctions();
   if (methods == nullptr) {
      return;
   }
   const SymbolTable* const table = definition.getSymbolTable();
   const SymbolTable* const base = table->getBaseClass();
   for (const auto& method : *methods) {
      const std::string& name = method->getName();
      if (name != "__str__" && name != "__repr__") {
         continue;
      }
      const ParameterList* const parameters = method->getParameters();
      if (parameters != nullptr && parameters->getParameters().size() > 1) {
         report_error(method->getLocation(), "'" + name + "' takes only self: python calls it with nothing else");
      } else if (!method->getReturnType().is(BuiltinType::Str)) {
         report_error(method->getLocation(),
                      "Return type of \"" + name + "\" has to be \"str\", as in supertype \"object\"");
      } else if (table->derivesFromException()) {
         report_error(method->getLocation(), "'" + definition.getName() + "' is an exception, which prints as "
                                                "the message it carries, so it cannot have a '" + name + "' yet");
      } else if (base != nullptr
                 && (base->lookupMember("__str__") != nullptr || base->lookupMember("__repr__") != nullptr)) {
         report_error(method->getLocation(),
                      "'" + definition.getName() + "' cannot replace how '" + table->getBaseClassName()
                         + "' is printed: that is an operator<<, which is not virtual, so wherever the object "
                           "is reached as its base, the base's would still be used");
      }
   }
}

/**
 * @brief Refuses a name written twice where the generated c++ declares rather than assigns.
 *
 * A class body and module level both become declarations - `static inline const` in a
 * class, a definition at namespace scope outside one - and c++ allows one declaration
 * per name, so the second is `redeclaration of 'Circle::label'` or a statement where
 * no statement may stand. Inside a function the same two lines are an ordinary
 * reassignment and stay perfectly legal, which is why this is asked here and not of
 * every assignment.
 */
void SemanticValidator::refuseSecondDeclaration(const AssignStatementNode& assignment, std::set<std::string>& declared,
                                                const std::string& where) {
   const auto* const target = dynamic_cast<const NameExpr*>(assignment.getLeftExpression());
   if (target == nullptr) {
      return;
   }
   if (!declared.insert(target->getName()).second) {
      report_error(assignment.getLocation(),
                   "'" + target->getName() + "' is declared twice " + where + ". Keep one of them");
   }
}

void SemanticValidator::visit(const ClassDef* cd) {
   refuseTruncatedEscape(cd->getDocString(), cd->getLocation());
   current_symbol_table = cd->getSymbolTable();
   //The attributes are walked as well as the methods, and before them, as python writes
   //them. Walking only getMemberFunctions() would leave a class attribute's
   //AssignStatementNode undispatched, and **every rule living in
   //visit(AssignStatementNode) would pass it by** - the type compatibility check, the
   //'# type:' refusal, the None assignment. 'species: str = 42' would be accepted and
   //left for the c++ compiler to complain about.
   const ClassAttributeList* const attributes = cd->getClassAttributes();
   if (attributes != nullptr) {
      std::set<std::string> declared;
      for (const auto& i : *attributes) {
         i.assignment->accept(this);
         refuseSecondDeclaration(*i.assignment, declared, "in the body of '" + cd->getName() + "'");
      }
   }
   refuseAttributesNotSetInTheConstructor(*cd);
   refuseHalfAContextManager(*cd);
   refuseTwoDestructors(*cd);
   refuseUnwritableTextForm(*cd);
   std::set<std::string> enclosingRead = std::exchange(privateAttributesRead, {});
   const FunctionDefList* fdl = cd->getMemberFunctions();
   if (fdl != nullptr) {
      for (const auto& i : *fdl) {
         i->accept(this);
      }
   }
   refuseUnusedPrivateAttributes(*cd);
   privateAttributesRead = std::move(enclosingRead);
   current_symbol_table = cd->getSymbolTable()->getParent();
}

void SemanticValidator::visit(const ConditionalExpr* ce) {
   if (ce->isBracketed()) {
      noteNothingFollows(ce);
   }
   ce->getCondition()->accept(this);
   ce->getWhenTrue()->accept(this);
   ce->getWhenFalse()->accept(this);
}

void SemanticValidator::visit([[maybe_unused]] const CommentNode* node) {
   //whether an empty comment is a stray '#' or the paragraph break of a comment block is
   //answered in the lexer, which is where the line above this one is known
}

namespace {

   /**
    * @brief Whether a place inside a container holds something its declaration refuses.
    *
    * An int beside a float is not a disagreement - python widens those and so does the
    * element type - which is the tolerance the rule that asks this already has.
    */
   bool doesNotFit(const Type& held, const Type& wanted) {
      const bool bothAreNumbers = (held.is(BuiltinType::Int) || held.is(BuiltinType::Float))
                               && (wanted.is(BuiltinType::Int) || wanted.is(BuiltinType::Float));
      return !held.is(BuiltinType::Unknown) && !wanted.is(BuiltinType::Unknown) && !bothAreNumbers
          && held.getKind() != wanted.getKind();
   }

   /**
    * @brief What to say about a container literal whose elements do not agree.
    *
    * The declaration's half of the sentence, for a container holding one kind. Which
    * element is named is the whole point: the one that disagrees with its neighbour may
    * be the one the declaration asked for.
    */
   std::string whyTheElementsDoNotFit(const ExpressionList& elements, const Type& declared, const std::string& what,
                                      const Type& found, const Type& held) {
      if (declared.getParameters().size() == 1) {
         const Type& wanted = declared.getParameters()[0];
         const auto wrong = std::ranges::find_if(
            elements, [&wanted](const auto& element) { return doesNotFit(element->getType(), wanted); });
         if (wrong != elements.end()) {
            return incompatibleInside(declared, 0, (*wrong)->getType(), wanted);
         }
      }
      return "the elements of a " + what + " must all have the same type: " + describeWithArticle(found)
           + " cannot join a " + what + " of " + describe(held);
   }

}

/**
 * @brief Refuses a list or set literal whose elements are of different kinds.
 *
 * A c++ container holds one element type. python does not - it would call `[1, "a"]`
 * a `list[object]` - so a literal whose elements disagree has to be refused here.
 * Without it the type is taken from the first element and the rest fail only in the
 * generated c++, which points at the wrong language.
 *
 * **An int beside a float is not a disagreement**: python widens those to float and
 * so does the element type, which is what keeps `[3, 1, 0.2]` working.
 */
void SemanticValidator::refuseMixedElements(const ExpressionList* elements, const Type& declared,
                                            const yy::location& where, const std::string& what) {
   if (elements == nullptr) {
      return;
   }
   Type held;
   for (const auto& element : *elements) {
      const Type thisOne = element->getType();
      if (thisOne.is(BuiltinType::Unknown)) {
         continue;
      }
      const bool bothAreNumbers = (held.is(BuiltinType::Int) || held.is(BuiltinType::Float))
                               && (thisOne.is(BuiltinType::Int) || thisOne.is(BuiltinType::Float));
      if (held.is(BuiltinType::Unknown) || bothAreNumbers) {
         held = held.is(BuiltinType::Float) ? held : thisOne;
         continue;
      }
      if (thisOne.getKind() != held.getKind()) {
         report_error(where, whyTheElementsDoNotFit(*elements, declared, what, thisOne, held));
         return;
      }
   }
}

namespace {

   /**
    * @brief What to say about a dict literal whose entries do not agree.
    *
    * Where the statement declares what the dict holds, the author has said what they
    * want and the useful complaint names the entry that breaks it, which is what mypy
    * reports. With nothing declared there is only the entries' word for what the dict
    * is, so what is wrong is that they disagree with one another.
    *
    * The declaration is asked of every entry rather than of the two that disagreed,
    * because the entry that disagrees with its neighbour may be the one the
    * declaration asked for.
    */
   std::string whyTheEntriesDoNotFit(const DictExpr& literal, const Type& declared, bool aboutKeys, const Type& found,
                                     const Type& rest) {
      if (declared.is(BuiltinType::Dict) && declared.getParameters().size() == 2) {
         for (const auto& entry : *literal.getElements()) {
            if (doesNotFit(entry->getKey()->getType(), declared.getParameters()[0])) {
               return incompatibleInside(declared, 0, entry->getKey()->getType(), declared.getParameters()[0]);
            }
            if (doesNotFit(entry->getValue()->getType(), declared.getParameters()[1])) {
               return incompatibleInside(declared, 1, entry->getValue()->getType(), declared.getParameters()[1]);
            }
         }
      }
      return std::string(aboutKeys ? "the keys" : "the values") + " of a dict must all have the same type: '"
           + describe(found) + "' cannot join a dict " + (aboutKeys ? "keyed by '" : "of '") + describe(rest) + "'";
   }

}

void SemanticValidator::visit(const DictExpr* de) {
   if (de->getElements() == nullptr) {
      return;
   }
   //a c++ dict holds one key type and one value type. python does not - it would
   //call {"name": "Alice", "age": 25} a dict[str, object] - so a literal whose
   //entries disagree has to be refused here. Without this the type is taken from
   //the first entry and the rest only fail in the generated c++, which points at
   //the wrong language
   //
   //the entries are walked with nothing declared, so a dict nested inside one is
   //measured against its own entries rather than against the enclosing statement
   const Type declared = declaredForTheLiteral;
   declaredForTheLiteral = Type();
   bool isFirst = true;
   Type keyType;
   Type valueType;
   for (const auto& entry : *de->getElements()) {
      entry->getKey()->accept(this);
      entry->getValue()->accept(this);
      const Type thisKey = entry->getKey()->getType();
      const Type thisValue = entry->getValue()->getType();
      if (isFirst) {
         keyType = thisKey;
         valueType = thisValue;
         isFirst = false;
         continue;
      }
      //an int beside a float is no disagreement, python widening the two as a list's do
      if (doesNotFit(thisKey, keyType)) {
         report_error(de->getLocation(), whyTheEntriesDoNotFit(*de, declared, true, thisKey, keyType));
         declaredForTheLiteral = declared;
         return;
      }
      if (doesNotFit(thisValue, valueType)) {
         report_error(de->getLocation(), whyTheEntriesDoNotFit(*de, declared, false, thisValue, valueType));
         declaredForTheLiteral = declared;
         return;
      }
   }
   if (declared.is(BuiltinType::Unknown)) {
      //nothing was declared, so what the literal holds is the only thing that says so
      validateType(de->getType(), de->getLocation());
   }
   declaredForTheLiteral = declared;
}

void SemanticValidator::visit(const ExpressionList* el) {
   for (const auto& expression : *el) {
      expression->accept(this);
   }
}

/**
 * An object built on a line of its own is destroyed where it is made, so whatever its
 * constructor set up is gone before the next statement. The author means it to live,
 * so it needs a name.
 */
void SemanticValidator::refuseDiscardedObject(const ExpressionStatement& statement) {
   const std::string built = constructedClassName(statement.getExpression());
   if (built.empty()) {
      return;
   }
   report_error(statement.getLocation(), nameOfCallee(statement.getExpression())
                                            + " builds an object and then drops it. Write 'thing = " + built
                                            + "(...)'");
}

/**
 * A statement that is only a value works something out and then drops it, so the line
 * has no effect at all. A call is the one shape that may: it is why print() is written
 * on a line of its own. A builtin but print() and open() only answers a value, which
 * c++ refuses to drop, as it is.
 */
void SemanticValidator::refuseStatementWithoutEffect(const ExpressionStatement& statement) {
   const auto* const call = dynamic_cast<const CallExpr*>(statement.getExpression());
   const auto* const callee = call == nullptr ? nullptr : dynamic_cast<const NameExpr*>(call->getExpression());
   if (callee != nullptr && isSupportedBuiltin(callee->getName()) && callee->getName() != "print"
       && callee->getName() != "open" && current_symbol_table->lookup(callee->getName()) == nullptr) {
      report_error(statement.getLocation(), callee->getName()
                                               + "() answers a value and this line drops it, so nothing comes of "
                                                 "it. Delete the line, or pass the value to something that uses it");
      return;
   }
   if (call != nullptr) {
      return;
   }
   report_error(statement.getLocation(),
                "this line is only a value, so nothing comes of it. Delete the line, or pass the "
                "value to something that uses it");
}

void SemanticValidator::visit(const ExpressionStatement* es) {
   validateTrailingComment(*es);
   refuseDiscardedObject(*es);
   refuseStatementWithoutEffect(*es);
   noteNothingFollows(es->getExpression());
   //a print is a statement here, not an expression: lowering turns one standing on a
   //line of its own into a stream of '<<' and has nothing to put anywhere else. This
   //records the one that may be a print, the shape 'open()' inside a 'with' uses
   const CallExpr* const enclosing = printAsAStatement;
   printAsAStatement = dynamic_cast<const CallExpr*>(es->getExpression());
   es->getExpression()->accept(this);
   printAsAStatement = enclosing;
}

namespace {

   bool isComment(const StatementNode* statement) {
      return dynamic_cast<const CommentNode*>(statement) != nullptr;
   }

   /** Whether any statement of a module is the 'def main()' that starts the program. */
   bool declaresAMainFunction(const StatementList* statements) {
      return std::ranges::any_of(statements->getStatements(), [](const auto& statement) {
         const auto* const function = dynamic_cast<const FunctionDefNode*>(statement.get());
         return function != nullptr && function->isMain();
      });
   }

   /**
    * @brief Whether a statement in the main guard is the handover to main().
    *
    * The guard's block becomes main()'s body only where the module declares no main()
    * of its own. Where it declares one, that function is the entry point and the block
    * is written nowhere at all - so the only statement that may stand in it is the one
    * the generated program performs anyway: calling main, which is what starting it does.
    */
   bool handsOverToMain(const StatementNode* statement) {
      const auto* const expressionStatement = dynamic_cast<const ExpressionStatement*>(statement);
      return expressionStatement != nullptr && nameOfCallee(expressionStatement->getExpression()) == "'main()'";
   }

   /** Whether a statement is 'sys.exit(main())', handing on what main answers. */
   bool exitsWithWhatMainAnswers(const StatementNode* statement) {
      const auto* const expressionStatement = dynamic_cast<const ExpressionStatement*>(statement);
      const ExpressionNode* const called
         = expressionStatement == nullptr ? nullptr : expressionStatement->getExpression();
      if (nameOfCallee(called) != "'sys.exit()'") {
         return false;
      }
      const ArgumentListNode* const passed = dynamic_cast<const CallExpr*>(called)->getArguments();
      if (passed == nullptr || passed->getArguments().size() != 1) {
         return false;
      }
      const ExpressionNode* const only = passed->getArguments().front().get();
      const auto* const positional = dynamic_cast<const PositionalArgument*>(only);
      return nameOfCallee(positional == nullptr ? only : positional->getArgument()) == "'main()'";
   }

   /**
    * @brief Whether a statement assigns a module level dunder, such as __all__.
    *
    * PEP 8 puts those above the imports deliberately - "module level dunder names ...
    * should be placed after the module docstring but before any import statements" - and
    * pylint's wrong-import-position exempts them for that stated reason.
    */
   bool isModuleLevelDunder(const StatementNode* statement) {
      const auto* const assignment = dynamic_cast<const AssignStatementNode*>(statement);
      if (assignment == nullptr) {
         return false;
      }
      const auto* const target = dynamic_cast<const NameExpr*>(assignment->getLeftExpression());
      if (target == nullptr) {
         return false;
      }
      const std::string& name = target->getName();
      return name.size() > 4 && name.starts_with("__") && name.ends_with("__");
   }

}

/**
 * @brief Refuses a main guard that the generated program could not carry out.
 *
 * python runs every guard a module holds and everything written in one. A generated
 * program has a single main(), so a second guard has nowhere to go, and where the
 * module declares its own main() that function is the entry point and the guard's
 * block is written nowhere at all.
 */
void SemanticValidator::validateMainGuard(const IfStatement& guard, bool declaresItsOwnMain, bool guardAlreadySeen) {
   if (guardAlreadySeen) {
      report_error(guard.getLocation(),
                   "a module has one entry point, so it has one main guard. Move "
                   "these statements into the one above");
   }
   if (!declaresItsOwnMain) {
      return;
   }
   for (const auto& inTheGuard : guard.getThenStatements()->getStatements()) {
      //main answers None, which is all an entry point may answer here - mypy's sentence
      if (exitsWithWhatMainAnswers(inTheGuard.get())) {
         report_error(inTheGuard->getLocation(),
                      "'main' does not return a value (it only ever returns None): call it on its own");
         continue;
      }
      if (!isComment(inTheGuard.get()) && !handsOverToMain(inTheGuard.get())) {
         report_error(inTheGuard->getLocation(),
                      "this module declares a 'main()', which is where it "
                      "starts, so the main guard can only call it. Move "
                      "this into 'main()'");
      }
   }
}

void SemanticValidator::visit(const FastModuleNode* fmn) {
   //a docstring is a string literal to python, so what it holds is read as one - and a
   //truncated escape in it is what python refuses the whole file for
   refuseTruncatedEscape(fmn->getMainDocString(), fmn->getLocation());
   const StatementList* statements = fmn->getStatements();
   //Imports belong at the top of the module, after the docstring - PEP 8 says so and
   //pylint enforces it as C0413 wrong-import-position. A comment may come between
   //them, and so may a module level dunder such as __all__ or __version__, which PEP 8
   //places above the imports on purpose; anything else ends the import section.
   //
   //pylint also happens to allow an *annotated* assignment there (`PI: float = 3.14`
   //then `import sys` scores 10.00) while flagging a plain one. That is not a rule but
   //a gap: pylint/checkers/imports.py registers compute_first_non_import_node for
   //Assign, Expr, If, Try, IfExp, Comprehension, AssignAttr, FunctionDef, ClassDef,
   //While and For - and there is no visit_annassign, so an AnnAssign is simply never
   //seen. The dunder exception right below it, by contrast, is written out with a PEP 8
   //citation. So this follows the documented exception and not the omission.
   bool importsAreOver = false;
   bool theGuardHasBeenSeen = false;
   const bool declaresItsOwnMain = declaresAMainFunction(statements);
   std::set<std::string> declared;
   for (const auto& i : statements->getStatements()) {
      const auto* const assignment = dynamic_cast<const AssignStatementNode*>(i.get());
      if (assignment != nullptr) {
         refuseSecondDeclaration(*assignment, declared, "at module level");
      }
      const auto* const import = dynamic_cast<const ImportStatement*>(i.get());
      if (import != nullptr) {
         if (importsAreOver) {
            report_error(import->getLocation(),
                         "an import must be at the top of the module, before anything but the "
                         "docstring, comments and module level dunder names. Move it up with the "
                         "others");
         }
      } else if (!isComment(i.get()) && !isModuleLevelDunder(i.get())) {
         importsAreOver = true;
      }
      //a module holds declarations, and the one 'if' that belongs among them is the
      //main guard. Any other reaches codegen and is written at namespace scope, where
      //c++ has no statements at all - a misspelt '__main__' is the way in
      const auto* const conditional = dynamic_cast<const IfStatement*>(i.get());
      if (conditional != nullptr && !conditional->isMain()) {
         report_error(conditional->getLocation(),
                      "an 'if' at module level can only be the main guard: write "
                      "'if __name__ == \"__main__\":'");
      }
      if (conditional != nullptr && conditional->isMain()) {
         validateMainGuard(*conditional, declaresItsOwnMain, theGuardHasBeenSeen);
         theGuardHasBeenSeen = true;
      }
      i->accept(this);
   }
   //after the walk, every name the module mentions having been seen by then
   refuseUnusedImports(*statements);
   //a block written outside every function has no function to be reported at the end
   //of, and a held report that nothing flushes is one that goes missing
   reportUnreadLocals();
}

/**
 * @brief Refuses an import nothing in the module goes on to use.
 *
 * pyflakes says "imported but unused" and pylint W0611, so this is the floor rather
 * than fastidious being strict. It reaches the generated c++ as an include nothing
 * needs, which is the same thing misc-include-cleaner refuses there.
 */
void SemanticValidator::refuseUnusedImports(const StatementList& statements) {
   for (const auto& i : statements.getStatements()) {
      const auto* const import = dynamic_cast<const ImportStatement*>(i.get());
      if (import == nullptr) {
         continue;
      }
      //'from x import y' binds y and 'import x' binds x, and it is the bound name that
      //the rest of the module either reads or does not
      const std::string& bound
         = import->getImportedName().empty() ? import->getModuleName() : import->getImportedName();
      if (!namesUsedAnywhere.contains(bound)) {
         report_error(import->getLocation(), "'" + bound + "' is imported and never used: drop the import");
      }
   }
}

void SemanticValidator::visit(const UnpackingAssignment* ua) {
   validateTrailingComment(*ua);
   refuseSuperfluousParens(ua->getValue(), "=");
   noteNothingFollows(ua->getValue());
   const std::vector<UnpackedName>& targets = ua->getTargets();
   const bool declaring = ua->declares(targets.front());
   std::set<std::string> seen;
   for (const UnpackedName& target : targets) {
      noteMentionInFinally(target.name);
      if (!seen.insert(target.name).second) {
         report_error(target.location,
                      "Redeclared variable '" + target.name + "' in assignment: c++ binds a name once");
      } else if (ua->declares(target) != declaring) {
         //c++ declares names together with a structured binding, or gives them new values
         //together with std::tie, and has no statement that does both
         const std::string& fresh = declaring ? targets.front().name : target.name;
         const std::string& held = declaring ? target.name : targets.front().name;
         report_error(target.location, "'" + fresh + "' is a new name and '" + held
                                          + "' already has a value, and c++ unpacks into one kind or the other: "
                                            "declare '" + fresh + "' first");
      } else if (!declaring) {
         captureNameOfTheEnclosingFunction(target.name, target.location, true);
      }
   }
   ua->getValue()->accept(this);
}

void SemanticValidator::visit(const DelStatement* ds) {
   refuseSuperfluousParens(ds->getTarget(), "del");
   ds->getTarget()->accept(this);
}

void SemanticValidator::visit(const ForStatementNode* fsn) {
   //'range' is lowered by this statement and nowhere else: a for over one becomes a
   //counted loop, while a range standing anywhere else is a python object c++ has no
   //answer for. So it is allowed here and refused everywhere else
   walkingWhatAForWalks = true;
   fsn->getExpression()->accept(this);
   walkingWhatAForWalks = false;
   //saved and put back, or every statement AFTER the loop would be checked inside the
   //loop's scope - where its locals and its loop variable are still visible. fastidious
   //has block scope, so a name declared in the body dies with it
   SymbolTable* const enclosing = current_symbol_table;
   refuseBlockWithNoStatement(fsn->getStatements(), fsn->getLocation(), "for");
   current_symbol_table = fsn->getStatements()->getSymbolTable();
   ++loopDepth;
   fsn->getStatements()->accept(this);
   --loopDepth;
   //asked after the body, namesUsed being what the walk has read so far
   refuseLoopVariablesNothingReads(*fsn);
   current_symbol_table = enclosing;
}

void SemanticValidator::visit(const FstringMiddleList* fml) {
   const std::vector<std::unique_ptr<FstringMiddleNode>>& nodes = fml->getMiddleNodes();
   for (const auto& i : nodes) {
      i->accept(this);
   }
}

void SemanticValidator::visit(const FstringMiddleNode* fmn) {
   const ExpressionNode* en = fmn->getExpression();
   //a node carries either the literal text or a placeholder, never both - so text
   //standing on its own is a piece that ends where the next '{' begins
   if (!refuseUnknownEscape(fmn->getString(), fmn->getLocation())
       && !refuseTruncatedEscape(fmn->getString(), fmn->getLocation()) && en == nullptr) {
      refuseLooseBackslash(fmn->getString(), fmn->getLocation());
   }
   if (en != nullptr) {
      en->accept(this);
   }
}

/**
 * @brief Whether this is python's 'super', which has been answered for here.
 *
 * It means something in a constructor's opening 'super().__init__(...)', and in a
 * call of one of the base's methods from a method of a derived class, and is refused
 * anywhere else.
 */
bool SemanticValidator::answeredAsSuper(const NameExpr& name) {
   if (name.getName() != "super" || current_symbol_table->lookup(name.getName()) != nullptr) {
      return false;
   }
   if (&name == superOfTheBaseInitialiser || supersOfABaseMethodCall.contains(&name)) {
      return true;
   }
   superWasRefused = true;
   const SymbolTable* const writtenIn = current_symbol_table->getClosestClass();
   if (writtenIn != nullptr && writtenIn->getBaseClassName().empty()) {
      report_error(name.getLocation(),
                   "'" + writtenIn->getName() + "' derives from no other class, so 'super()' has no base to name");
      return true;
   }
   report_error(name.getLocation(),
                "'super()' is understood as the first statement of a derived class's __init__, as in "
                "'super().__init__(...)', and as a call of a method of the base, as in 'super().speak()', "
                "and not yet anywhere else");
   return true;
}

void SemanticValidator::noteClassNamed(const std::string& name) {
   if (current_symbol_table->getClosestClass() != nullptr || current_symbol_table->findClass(name) == nullptr) {
      return;
   }
   Symbol* const declared = current_symbol_table->lookup(name);
   if (declared != nullptr) {
      declared->markNamedOutsideAClass();
   }
}

/**
 * An annotation may name a class defined further down the file - python evaluates
 * annotations lazily and mypy reads the whole module, so both accept that - but it may
 * not name something that does not exist at all, and neither a set nor a dict can hold
 * a class.
 */
void SemanticValidator::validateType(const Type& type, const yy::location& loc, BuiltinType storedBy, bool returned) {
   if (type.is(BuiltinType::Iterator)) {
      refuseMisplacedIterator(loc, returned);
   }
   if (type.is(BuiltinType::Callable)) {
      refuseMisplacedCallable(loc, &type == parameterAnnotation || returned);
   }
   if (type.is(BuiltinType::Instance)) {
      noteClassNamed(type.getClassName());
      if (current_symbol_table->findClass(type.getClassName()) == nullptr) {
         report_error(loc, std::string("unknown type hint: '") + type.getClassName() + "' is not a class");
      } else if (const std::string why = cannotStoreAClass(storedBy, type.getClassName()); !why.empty()) {
         report_error(loc, why);
      }
      return;
   }
   //an optional is deliberately not one of these: it holds at most one object, in place,
   //where a container has to move what it holds about
   const bool stores = type.is(BuiltinType::List) || type.is(BuiltinType::Set) || type.is(BuiltinType::Dict)
                    || type.is(BuiltinType::Tuple);
   for (const auto& i : type.getParameters()) {
      validateType(i, loc, stores ? type.getKind() : storedBy);
   }
}

/**
 * @brief Refuses an Iterator nothing imported, or one anywhere but a function's return type.
 *
 * A generator is walked once and then is spent, so it is passed on by moving it, and
 * fastidious does not track that yet. As what a function answers, it is a coroutine.
 */
void SemanticValidator::refuseMisplacedIterator(const yy::location& loc, bool returned) {
   namesUsedAnywhere.insert("Iterator");
   const Symbol* const imported = current_symbol_table->lookup("Iterator");
   if (imported == nullptr || imported->getImportedFrom() != "collections.abc") {
      report_error(loc, "Name 'Iterator' is not defined: import it with 'from collections.abc import Iterator'");
   } else if (!returned) {
      report_error(loc, "an Iterator is understood only as what a generator function returns yet");
   }
}

/**
 * @brief Refuses a Callable nothing imported, or one anywhere but what a function takes or returns.
 *
 * Kept in a container or an attribute, what it holds would have to be followed for
 * how long it lives, which nothing does yet.
 */
void SemanticValidator::refuseMisplacedCallable(const yy::location& loc, bool asAParameterOrReturned) {
   namesUsedAnywhere.insert("Callable");
   const Symbol* const imported = current_symbol_table->lookup("Callable");
   if (imported == nullptr || imported->getImportedFrom() != "collections.abc") {
      report_error(loc, "Name 'Callable' is not defined: import it with 'from collections.abc import Callable'");
   } else if (!asAParameterOrReturned) {
      report_error(loc, "a Callable is understood only as what a function takes or returns yet");
   }
}

/** A lambda or a function's name passed to a method, which TypeInferenceVisitor answers for. */
void SemanticValidator::welcomeForTheMethod(const ExpressionNode& given) {
   const auto* const named = dynamic_cast<const NameExpr*>(&given);
   const Symbol* const function = named == nullptr ? nullptr : current_symbol_table->lookup(named->getName());
   if (dynamic_cast<const LambdaExpr*>(&given) != nullptr) {
      lambdasGivenToAMethod.insert(&given);
   } else if (function != nullptr && function->isFunction() && named->getSubscript() == nullptr) {
      namesWelcomedAsValues.insert(&given);
   }
}

/**
 * @brief Lets a function's name, or a lambda, stand where a parameter is a Callable.
 *
 * The parameter's type is what says what the lambda's parameters are.
 */
void SemanticValidator::welcomeCallableArguments(const CallExpr& call, const Symbol* callee) {
   if (call.getArguments() == nullptr) {
      return;
   }
   //a method's class is not known until TypeInferenceVisitor types the receiver, which
   //refuses what its parameter does not take
   if (dynamic_cast<const MemberAccessExpr*>(call.getExpression()) != nullptr) {
      for (const auto& argument : call.getArguments()->getArguments()) {
         if (const auto* const positional = dynamic_cast<const PositionalArgument*>(argument.get())) {
            welcomeForTheMethod(*positional->getArgument());
         }
      }
      return;
   }
   if (callee == nullptr) {
      return;
   }
   const std::vector<Type>& types = callee->getParameterTypes();
   const std::vector<std::string>& names = callee->getParameterNames();
   std::size_t position = 0;
   for (const auto& argument : call.getArguments()->getArguments()) {
      const ExpressionNode* given = nullptr;
      std::size_t parameter = position++;
      if (const auto* const positional = dynamic_cast<const PositionalArgument*>(argument.get())) {
         given = positional->getArgument();
      } else if (const auto* const keyword = dynamic_cast<const KeywordArgument*>(argument.get())) {
         given = keyword->getExpression();
         parameter = static_cast<std::size_t>(std::ranges::find(names, keyword->getKeyword()) - names.begin());
      }
      if (given == nullptr || parameter >= types.size() || parameter >= names.size()
          || !types[parameter].is(BuiltinType::Callable)) {
         continue;
      }
      const auto* const named = dynamic_cast<const NameExpr*>(given);
      const Symbol* const function = named == nullptr ? nullptr : current_symbol_table->lookup(named->getName());
      if (dynamic_cast<const LambdaExpr*>(given) != nullptr) {
         lambdasGivenToACallable.emplace(given, types[parameter]);
      } else if (function != nullptr && function->isFunction() && named->getSubscript() == nullptr) {
         namesWelcomedAsValues.insert(given);
      }
   }
}

namespace {

   bool definitelyReturns(const StatementList* statements);

   /** Whether this 'while' is one control never leaves except by returning. */
   bool loopNeverFallsThrough(const WhileStatement& loop);

   /** Whether every branch of this if/elif/else returns, which needs an else to exist. */
   bool everyBranchReturns(const IfStatement& conditional) {
      if (!definitelyReturns(conditional.getThenStatements())) {
         return false;
      }
      if (conditional.getElseIf() != nullptr) {
         return everyBranchReturns(*conditional.getElseIf());
      }
      return definitelyReturns(conditional.getElseStatements());
   }

   /** Whether control leaving this statement means a value has been returned. */
   bool statementAlwaysReturns(const StatementNode* statement) {
      if (const auto* const returned = dynamic_cast<const ReturnStatement*>(statement); returned != nullptr) {
         //a bare 'return' answers None, which is not a value
         return returned->getExpression() != nullptr;
      }
      //sys.exit never comes back - mypy knows it from the NoReturn annotation and
      //c++ from [[noreturn]] on std::exit - so a path that reaches one has left,
      //and nothing after it owes the function a value
      if (const auto* const expressed = dynamic_cast<const ExpressionStatement*>(statement); expressed != nullptr) {
         return callsSysExit(expressed->getExpression());
      }
      if (const auto* const conditional = dynamic_cast<const IfStatement*>(statement); conditional != nullptr) {
         return everyBranchReturns(*conditional);
      }
      if (const auto* const loop = dynamic_cast<const WhileStatement*>(statement); loop != nullptr) {
         return loopNeverFallsThrough(*loop);
      }
      //a raise leaves as surely as a return, and owes nothing after it
      if (dynamic_cast<const RaiseStatement*>(statement) != nullptr) {
         return true;
      }
      if (const auto* const attempt = dynamic_cast<const TryStatement*>(statement); attempt != nullptr) {
         return definitelyReturns(attempt->getStatements())
             && std::ranges::all_of(attempt->getHandlers(),
                                    [](const auto& handler) { return definitelyReturns(handler->getStatements()); });
      }
      //a 'for' never counts: it may run no times at all, and then the body proves
      //nothing about what happens after it
      return false;
   }

   /**
    * What a statement leaves behind it, empty for one that leaves nothing.
    *
    * The keyword and what it ends, which is what the message about a statement
    * nothing can reach is built from.
    */
   std::pair<std::string, std::string> whatIsLeftBy(const StatementNode* statement) {
      if (dynamic_cast<const ReturnStatement*>(statement) != nullptr) {
         return {"return", "function"};
      }
      if (dynamic_cast<const BreakStatement*>(statement) != nullptr) {
         return {"break", "loop"};
      }
      if (dynamic_cast<const ContinueStatement*>(statement) != nullptr) {
         return {"continue", "loop"};
      }
      const auto* const expressed = dynamic_cast<const ExpressionStatement*>(statement);
      if (expressed != nullptr && callsSysExit(expressed->getExpression())) {
         return {"sys.exit", "program"};
      }
      return {};
   }

   bool definitelyReturns(const StatementList* statements) {
      if (statements == nullptr) {
         return false;
      }
      return std::ranges::any_of(statements->getStatements(),
                                 [](const auto& statement) { return statementAlwaysReturns(statement.get()); });
   }

   bool loopNeverFallsThrough(const WhileStatement& loop) {
      //'while True' with no break is left only by returning, which is why mypy accepts
      //it and why c++ does not ask for a return after one
      const auto* const condition = dynamic_cast<const BoolExpr*>(loop.getExpression());
      return condition != nullptr && condition->getValue() && !holdsABreak(loop.getStatements());
   }

}

namespace {

   /** The kind of statement that owns a block, and whether running it may repeat the block. */
   struct BlockOwner {
      std::string kind;
      bool repeats {false};
   };

   std::optional<BlockOwner> ownerInIfChain(const IfStatement& conditional, const StatementList* child,
                                            const char* kind) {
      if (conditional.getThenStatements() == child) {
         return BlockOwner {.kind = kind, .repeats = false};
      }
      if (conditional.getElseStatements() == child) {
         return BlockOwner {.kind = "else", .repeats = false};
      }
      return conditional.getElseIf() == nullptr ? std::nullopt
                                                : ownerInIfChain(*conditional.getElseIf(), child, "elif");
   }

   /** Which statement of the parent block holds the child block directly. */
   std::optional<BlockOwner> ownerOf(const StatementList& parent, const StatementList* child) {
      for (const auto& statement : parent.getStatements()) {
         if (const auto* const conditional = dynamic_cast<const IfStatement*>(statement.get())) {
            if (auto found = ownerInIfChain(*conditional, child, "if")) {
               return found;
            }
         } else if (const auto* const loop = dynamic_cast<const WhileStatement*>(statement.get());
                    loop != nullptr && loop->getStatements() == child) {
            return BlockOwner {.kind = "while", .repeats = true};
         } else if (const auto* const walk = dynamic_cast<const ForStatementNode*>(statement.get());
                    walk != nullptr && walk->getStatements() == child) {
            return BlockOwner {.kind = "for", .repeats = true};
         } else if (const auto* const with = dynamic_cast<const WithStatement*>(statement.get());
                    with != nullptr && with->getStatements() == child) {
            return BlockOwner {.kind = "with", .repeats = false};
         } else if (const auto* const attempt = dynamic_cast<const TryStatement*>(statement.get())) {
            if (attempt->getStatements() == child) {
               return BlockOwner {.kind = "try", .repeats = false};
            }
            if (std::ranges::any_of(attempt->getHandlers(),
                                    [child](const auto& handler) { return handler->getStatements() == child; })) {
               return BlockOwner {.kind = "except", .repeats = false};
            }
            if (attempt->getFinally() != nullptr && attempt->getFinally()->getStatements() == child) {
               return BlockOwner {.kind = "finally", .repeats = false};
            }
         }
      }
      return std::nullopt;
   }

   /** Whether working the value out does nothing but answer it, wherever it is moved. */
   bool writtenOut(const ExpressionNode* value) {
      if (dynamic_cast<const NumberExpr*>(value) != nullptr || dynamic_cast<const StringExpr*>(value) != nullptr
          || dynamic_cast<const BoolExpr*>(value) != nullptr || dynamic_cast<const NoneExpr*>(value) != nullptr) {
         return true;
      }
      if (const auto* const unary = dynamic_cast<const UnaryExpr*>(value); unary != nullptr) {
         return writtenOut(unary->getExpression());
      }
      if (const auto* const binary = dynamic_cast<const BinaryExpr*>(value); binary != nullptr) {
         return writtenOut(binary->getLeftExpression()) && writtenOut(binary->getRightExpression());
      }
      return false;
   }

   /** The blocks every one of the paths begins with. */
   std::vector<const StatementList*> sharedStart(const std::vector<std::vector<const StatementList*>>& paths) {
      std::vector<const StatementList*> shared = paths.front();
      for (const auto& path : paths) {
         const auto [differs, unused] = std::ranges::mismatch(shared, path);
         shared.erase(differs, shared.end());
      }
      return shared;
   }

}

void SemanticValidator::noteLocalDeclared(const AssignStatementNode& asn, const NameExpr* target) {
   if (target == nullptr || !walkingAFunctionBody) {
      return;
   }
   const Symbol* const declared = current_symbol_table->lookup(target->getName());
   if (target->getSubscript() != nullptr) {
      //'names[0] = x' uses the list, and the left side is never walked
      noteLocalRead(declared);
   } else if (declared != nullptr && !localsDeclared.contains(declared)) {
      localsDeclared.emplace(declared, DeclaredLocal {.statement = &asn, .path = blockPath});
   }
}

void SemanticValidator::noteNestedFunctionDeclared(const FunctionDefNode& function) {
   const SymbolTable* const own = function.getCurrentSymbolTable();
   if (!function.isNested() || !walkingAFunctionBody || own == nullptr || own->getParent() == nullptr) {
      return;
   }
   const Symbol* const declared = own->getParent()->lookupInThisScope(function.getName());
   if (declared != nullptr) {
      localsDeclared.emplace(declared, DeclaredLocal {.function = &function, .path = blockPath});
   }
}

void SemanticValidator::noteLocalRead(const Symbol* symbol) {
   if (walkingAFunctionBody && symbol != nullptr) {
      localsRead[symbol].push_back(blockPath);
   }
}

namespace {

   /** The kind of the smallest block below the declaration's that holds every use, or "" if none does. */
   std::string smallestBlockHoldingEveryUse(const std::vector<const StatementList*>& declaredIn,
                                            const std::vector<const StatementList*>& shared) {
      std::string smallest;
      for (std::size_t depth = declaredIn.size(); depth < shared.size(); ++depth) {
         const std::optional<BlockOwner> owner = ownerOf(*shared[depth - 1], shared[depth]);
         if (!owner.has_value() || owner->repeats) {
            break;
         }
         smallest = owner->kind;
      }
      return smallest;
   }

}

/**
 * @brief Refuses a local declared further out than every use of it, and a nested function nothing calls.
 *
 * fastidious gives a name the block it is written in, as c++ does, so one read only
 * inside an if could be declared there, where a reader sees it beside its use. The
 * words are cppcheck's, whose variableScope asks the same of a c++ variable. A loop
 * body is not offered, since moving a declaration into one builds the value every turn,
 * and only a value that is written out is moved: anything else might be worked out
 * differently, or not at all, in the smaller block. A nested function is a lambda
 * held in a local, so the same is asked of it; an unused one is pylint's W0612.
 */
void SemanticValidator::refuseScopeThatCanBeReduced() {
   for (const auto& [symbol, declared] : localsDeclared) {
      const auto reads = localsRead.find(symbol);
      const FunctionDefNode* const function = declared.function;
      //a call from a sibling nested function has been refused already
      if (function != nullptr && reads == localsRead.end() && !namesReachedFromInside.contains(symbol->getName())) {
         report_error(function->getLocation(),
                      "Unused variable '" + symbol->getName() + "': nothing calls this nested function, so drop it");
         continue;
      }
      if (reads == localsRead.end()
          || (function == nullptr
              && (!symbol->isAssignedOnce() || !writtenOut(declared.statement->getRightExpression())))) {
         continue;
      }
      const std::string smallest = smallestBlockHoldingEveryUse(declared.path, sharedStart(reads->second));
      if (!smallest.empty()) {
         report_error(function != nullptr ? function->getLocation() : declared.statement->getLocation(),
                      "The scope of the " + std::string(function != nullptr ? "function" : "variable") + " '"
                         + symbol->getName() + "' can be reduced: every use of it is inside the " + smallest
                         + " block, so declare it there");
      }
   }
}

/**
 * @brief Refuses a name a block declares and nothing in that block reads.
 *
 * **pylint says the same** - W0612 unused-variable - and the generated c++ would not
 * compile either, an unread local drawing -Wunused-variable from a build that treats
 * warnings as errors. A name beginning with an underscore is exempt and is generated
 * '[[maybe_unused]]', that being how both languages say a name is there to be ignored.
 *
 * Asked of each block rather than of the whole function, because fastidious gives a
 * name to the block it is written in. Two branches writing the same name write two
 * names, so one of them being read says nothing about the other - and the branch that
 * does not read its own declares a variable the generated c++ never touches.
 */
void SemanticValidator::refuseLocalsNothingReads(const StatementList& block) {
   std::vector<SemanticValidator::DeclaredName> declared;
   collectDeclarationsInThisBlock(block, declared);
   std::set<std::string> reported;
   for (const auto& [name, where, valueDoesNothing] : declared) {
      if (!reported.insert(name).second) {
         continue;
      }
      //the underscore is a claim about the name, so it is asked both ways round: one
      //that says it is ignored and is then read has stopped meaning what it says, and
      //the '[[maybe_unused]]' it generates would mislead a c++ reader too
      if (name.starts_with('_')) {
         if (namesUsed.contains(name)) {
            report_error(where,
                         "'" + name + "' says it is there to be ignored, and then it is read: drop the underscore");
         }
         continue;
      }
      if (!namesUsed.contains(name)) {
         //held until the function has been walked through: a name that also turns out
         //not to resolve where it is read later is one mistake with two symptoms, and
         //'drop it' is the wrong half to tell an author who plainly wants the value
         unreadLocals.emplace_back(name, where, valueDoesNothing);
      }
   }
}

/** Reports the names held back above, now that what else the function says is known. */
void SemanticValidator::reportUnreadLocals() {
   for (const auto& [name, where, valueDoesNothing] : unreadLocals) {
      if (!namesReportedUndeclared.contains(name)) {
         //a value the program never works out leaves nothing to keep, so dropping
         //the statement is the whole of what there is to say. Where a call may have
         //done something, the name is what keeps the call and the underscore is what
         //says nothing reads what it answered
         const std::string waysOut
            = valueDoesNothing ? "" : ": drop it, or name it '_" + name + "' to say it is there to be ignored";
         report_error(where, "'" + name + "' is assigned and never read" + waysOut);
      }
   }
   unreadLocals.clear();
   namesReportedUndeclared.clear();
}

/**
 * @brief Refuses a loop variable the body never reads.
 *
 * An underscore marks a name as deliberately ignored, so it is exempt - and asked both
 * ways round, as it is for a local and for a parameter.
 */
void SemanticValidator::refuseLoopVariablesNothingReads(const ForStatementNode& loop) {
   const std::vector<std::string> bound = loop.getUnpackedVariables().empty()
                                           ? std::vector<std::string> {loop.getLoopVariableName()}
                                           : loop.getUnpackedVariables();
   for (const std::string& name : bound) {
      if (name.starts_with('_')) {
         if (namesUsed.contains(name)) {
            report_error(loop.getLocation(), "'" + name
                                                + "' says it is there to be ignored, and then the loop reads it: "
                                                  "drop the underscore");
         }
         continue;
      }
      if (!namesUsed.contains(name)) {
         report_error(loop.getLocation(), "'" + name
                                             + "' is the loop variable and nothing in the loop reads it: drop it, "
                                               "or name it '_" + name + "' to say it is there to be ignored");
      }
   }
}

/**
 * @brief Refuses a parameter the function never mentions.
 *
 * **pylint says the same** - W0613 unused-argument - and the generated c++ would not
 * compile either, a parameter nothing reads drawing -Wunused-parameter from a build
 * that treats warnings as errors. A name beginning with an underscore is exempt,
 * because that is how both languages say a parameter is there to be ignored, and such
 * a one is generated '[[maybe_unused]]'.
 */
void SemanticValidator::refuseParametersNothingUses(const FunctionDefNode& function) {
   const ParameterList* const parameters = function.getParameters();
   if (parameters == nullptr) {
      return;
   }
   for (const auto& parameter : parameters->getParameters()) {
      const std::string& name = parameter->getName();
      if (name == "self") {
         continue;
      }
      //asked both ways round for the same reason as a local: the underscore is a claim,
      //and a parameter that says it is ignored and is then used no longer means it
      if (name.starts_with('_')) {
         if (namesUsed.contains(name)) {
            report_error(parameter->getLocation(), "'" + name + "' says it is there to be ignored, and then '"
                                                      + function.getName() + "' uses it: drop the underscore");
         }
         continue;
      }
      if (!namesUsed.contains(name)) {
         //python hands __exit__ its three whether they are read or not
         const std::string remedy
            = function.getName() == "__exit__" ? "python requires it, so rename it '_" : "drop it, or rename it '_";
         report_error(parameter->getLocation(), "'" + name + "' is a parameter of '" + function.getName()
                                                   + "' that nothing in it uses: " + remedy + name
                                                   + "' to say so on purpose");
      }
   }
}

namespace {

   /** Where a path through a body can end, as bits: several may be possible at once. */
   enum PathEnd : unsigned {
      FallsThrough = 1U,
      Leaves = 2U,
      Recurses = 4U,
      Breaks = 8U,
      Continues = 16U
   };

   /** The function a body is asked about, and the first call to itself met in it. */
   struct SelfCall {
      std::string name;
      bool isMethod = false;
      std::optional<yy::location> first;
   };

   bool callsItselfIn(const ExpressionNode* expression, SelfCall& self);

   bool anyCallsItself(const ExpressionList* expressions, SelfCall& self) {
      return expressions != nullptr && std::ranges::any_of(*expressions, [&self](const auto& expression) {
         return callsItselfIn(expression.get(), self);
      });
   }

   /** Whether this is the call itself: by its plain name, or for a method through 'self'. */
   bool isTheCallItself(const CallExpr& call, const SelfCall& self) {
      if (!self.isMethod) {
         const auto* const named = dynamic_cast<const NameExpr*>(call.getExpression());
         return named != nullptr && named->getName() == self.name;
      }
      const auto* const member = dynamic_cast<const MemberAccessExpr*>(call.getExpression());
      const auto* const receiver
         = member == nullptr ? nullptr : dynamic_cast<const NameExpr*>(member->getLeftExpression());
      const auto* const method
         = member == nullptr ? nullptr : dynamic_cast<const NameExpr*>(member->getRightExpression());
      return receiver != nullptr && method != nullptr && receiver->getName() == "self"
          && method->getName() == self.name;
   }

   bool callInvolvesItself(const CallExpr& call, SelfCall& self) {
      if (isTheCallItself(call, self)) {
         if (!self.first.has_value()) {
            self.first = call.getLocation();
         }
         return true;
      }
      if (callsItselfIn(call.getExpression(), self)) {
         return true;
      }
      return call.getArguments() != nullptr
          && std::ranges::any_of(call.getArguments()->getArguments(),
                                 [&self](const auto& argument) { return callsItselfIn(argument.get(), self); });
   }

   /**
    * @brief Whether working this expression out always calls the function itself.
    *
    * The right of an 'and' or an 'or' may never be reached, so it is not looked at, and
    * neither is either branch of a conditional.
    */
   bool callsItselfIn(const ExpressionNode* expression, SelfCall& self) {
      if (const auto* const call = dynamic_cast<const CallExpr*>(expression); call != nullptr) {
         return callInvolvesItself(*call, self);
      }
      if (const auto* const binary = dynamic_cast<const BinaryExpr*>(expression); binary != nullptr) {
         return callsItselfIn(binary->getLeftExpression(), self)
             || (!isBooleanOperation(binary->getOperation()) && callsItselfIn(binary->getRightExpression(), self));
      }
      if (const auto* const unary = dynamic_cast<const UnaryExpr*>(expression); unary != nullptr) {
         return callsItselfIn(unary->getExpression(), self);
      }
      if (const auto* const conditional = dynamic_cast<const ConditionalExpr*>(expression); conditional != nullptr) {
         return callsItselfIn(conditional->getCondition(), self);
      }
      if (const auto* const member = dynamic_cast<const MemberAccessExpr*>(expression); member != nullptr) {
         return callsItselfIn(member->getLeftExpression(), self);
      }
      if (const auto* const positional = dynamic_cast<const PositionalArgument*>(expression); positional != nullptr) {
         return callsItselfIn(positional->getArgument(), self);
      }
      if (const auto* const keyword = dynamic_cast<const KeywordArgument*>(expression); keyword != nullptr) {
         return callsItselfIn(keyword->getExpression(), self);
      }
      if (const auto* const name = dynamic_cast<const NameExpr*>(expression); name != nullptr) {
         return callsItselfIn(name->getSubscript(), self);
      }
      if (const auto* const list = dynamic_cast<const ListExpr*>(expression); list != nullptr) {
         return anyCallsItself(list->getElements(), self);
      }
      if (const auto* const set = dynamic_cast<const SetExpr*>(expression); set != nullptr) {
         return anyCallsItself(set->getElements(), self);
      }
      if (const auto* const tuple = dynamic_cast<const TupleExpr*>(expression); tuple != nullptr) {
         return anyCallsItself(tuple->getElements(), self);
      }
      if (const auto* const dict = dynamic_cast<const DictExpr*>(expression);
          dict != nullptr && dict->getElements() != nullptr) {
         return std::ranges::any_of(*dict->getElements(), [&self](const auto& entry) {
            return callsItselfIn(entry->getKey(), self) || callsItselfIn(entry->getValue(), self);
         });
      }
      if (const auto* const joined = dynamic_cast<const JoinedStringExpr*>(expression);
          joined != nullptr && joined->getMiddleList() != nullptr) {
         return std::ranges::any_of(joined->getMiddleList()->getMiddleNodes(), [&self](const auto& middle) {
            return callsItselfIn(middle->getExpression(), self);
         });
      }
      return false;
   }

   /** Whether a statement of this kind is anywhere in these statements, however deep. */
   template <typename Wanted> bool holdsA(const StatementList* statements) {
      if (statements == nullptr) {
         return false;
      }
      return std::ranges::any_of(statements->getStatements(), [](const auto& statement) {
         if (dynamic_cast<const Wanted*>(statement.get()) != nullptr) {
            return true;
         }
         if (const auto* const conditional = dynamic_cast<const IfStatement*>(statement.get());
             conditional != nullptr) {
            for (const IfStatement* branch = conditional; branch != nullptr; branch = branch->getElseIf()) {
               if (holdsA<Wanted>(branch->getThenStatements()) || holdsA<Wanted>(branch->getElseStatements())) {
                  return true;
               }
            }
            return false;
         }
         if (const auto* const loop = dynamic_cast<const ForStatementNode*>(statement.get()); loop != nullptr) {
            return holdsA<Wanted>(loop->getStatements());
         }
         if (const auto* const loop = dynamic_cast<const WhileStatement*>(statement.get()); loop != nullptr) {
            return holdsA<Wanted>(loop->getStatements());
         }
         if (const auto* const managed = dynamic_cast<const WithStatement*>(statement.get()); managed != nullptr) {
            return holdsA<Wanted>(managed->getStatements());
         }
         const auto* const attempt = dynamic_cast<const TryStatement*>(statement.get());
         return attempt != nullptr && std::ranges::any_of(attempt->getBlocks(), [](const StatementList* block) {
            return holdsA<Wanted>(block);
         });
      });
   }

   unsigned endsOf(const StatementList* statements, SelfCall& self);

   unsigned endsOfIf(const IfStatement& conditional, SelfCall& self) {
      if (callsItselfIn(conditional.getExpression(), self)) {
         return Recurses;
      }
      unsigned ends = endsOf(conditional.getThenStatements(), self);
      if (conditional.getElseIf() != nullptr) {
         ends |= endsOfIf(*conditional.getElseIf(), self);
      } else if (conditional.getElseStatements() != nullptr) {
         ends |= endsOf(conditional.getElseStatements(), self);
      } else {
         ends |= FallsThrough;
      }
      return ends;
   }

   /** A loop may run no times, so what follows it is reached too - unless it never stops. */
   unsigned endsOfLoop(const ExpressionNode* header, const StatementList* body, bool forever, SelfCall& self) {
      if (callsItselfIn(header, self)) {
         return Recurses;
      }
      const unsigned inside = endsOf(body, self);
      unsigned ends = inside & (Leaves | Recurses);
      if ((inside & Breaks) != 0 || !forever) {
         ends |= FallsThrough;
      }
      return ends;
   }

   /**
    * A handler may run in place of the rest of the body, and the finally block after
    * either. The compilers count a handler as reached only where the body raises
    * something itself, so that is when it is a way out here.
    */
   unsigned endsOfTry(const TryStatement& attempt, SelfCall& self) {
      const StatementList* const last
         = attempt.getFinally() == nullptr ? nullptr : attempt.getFinally()->getStatements();
      unsigned ends = endsOf(attempt.getStatements(), self);
      if (holdsA<RaiseStatement>(attempt.getStatements())) {
         const auto& handlers = attempt.getHandlers();
         ends = std::accumulate(handlers.begin(), handlers.end(), ends, [&self](unsigned soFar, const auto& handler) {
            return soFar | endsOf(handler->getStatements(), self);
         });
      }
      if (last == nullptr) {
         return ends;
      }
      const unsigned afterwards = endsOf(last, self);
      return afterwards == Recurses ? Recurses : ends | (afterwards & ~static_cast<unsigned>(FallsThrough));
   }

   unsigned endsOfSimpleStatement(const StatementNode* statement, SelfCall& self) {
      if (const auto* const expressed = dynamic_cast<const ExpressionStatement*>(statement); expressed != nullptr) {
         return callsItselfIn(expressed->getExpression(), self) ? Recurses : FallsThrough;
      }
      if (const auto* const assigned = dynamic_cast<const AssignStatementNode*>(statement); assigned != nullptr) {
         return callsItselfIn(assigned->getRightExpression(), self)
                   || callsItselfIn(assigned->getLeftExpression(), self)
                 ? Recurses
                 : FallsThrough;
      }
      if (const auto* const returned = dynamic_cast<const ReturnStatement*>(statement); returned != nullptr) {
         return callsItselfIn(returned->getExpression(), self) ? Recurses : Leaves;
      }
      if (const auto* const raised = dynamic_cast<const RaiseStatement*>(statement); raised != nullptr) {
         return callsItselfIn(raised->getRaised(), self) ? Recurses : Leaves;
      }
      if (dynamic_cast<const BreakStatement*>(statement) != nullptr) {
         return Breaks;
      }
      if (dynamic_cast<const ContinueStatement*>(statement) != nullptr) {
         return Continues;
      }
      return FallsThrough;
   }

   unsigned endsOfStatement(const StatementNode* statement, SelfCall& self) {
      if (const auto* const conditional = dynamic_cast<const IfStatement*>(statement); conditional != nullptr) {
         return endsOfIf(*conditional, self);
      }
      if (const auto* const loop = dynamic_cast<const ForStatementNode*>(statement); loop != nullptr) {
         return endsOfLoop(loop->getExpression(), loop->getStatements(), false, self);
      }
      if (const auto* const loop = dynamic_cast<const WhileStatement*>(statement); loop != nullptr) {
         const auto* const condition = dynamic_cast<const BoolExpr*>(loop->getExpression());
         return endsOfLoop(loop->getExpression(), loop->getStatements(), condition != nullptr && condition->getValue(),
                           self);
      }
      if (const auto* const managed = dynamic_cast<const WithStatement*>(statement); managed != nullptr) {
         return callsItselfIn(managed->getExpression(), self) ? Recurses : endsOf(managed->getStatements(), self);
      }
      if (const auto* const attempt = dynamic_cast<const TryStatement*>(statement); attempt != nullptr) {
         return endsOfTry(*attempt, self);
      }
      return endsOfSimpleStatement(statement, self);
   }

   /** Where the paths through these statements can end, walked in order. */
   unsigned endsOf(const StatementList* statements, SelfCall& self) {
      unsigned ends = FallsThrough;
      if (statements == nullptr) {
         return ends;
      }
      for (const auto& statement : statements->getStatements()) {
         if ((ends & FallsThrough) == 0) {
            break;
         }
         ends = (ends & ~static_cast<unsigned>(FallsThrough)) | endsOfStatement(statement.get(), self);
      }
      return ends;
   }

}

/**
 * @brief Refuses a function that calls itself on every path through it.
 *
 * `def f(): f()` is a RecursionError in python and *infinite recursion detected* from
 * the c++ compiler, so the generated project does not build at all. A path is followed
 * as the compiler follows it: a call on one branch of an if and not the other leaves a
 * way out, a loop may run no times, and a return or raise before the call ends a path
 * without it. A generator is left alone, calling one running none of its body.
 */
void SemanticValidator::refuseEndlessRecursion(const FunctionDefNode& function) {
   const StatementList* const body = function.getStatements();
   //main calling itself is refused by the rule about calling main at all, which says
   //something more useful about it - so this one stays quiet rather than reporting the
   //same line twice
   if (body == nullptr || function.getName() == "main" || holdsA<YieldStatement>(body)) {
      return;
   }
   SelfCall self {.name = function.getName(), .isMethod = function.isMemberFunction(), .first = std::nullopt};
   if (endsOf(body, self) == Recurses && self.first.has_value()) {
      report_error(*self.first, "infinite recursion detected");
   }
}

/**
 * @brief Refuses a module-level function named after a C library function.
 *
 * Both live in c++'s global scope, and a call that matches the library's parameters
 * better reaches it instead: `remove("a label")` deletes a file.
 */
void SemanticValidator::refuseCLibraryName(const FunctionDefNode& function) {
   if (function.isMemberFunction() || !isCLibraryFunction(function.getName())) {
      return;
   }
   report_error(function.getLocation(), "'" + function.getName()
                                           + "' is also a function in the C library, which a call could reach instead "
                                             "of this one: choose another name");
}

/** Lets the 'super' of a constructor's opening 'super().__init__(...)' through. */
void SemanticValidator::permitBaseInitialiser(const FunctionDefNode& fdn) {
   superOfTheBaseInitialiser = nullptr;
   superWasRefused = false;
   const CallExpr* const initialiser = fdn.getBaseInitialiser();
   if (initialiser == nullptr) {
      return;
   }
   //the base it builds is part of the instance
   selfWasUsed = true;
   const auto* const method = dynamic_cast<const MemberAccessExpr*>(initialiser->getExpression());
   const auto* const super = dynamic_cast<const CallExpr*>(method->getLeftExpression());
   superOfTheBaseInitialiser = dynamic_cast<const NameExpr*>(super->getExpression());
}

/**
 * @brief Refuses a derived class's constructor that does not build its base first.
 *
 * c++ builds a base in the constructor's initializer list, before the body runs, so
 * 'super().__init__(...)' anywhere but first has nowhere to go. Leaving it out is
 * pylint's W0231 super-init-not-called, and in c++ a base whose constructor takes
 * arguments cannot be built without them.
 */
void SemanticValidator::refuseMissingBaseInitialiser(const FunctionDefNode& fdn) {
   const SymbolTable* const declaring
      = fdn.getCurrentSymbolTable() == nullptr ? nullptr : fdn.getCurrentSymbolTable()->getParent();
   const SymbolTable* const base = declaring == nullptr ? nullptr : declaring->getBaseClass();
   const bool derives = declaring != nullptr && !declaring->getBaseClassName().empty();
   const bool missing = fdn.isMemberFunction() && fdn.getName() == "__init__" && derives
                     && fdn.getBaseInitialiser() == nullptr && !superWasRefused;
   superOfTheBaseInitialiser = nullptr;
   //an exception is built from its message, which nothing but its base can hold
   if (missing && (base == nullptr || base->lookupMember("__init__") != nullptr || base->derivesFromException())) {
      report_error(fdn.getLocation(), "__init__ method from base class '" + declaring->getBaseClassName()
                                         + "' is not called first. c++ builds a base before anything else in the "
                                           "constructor, so 'super().__init__(...)' is its first statement");
   }
}

void SemanticValidator::refuseUnannotatedParameters(const FunctionDefNode& fdn) {
   const ParameterList* const parameters = fdn.getParameters();
   if (parameters == nullptr) {
      return;
   }
   bool isFirst = true;
   for (const auto& i : parameters->getParameters()) {
      //'self' names the object a method is already bound to, and carries no
      //annotation in python either
      const bool isSelf = isFirst && fdn.isMemberFunction() && i->getName() == "self";
      isFirst = false;
      if (!isSelf && i->getType().is(BuiltinType::Unknown)) {
         report_error(i->getLocation(),
                      std::string("Missing type hint for parameter '") + i->getName() + "' of '" + fdn.getName() + "'");
      }
      parameterAnnotation = &i->getType();
      validateType(i->getType(), i->getLocation());
      parameterAnnotation = nullptr;
   }
}

void SemanticValidator::visit(const FunctionDefNode* fdn) {
   noteNestedFunctionDeclared(*fdn);
   refusePassInADocumentedBody(*fdn);
   refuseCLibraryName(*fdn);
   refuseTruncatedEscape(fdn->getDocString(), fdn->getLocation());
   //a loop around the def does not lend its break to the body
   const unsigned int enclosingLoopDepth = loopDepth;
   loopDepth = 0;
   const bool enclosingEnter = insideTheEnterMethod;
   insideTheEnterMethod = fdn->getName() == "__enter__";
   const bool enclosingGenerator = std::exchange(insideAGenerator, fdn->getReturnType().is(BuiltinType::Iterator));
   const Type enclosingCallable
      = std::exchange(returnedCallable, fdn->getReturnType().is(BuiltinType::Callable) ? fdn->getReturnType() : Type());
   const bool enclosingYield = std::exchange(sawAYield, false);
   const bool enclosingInsideMain = isInsideMain;
   if (fdn->isMain()) {
      hasProperMainFunction = true;
      isInsideMain = true;
   } else if (fdn->isNested()) {
      //its body is a lambda's, which main's arguments do not reach
      isInsideMain = false;
   }
   if (fdn->isNested()) {
      enterNestedFunction(*fdn);
   }
   SymbolTable* const enclosingTable = current_symbol_table;
   current_symbol_table = fdn->getCurrentSymbolTable();
   //__exit__ becomes a destructor, which takes nothing, so its three exception
   //parameters vanish. python still requires them and mypy --strict still wants them
   //annotated - and 'object' is the honest annotation there - so the annotations are
   //left unchecked rather than being made to name a c++ type they never reach
   const bool isExit = fdn->isMemberFunction() && fdn->getName() == "__exit__";
   if (!isExit) {
      refuseUnannotatedParameters(*fdn);
   }
   const std::vector<std::string> enclosingForbidden = forbiddenNames;
   if (isExit) {
      forbiddenNames.clear();
      bool isFirst = true;
      for (const auto& i : fdn->getParameters()->getParameters()) {
         if (!isFirst) {
            forbiddenNames.push_back(i->getName());
         }
         isFirst = false;
      }
   }
   validateType(fdn->getReturnType(), fdn->getLocation(), BuiltinType::None, true);
   //through the StatementList rather than over it, so the rules that belong to a
   //whole scope - such as where a pass may stand - are actually applied
   validateLifetimeDunder(*fdn);
   const bool enclosingSelfWasUsed = selfWasUsed;
   selfWasUsed = false;
   const std::set<std::string> enclosingNamesUsed = namesUsed;
   namesUsed.clear();
   const bool enclosingBody = std::exchange(walkingAFunctionBody, true);
   std::vector<const StatementList*> enclosingPath = std::exchange(blockPath, {});
   std::map<const Symbol*, DeclaredLocal> enclosingDeclared = std::exchange(localsDeclared, {});
   std::map<const Symbol*, std::vector<std::vector<const StatementList*>>> enclosingRead
      = std::exchange(localsRead, {});
   permitBaseInitialiser(*fdn);
   fdn->getStatements()->accept(this);
   refuseMissingBaseInitialiser(*fdn);
   refuseParametersNothingUses(*fdn);
   refuseEndlessRecursion(*fdn);
   markNamesAssignedMoreThanOnce(*fdn->getStatements());
   refuseScopeThatCanBeReduced();
   walkingAFunctionBody = enclosingBody;
   blockPath = std::move(enclosingPath);
   localsDeclared = std::move(enclosingDeclared);
   localsRead = std::move(enclosingRead);
   //a function that promises a value has to produce one however it is left. c++ says
   //so with -Werror=return-type and **mypy says 'Missing return statement'**, so this
   //is the floor rather than fastidious being strict
   const Type& answers = fdn->getReturnType();
   if (insideAGenerator && !sawAYield) {
      report_error(fdn->getLocation(), "'" + fdn->getName()
                                          + "' is declared '-> Iterator[...]' and never yields. fastidious writes "
                                            "a generator as a coroutine, and only a yield makes it one");
   } else if (!insideAGenerator && !answers.is(BuiltinType::None) && !answers.is(BuiltinType::Unknown)
              && !definitelyReturns(fdn->getStatements())) {
      report_error(fdn->getLocation(), "'" + fdn->getName() + "' is declared '-> " + describe(answers)
                                          + "', so every path through it has to return a value");
   }
   insideAGenerator = enclosingGenerator;
   returnedCallable = enclosingCallable;
   sawAYield = enclosingYield;
   reportUnreadLocals();
   namesUsed = enclosingNamesUsed;
   //a name the nested function reached for is one the enclosing function uses, and
   //reporting it unused would be a second message about the one mistake
   if (!fdn->isNested()) {
      namesReachedFromInside.clear();
   }
   namesUsed.insert(namesReachedFromInside.begin(), namesReachedFromInside.end());
   //a method that never mentions 'self' is a function that happens to live in a class.
   //c++ says so out loud: cppcheck answers 'can be static' for the member function this
   //generates, and tools/pre-commit.sh runs cppcheck over every generated project with
   //--error-exitcode=1 - so accepting this means emitting c++ the gate itself refuses.
   //A dunder is exempt: __init__ becomes a constructor and __exit__ or __del__ the
   //destructor, and none of those can be static whatever it touches
   const bool isMethod = fdn->getCurrentSymbolTable() != nullptr && fdn->getCurrentSymbolTable()->getParent() != nullptr
                      && fdn->getCurrentSymbolTable()->getParent()->isClassScope();
   //cppcheck folds '!selfWasUsed' to always true: it sees the assignment that clears the
   //flag and not the one that sets it, because that one is in visit(MemberAccessExpr),
   //reached through the accept() call between the two. The evidence the value does change
   //is the behaviour - a method that uses 'self' is accepted, where a correct fold would
   //report every method alike. Remove this when cppcheck follows a visitor callback, and
   //check the warning really has gone rather than assuming it has.
   //cppcheck-suppress knownConditionTrueFalse
   if (isMethod && !selfWasUsed && !fdn->isStatic() && !fdn->getName().starts_with("__")) {
      report_error(fdn->getLocation(),
                   "method '" + fdn->getName()
                       + "' never uses 'self', so it is a function rather than a method. Write it with the "
                         "'@staticmethod' decorator, or have it use the instance");
   }
   //what a nested function does with 'self' it does for the method around it
   selfWasUsed = enclosingSelfWasUsed || (fdn->isNested() && selfWasUsed);
   forbiddenNames = enclosingForbidden;
   loopDepth = enclosingLoopDepth;
   insideTheEnterMethod = enclosingEnter;
   isInsideMain = fdn->isNested() && enclosingInsideMain;
   current_symbol_table = enclosingTable;
   if (fdn->isNested()) {
      leaveNestedFunction();
   }
}

void SemanticValidator::enterNestedFunction(const FunctionDefNode& fdn) {
   nestedFunctions.push_back(
      NestedFunction {.scope = fdn.getCurrentSymbolTable(),
                      .symbol = fdn.getCurrentSymbolTable()->getParent()->lookupInThisScope(fdn.getName()),
                      .name = fdn.getName(),
                      .where = fdn.getLocation(),
                      .nonlocals = {}});
   if (fdn.getReturnType().is(BuiltinType::Iterator)) {
      report_error(fdn.getLocation(), "'" + fdn.getName() + "' is a generator, which a nested function cannot "
                                                            "be yet. Declare it outside the function");
   }
}

void SemanticValidator::leaveNestedFunction() {
   //the lambda reads what it captures where it is declared
   for (const std::string& captured : nestedFunctions.back().symbol->getCaptures()) {
      noteLocalRead(current_symbol_table->lookup(captured));
   }
   nestedFunctions.pop_back();
}

/**
 * @brief Has a nested function capture a name of the function it is nested in.
 *
 * The lambda it becomes captures by reference, as python reads such a name when the call
 * is made rather than when the def runs, and every lambda between the use and the name
 * captures it too. A lambda cannot name itself. Assigning the name is refused: python
 * makes it a new local of the nested function, where c++ would see the outer one.
 */
SemanticValidator::FoundOutside SemanticValidator::findFromTheNestedFunctions(const std::string& name) const {
   std::size_t left = 0;
   for (const SymbolTable* scope = current_symbol_table; scope != nullptr; scope = scope->getParent()) {
      if (scope->isClassScope()) {
         continue; //skipped on the way out, as lookup() does
      }
      if (Symbol* const found = scope->lookupInThisScope(name); found != nullptr) {
         return FoundOutside {.symbol = found, .scope = scope, .left = left};
      }
      if (left < nestedFunctions.size() && scope == nestedFunctions[nestedFunctions.size() - 1 - left].scope) {
         ++left;
      }
   }
   return FoundOutside {.left = left};
}

void SemanticValidator::captureNameOfTheEnclosingFunction(const std::string& name, const yy::location& where,
                                                          bool assigning) {
   if (nestedFunctions.empty()) {
      return;
   }
   const FoundOutside found = findFromTheNestedFunctions(name);
   if (found.symbol != nullptr && found.left != 0 && found.scope->getParent() != nullptr) {
      namesReachedFromInside.insert(name);
      refuseOrCapture(*found.symbol, where, assigning,
                      std::span(nestedFunctions).subspan(nestedFunctions.size() - found.left));
   }
}

/** The capture itself, for the nested functions the use is inside of and the name is outside of. */
void SemanticValidator::refuseOrCapture(Symbol& found, const yy::location& where, bool assigning,
                                        std::span<const NestedFunction> capturing) {
   const std::string& name = found.getName();
   if (std::ranges::any_of(capturing, [&found](const auto& nested) { return nested.symbol == &found; })) {
      report_error(where, "'" + name + "' calls itself, which a nested function cannot do yet. "
                                       "Declare it outside the function");
   } else if (assigning && !capturing.back().nonlocals.contains(name)) {
      report_error(where, "'" + name + "' belongs to the function '" + capturing.back().name
                             + "' is nested in, and assigning it there makes a new local in python. Give that one "
                               "another name, or write 'nonlocal "
                             + name + "' to assign the outer one");
   } else {
      if (assigning) {
         //the declaration the function around writes depends on knowing it changes
         found.markAssignedAgain();
      }
      found.markAsCaptured();
      for (const NestedFunction& nested : capturing) {
         nested.symbol->addCapture(name);
      }
   }
}

/**
 * @brief Refuses a nested function named above its def.
 *
 * It is a local, bound when the def runs: python raises UnboundLocalError for a call
 * above it, and the lambda it becomes is not declared there either. mypy's words.
 */
void SemanticValidator::refuseNestedFunctionUsedBeforeItsDef(const NameExpr& ne) {
   const Symbol* const symbol = current_symbol_table->lookup(ne.getName());
   if (symbol == nullptr || !symbol->isNestedFunction()) {
      return;
   }
   const yy::position& used = ne.getLocation().begin;
   const yy::position& defined = symbol->getFirstLocation().begin;
   if (used.line < defined.line || (used.line == defined.line && used.column < defined.column)) {
      report_error(ne.getLocation(), "Name \"" + ne.getName() + "\" is used before definition");
   }
}

/**
 * @brief The shape '__del__' has to have, which is a destructor's.
 *
 * c++ calls a destructor with nothing and has nowhere to put an answer. The parameter
 * half is the sharper one: the destructor branch in codegen writes '~Class()' and never
 * looks at the parameter list, so without this a second parameter is dropped in silence
 * and only a body that uses it fails to build.
 */
void SemanticValidator::validateDelMethod(const FunctionDefNode& fdn) {
   if (!fdn.getReturnType().is(BuiltinType::None)) {
      report_error(fdn.getLocation(), "__del__ has to be '-> None'");
   }
   const ParameterList* const parameters = fdn.getParameters();
   if (parameters == nullptr) {
      return;
   }
   const auto besidesSelf = [](const auto& parameter) { return parameter->getName() != "self"; };
   const auto given = std::ranges::count_if(parameters->getParameters(), besidesSelf);
   if (given > 0) {
      //pylint's own E0302, verbatim, plural and all - python calls __del__ with the
      //object and nothing else, so the restriction is python's rather than c++'s
      report_error(fdn.getLocation(), "The special method '__del__' expects 0 param(s), " + std::to_string(given)
                                         + (given == 1 ? " was given" : " were given"));
   }
}

/**
 * @brief The shape the three lifetime dunders have to have to become c++.
 *
 * __enter__'s body runs in the constructor, which has nothing to return and no scope of
 * its own; __exit__'s and __del__'s run in the destructor, which cannot return anything
 * either and is called with nothing. The restrictions are real, so they are said out
 * loud rather than left to the c++ compiler to phrase in its own terms.
 */
void SemanticValidator::validateLifetimeDunder(const FunctionDefNode& fdn) {
   if (!fdn.isMemberFunction()) {
      return;
   }
   if (fdn.getName() == "__exit__" && !fdn.getReturnType().is(BuiltinType::None)) {
      report_error(fdn.getLocation(), "__exit__ has to be '-> None'");
      return;
   }
   if (fdn.getName() == "__del__") {
      validateDelMethod(fdn);
      return;
   }
   if (fdn.getName() != "__enter__") {
      return;
   }
   for (const auto& statement : fdn.getStatements()->getStatements()) {
      const auto* const returned = dynamic_cast<const ReturnStatement*>(statement.get());
      if (returned == nullptr) {
         continue;
      }
      const auto* const name = dynamic_cast<const NameExpr*>(returned->getExpression());
      if (name == nullptr || name->getName() != "self") {
         report_error(returned->getLocation(),
                      "__enter__ has to return self here, or return nothing. The with variable "
                      "is the object itself, built where the block begins, so there is nowhere "
                      "for a different object to go");
      }
   }
}

void SemanticValidator::visit(const IfStatement* is) {
   //saved rather than forced back to false at the end: forcing it would clear the flag
   //for everything after an ordinary 'if' inside main(), so 'sys.argv' written below
   //one would be wrongly refused as being outside main
   const bool wasInsideMain = isInsideMain;
   if (!hasProperMainFunction && is->isMain()) {
      isInsideMain = true;
   }
   //the condition of the main if is deliberately not walked. IfStatement::isMain()
   //already matched its exact shape - '__name__ == "__main__"', either way round - so
   //there is nothing left to check, and walking it would report '__name__' as a name
   //that was never declared, which is true of it and of no use to anybody
   if (!is->isMain()) {
      refuseSuperfluousParens(is->getExpression(), elifs.contains(is) ? "elif" : "if");
      noteNothingFollows(is->getExpression());
      is->getExpression()->accept(this);
   }
   const StatementList* thenStatements = is->getThenStatements();
   //the main guard is a block written under an 'if' like any other
   refuseBlockWithNoStatement(thenStatements, is->getLocation(), "if");
   current_symbol_table = thenStatements->getSymbolTable();
   const bool wasInsideTheMainGuard = insideTheMainGuard;
   insideTheMainGuard = is->isMain();
   //the main guard's statements become the body of main() in the generated c++, so a
   //name declared here is a local there and is held to what every other local is: the
   //same program is otherwise refused inside a function and accepted in this block
   const std::set<std::string> enclosingNamesUsed = namesUsed;
   if (is->isMain()) {
      namesUsed.clear();
   }
   thenStatements->accept(this);
   if (is->isMain()) {
      markNamesAssignedMoreThanOnce(*thenStatements);
      reportUnreadLocals();
      namesUsed = enclosingNamesUsed;
   }
   insideTheMainGuard = wasInsideTheMainGuard;
   //an elif hangs off the if as another if, and has to be walked like one
   if (is->getElseIf() != nullptr) {
      elifs.insert(is->getElseIf());
      is->getElseIf()->accept(this);
   }
   const StatementList* elseStatements = is->getElseStatements();
   if (elseStatements != nullptr) {
      //reported at the 'if' that owns the else: a StatementList's own location runs to
      //the end of its first line, which would put the range past the end of a line
      refuseBlockWithNoStatement(elseStatements, is->getLocation(), "else");
      current_symbol_table = elseStatements->getSymbolTable();
      elseStatements->accept(this);
   }
   isInsideMain = wasInsideMain;
   current_symbol_table = thenStatements->getSymbolTable()->getParent();
}

void SemanticValidator::visit(const ImportStatement* is) {
   const bool fromTheStandardLibrary = isStandardLibraryModule(is->getModuleName());
   //a name taken out of a stdlib module is written into the generated c++ as it stands,
   //so one fastidious has no rule for is a name c++ never heard of. Asked here rather
   //than where it is used: the import is where the module and the name are both known
   if (fromTheStandardLibrary && !is->getImportedName().empty()
       && !isSupportedModuleName(is->getModuleName(), is->getImportedName())) {
      report_error(is->getLocation(),
                   "fastidious has no c++ meaning for '" + is->getModuleName() + "." + is->getImportedName() + "' yet");
      return;
   }
   if (fromTheStandardLibrary && is->getImportedName().empty()) {
      //'import os' binds the name 'os' and declares no symbol, so this is what lets a
      //later 'os.remove' be told apart from a name nothing ever imported
      importedModules.insert(is->getModuleName());
   }
   if (!fromTheStandardLibrary) {
      const std::filesystem::path filePath = main_file_name.parent_path() / std::string(is->getModuleName() + ".py");
      if (!std::filesystem::exists(filePath)) {
         //python's words, the module being named rather than the file it would be read from
         report_error(is->getLocation(), "No module named '" + is->getModuleName() + "'");
      }
   }
}

void SemanticValidator::visit(const JoinedStringExpr* jse) {
   const FstringMiddleList* ml = jse->getMiddleList();
   if (ml != nullptr) {
      ml->accept(this);
   }
}

/**
 * @brief Refuses a lambda that only hands its parameters on to a function.
 *
 * **pylint says the same** - W0108 unnecessary-lambda. The function is a projection
 * itself, so the key can be it.
 */
void SemanticValidator::refuseUnnecessaryLambda(const LambdaExpr& lambda) {
   const auto* const call = dynamic_cast<const CallExpr*>(lambda.getBody());
   if (call == nullptr || call->getArguments() == nullptr) {
      return;
   }
   const std::vector<std::string>& parameters = lambda.getParameterNames();
   const auto& arguments = call->getArguments()->getArguments();
   if (arguments.size() != parameters.size()) {
      return;
   }
   for (std::size_t i = 0; i < arguments.size(); ++i) {
      const auto* const positional = dynamic_cast<const PositionalArgument*>(arguments[i].get());
      const auto* const name
         = positional == nullptr ? nullptr : dynamic_cast<const NameExpr*>(positional->getArgument());
      if (name == nullptr || name->getName() != parameters[i] || name->getSubscript() != nullptr) {
         return;
      }
   }
   //the function called must not be one of the parameters, nor a method of one
   const auto* const named = dynamic_cast<const NameExpr*>(call->getExpression());
   if (named == nullptr || named->getSubscript() != nullptr || std::ranges::contains(parameters, named->getName())) {
      return;
   }
   report_error(lambda.getLocation(), "Lambda may not be necessary: pass '" + named->getName() + "' itself");
}

/**
 * @brief A lambda, which fastidious takes only as a key so far.
 *
 * The key is called with one element, so it takes one parameter. What it uses of the
 * function around it is captured, as a nested function's is.
 */
void SemanticValidator::visit(const LambdaExpr* le) {
   const auto welcomed = welcomedLambdas.find(le);
   const auto given = lambdasGivenToACallable.find(le);
   if (given != lambdasGivenToACallable.end()) {
      //a wrong number of parameters is TypeInferenceVisitor's, which knows the whole signature
      if (le->getParameterNames().size() == given->second.getArgumentTypes().size()) {
         refuseUnnecessaryLambda(*le);
      }
   } else if (lambdasGivenToAMethod.contains(le)) {
      refuseUnnecessaryLambda(*le);
   } else if (welcomed == welcomedLambdas.end()) {
      if (!lambdasRefusedWhereTheyStand.contains(le)) {
         report_error(le->getLocation(), lambdaWithNothingToTypeIt());
      }
   } else if (le->getParameterNames().size() != 1) {
      report_error(le->getLocation(), "the key of " + welcomed->second
                                         + "() is called with one element, so the lambda takes one parameter");
   } else {
      refuseUnnecessaryLambda(*le);
   }
   for (const std::string& parameter : le->getParameterNames()) {
      refuseHidingAnOuterName(parameter, le->getLocation(), "lambda");
   }
   SymbolTable* const scope = le->getSymbolTable();
   nestedFunctions.push_back(NestedFunction {.scope = scope,
                                             .symbol = scope->lookupInThisScope(LambdaExpr::ownSymbol),
                                             .name = LambdaExpr::ownSymbol,
                                             .where = le->getLocation(),
                                             .nonlocals = {}});
   SymbolTable* const around = std::exchange(current_symbol_table, scope);
   le->getBody()->accept(this);
   current_symbol_table = around;
   leaveNestedFunction();
}

void SemanticValidator::visit(const KeywordArgument* ka) {
   //the value is an ordinary expression; whether a keyword argument may stand here
   //at all is a question about the call, and is answered in visit(CallExpr)
   ka->getExpression()->accept(this);
}
void SemanticValidator::visit(const ListExpr* le) {
   //the elements are walked with nothing declared, so a literal nested inside one is
   //measured against its own elements rather than against the enclosing statement
   const Type declaredHere = declaredForTheLiteral;
   declaredForTheLiteral = Type();
   le->getElements()->accept(this);
   refuseMixedElements(le->getElements(), declaredHere, le->getLocation(), "list");
   if (declaredHere.is(BuiltinType::Unknown)) {
      //nothing was declared, so what the literal holds is the only thing that says so
      validateType(le->getType(), le->getLocation());
   }
   declaredForTheLiteral = declaredHere;
}

/**
 * @brief Refuses an attribute hung off a function reached through a module.
 *
 * `sys.exit` is a function, and python raises AttributeError for an attribute of one.
 * It matters more here than the message suggests: lowering rewrites the inner access
 * into what the function means in c++, so an outer access is left with nothing on its
 * left at all.
 */
void SemanticValidator::refuseAttributeOfAModuleFunction(const MemberAccessExpr& access) {
   const auto* const receiver = dynamic_cast<const MemberAccessExpr*>(access.getLeftExpression());
   const auto* const field = dynamic_cast<const NameExpr*>(access.getRightExpression());
   if (receiver == nullptr || field == nullptr) {
      return;
   }
   const auto* const module = dynamic_cast<const NameExpr*>(receiver->getLeftExpression());
   const auto* const named = dynamic_cast<const NameExpr*>(receiver->getRightExpression());
   if (module == nullptr || named == nullptr || !isSupportedModuleName(module->getName(), named->getName())) {
      return;
   }
   report_error(access.getLocation(), "'" + module->getName() + "." + named->getName()
                                         + "' is a function, so it has no '" + field->getName() + "' to read");
}

/**
 * @brief Refuses a module's function standing anywhere but in front of its arguments.
 *
 * `sys.exit` without brackets is the function itself, which python treats as an
 * ordinary value. Lowering rewrites it into what it means in c++ - inside main, a
 * `return` - so a value position is handed a statement: `std::cout << return;`.
 *
 * The rule about a declared function's name is the same one. A module's function takes
 * a different road, through a member access rather than a plain name, which is why it
 * needs asking separately. `sys.argv` is data and may stand wherever a value may.
 */
void SemanticValidator::refuseModuleFunctionAsAValue(const MemberAccessExpr& access) {
   const auto* const module = dynamic_cast<const NameExpr*>(access.getLeftExpression());
   const auto* const named = dynamic_cast<const NameExpr*>(access.getRightExpression());
   //a function standing where an attribute is read off it is refused by the rule
   //about that, which names the mistake rather than the family it belongs to
   if (module == nullptr || named == nullptr || &access == reachedCalleeBeingWalked
       || &access == reachedReceiverBeingWalked) {
      return;
   }
   if (!isSupportedModuleFunction(module->getName(), named->getName())
       || current_symbol_table->lookup(module->getName()) != nullptr) {
      return;
   }
   report_error(access.getLocation(), "'" + module->getName() + "." + named->getName()
                                         + "' is a function, so it can only be written in front of its "
                                           "arguments, as in '" + module->getName() + "." + named->getName() + "(...)'");
}

/**
 * @brief Refuses a '.' followed by something that is not a name.
 *
 * An attribute is named, so python takes a name after the dot and nothing else -
 * `print('a'. 'b')` is a SyntaxError there. The grammar here takes any primary
 * expression, which is what lets a literal through, and the generated c++ then reads
 * `"a"."b"` and does not compile.
 */
void SemanticValidator::refuseAttributeThatIsNotAName(const MemberAccessExpr& access) {
   const ExpressionNode* const attribute = access.getRightExpression();
   if (attribute == nullptr || dynamic_cast<const NameExpr*>(attribute) != nullptr) {
      return;
   }
   report_error(access.getLocation(), "a '.' is followed by the name of an attribute, and this is "
                                         + describeWithArticle(attribute->getType()));
}

void SemanticValidator::visit(const MemberAccessExpr* mae) {
   refuseAttributeThatIsNotAName(*mae);
   refuseAttributeOfAModuleFunction(*mae);
   refuseModuleFunctionAsAValue(*mae);
   if (dynamic_cast<const NameExpr*>(mae->getLeftExpression()) != nullptr
       && dynamic_cast<const NameExpr*>(mae->getRightExpression()) != nullptr) {
      const std::string firstName(dynamic_cast<const NameExpr*>(mae->getLeftExpression())->getName());
      const std::string lastName(dynamic_cast<const NameExpr*>(mae->getRightExpression())->getName());
      //reaching through a name is reading it, and two of the branches below answer and
      //return before the left side is ever walked
      namesUsedAnywhere.insert(firstName);
      noteMentionInFinally(firstName);
      if (firstName == "self") {
         selfWasUsed = true;
      }
      if (firstName == "sys" && lastName == "argv") {
         if (!isInsideMain) {
            report_error(mae->getLocation(), "sys.argv is only accessible from within the main function");
         }
         return;
      }
      //'import math' declares nothing, the name standing for the module itself, so a
      //name reached through it is recognised by its spelling. Without this it reaches
      //the generated source as 'math.sqrt', which c++ reads as a member of a variable
      //that was never declared
      if (python::builtins::is_builtin_module(firstName) && current_symbol_table->lookup(firstName) == nullptr
          && !isSupportedModuleName(firstName, lastName)) {
         report_error(mae->getLocation(), "fastidious has no c++ meaning for '" + firstName + "." + lastName + "' yet");
         return;
      }
   }
   if (const auto* const field = dynamic_cast<const NameExpr*>(mae->getRightExpression());
       field != nullptr && SymbolTable::isPrivateName(field->getName())) {
      privateAttributesRead.insert(field->getName());
   }
   const NameExpr* const enclosingReceiver = receiverBeingWalked;
   const MemberAccessExpr* const enclosingReached = reachedReceiverBeingWalked;
   receiverBeingWalked = dynamic_cast<const NameExpr*>(mae->getLeftExpression());
   reachedReceiverBeingWalked = dynamic_cast<const MemberAccessExpr*>(mae->getLeftExpression());
   mae->getLeftExpression()->accept(this);
   reachedReceiverBeingWalked = enclosingReached;
   receiverBeingWalked = enclosingReceiver;
   if (const auto* const field = dynamic_cast<const NameExpr*>(mae->getRightExpression());
       field != nullptr && field->getSubscript() != nullptr) {
      field->getSubscript()->accept(this);
   }
   //the right hand side names an attribute of the object on the left, not something in
   //the current scope, so it cannot be checked as a plain name. Whether the class has
   //it is asked in TypeInferenceVisitor, the receiver's type being what names the class
}

/**
 * @brief Refuses a module dunder other than __name__, answering whether it did.
 *
 * python's builtins module carries a handful, and only __name__ has a c++ meaning here -
 * lowering writes the module's name in its place. Nothing in the generated code would
 * declare the others. One that is a function is the builtin-function rule's to report.
 */
bool SemanticValidator::refuseDunderWithNoCppMeaning(const NameExpr& name) {
   const std::string& spelled = name.getName();
   const bool isADunder = spelled.size() > 4 && spelled.starts_with("__") && spelled.ends_with("__");
   if (!isADunder || spelled == "__name__" || !python::builtins::is_builtin_name(spelled)
       || python::builtins::is_builtin_function(spelled) || current_symbol_table->lookup(spelled) != nullptr) {
      return false;
   }
   report_error(name.getLocation(), "fastidious has no c++ meaning for '" + spelled + "' yet");
   return true;
}

namespace {

   /**
    * @brief What to say about a name nothing in scope declares.
    *
    * An attribute is the one case where what the author wants is in plain sight and the
    * spelling is the whole of what is wrong, python not looking in a class body for a
    * bare name. python says the same thing - *Did you mean: 'self.species'?*
    */
   std::string undeclaredNameComplaint(const std::string& name, SymbolTable* const scope) {
      const SymbolTable* const body = scope == nullptr ? nullptr : scope->getClosestClass();
      if (body != nullptr && body->lookupMember(name) != nullptr) {
         return "'" + name + "' is an attribute of '" + body->getName()
              + "' rather than a name in scope here: write 'self." + name + "'";
      }
      return "'" + name + "' has not been declared";
   }

}

/**
 * @brief Refuses a local read on a line above the one that assigns it.
 *
 * python resolves a local by where it is written, so one whose assignment stands below
 * the line reading it holds nothing yet - UnboundLocalError there, used-before-def to
 * mypy and E0601 to pylint - and the generated c++ names a variable it declares later.
 *
 * A function is exempt, being callable above its definition, and so is everything the
 * module declares: python resolves one of those when the function runs rather than
 * where it is written, so a constant may be declared below its reader. A comprehension's
 * element is written before the 'for' that declares what it reads.
 */
void SemanticValidator::refuseReadBeforeAssignment(const NameExpr& name, const Symbol& symbol) {
   const SymbolTable* const declaring = scopeDeclaring(current_symbol_table, name.getName());
   const bool isALocal = declaring != nullptr && declaring->getParent() != nullptr;
   if (isALocal && !symbol.isFunction() && !symbol.isWalkedByAComprehension()
       && symbol.getFirstLocation().begin.line > name.getLocation().begin.line) {
      report_error(name.getLocation(), "'" + name.getName()
                                          + "' is used before it is assigned: move the assignment above the "
                                            "line that reads it");
   }
   //the same name read by the statement that declares it - 'count = count + 1' with
   //nothing above it. Both stand on one line, so only the walk can tell them apart
   if (namesBeingDeclared.contains(name.getName())) {
      report_error(name.getLocation(),
                   "'" + name.getName() + "' is read by the statement that declares it, so it has no value yet");
   }
}

void SemanticValidator::visit(const NameExpr* ne) {
   //'words[at]' reads 'at' as surely as it reads 'words', and the subscript hangs off
   //this node rather than standing beside it. Without this walk a name used only as an
   //index looks unused, and an undeclared one is never reported at all
   if (ne->getSubscript() != nullptr) {
      ne->getSubscript()->accept(this);
   }
   //what a parameter nothing uses is found by: every name the body mentions lands here,
   //the declaration check below having to see them all anyway
   namesUsed.insert(ne->getName());
   namesUsedAnywhere.insert(ne->getName());
   noteMentionInFinally(ne->getName());
   //counted here because this is the one place every read passes through. What it is
   //for is the other half of the question a lowering answers when it takes a name's
   //text: whether anything was left to read it
   noteReadOf(current_symbol_table->lookup(ne->getName()));
   noteLocalRead(current_symbol_table->lookup(ne->getName()));
   captureNameOfTheEnclosingFunction(ne->getName(), ne->getLocation(), false);
   refuseNestedFunctionUsedBeforeItsDef(*ne);
   //no naming convention is enforced from here, and a use is the wrong place for one
   //anyway: a name used ten times would be reported ten times. A class name is already
   //checked where it is declared, by SymbolTable::classNameProblem.
   //
   //TODO(nyllet): refuse a function, parameter or variable that is not snake_case, at
   //the point it is declared. pylint reports C0103 for one, so the floor says refuse it.
   //The matching rule for a constant does NOT follow: pylint asks for UPPER_CASE only
   //where it can infer the value, so a module level name bound to a call is clean to
   //pylint and to fastidious alike, and a blanket rule would refuse it.
   if (std::ranges::find(forbiddenNames, ne->getName()) != forbiddenNames.end()) {
      //an __exit__ that looks at the exception is not a destructor: a destructor
      //cannot see one, and __exit__ runs exactly once, so it cannot be both
      report_error(ne->getLocation(),
                   "'" + ne->getName() + "' is one of __exit__'s exception parameters and cannot be read");
      return;
   }
   //'self' is the instance in python and may stand anywhere a value may. Here it is
   //the dropped first parameter of a member function, written 'this->' and only in
   //front of a member - so a bare one reaches the generated c++ as a name c++ never
   //declared. __enter__'s 'return self' is the exception: lowering drops it, a
   //constructor having nothing to return
   if (ne->getName() == "self" && ne != receiverBeingWalked && !selvesRunOnThroughTheClass.contains(ne)
       && !selvesCopied.contains(ne)) {
      report_error(ne->getLocation(),
                   "'self' is the object itself rather than one of its values: write "
                   "'self.<attribute>' or call a method on it");
      return;
   }
   //a stdlib module's name is exempt from the declaration check only where the module
   //was imported. Exempting every module name instead let 'random(x)' through in a
   //program that imports nothing, and c's random() from <cstdlib> then took the call
   const bool namesAnImportedModule = importedModules.contains(ne->getName());
   if (!refuseDunderWithNoCppMeaning(*ne) && !python::builtins::is_builtin_function(ne->getName())
       && !namesAnImportedModule) {
      const Symbol* sym = current_symbol_table->lookup(ne->getName());
      //python's exceptions that fastidious understands are built where they are raised
      const bool raisesPythonsOwn = ne == pythonsOwnBeingRaised;
      if (sym == nullptr && !python::builtins::is_builtin_name(ne->getName()) && !raisesPythonsOwn) {
         namesReportedUndeclared.insert(ne->getName());
         report_error(ne->getLocation(), undeclaredNameComplaint(ne->getName(), current_symbol_table));
         hasErrors = true;
      }
      if (sym != nullptr) {
         refuseReadBeforeAssignment(*ne, *sym);
      }
      //a function's name standing anywhere but in front of its arguments reaches the
      //generated c++ as the function itself, where 'alias = framed' is a conversion to
      //the return type and 'print(framed)' takes its address. pylint W0143 covers the
      //comparison alone, so the rest is fastidious's own call
      //a name bound by 'from os import getenv' is a function too, and carries the
      //module it came from rather than the marker a declared one gets
      const bool imported = sym != nullptr && isSupportedModuleFunction(sym->getImportedFrom(), ne->getName());
      if (sym != nullptr && (sym->isFunction() || imported) && ne != calleeBeingWalked
          && !namesWelcomedAsValues.contains(ne)) {
         report_error(ne->getLocation(), functionUsedAsAValue(ne->getName()));
      }
      noteClassNamed(ne->getName());
      //a class's name is a type in the generated c++, and a type may stand in front of
      //a call's brackets or before the dot of a class attribute and nowhere else
      if (ne != calleeBeingWalked && ne != receiverBeingWalked
          && current_symbol_table->findClass(ne->getName()) != nullptr) {
         report_error(ne->getLocation(), "'" + ne->getName()
                                            + "' is a class, which fastidious cannot use as a value. Build one: '"
                                            + ne->getName() + "(...)'");
      }
      return;
   }
   //a builtin fastidious cannot write in c++ would otherwise reach the generated source
   //as it stands, where the name means nothing. A program declaring one of its own is a
   //different thing and keeps it, which is what the lookup asks
   const bool supported = isSupportedBuiltin(ne->getName()) && (ne->getName() != "range" || walkingWhatAForWalks);
   const bool answered = answeredAsSuper(*ne);
   if (python::builtins::is_builtin_function(ne->getName()) && !supported && !answered
       && current_symbol_table->lookup(ne->getName()) == nullptr && !unnecessaryStrNames.contains(ne)) {
      report_error(ne->getLocation(),
                   "'" + ne->getName() + "' is a python builtin that fastidious has no c++ meaning for yet");
   }
   //a builtin is a function like any other, and the same holds for it: standing
   //anywhere but in front of its arguments, 'len' reaches the generated c++ as a name
   //c++ never declared. A program that declares one of its own keeps it, which is what
   //the lookup asks
   if (supported && ne != calleeBeingWalked && !namesWelcomedAsValues.contains(ne)
       && current_symbol_table->lookup(ne->getName()) == nullptr) {
      report_error(ne->getLocation(), "'" + ne->getName()
                                         + "' is a python builtin, which fastidious cannot use as a value. Call it: '"
                                         + ne->getName() + "(...)'");
   }
}

void SemanticValidator::visit([[maybe_unused]] const NoneExpr* node) {
   //a None on its own is fine. Where it may stand is the restriction, and that is
   //checked by whoever owns it - see visit(AssignStatementNode)
}
void SemanticValidator::visit(const NumberExpr*) {
   //nothing much to do?
}

void SemanticValidator::visit(const BreakStatement* bs) {
   requireEnclosingLoop(bs->getLocation(), "break");
}

void SemanticValidator::visit(const ContinueStatement* cs) {
   requireEnclosingLoop(cs->getLocation(), "continue");
}

/**
 * break and continue both need a loop to act on, and neither can see one through a
 * function boundary - which is why this counts loops rather than looking at the
 * block it is written in.
 */
void SemanticValidator::requireEnclosingLoop(const yy::location& loc, const std::string& keyword) {
   if (loopDepth == 0 && insideFinally) {
      report_error(loc, keyword
                           + " statement in finally block may swallow exception, and fastidious runs a finally "
                             "block from a destructor, which cannot leave the loop around it");
   } else if (loopDepth == 0) {
      report_error(loc, keyword + " can only be written inside a for or a while loop");
   }
}

namespace {

   bool isAbove(const yy::position& first, const yy::position& second) {
      return first.line < second.line || (first.line == second.line && first.column < second.column);
   }

   /** Whether a function, rather than the module, binds the name somewhere around the scope. */
   bool aFunctionBinds(const SymbolTable* scope, const std::string& name) {
      for (; scope != nullptr && scope->getParent() != nullptr; scope = scope->getParent()) {
         if (!scope->isClassScope() && scope->lookupInThisScope(name) != nullptr) {
            return true;
         }
      }
      return false;
   }

}

/**
 * @brief Lets a nested function assign the names it declares nonlocal.
 *
 * The lambda already captures them by reference, so what is left is refusing what python
 * refuses. A refused name is not reported again as one left unread or assigned.
 */
void SemanticValidator::visit(const NonlocalStatement* statement) {
   for (const std::string& name : statement->getNames()) {
      const std::string problem = nonlocalProblem(name, statement->getLocation());
      if (!problem.empty()) {
         report_error(statement->getLocation(), problem);
         namesUsed.insert(name);
         namesReachedFromInside.insert(name);
      }
      if (!nestedFunctions.empty()) {
         nestedFunctions.back().nonlocals.insert(name);
      }
   }
}

/**
 * @brief What is wrong with declaring the name nonlocal here, or nothing.
 *
 * python's own words, and one of fastidious's: a name the function around binds only
 * below the def is one c++ cannot capture.
 */
std::string SemanticValidator::nonlocalProblem(const std::string& name, const yy::location& where) const {
   const FoundOutside found = findFromTheNestedFunctions(name);
   const bool boundByAFunction = found.symbol != nullptr && found.scope->getParent() != nullptr;
   const std::string below = nestedFunctions.empty() ? "" : "'" + name + "' is declared below the nested function '";
   if (boundByAFunction && (found.left == 0 || nestedFunctions.empty())) {
      if (found.symbol->isParameter()) {
         return "name '" + name + "' is parameter and nonlocal";
      }
      if (isAbove(found.symbol->getFirstLocation().begin, where.begin)) {
         return "name '" + name + "' is assigned to before nonlocal declaration";
      }
      if (!nestedFunctions.empty() && aFunctionBinds(nestedFunctions.back().scope->getParent(), name)) {
         return below + nestedFunctions.back().name
              + "', and c++ can only capture a name declared above it. Declare it first";
      }
      return "no binding for nonlocal '" + name + "' found";
   }
   if (!boundByAFunction || nestedFunctions.empty()) {
      return "no binding for nonlocal '" + name + "' found";
   }
   if (namesUsed.contains(name)) {
      return "name '" + name + "' is used prior to nonlocal declaration";
   }
   const NestedFunction& outermost = nestedFunctions[nestedFunctions.size() - found.left];
   if (!isAbove(found.symbol->getFirstLocation().begin, outermost.where.begin)) {
      return below + outermost.name + "', and c++ can only capture a name declared above it. Declare it first";
   }
   return "";
}

void SemanticValidator::visit([[maybe_unused]] const PassStatement* node) {
   //validated in the StatementList instead
}

void SemanticValidator::visit(const PositionalArgument* parg) {
   parg->getArgument()->accept(this);
}

void SemanticValidator::visit(const ReturnStatement* rs) {
   for (auto& i : returnsAFinallyFollows) {
      i.push_back(rs);
   }
   if (insideFinally) {
      report_error(rs->getLocation(),
                   "return statement in finally block may swallow exception, and fastidious runs "
                   "a finally block from a destructor, which cannot return from the function");
   }
   const ExpressionNode* en = rs->getExpression();
   if (en == nullptr) {
      return;
   }
   refuseSuperfluousParens(en, "return");
   noteNothingFollows(en);
   if (insideAGenerator) {
      report_error(rs->getLocation(),
                   "No return value expected: a generator ends with a bare 'return', and the "
                   "value python would hand to StopIteration has no c++ counterpart");
   }
   //'return self' is what nearly every __enter__ ends with, and lowering drops it: a
   //constructor has nothing to return, the object being self. It is the ONE bare
   //'self' that means something here, so it is let past rather than walked - anywhere
   //else in __enter__ a bare one is as untranslatable as it is in any other method
   const auto* const named = dynamic_cast<const NameExpr*>(en);
   if (insideTheEnterMethod && named != nullptr && named->getName() == "self") {
      return;
   }
   if (returnedCallable.is(BuiltinType::Callable)) {
      welcomeReturnedFunction(*en);
   }
   en->accept(this);
}

/**
 * @brief Lets a function or a lambda be returned where a Callable is, keeping copies of what it uses.
 *
 * It outlives the function around it, whose locals a reference would outlive too.
 */
void SemanticValidator::welcomeReturnedFunction(const ExpressionNode& returned) {
   if (const auto* const lambda = dynamic_cast<const LambdaExpr*>(&returned)) {
      lambdasGivenToACallable.emplace(&returned, returnedCallable);
      if (Symbol* const own = lambda->getSymbolTable()->lookupInThisScope(LambdaExpr::ownSymbol)) {
         own->markAsOutlivingItsFunction();
      }
      return;
   }
   const auto* const named = dynamic_cast<const NameExpr*>(&returned);
   Symbol* const symbol = named == nullptr ? nullptr : current_symbol_table->lookup(named->getName());
   if (symbol == nullptr || named->getSubscript() != nullptr) {
      return;
   }
   if (symbol->isFunction()) {
      namesWelcomedAsValues.insert(&returned);
      symbol->markAsOutlivingItsFunction();
   } else if (symbol->isParameter() && symbol->getType().is(BuiltinType::Callable)) {
      report_error(returned.getLocation(), "'" + named->getName()
                                              + "' refers to what the caller passed, which may end with the call, "
                                                "so it cannot be returned");
   }
}

void SemanticValidator::visit(const AssertStatement* as) {
   const ExpressionNode* const message = as->getMessage();
   if (message == nullptr) {
      refuseSuperfluousParens(as->getCondition(), "assert");
      noteNothingFollows(as->getCondition());
   }
   as->getCondition()->accept(this);
   if (message == nullptr) {
      return;
   }
   if (dynamic_cast<const StringExpr*>(message) == nullptr) {
      report_error(message->getLocation(),
                   "the message of an assert is written into the c++ as it stands, so it "
                   "has to be a string literal");
      return;
   }
   message->accept(this);
}

void SemanticValidator::visit(const YieldStatement* ys) {
   sawAYield = true;
   if (!insideAGenerator) {
      report_error(ys->getLocation(),
                   "The return type of a generator function should be 'Iterator[...]': a "
                   "function that yields has to say what it yields");
   } else if (insideFinally) {
      report_error(ys->getLocation(),
                   "'yield' in a finally block: fastidious runs one from a destructor, "
                   "which cannot hand a value to the caller");
   } else if (handlerDepth > 0) {
      report_error(ys->getLocation(),
                   "'yield' in an except block: c++ cannot suspend a coroutine while it "
                   "is handling an exception. Yield after the try statement instead");
   }
   ys->getExpression()->accept(this);
}

void SemanticValidator::visit(const SetExpr* se) {
   //the elements are walked with nothing declared, so a literal nested inside one is
   //measured against its own elements rather than against the enclosing statement
   const Type declaredHere = declaredForTheLiteral;
   declaredForTheLiteral = Type();
   if (se->getElements() != nullptr) {
      se->getElements()->accept(this);
   }
   refuseMixedElements(se->getElements(), declaredHere, se->getLocation(), "set");
   if (declaredHere.is(BuiltinType::Unknown)) {
      //nothing was declared, so what the literal holds is the only thing that says so
      validateType(se->getType(), se->getLocation());
   }
   declaredForTheLiteral = declaredHere;
}

namespace {

   /**
    * @brief How many statements of a block python would count, which a comment is not.
    *
    * fastidious reads a comment as a statement - it is carried into the generated c++,
    * it is indented with the block it belongs to, and it may stand between statements.
    * python throws comments away before it ever counts anything, so a block holding
    * nothing else is empty to python and an IndentationError.
    */
   std::size_t realStatementsIn(const StatementList* statements) {
      if (statements == nullptr) {
         return 0;
      }
      return static_cast<std::size_t>(std::ranges::count_if(statements->getStatements(), [](const auto& statement) {
         return dynamic_cast<const CommentNode*>(statement.get()) == nullptr;
      }));
   }

}

/**
 * @brief Refuses a block that holds no statement python would count.
 *
 * python wants something indented under an `if`, a `for`, a `while`, an `else` or a
 * `with`, and a comment is not it. A function or a class is a different matter: its
 * docstring is a statement to python, so a body holding only that is complete.
 *
 * The wording is python's, and the advice is the one python's own tutorial gives.
 */
void SemanticValidator::refuseBlockWithNoStatement(const StatementList* body, const yy::location& where,
                                                   const std::string& opener) {
   if (realStatementsIn(body) != 0) {
      return;
   }
   report_error(
      where, "expected an indented block after '" + opener + "': write 'pass' where the block is meant to do nothing");
}

/**
 * @brief Refuses a pass in a function body that already holds a docstring.
 *
 * A pass stands in for a block that would otherwise be empty, and a documented body
 * never is - so the pass stands in for nothing. pylint says the same, W0107.
 *
 * A body with no docstring is a different matter and is left alone: a private method
 * is not required to carry one, and there the pass is all that keeps the body from
 * being empty.
 */
void SemanticValidator::refusePassInADocumentedBody(const FunctionDefNode& function) {
   const StatementList* const body = function.getStatements();
   if (body == nullptr || function.getDocString().empty() || body->getStatements().size() != 1) {
      return;
   }
   const auto& only = body->getStatements().front();
   if (dynamic_cast<const PassStatement*>(only.get()) == nullptr) {
      return;
   }
   report_error(only->getLocation(), "this pass is unnecessary: the docstring above it already fills the body");
}

void SemanticValidator::visit(const StatementList* sl) {
   //a pass stands in for a block that would otherwise be empty, so one in a block
   //holding anything else could be removed. Each of them is reported rather than the
   //first or the last: two passes are two statements that do nothing, which is what
   //pylint says about them as well
   //a comment does not make a block non-empty, so it does not make a pass unnecessary
   //either - which is the same question asked the other way round
   const bool alone = realStatementsIn(sl) == 1;
   blockPath.push_back(sl);
   //a block's own names are read in it or in the blocks nested inside it, and nowhere
   //else: one written here and read after the block has ended is already refused for
   //escaping. So the uses are gathered afresh and handed back to the enclosing block
   //afterwards, a name reached from in here having been used out there as well
   const std::set<std::string> enclosingNamesUsed = namesUsed;
   namesUsed.clear();
   std::pair<std::string, std::string> alreadyLeft;
   bool saidSo = false;
   for (const auto& i : sl->getStatements()) {
      if (!alone && dynamic_cast<const PassStatement*>(i.get()) != nullptr) {
         report_error(i->getLocation(),
                      "this pass is unnecessary: a pass stands in for an empty block, "
                      "and this block has other statements");
      }
      //**pylint says the same** - W0101 unreachable - and the first one is enough:
      //everything below it is out of reach for the one reason. A comment is exempt,
      //being what a reader rather than the program is meant to reach, and a pass has
      //the rule above to answer for it
      if (!alreadyLeft.first.empty() && !saidSo && dynamic_cast<const CommentNode*>(i.get()) == nullptr
          && dynamic_cast<const PassStatement*>(i.get()) == nullptr) {
         report_error(i->getLocation(), "nothing can reach this statement: the '" + alreadyLeft.first
                                           + "' above it leaves the " + alreadyLeft.second);
         saidSo = true;
      }
      i->accept(this);
      if (alreadyLeft.first.empty()) {
         alreadyLeft = whatIsLeftBy(i.get());
      }
   }
   refuseLocalsNothingReads(*sl);
   namesUsed.insert(enclosingNamesUsed.begin(), enclosingNamesUsed.end());
   blockPath.pop_back();
}

namespace {

   /** python's complaint about an escape it does not know, and what to write instead. */
   std::string unknownEscapeComplaint(char escaped) {
      return std::string("unknown escape sequence '\\") + escaped + "': write '\\\\" + escaped
           + "' to mean a backslash";
   }

   /**
    * @brief Whether the text ends in a backslash that escapes whatever comes next.
    *
    * An f-string's literal text stops at the '{' of a placeholder, so a backslash at the
    * very end of one escapes a character held by the next token. The scan below cannot
    * see it: it asks what FOLLOWS a backslash, and here that is in a piece of its own.
    *
    * An even run escapes itself and means a backslash, which is what python reads too.
    */
   bool endsInALooseBackslash(std::string_view text) {
      std::size_t trailing = 0;
      while (trailing < text.size() && text[text.size() - 1 - trailing] == '\\') {
         ++trailing;
      }
      return trailing % 2 == 1;
   }

   /**
    * The first character python would refuse after a backslash, if the text holds one.
    *
    * python takes `\\n`, `\\t`, a doubled backslash, either quote, `\\a\\b\\f\\r\\v`, an octal
    * digit, `\\x`, and `\\N`, `\\u`, `\\U`; anything else draws a SyntaxWarning saying it will
    * stop working. c++ reads every one of those the same way, so what is left over is
    * exactly the set python is warning about - and c++ either refuses it or, for `\\?` and
    * `\\e`, reads it as something else entirely.
    *
    * The backslashes are doubled above because doxygen claims several single letters as
    * commands of its own, and clang checks what a doc comment says.
    */
   std::optional<char> escapePythonWouldRefuse(std::string_view text) {
      constexpr std::string_view known = R"(\'"abfnrtv01234567xNuU)";
      for (std::size_t at = 0; at + 1 < text.size(); ++at) {
         if (text[at] != '\\') {
            continue;
         }
         if (known.find(text[at + 1]) == std::string_view::npos) {
            return text[at + 1];
         }
         ++at;   //an escaped character cannot begin an escape of its own
      }
      return std::nullopt;
   }

   /**
    * The escape python would call truncated or malformed, if the text holds one.
    *
    * `\\x` wants two hex digits after it, `\\u` four and `\\U` eight, and `\\N` wants a name in
    * braces. python refuses the file outright when one of them is short. c++ reads as many
    * hex digits as it finds, so the same literal is different text in the two languages -
    * and for `\\x` it is worse than that, c++ reading an unbounded run of them.
    *
    * The wording follows python's, which names the shape it wanted.
    */
   std::optional<std::string> truncatedEscape(std::string_view text) {
      for (std::size_t at = 0; at + 1 < text.size(); ++at) {
         if (text[at] != '\\') {
            continue;
         }
         const char letter = text[at + 1];
         if (letter == 'N' && (at + 2 >= text.size() || text[at + 2] != '{')) {
            return R"(malformed \N character escape: it names a character, as in '\N{BULLET}')";
         }
         const std::size_t wanted = letter == 'x' ? 2 : (letter == 'u' ? 4 : (letter == 'U' ? 8 : 0));
         if (wanted != 0) {
            std::size_t digits = 0;
            while (digits < wanted && at + 2 + digits < text.size()
                   && std::isxdigit(static_cast<unsigned char>(text[at + 2 + digits])) != 0) {
               ++digits;
            }
            if (digits < wanted) {
               return std::string("truncated \\") + letter + std::string(wanted, 'X')
                    + " escape: " + std::to_string(wanted) + " hex digits must follow";
            }
         }
         ++at;   //an escaped character cannot begin an escape of its own
      }
      return std::nullopt;
   }

   /** Whether the text holds '\\0' spelling a NUL, rather than '\\07' spelling a bell. */
   bool holdsOctalNul(std::string_view text) {
      for (std::size_t at = text.find("\\0"); at != std::string_view::npos; at = text.find("\\0", at + 2)) {
         std::size_t after = at + 2;
         while (after < text.size() && text[after] == '0') {
            ++after;
         }
         //'\\0', '\\00' and '\\000' are all a NUL; '\\012' is an octal escape of its own
         if (after >= text.size() || text[after] < '1' || text[after] > '7') {
            return true;
         }
      }
      return false;
   }

}

/**
 * Refuses an escape sequence python does not know, in a string or an f-string alike.
 *
 * Reported from both, because the text of an f-string reaches the generated c++ by its
 * own route - a rule written for one of them would leave the other saying something
 * else entirely, which is how `\?` came to mean a question mark on one side and a
 * backslash and a question mark on the other.
 */
bool SemanticValidator::refuseUnknownEscape(const std::string& text, const yy::location& where) {
   const std::optional<char> refused = escapePythonWouldRefuse(text);
   if (!refused.has_value()) {
      return false;
   }
   report_error(where, unknownEscapeComplaint(*refused));
   return true;
}

/**
 * Refuses an escape python reads as truncated, in a string or an f-string alike.
 *
 * Reported from both for the same reason the unknown-escape rule is: the text of an
 * f-string reaches the generated c++ by its own route.
 */
bool SemanticValidator::refuseTruncatedEscape(const std::string& text, const yy::location& where) {
   const std::optional<std::string> refused = truncatedEscape(text);
   if (!refused.has_value()) {
      return false;
   }
   report_error(where, *refused);
   return true;
}

/**
 * Refuses a backslash standing at the end of an f-string's literal text.
 *
 * What it escapes is the '{' of the placeholder after it, which python reads as the
 * unknown escape '\{' and warns will stop working. The generated c++ is worse than
 * merely different: the backslash escapes the literal's own closing quote, so the
 * source does not compile.
 */
void SemanticValidator::refuseLooseBackslash(const std::string& text, const yy::location& where) {
   if (endsInALooseBackslash(text)) {
      report_error(where, unknownEscapeComplaint('{'));
   }
}

void SemanticValidator::visit(const StringExpr* node) {
   //python counts characters and keeps going past a NUL; c++ writes the literal into a
   //'const char[]', where a NUL is where the string ends. So 'a\\0b' is three characters
   //in python and one in the generated program - a silent wrong answer rather than a
   //file that will not compile, which is the worse of the two
   const std::string& text = node->getString();
   if (refuseUnknownEscape(text, node->getLocation()) || refuseTruncatedEscape(text, node->getLocation())) {
      return;
   }
   if (text.find("\\x00") == std::string::npos && !holdsOctalNul(text)) {
      return;
   }
   report_error(node->getLocation(), "a string cannot hold a null character");
}

void SemanticValidator::visit(const TupleExpr* te) {
   te->getElements()->accept(this);
}

namespace {

   /** A comparison with an opposite of its own as it is written, empty for any other operation. */
   std::string spelledComparison(BinaryOperation operation) {
      switch (operation) {
         case BinaryOperation::EqEqual:
            return "==";
         case BinaryOperation::NotEqual:
            return "!=";
         case BinaryOperation::Less:
            return "<";
         case BinaryOperation::LessEqual:
            return "<=";
         case BinaryOperation::Greater:
            return ">";
         case BinaryOperation::GreaterEqual:
            return ">=";
         case BinaryOperation::In:
            return "in";
         case BinaryOperation::NotIn:
            return "not in";
         default:
            return {};
      }
   }

   /** The comparison that says what 'not' in front of this one says, empty where there is none. */
   std::string oppositeOf(BinaryOperation operation) {
      switch (operation) {
         case BinaryOperation::EqEqual:
            return "!=";
         case BinaryOperation::NotEqual:
            return "==";
         case BinaryOperation::Less:
            return ">=";
         case BinaryOperation::LessEqual:
            return ">";
         case BinaryOperation::Greater:
            return "<=";
         case BinaryOperation::GreaterEqual:
            return "<";
         case BinaryOperation::In:
            return "not in";
         case BinaryOperation::NotIn:
            return "in";
         default:
            return {};
      }
   }

}

void SemanticValidator::visit(const SliceExpr* se) {
   se->getContainer()->accept(this);
   for (const ExpressionNode* const part : {se->getStart(), se->getStop(), se->getStep()}) {
      if (part != nullptr) {
         part->accept(this);
      }
   }
}

void SemanticValidator::visit(const SubscriptExpr* se) {
   se->getContainer()->accept(this);
   se->getIndex()->accept(this);
}

/**
 * @brief Refuses 'not' in front of a comparison that has an opposite of its own.
 *
 * pylint says C0117 unnecessary-negation wherever it can tell what the operands are,
 * and fastidious always can.
 */
void SemanticValidator::visit(const UnaryExpr* ue) {
   if (ue->getOperation() == UnaryOperation::Not && (ue->isBracketed() || nothingFollows.contains(ue))) {
      refuseSuperfluousParens(ue->getExpression(), "not");
   }
   const auto* const compared = dynamic_cast<const BinaryExpr*>(ue->getExpression());
   if (ue->getOperation() == UnaryOperation::Not && compared != nullptr) {
      const std::string spelled = spelledComparison(compared->getOperation());
      if (!spelled.empty()) {
         report_error(ue->getLocation(), "Consider changing \"not ... " + spelled + " ...\" to \"... "
                                            + oppositeOf(compared->getOperation()) + " ...\"");
      }
   }
   ue->getExpression()->accept(this);
}

namespace {

   /**
    * @brief Every class an exception of this name is caught as, itself first.
    *
    * Empty for a name that is neither an exception class of the program nor one of
    * python's that fastidious understands.
    */
   std::vector<std::string> exceptionAncestry(const std::string& name, const SymbolTable& scope) {
      std::vector<std::string> chain;
      const SymbolTable* body = scope.findClass(name);
      std::string root = name;
      if (body != nullptr) {
         if (!body->derivesFromException()) {
            return chain;
         }
         root = body->rootBaseName();
         for (; body != nullptr; body = body->getBaseClass()) {
            chain.push_back(body->getName());
         }
      } else if (!python_exceptions::isUnderstood(name)) {
         return chain;
      }
      chain.push_back(root);
      if (root != "Exception") {
         chain.emplace_back("Exception");
      }
      return chain;
   }

}

/**
 * @brief Refuses what fastidious cannot throw: anything but an exception built where it is raised.
 *
 * c++ throws a copy of what it is given, so raising a name would throw a copy of the
 * object rather than the object itself, and one caught as its base would be cut down
 * to it. Built on the spot there is nothing to copy. A bare 'raise' throws again what
 * a handler caught, which is the one thing it can mean.
 */
void SemanticValidator::visit(const RaiseStatement* rs) {
   if (insideFinally) {
      report_error(rs->getLocation(),
                   "fastidious runs a finally block from a destructor, and an exception raised "
                   "out of one ends the program");
      return;
   }
   if (rs->getRaised() == nullptr) {
      if (handlerDepth == 0) {
         report_error(rs->getLocation(),
                      "The raise statement is not inside an except clause, so there is no "
                      "exception to raise again");
      }
      return;
   }
   //python builds an object of a class raised by name, with no message to carry
   if (const auto* const bare = dynamic_cast<const NameExpr*>(rs->getRaised());
       bare != nullptr && !exceptionAncestry(bare->getName(), *current_symbol_table).empty()) {
      report_error(rs->getLocation(), "'" + bare->getName() + "' is raised without being built. fastidious builds "
                                         "it where it is raised, with its message, as in '" + bare->getName()
                                         + "(\"...\")'");
      return;
   }
   const auto* const built = dynamic_cast<const CallExpr*>(rs->getRaised());
   const auto* const named = built == nullptr ? nullptr : dynamic_cast<const NameExpr*>(built->getExpression());
   const bool pythonsOwn = named != nullptr && python::builtins::is_builtin_exception(named->getName())
                        && current_symbol_table->lookup(named->getName()) == nullptr;
   if (!pythonsOwn || python_exceptions::isUnderstood(named->getName())) {
      pythonsOwnBeingRaised = pythonsOwn ? named : nullptr;
      rs->getRaised()->accept(this);
      pythonsOwnBeingRaised = nullptr;
   }
   if (named != nullptr && !exceptionAncestry(named->getName(), *current_symbol_table).empty()) {
      return;
   }
   if (pythonsOwn) {
      report_error(rs->getLocation(), "'" + named->getName()
                                         + "' is one of python's own exceptions that fastidious does not understand "
                                           "yet. Raise Exception, ValueError or IndexError, or a class derived from "
                                           "one of them");
      return;
   }
   if (named != nullptr && current_symbol_table->findClass(named->getName()) != nullptr) {
      report_error(rs->getLocation(),
                   "'" + named->getName() + "' does not derive from Exception, so it cannot be raised");
      return;
   }
   report_error(rs->getLocation(),
                "fastidious raises an exception built where it is raised, of a class derived "
                "from Exception, as in 'raise CustomError(...)'");
}

/**
 * @brief Refuses a handler that catches nothing an exception could reach it with.
 *
 * c++ tries the handlers in the order written, as python does, so one for a class
 * derived from what an earlier one catches is never reached - which gcc warns about,
 * and the generated build makes that an error. pylint says E0701 bad-except-order.
 */
void SemanticValidator::refuseUnreachableHandlers(const TryStatement& ts) {
   std::vector<std::string> caughtAbove;
   for (const auto& handler : ts.getHandlers()) {
      const std::vector<std::string> ancestry = exceptionAncestry(handler->getClassName(), *current_symbol_table);
      const auto earlier = std::ranges::find_first_of(ancestry, caughtAbove);
      if (earlier != ancestry.end()) {
         report_error(handler->getLocation(), "Bad except clauses order ('" + *earlier + "' is caught above '"
                                                 + handler->getClassName() + "', so this handler is never reached)");
      }
      caughtAbove.push_back(handler->getClassName());
   }
}

/**
 * @brief Refuses 'except Exception' that keeps what it caught.
 *
 * It catches whatever the program throws, the failures nobody expected included, and
 * a handler that does not raise it again hides them. pylint says W0718
 * broad-exception-caught, and is content where the handler raises again.
 */
void SemanticValidator::refuseBroadHandler(const ExceptClause& handler) {
   if (handler.getClassName() != "Exception" || current_symbol_table->findClass("Exception") != nullptr) {
      return;
   }
   const auto& statements = handler.getStatements()->getStatements();
   if (std::ranges::any_of(statements, [](const auto& statement) {
      return dynamic_cast<const RaiseStatement*>(statement.get()) != nullptr;
   })) {
      return;
   }
   report_error(handler.getLocation(),
                "Catching too general exception Exception: it catches whatever the program "
                "throws, the failures nobody expected included. Catch what is expected here, "
                "or raise it again");
}

/**
 * @brief Walks a try statement, each handler in a scope of its own.
 *
 * What a handler catches has to be an exception - a class derived from one of python's
 * that fastidious understands, or one of those - which c++ catches by reference.
 */
void SemanticValidator::visit(const TryStatement* ts) {
   if (ts->getFinally() != nullptr) {
      returnsAFinallyFollows.emplace_back();
   }
   refuseBlockWithNoStatement(ts->getStatements(), ts->getLocation(), "try");
   SymbolTable* const enclosing = current_symbol_table;   //see visit(ForStatementNode)
   current_symbol_table = ts->getStatements()->getSymbolTable();
   ts->getStatements()->accept(this);
   current_symbol_table = enclosing;
   refuseUnreachableHandlers(*ts);
   for (const auto& handler : ts->getHandlers()) {
      const std::string& caught = handler->getClassName();
      if (exceptionAncestry(caught, *current_symbol_table).empty()) {
         report_error(handler->getLocation(),
                      python::builtins::is_builtin_exception(caught)
                         ? "'" + caught + "' is one of python's own exceptions that fastidious does not understand yet"
                         : "'" + caught + "' is not a class derived from Exception that this program declares, so "
                                          "there is nothing of it to catch");
      } else {
         noteClassNamed(caught);
      }
      refuseBroadHandler(*handler);
      refuseBlockWithNoStatement(handler->getStatements(), handler->getLocation(), "except");
      current_symbol_table = handler->getStatements()->getSymbolTable();
      ++handlerDepth;
      handler->getStatements()->accept(this);
      --handlerDepth;
      current_symbol_table = enclosing;
   }
   if (ts->getFinally() != nullptr) {
      const std::vector<const ReturnStatement*> returns = std::move(returnsAFinallyFollows.back());
      returnsAFinallyFollows.pop_back();
      visitFinally(*ts->getFinally(), returns);
   }
}

/**
 * @brief Walks a finally block, which leaves only by reaching its end.
 *
 * It becomes the action of a guard's destructor, which returns nothing to the
 * function, leaves no loop around it, and ends the program by throwing.
 */
void SemanticValidator::visitFinally(const FinallyClause& cleanup, const std::vector<const ReturnStatement*>& returns) {
   refuseBlockWithNoStatement(cleanup.getStatements(), cleanup.getLocation(), "finally");
   SymbolTable* const enclosing = current_symbol_table;
   current_symbol_table = cleanup.getStatements()->getSymbolTable();
   const unsigned int enclosingLoopDepth = std::exchange(loopDepth, 0);
   const bool enclosingFinally = std::exchange(insideFinally, true);
   std::set<std::string> enclosingMentions = std::exchange(namesAFinallyMentions, {});
   cleanup.getStatements()->accept(this);
   refuseReturnedObjectTheFinallyUses(returns);
   namesAFinallyMentions.merge(enclosingMentions);
   insideFinally = enclosingFinally;
   loopDepth = enclosingLoopDepth;
   current_symbol_table = enclosing;
}

void SemanticValidator::noteMentionInFinally(const std::string& name) {
   if (insideFinally) {
      namesAFinallyMentions.insert(name);
   }
}

/** The left of an assignment is never walked, so a name it binds is noted here. */
void SemanticValidator::noteTargetInFinally(const ExpressionNode* target) {
   if (const auto* const named = dynamic_cast<const NameExpr*>(target); named != nullptr) {
      noteMentionInFinally(named->getName());
   }
}

/**
 * @brief Refuses returning a variable the finally block uses after the return.
 *
 * python returns the object itself, which the finally block may go on to change. c++
 * runs the finally block once the value to return has been made, and whether that
 * value is the variable itself, a copy of it or what was moved out of it is the
 * compiler's choice.
 */
void SemanticValidator::refuseReturnedObjectTheFinallyUses(const std::vector<const ReturnStatement*>& returns) {
   for (const ReturnStatement* const i : returns) {
      const ExpressionNode* root = i->getExpression();
      while (const auto* const access = dynamic_cast<const MemberAccessExpr*>(root)) {
         root = access->getLeftExpression();
      }
      const auto* const named = dynamic_cast<const NameExpr*>(root);
      if (named != nullptr && namesAFinallyMentions.contains(named->getName())) {
         report_error(i->getLocation(), "'" + named->getName()
                                           + "' is returned and then used by the finally block. python returns the "
                                             "object itself, and c++ a copy of it or what was moved out of it");
      }
   }
}

void SemanticValidator::visit(const WhileStatement* ws) {
   refuseSuperfluousParens(ws->getExpression(), "while");
   noteNothingFollows(ws->getExpression());
   ws->getExpression()->accept(this);
   refuseBlockWithNoStatement(ws->getStatements(), ws->getLocation(), "while");
   SymbolTable* const enclosing = current_symbol_table;   //see visit(ForStatementNode)
   current_symbol_table = ws->getStatements()->getSymbolTable();
   ++loopDepth;
   ws->getStatements()->accept(this);
   --loopDepth;
   current_symbol_table = enclosing;
}

void SemanticValidator::visit(const WithStatement* ws) {
   validateWith(*ws);
   const CallExpr* const enclosing = withResourceCall;
   withResourceCall = ws->getOpenCall();
   ws->getExpression()->accept(this);
   withResourceCall = enclosing;
   refuseBlockWithNoStatement(ws->getStatements(), ws->getLocation(), "with");
   SymbolTable* const enclosingScope = current_symbol_table;   //see visit(ForStatementNode)
   current_symbol_table = ws->getStatements()->getSymbolTable();
   ws->getStatements()->accept(this);
   current_symbol_table = enclosingScope;
}

/**
 * @brief What a with statement may open: a file, or a context manager of the author's own.
 *
 * c++ needs no __exit__ for either: a stream's destructor closes the file however the
 * block is left, and a manager's own destructor is what '__exit__' becomes.
 */
void SemanticValidator::validateWith(const WithStatement& ws) {
   if (ws.getOpenCall() == nullptr) {
      validateManagedWith(ws);
      return;
   }
   if (ws.getFileNameArgument() == nullptr) {
      report_error(ws.getLocation(), "open() needs the name of the file to open");
      return;
   }
   if (ws.getPositionalArgumentCount() > 2) {
      //buffering and the error/newline policies are the arguments after the mode, and
      //none of them has anything a std::ifstream can be told
      report_error(ws.getLocation(),
                   "open() takes a name and a mode here, and nothing else positionally. "
                   "Buffering and the error policy have no equivalent to pass on to a c++ stream");
      return;
   }
   //two different complaints, because they ask the author for different things: one
   //for a mode that cannot be worked out here, one for a mode that can and is not
   //implemented. python's mode string also carries 'b' for binary, '+' for both
   //directions and 'x' for refusing to overwrite, and each is a different c++ stream
   //or open flag
   const std::optional<std::string> mode = ws.writtenMode();
   if (!mode.has_value()) {
      report_error(ws.getModeArgument()->getLocation(),
                   "the mode has to be known here: write 'r', 'w' or 'a', or a name bound once "
                   "to one of them");
      return;
   }
   //python refuses binary mode and an encoding together, bytes being handed over with
   //nothing done to them, so this pair stays refused whatever of the mode string is
   //understood later. It is worth its own sentence because the one below tells the
   //author to wait, and waiting would not help here
   const auto& arguments = ws.getOpenCall()->getArguments()->getArguments();
   const bool hasEncoding = std::ranges::any_of(arguments, [](const auto& argument) {
      const auto* const keyword = dynamic_cast<const KeywordArgument*>(argument.get());
      return keyword != nullptr && keyword->getKeyword() == "encoding";
   });
   if (mode->contains('b') && hasEncoding) {
      report_error(ws.getModeArgument()->getLocation(),
                   "binary mode hands back bytes, which nothing has decoded, so it cannot be given "
                   "an encoding as well - drop one of the two");
      return;
   }
   if (*mode != "r" && *mode != "w" && *mode != "a") {
      report_error(ws.getModeArgument()->getLocation(),
                   "the mode has to be 'r', 'w' or 'a' - read, write or append. Binary mode, the "
                   "'+' modes and 'x' are not implemented yet");
   }
}
