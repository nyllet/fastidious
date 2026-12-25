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

#include "ast/assert_statement.hpp"
#include "ast/assign_statement_node.hpp"
#include "ast/binary_expr.hpp"
#include "ast/bool_expr.hpp"
#include "ast/call_expr.hpp"
#include "ast/class_def.hpp"
#include "ast/comment_node.hpp"
#include "ast/conditional_expr.hpp"
#include "ast/del_statement.hpp"
#include "ast/dict_expr.hpp"
#include "dict_entry.hpp"
#include "ast/expression_list.hpp"
#include "ast/expression_node.hpp"
#include "ast/expression_statement.hpp"
#include "ast/fast_module_node.hpp"
#include "ast/for_statement_node.hpp"
#include "ast/function_def_node.hpp"
#include "ast/generator_expr.hpp"
#include "ast/joined_string_expr.hpp"
#include "ast/lambda_expr.hpp"
#include "ast/list_expr.hpp"
#include "ast/member_access_expr.hpp"
#include "ast/name_expr.hpp"
#include "ast/none_expr.hpp"
#include "ast/number_expr.hpp"
#include "ast/print_statement_node.hpp"
#include "ast/return_statement.hpp"
#include "ast/set_expr.hpp"
#include "ast/tuple_expr.hpp"
#include "ast/slice_expr.hpp"
#include "ast/string_expr.hpp"
#include "ast/subscript_expr.hpp"
#include "ast/unary_expr.hpp"
#include "ast/unpacking_assignment.hpp"
#include "ast/try_statement.hpp"
#include "ast/while_statement.hpp"
#include "ast/with_statement.hpp"
#include "builtin_types.hpp"
#include "cmake_version.hpp"
#include "code_generating_visitor.hpp"
#include "symbol.hpp"
#include <algorithm>
#include <cassert>
#include <cctype>
#include <cstdlib> // For std::system
#include <ctime>
#include <exception>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <memory>
#include <mutex>
#include <set>
#include <sstream>
#include <stdexcept>
#include <type_traits>
#include <string>
#include <system_error>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

CodeGeneratingVisitor::CodeGeneratingVisitor(SymbolTable* root_st, const std::string& output_dir,
                                             std::string main_file_name_, bool formatTheOutput)
   : current_symbol_table(root_st), hasErrors(false),
     output_path(output_dir.empty()
                    ? std::filesystem::temp_directory_path() / ("fastidious_" + std::to_string(std::time(nullptr)))
                    : std::filesystem::path(output_dir)),
     formatsTheOutput(formatTheOutput), main_file_name(std::move(main_file_name_)), hasProperMainFunction(false),
     isInsideMain(false) {
   create_directory(output_path);
}

void CodeGeneratingVisitor::create_directory(const std::filesystem::path& dir_to_create) {
   try {
      if (std::filesystem::is_directory(dir_to_create)) {
         return;
      }
      // Create the directory (and parent directories if needed)
      if (!std::filesystem::create_directories(dir_to_create)) {
         std::cerr << "Failed to create directory: " << dir_to_create << '\n';
         hasErrors = true;
      }

   } catch (const std::filesystem::filesystem_error& e) {
      std::cerr << "Filesystem error: " << e.what() << '\n';
      hasErrors = true;
   } catch (const std::exception& e) {
      std::cerr << "Error: " << e.what() << '\n';
      hasErrors = true;
   }
}

static std::string type_to_string(const Type& t);

bool CodeGeneratingVisitor::has_errors() const {
   return hasErrors;
}

void CodeGeneratingVisitor::setProjectIncludes(std::set<std::string> includes) {
   projectIncludes = std::move(includes);
}

void CodeGeneratingVisitor::setSymbolTable(SymbolTable* symbols) {
   current_symbol_table = symbols;
}

void CodeGeneratingVisitor::writeSourceIncludes(const std::set<std::string>& includes) {
   for (const auto& item : includes) {
      *currentStream.top() << "#include " << item << '\n';
      copyRuntimeHeader(item);
   }
}

/**
 * A "fastidious/..." header is part of the runtime rather than of the standard
 * library, so it has to travel with the code that includes it.
 */
void CodeGeneratingVisitor::copyRuntimeHeader(const std::string& include) {
   if (!include.starts_with("\"fastidious/")) {
      return;
   }
   const std::string relative(include.substr(1, include.size() - 2)); //without the quotes
   const std::filesystem::path source(std::filesystem::path(fastidious_runtime_include_dir) / relative);
   const std::filesystem::path destination(output_path / "include" / relative);
   if (std::filesystem::exists(destination)) {
      return; //already provided, and this is what stops a cycle between two headers
   }
   create_directory(destination.parent_path());
   std::error_code error;
   std::filesystem::copy_file(source, destination, std::filesystem::copy_options::overwrite_existing, error);
   if (error) {
      std::cerr << "Failed to provide " << relative << ": " << error.message() << '\n';
      hasErrors = true;
      return;
   }
   //a runtime header may need another one - dict.hpp uses to_repr from format.hpp -
   //and the generated code need not mention that one at all, so follow the include
   //rather than leaving the user with a header that cannot find its own dependency
   std::ifstream copied(source);
   std::string line;
   while (std::getline(copied, line)) {
      const std::size_t opening = line.find("#include \"fastidious/");
      if (opening == std::string::npos) {
         continue;
      }
      const std::size_t closing = line.find('"', opening + 10);
      if (closing != std::string::npos) {
         copyRuntimeHeader(line.substr(opening + 9, closing - opening - 8));
      }
   }
}

/**
 * Writes an expression, converted first where c++ would otherwise print it
 * differently than python does, or where it cannot be concatenated as it is.
 */
void CodeGeneratingVisitor::writeExpression(const ir::ExpressionNode* expression, bool forConcatenation) {
   //what reaches here as an optional has been checked, TypeInferenceVisitor refusing
   //one nothing proved holds a value - so the value is written rather than the box
   //round it, converted as the value would be. A program that printed the word "None"
   //would be pretending to have something, where a container of optionals still says
   //None for an element, which is what python says of the same list
   const bool unwrapped = expression->getType().is(BuiltinType::Optional);
   const Type type = unwrapped ? expression->getType().getValueType() : expression->getType();
   const char* conversion = nullptr;
   //a dict is here and a bool is not, which is what separates this from the question
   //of naming the header: a bool streams as a plain 1 or 0 on its own
   if (type.is(BuiltinType::List) || type.is(BuiltinType::Set) || type.is(BuiltinType::Tuple)
       || type.is(BuiltinType::Dict)) {
      conversion = "fastidious::to_string("; //c++ streams none of these containers
   } else if (type.is(BuiltinType::Float)) {
      //the shortest text that reads back as the same value is what python prints,
      //and python keeps a whole number looking like a float on top of that - 2.0 is
      //"2" to std::format and "2.0" to python, which is what the runtime header puts
      //back. A float the author NAMED keeps c++'s spelling instead, that value being
      //an int to python too. Neither std::to_string nor streaming would do either
      //way: libc++ still formats a double as sprintf("%f") does, and operator<< stops
      //at six significant digits, silently changing the number
      conversion = floatWrittenThroughTheRuntime(type) ? "fastidious::to_string(" : "std::format(\"{}\", ";
   } else if (forConcatenation && (type.is(BuiltinType::Int) || type.is(BuiltinType::Bool))) {
      //a bool streams as 1 or 0 on its own, which is what c++ does and what the
      //generated code should look like. It only needs converting where it is being
      //concatenated onto a string, which a bool cannot be. An integer is unaffected
      //by the floating point rule above, so std::to_string is the simpler spelling
      conversion = "std::to_string(";
   }
   if (conversion != nullptr) {
      *currentStream.top() << conversion;
   }
   if (unwrapped) {
      writeUnwrapped(expression);
   } else {
      expression->accept(this);
   }
   if (conversion != nullptr) {
      *currentStream.top() << ')';
   }
}

void CodeGeneratingVisitor::visit(const ir::ArgumentListNode* aln) {
   const std::vector<std::unique_ptr<ir::ExpressionNode>>& myArguments = aln->getArguments();
   bool isFirst = true;
   for (const auto& arg : myArguments) {
      if (!isFirst) {
         *currentStream.top() << ", ";
      }
      isFirst = false;
      arg->accept(this);
   }
}

/** What a declaration writes before the name it declares. */
void CodeGeneratingVisitor::writeDeclarationOf(const ir::AssignStatementNode& asn, const ir::NameExpr& target) {
   //a leading underscore is how python says a name is there to be ignored, and
   //pylint reads it that way - so the declaration says the same rather than
   //drawing -Wunused-variable, which the author could do nothing about
   if (target.getName().starts_with('_') || asn.isReadOnlyByAsserts()) {
      *currentStream.top() << "[[maybe_unused]] ";
   }
   //module level holds constants and no variables, so one written in a module's
   //own source says so as plainly as one written into a header. 'inline' gives it
   //one definition and keeps an unread one from drawing a warning nobody can act on
   if (writingModuleLevel) {
      *currentStream.top() << (asn.isCompileTimeConstant() ? "inline constexpr " : "inline const ");
   } else if (!writingAConstantDeclaration && asn.isCompileTimeConstant() && asn.bindsTheNameOnce()) {
      //a local bound once to a written-out value is a constant too, and saying so
      //lets it stand where a constant expression is wanted. A name given a new
      //value later is a variable, which is what the second question asks. A
      //declaration written into a header is spelled by whatever writes it, not here.
      //A static one is reached from a lambda without being captured, which clang
      //refuses for a constant the lambda only reads
      const Symbol* const symbol
         = current_symbol_table == nullptr ? nullptr : current_symbol_table->lookup(target.getName());
      if (symbol != nullptr && symbol->isCaptured()) {
         *currentStream.top() << "static ";
         staticConstants.insert(symbol);
      }
      *currentStream.top() << "constexpr ";
   }
   if (asn.bindsAReference()) {
      *currentStream.top() << "const auto& ";
      return;
   }
   //c++ deduces the type unless the author asked for a particular one
   const Type& declared = asn.getDeclaredType();
   *currentStream.top() << (declared.getKind() == BuiltinType::Unknown ? "auto" : type_to_string(declared)) << " ";
}

void CodeGeneratingVisitor::visit(const ir::AssignStatementNode* asn) {
   const auto* const target = dynamic_cast<const ir::NameExpr*>(asn->getLeftExpression());
   if (target != nullptr) {
      //whether this assignment declares its target was decided during lowering, where
      //the symbol table still says which statement a name was first bound by. Asking
      //again here would mean asking the table codegen happens to hold, which is the
      //ROOT module's - so a name an imported module declares for itself was not in it
      if (asn->hasTypeDeclaration()) {
         writeDeclarationOf(*asn, *target);
      }
   }
   asn->getLeftExpression()->accept(this);
   //a std::string is empty before anything is assigned to it, so '= ""' on a
   //declaration says twice what the type says once. Only a plain std::string: a
   //constant spelled std::string_view keeps its initialiser, and an assignment that
   //declares nothing has a value to write
   const auto* const literal = dynamic_cast<const ir::StringExpr*>(asn->getRightExpression());
   const bool saysEmptyTwice = target != nullptr && asn->hasTypeDeclaration() && literal != nullptr
                            && literal->getString().empty() && type_to_string(asn->getDeclaredType()) == "std::string";
   if (saysEmptyTwice) {
      return;
   }
   if (writeAugmentedValue(*asn)) {
      return;
   }
   *currentStream.top() << " = ";
   asn->getRightExpression()->accept(this);
}

/**
 * @brief Writes ' += value' for 'total += value', answering whether it did.
 *
 * Only where lowering left the operation as it was written, and the target is not an
 * optional, which has no '+='. The plain assignment says the same everywhere else.
 */
bool CodeGeneratingVisitor::writeAugmentedValue(const ir::AssignStatementNode& assignment) {
   const auto* const operation = dynamic_cast<const ir::BinaryExpr*>(assignment.getRightExpression());
   if (!assignment.isAugmented() || assignment.hasTypeDeclaration() || operation == nullptr
       || assignment.getLeftExpression()->getType().is(BuiltinType::Optional)) {
      return false;
   }
   switch (operation->getOperation()) {
      case BinaryOperation::Plus:
         *currentStream.top() << " += ";
         break;
      case BinaryOperation::Minus:
         *currentStream.top() << " -= ";
         break;
      case BinaryOperation::Star:
         *currentStream.top() << " *= ";
         break;
      case BinaryOperation::Slash:
         *currentStream.top() << " /= ";
         break;
      case BinaryOperation::BitAnd:
         *currentStream.top() << " &= ";
         break;
      case BinaryOperation::BitOr:
         *currentStream.top() << " |= ";
         break;
      case BinaryOperation::BitXor:
         *currentStream.top() << " ^= ";
         break;
      case BinaryOperation::LeftShift:
         *currentStream.top() << " <<= ";
         break;
      case BinaryOperation::RightShift:
         *currentStream.top() << " >>= ";
         break;
      default:
         return false;
   }
   writeUnwrapped(operation->getRightExpression());
   return true;
}

void CodeGeneratingVisitor::visit(const ir::PushedListStatement* pls) {
   const std::string& name = pls->getVariableName();
   const ir::ExpressionList* const elements = pls->getElements();
   //the last statement is left without its semicolon, which the statement list writes
   *currentStream.top() << type_to_string(pls->getListType()) << " " << name;
   if (elements->size() > 1) {
      //every element is moved in, so the room for them is asked for once rather than
      //the vector growing under them
      *currentStream.top() << ";\n" << name << ".reserve(" << elements->size() << ")";
   }
   for (const auto& element : *elements) {
      *currentStream.top() << ";\n" << name << ".push_back(";
      element->accept(this);
      *currentStream.top() << ")";
   }
}

namespace {
   /** `std::string(label)`, which may as well be read as declaring a parameter called label. */
   bool readsAsAParameter(const ir::ExpressionNode& argument) {
      const auto* const owned = dynamic_cast<const ir::CallExpr*>(&argument);
      if (owned == nullptr || !owned->ownsACopy() || owned->getArguments()->getArguments().size() != 1) {
         return false;
      }
      const auto* const name = dynamic_cast<const ir::NameExpr*>(owned->getArguments()->getArguments().front().get());
      return name != nullptr && name->getSubscript() == nullptr;
   }
}

void CodeGeneratingVisitor::visit(const ir::ConstructStatement* cs) {
   *currentStream.top() << cs->getClassName() << " " << cs->getVariableName();
   //'Circle circle();' would declare a function rather than build anything, so a
   //constructor that takes nothing is handed no parentheses at all. Nor does one whose
   //every argument reads as a parameter declaration, and braces cannot be read so;
   //they refuse a narrowing conversion, which is why they are not written everywhere
   const auto& arguments = cs->getArguments()->getArguments();
   if (arguments.empty()) {
      return;
   }
   const bool braced
      = std::ranges::all_of(arguments, [](const auto& argument) { return readsAsAParameter(*argument); });
   *currentStream.top() << (braced ? "{" : "(");
   cs->getArguments()->accept(this);
   *currentStream.top() << (braced ? "}" : ")");
}

/**
 * @brief Writes an expression, unwrapping an optional where c++ has no operator for one.
 *
 * value() is the faithful spelling rather than a safety compromise: it throws on the
 * statement python raises TypeError on. A comparison is deliberately not a caller,
 * `optional == int` being valid c++ that answers what python answers.
 */
void CodeGeneratingVisitor::writeUnwrapped(const ir::ExpressionNode* en) {
   en->accept(this);
   if (en->getType().is(BuiltinType::Optional)) {
      *currentStream.top() << ".value()";
   }
}

namespace {
   /**
    * @brief How tightly c++ binds the operator a binary expression is written with.
    *
    * Only the order matters. 'in' and 'not in' are written as a call, which binds tighter
    * than any operator here.
    */
   int cppPrecedence(BinaryOperation operation) {
      switch (operation) {
         case BinaryOperation::Or:
            return 0;
         case BinaryOperation::And:
            return 1;
         case BinaryOperation::BitOr:
            return 2;
         case BinaryOperation::BitXor:
            return 3;
         case BinaryOperation::BitAnd:
            return 4;
         case BinaryOperation::EqEqual:
         case BinaryOperation::NotEqual:
         case BinaryOperation::Is:
         case BinaryOperation::IsNot:
            return 5;
         case BinaryOperation::Greater:
         case BinaryOperation::GreaterEqual:
         case BinaryOperation::Less:
         case BinaryOperation::LessEqual:
            return 6;
         case BinaryOperation::StreamInsertion:   //the same operator as a shift
         case BinaryOperation::LeftShift:
         case BinaryOperation::RightShift:
            return 7;
         case BinaryOperation::Minus:
         case BinaryOperation::Plus:
            return 8;
         case BinaryOperation::Slash:
         case BinaryOperation::Star:
            return 9;
         case BinaryOperation::In:
         case BinaryOperation::NotIn:
         case BinaryOperation::FloorDivide:   //these three are written as a call
         case BinaryOperation::Modulo:
         case BinaryOperation::Power:
            return 10;
      }
      throw std::logic_error("unknown binary operation");
   }

   /**
    * @brief Whether a binary operand has to be bracketed to keep the grouping python gave it.
    *
    * The ir keeps nothing of the brackets the source wrote, so they are worked out again
    * here. One binding looser than the operator around it
    * needs them, and so does a right operand that binds the same: '(a - b) - c' is what
    * c++ reads 'a - b - c' as, and 'a - (b - c)' is not. An 'and' inside an 'or' gets
    * them although c++ would read it the same, because -Wparentheses asks for them.
    */
   bool needsBracketsAsOperand(BinaryOperation outer, const ir::ExpressionNode* operand, bool isRightOperand) {
      //'?:' binds looser than every binary operator
      if (dynamic_cast<const ir::ConditionalExpr*>(operand) != nullptr) {
         return true;
      }
      const auto* const nested = dynamic_cast<const ir::BinaryExpr*>(operand);
      if (nested == nullptr) {
         return false;
      }
      const int inner = cppPrecedence(nested->getOperation());
      const int around = cppPrecedence(outer);
      if (inner < around || (inner == around && isRightOperand)) {
         return true;
      }
      //a comparison of what a comparison answered, which -Wparentheses asks to see bracketed.
      //'in' is written as a call, which needs none
      if (isAComparison(outer) && isAComparison(nested->getOperation())
          && nested->getOperation() != BinaryOperation::In) {
         return true;
      }
      //-Wparentheses asks for them around anything but the same operator inside a
      //bitwise one, as in 'a | (b & c)' and 'a << (b + c)'
      if (isBitwise(outer) && nested->getOperation() != outer) {
         return true;
      }
      return isBooleanOperation(outer) && isBooleanOperation(nested->getOperation()) && nested->getOperation() != outer;
   }
} // namespace

/**
 * @brief Writes one operand of a binary expression, bracketed where c++ would group it
 * differently and unwrapping an optional where the operator needs the value.
 *
 * Arithmetic and concatenation do; a comparison deliberately does not, `optional == int`
 * being valid c++ that answers false for an absent one - which is what python answers.
 */
void CodeGeneratingVisitor::writeOperandOf(BinaryOperation operation, const ir::ExpressionNode* en,
                                           bool isRightOperand) {
   const bool needsBrackets = needsBracketsAsOperand(operation, en, isRightOperand);
   if (needsBrackets) {
      *currentStream.top() << '(';
   }
   if (isArithmetic(operation)) {
      writeUnwrapped(en);
   } else {
      en->accept(this);
   }
   if (needsBrackets) {
      *currentStream.top() << ')';
   }
}

/**
 * A nested conditional is bracketed where it is the condition or the answer when true.
 * c++ reads it right either way, '?:' grouping to the right, but only the one on the
 * right reads as a chain to a person.
 */
void CodeGeneratingVisitor::visit(const ir::ConditionalExpr* ce) {
   const auto writeBracketedIfConditional = [this](const ir::ExpressionNode* part) {
      const bool bracketed = dynamic_cast<const ir::ConditionalExpr*>(part) != nullptr;
      if (bracketed) {
         *currentStream.top() << '(';
      }
      part->accept(this);
      if (bracketed) {
         *currentStream.top() << ')';
      }
   };
   writeBracketedIfConditional(ce->getCondition());
   *currentStream.top() << " ? ";
   writeBracketedIfConditional(ce->getWhenTrue());
   *currentStream.top() << " : ";
   ce->getWhenFalse()->accept(this);
}

void CodeGeneratingVisitor::visit(const ir::BinaryExpr* be) {
   if (be->getOperation() == BinaryOperation::In || be->getOperation() == BinaryOperation::NotIn) {
      //python asks one question of every container; c++ answers it two ways, both of
      //them one expression - a free algorithm for a list, a member for the three that
      //have one. SemanticValidator has refused anything else
      const Type container = be->getRightExpression()->getType();
      if (be->getOperation() == BinaryOperation::NotIn) {
         *currentStream.top() << '!';
      }
      if (container.is(BuiltinType::List)) {
         *currentStream.top() << "std::ranges::contains(";
         be->getRightExpression()->accept(this);
         *currentStream.top() << ", ";
         //a bare "a" is a const char[2], which std::ranges::contains will not compare
         //against a std::string - the same wrapping a for loop over a string literal
         //needs, and for the same reason
         const auto* const built = dynamic_cast<const ir::CallExpr*>(be->getLeftExpression());
         const bool needsString
            = be->getLeftExpression()->getType().is(BuiltinType::Str) && (built == nullptr || !built->ownsACopy());
         if (needsString) {
            *currentStream.top() << "std::string(";
         }
         be->getLeftExpression()->accept(this);
         if (needsString) {
            *currentStream.top() << ')';
         }
         *currentStream.top() << ')';
         return;
      }
      //a dict, a set and a string all have a contains() member
      const bool bracketed = dynamic_cast<const ir::BinaryExpr*>(be->getRightExpression()) != nullptr;
      if (bracketed) {
         *currentStream.top() << '(';
      }
      be->getRightExpression()->accept(this);
      if (bracketed) {
         *currentStream.top() << ')';
      }
      *currentStream.top() << ".contains(";
      be->getLeftExpression()->accept(this);
      *currentStream.top() << ')';
      return;
   }
   if (be->getOperation() == BinaryOperation::Is || be->getOperation() == BinaryOperation::IsNot) {
      //python's 'is' asks whether two names denote the same object. c++ has value
      //semantics, so the same question is whether they name the same storage.
      //SemanticValidator has already refused anything without an address, and
      //'x is None' never reaches here - lowering turned it into has_value()
      *currentStream.top() << "&";
      be->getLeftExpression()->accept(this);
      *currentStream.top() << (be->getOperation() == BinaryOperation::Is ? " == &" : " != &");
      be->getRightExpression()->accept(this);
      return;
   }
   writeOperandOf(be->getOperation(), be->getLeftExpression(), false);
   switch (be->getOperation()) {
      case BinaryOperation::EqEqual:
         *currentStream.top() << " == ";
         break;
      case BinaryOperation::NotEqual:
         *currentStream.top() << " != ";
         break;
      case BinaryOperation::Less:
         *currentStream.top() << " < ";
         break;
      case BinaryOperation::LessEqual:
         *currentStream.top() << " <= ";
         break;
      case BinaryOperation::Greater:
         *currentStream.top() << " > ";
         break;
      case BinaryOperation::GreaterEqual:
         *currentStream.top() << " >= ";
         break;
      case BinaryOperation::StreamInsertion:
         *currentStream.top() << " << ";
         break;
      case BinaryOperation::And:
         *currentStream.top() << " && ";
         break;
      case BinaryOperation::Or:
         *currentStream.top() << " || ";
         break;
      case BinaryOperation::Minus:
         *currentStream.top() << " - ";
         break;
      case BinaryOperation::Plus:
         *currentStream.top() << " + ";
         break;
      case BinaryOperation::Star:
         *currentStream.top() << " * ";
         break;
      case BinaryOperation::Slash:
         *currentStream.top() << " / ";
         break;
      case BinaryOperation::BitAnd:
         *currentStream.top() << " & ";
         break;
      case BinaryOperation::BitOr:
         *currentStream.top() << " | ";
         break;
      case BinaryOperation::BitXor:
         *currentStream.top() << " ^ ";
         break;
      case BinaryOperation::LeftShift:
         *currentStream.top() << " << ";
         break;
      case BinaryOperation::RightShift:
         *currentStream.top() << " >> ";
         break;
      default:
         throw std::logic_error("unknown binary operation");
   }
   writeOperandOf(be->getOperation(), be->getRightExpression(), true);
}

void CodeGeneratingVisitor::visit(const ir::BoolExpr* be) {
   if (be->getValue()) {
      *currentStream.top() << "true";
   } else {
      *currentStream.top() << "false";
   }
}

void CodeGeneratingVisitor::visit(const ir::CallExpr* ce) {
   const ir::ExpressionNode* en = ce->getExpression();
   if (en == nullptr) {
      std::cerr << "Internal error: CallExpr::getExpression() returned nullptr" << '\n';
      hasErrors = true;
      return;
   }
   en->accept(this);
   *currentStream.top() << '(';
   ce->getArguments()->accept(this);
   *currentStream.top() << ')';
}

/**
 * The move constructor and move assignment of a class that ends, which leave what they
 * moved from inert.
 *
 * A std::vector moves its elements where it grows, erases or reorders, and python runs
 * __del__ once per object - so the one a move left behind must not run it again over
 * members it has just handed away. What an assignment moves over ends there, as python
 * frees an object once nothing refers to it.
 */
void CodeGeneratingVisitor::writeMoveConstructor(const ir::ClassDef* cd) {
   const std::string& name = cd->getName();
   std::string initialisers;
   std::string assignments;
   //the order the class declares them in, which is what -Wreorder asks for
   const auto append = [&initialisers, &assignments](const ir::MemberVariable& member) {
      initialisers += member.name + "(std::move(other." + member.name + ")), ";
      assignments += member.name + " = std::move(other." + member.name + ");\n";
   };
   for (const auto& i : cd->getMemberVariables()) {
      if (!i.isPrivate) {
         append(i);
      }
   }
   for (const auto& i : cd->getMemberVariables()) {
      if (i.isPrivate) {
         append(i);
      }
   }
   const std::string& inert = cd->getInertFlag();
   *currentStream.top() << name << "(" << name << "&& other) noexcept : " << initialisers << inert
                        << "(std::exchange(other." << inert << ", true)) {}\n"
                        << name << "& operator=(" << name << "&& other) noexcept {\n"
                        << "if (this != &other) {\n"
                        << name << " ending(std::move(*this));\n"
                        << assignments << inert << " = std::exchange(other." << inert << ", true);\n"
                        << "}\nreturn *this;\n}\n";
}

/**
 * The member functions of one access level. Python has no access specifiers, so
 * lowering decided which these are from the '__' naming convention.
 */
void CodeGeneratingVisitor::writeMemberFunctions(const ir::ClassDef* cd, bool wantPrivate) {
   const ir::FunctionDefList* functions = cd->getMemberFunctions();
   if (functions == nullptr) {
      return;
   }
   SymbolTable* const enclosing_symbol_table = current_symbol_table;
   currentClassName = cd->getName();
   for (const auto& i : *functions) {
      if (i->isPrivate() != wantPrivate) {
         continue;
      }
      //the doc comment goes with the declaration, which is what a reader of the header
      //sees and what doxygen reads
      writeLeadingComment(i->getComment());
      if (!i->getDocString().empty()) {
         writeDocComment(i->getDocString());
      }
      writingADeclaration = true;
      writeFunctionSignature(i.get());
      writingADeclaration = false;
      *currentStream.top() << ";\n\n";
   }
   currentClassName.clear();
   current_symbol_table = enclosing_symbol_table;
}

void CodeGeneratingVisitor::visit(const ir::ClassSource* cs) {
   writeSourceIncludes(cs->getSourceIncludes());
   *currentStream.top() << '\n';
   writeDeclarations(cs->getDeclarations());
   SymbolTable* const enclosing_symbol_table = current_symbol_table;
   currentClassName = cs->getName();
   writingOutOfLine = true;
   for (const auto& i : *cs->getMemberFunctions()) {
      writeFunctionDefinition(i.get());
   }
   writingOutOfLine = false;
   currentClassName.clear();
   current_symbol_table = enclosing_symbol_table;
}

void CodeGeneratingVisitor::writeDeclarations(const ir::FunctionDefList* declarations) {
   if (declarations == nullptr || declarations->empty()) {
      return;
   }
   //python looks a name up when the line runs; c++ reads a file top to bottom, so a
   //call standing above the definition it reaches needs this
   writingADeclaration = true;
   for (const auto& i : *declarations) {
      writeFunctionSignature(i.get());
      *currentStream.top() << ";\n";
   }
   writingADeclaration = false;
   *currentStream.top() << '\n';
}

/**
 * @brief Keeps a docstring's text from ending or nesting the comment it is written in.
 *
 * A docstring is prose and may say anything, `*` and `/` next to each other included -
 * and `*​/` in the middle of one closes the doc comment early, so the rest of the
 * sentence lands in the source as code. A space between the two reads the same and
 * cannot do that; `/​*` only warns, under -Werror=comment, and is parted for the same
 * reason.
 */
std::string CodeGeneratingVisitor::commentSafe(const std::string& text) {
   std::string safe;
   safe.reserve(text.size());
   for (const char letter : text) {
      const bool closes = letter == '/' && !safe.empty() && safe.back() == '*';
      const bool opens = letter == '*' && !safe.empty() && safe.back() == '/';
      if (closes || opens) {
         safe.push_back(' ');
      }
      safe.push_back(letter);
   }
   return safe;
}

/**
 * @brief One python comment, written as a c++ comment that cannot run on.
 *
 * The lexer has stripped the `#` and the space after it, so the space is put back,
 * and a comment with nothing in it gets a bare `//`.
 *
 * A backslash at the end of a `//` comment splices the line below into it, so the
 * statement under the comment is never compiled. A space between the two does not
 * settle it - both compilers warn on the whitespace as well - so such a comment is
 * written as a block, which closes on its own line where a trailing backslash means
 * nothing at all.
 */
std::string CodeGeneratingVisitor::lineComment(const std::string& text) {
   const std::string safe = commentSafe(text);
   if (safe.empty()) {
      return "//";
   }
   if (safe.back() == '\\') {
      return "/* " + safe + " */";
   }
   return "// " + safe;
}

/**
 * @brief Writes a python docstring out as a doxygen comment.
 *
 * PEP 257 and doxygen agree on the shape of a documentation comment: a one line
 * summary, a blank line, then the details. So the first line of the docstring
 * becomes the \@brief and whatever follows becomes the detailed description.
 *
 * \@brief is written out rather than left to JAVADOC_AUTOBRIEF, because a generated
 * project ships no Doxyfile and doxygen defaults that setting to NO - the brief
 * would otherwise be empty for anyone running doxygen over the output.
 *
 * The continuation lines carry the indentation they had inside the python source,
 * which is stripped here: four leading spaces would otherwise make doxygen treat the
 * body as a code block.
 */
void CodeGeneratingVisitor::writeDocComment(const std::string& docstring) {
   if (docstring.empty()) {
      return;
   }
   std::vector<std::string> lines;
   std::size_t start = 0;
   while (start <= docstring.size()) {
      const std::size_t end = docstring.find('\n', start);
      std::string line = docstring.substr(start, end == std::string::npos ? end : end - start);
      const std::size_t lastCharacter = line.find_last_not_of(" \t\r");
      line.erase(lastCharacter == std::string::npos ? 0 : lastCharacter + 1);
      lines.push_back(line);
      if (end == std::string::npos) {
         break;
      }
      start = end + 1;
   }
   //a docstring usually ends on the line holding its closing quotes, which leaves a
   //blank line that would otherwise become a trailing ' *'
   while (lines.size() > 1 && lines.back().empty()) {
      lines.pop_back();
   }
   //the indentation the body had in python says nothing here, and doxygen would read
   //it as a code block
   std::size_t commonIndent = std::string::npos;
   for (std::size_t i = 1; i < lines.size(); ++i) {
      if (lines[i].empty()) {
         continue;
      }
      commonIndent = std::min(commonIndent, lines[i].find_first_not_of(" \t"));
   }
   *currentStream.top() << "/**\n * @brief " << commentSafe(lines.front()) << '\n';
   bool bodyStarted = false;
   for (std::size_t i = 1; i < lines.size(); ++i) {
      const std::string body
         = lines[i].empty() || commonIndent == std::string::npos ? lines[i] : lines[i].substr(commonIndent);
      if (body.empty() && !bodyStarted) {
         continue; //the blank line between summary and details is supplied below
      }
      if (!bodyStarted) {
         *currentStream.top() << " *\n";
         bodyStarted = true;
      }
      *currentStream.top() << " *" << (body.empty() ? "" : " ") << commentSafe(body) << '\n';
   }
   *currentStream.top() << " */\n";
}

/**
 * An object is reached through a reference to its base, and a class that makes
 * something virtual is ended the same way.
 */
void CodeGeneratingVisitor::writeVirtualDestructor(const ir::ClassDef* cd) {
   const ir::FunctionDefList* const functions = cd->getMemberFunctions();
   if (functions != nullptr && std::ranges::any_of(*functions, [](const std::unique_ptr<ir::FunctionDefNode>& f) {
      return f->isVirtual();
   })) {
      *currentStream.top() << "virtual ~" << cd->getName() << "() = default;\n\n";
   }
}

/** A class with no __init__ of its own is built by its base's. */
void CodeGeneratingVisitor::writeInheritedConstructors(const ir::ClassDef* cd) {
   if (!cd->inheritsConstructors()) {
      return;
   }
   //a constructor is named for its class alone, without the namespace around it
   const std::string& base = cd->getBaseName();
   const std::size_t scope = base.rfind("::");
   *currentStream.top() << "using " << base << "::" << (scope == std::string::npos ? base : base.substr(scope + 2))
                        << ";\n\n";
}

void CodeGeneratingVisitor::visit(const ir::ClassDef* cd) {
   *currentStream.top() << "#pragma once\n\n";
   writeSourceIncludes(cd->getSourceIncludes());
   *currentStream.top() << '\n';
   writeDocComment(cd->getDocString());
   *currentStream.top() << "class " << cd->getName();
   if (!cd->getBaseName().empty()) {
      *currentStream.top() << " : public " << cd->getBaseName();
   }
   *currentStream.top() << " {\n";
   const ir::FunctionDefList* functions = cd->getMemberFunctions();
   const std::vector<ir::MemberVariable>& members = cd->getMemberVariables();
   const std::vector<ir::ClassAttribute>& attributes = cd->getClassAttributes();
   const auto isPublicFunction = [](const std::unique_ptr<ir::FunctionDefNode>& f) { return !f->isPrivate(); };
   const auto isPublicMember = [](const ir::MemberVariable& m) { return !m.isPrivate; };
   const auto isPublicAttribute = [](const ir::ClassAttribute& a) { return !a.isPrivate; };
   if ((functions != nullptr && std::ranges::any_of(*functions, isPublicFunction))
       || std::ranges::any_of(members, isPublicMember) || std::ranges::any_of(attributes, isPublicAttribute)
       || cd->inheritsConstructors()) {
      *currentStream.top() << "public:\n";
   }
   writeInheritedConstructors(cd);
   for (const auto& i : attributes) {
      if (isPublicAttribute(i)) {
         writeClassAttribute(i);
      }
   }
   writeMemberFunctions(cd, false);
   writeVirtualDestructor(cd);
   if (functions != nullptr && std::ranges::any_of(*functions, [](const std::unique_ptr<ir::FunctionDefNode>& f) {
      return f->isDestructor();
   })) {
      //a class whose destructor releases something must not be copied, or the release
      //runs twice. python never copies an object implicitly either, so deleting these
      //is the faithful translation as much as the safe one
      *currentStream.top() << "\n"
                           << cd->getName() << "(const " << cd->getName() << "&) = delete;\n"
                           << cd->getName() << "& operator=(const " << cd->getName() << "&) = delete;\n";
      writeMoveConstructor(cd);
   }
   for (const auto& i : members) {
      if (isPublicMember(i)) {
         *currentStream.top() << type_to_string(i.type) << " " << i.name << ";\n";
      }
   }
   bool hasPrivateSection = false;
   const auto openPrivateSection = [this, &hasPrivateSection]() {
      if (!hasPrivateSection) {
         *currentStream.top() << "\nprivate:\n";
         hasPrivateSection = true;
      }
   };
   if (functions != nullptr && !std::ranges::all_of(*functions, isPublicFunction)) {
      openPrivateSection();
      writeMemberFunctions(cd, true);
   }
   for (const auto& i : members) {
      if (!isPublicMember(i)) {
         openPrivateSection();
         *currentStream.top() << type_to_string(i.type) << " " << i.name << ";\n";
      }
   }
   for (const auto& i : attributes) {
      if (!isPublicAttribute(i)) {
         openPrivateSection();
         writeClassAttribute(i);
      }
   }
   if (!cd->getInertFlag().empty()) {
      openPrivateSection();
      *currentStream.top() << "bool " << cd->getInertFlag() << " {false};\n";
   }
   *currentStream.top() << "};\n";
}

/**
 * The comment that was written at the end of the line opening a block, kept where
 * python had it. Always ends the line, comment or not.
 */
void CodeGeneratingVisitor::writeTrailingComment(const std::string& comment) {
   if (!comment.empty()) {
      *currentStream.top() << "  " << lineComment(comment);
   }
   *currentStream.top() << '\n';
}

/**
 * A comment written above a member, one '//' line per line of it.
 */
void CodeGeneratingVisitor::writeLeadingComment(const std::string& comment) {
   std::size_t start = 0;
   while (start < comment.size()) {
      const std::size_t end = comment.find('\n', start);
      const std::string line = comment.substr(start, end == std::string::npos ? end : end - start);
      *currentStream.top() << lineComment(line) << '\n';
      if (end == std::string::npos) {
         return;
      }
      start = end + 1;
   }
}

/**
 * A python class attribute belongs to the class rather than to an instance, so it
 * becomes static.
 *
 * The header is included by several sources and there is no .cpp to define the member
 * in, so it has to be inline - and a constexpr static data member already is, where a
 * const one has to say so. Writing it on both would put a keyword that does nothing on
 * every constant: clang-tidy calls that readability-redundant-inline-specifier. A
 * constant at NAMESPACE scope is the other way round and keeps its inline.
 */
void CodeGeneratingVisitor::writeClassAttribute(const ir::ClassAttribute& attribute) {
   writeLeadingComment(attribute.leadingComment);
   const char* const spelling = attribute.isCompileTimeConstant ? "static constexpr " : "static inline const ";
   *currentStream.top() << spelling << type_to_string(attribute.type) << " " << attribute.name << " = ";
   attribute.value->accept(this);
   *currentStream.top() << ";\n";
}

void CodeGeneratingVisitor::visit(const ir::CommentNode* cn) {
   *currentStream.top() << lineComment(cn->getComment());
}

void CodeGeneratingVisitor::visit(const ir::DictExpr* de) {
   //an empty literal carries no key or value type, so the declaration has to supply
   //it: 'fastidious::dict<std::string, int> d = {};'
   if (de->getElements().empty()) {
      *currentStream.top() << "{}";
      return;
   }
   *currentStream.top() << type_to_string(de->getType()) << "{";
   bool isFirst = true;
   for (const auto& element : de->getElements()) {
      if (!isFirst) {
         *currentStream.top() << ", ";
      }
      *currentStream.top() << '{';
      element->getKey()->accept(this);
      *currentStream.top() << ", ";
      element->getValue()->accept(this);
      *currentStream.top() << '}';
      isFirst = false;
   }
   *currentStream.top() << "}";
}

void CodeGeneratingVisitor::visit(const ir::ExpressionStatement* es) {
   es->getExpression()->accept(this);
}

/**
 * std::system is not thread-safe by design because it interacts with global state (e.g., the
 * environment, process state, and shared system resources). Calling it from multiple threads
 * can lead to race conditions, undefined behavior, or crashes.
 */
int CodeGeneratingVisitor::safe_system(const char* command) {
   const std::scoped_lock<std::mutex> lock(system_mutex);
   // NOLINTNEXTLINE(concurrency-mt-unsafe)
   return std::system(command);
}

void CodeGeneratingVisitor::visit(const ir::FastModuleNode* fmn) {
   //above the includes: a licence header is the first thing in the file it came from,
   //and should be the first thing in the file it becomes
   writeLeadingComment(fmn->getLeadingComment());
   writeSourceIncludes(fmn->getSourceIncludes());
   writeDocComment(fmn->getMainDocString());
   writeDeclarations(fmn->getDeclarations());
   writingModuleLevel = true;
   fmn->getStatements()->accept(this);
   writingModuleLevel = false;
   if (hasErrors) {
      return;
   }

   if (!fmn->isRootModule()) {
      return; //an imported module is built as part of the project, it is not the project
   }

   //-Wshadow because c++ puts a class's members in scope inside a member function
   //where python does not: a name a function scope declares is generated clear of
   //the class's own, and this is what says so
   const std::string compiler_flags("-Wall -Wextra -Wshadow -Werror -O2 -march=native");
   std::ofstream myCmakeStream(output_path / "CMakeLists.txt", std::ofstream::out);
   //LANGUAGES CXX, or cmake looks for a C compiler as well - identification, ABI
   //detection and all - for a project that has no C in it. On a machine without one
   //that is a configure failure for no reason
   myCmakeStream << "cmake_minimum_required(VERSION " << fastidious_cmake_version << ")\n\nproject(" << main_file_name
                 << " LANGUAGES CXX)\n\nset(CMAKE_CXX_STANDARD 26)\nset(CMAKE_CXX_STANDARD_REQUIRED True)\n\n"
                    "# CMAKE_CXX_FLAGS is written last, so anything passed to cmake overrides these\n"
                    "# rather than being overridden by them: a compiler newer than the one this was\n"
                    "# generated with may warn about something new, and\n"
                    "#     cmake -DCMAKE_CXX_FLAGS=-Wno-error ..\n"
                    "# is then what turns that back into a warning, without editing this file\n"
                    "set(CMAKE_CXX_FLAGS \""
                 << compiler_flags
                 << " ${CMAKE_CXX_FLAGS}\")\n\ninclude_directories(include)\nfile(GLOB SOURCES \"src/*.cpp\" "
                    "\"src/classes/*.cpp\")\n\n";
   //a dict is a Boost.MultiIndex container, so a project that uses one needs boost's
   //headers. It is header only, so there is nothing to link - and the find_package is
   //written only when a dict is actually used, so no other project is made to install
   //boost to build hello world
   //asked of the whole project rather than of this module: the CMakeLists is written
   //once, by the root, and a dict in a module it imports is just as much a dependency
   if (projectIncludes.contains("\"fastidious/dict.hpp\"")) {
      myCmakeStream << "# a python dict becomes fastidious::dict, which is built on\n"
                       "# Boost.MultiIndex - header only, so nothing is linked\n"
                       "find_package(Boost REQUIRED)\ninclude_directories(${Boost_INCLUDE_DIRS})\n\n";
   }
   if (projectIncludes.contains("<generator>")) {
      myCmakeStream << "# g++ reports a mismatched new and delete inside libstdc++'s std::generator\n"
                       "# where there is none: its operator delete hands the frame back to what allocated it\n"
                       "add_compile_options($<$<CXX_COMPILER_ID:GNU>:-Wno-mismatched-new-delete>)\n\n";
   }
   if (fmn->hasMainIf() || fmn->hasMainFunction()) {
      myCmakeStream << "add_executable(" << main_file_name << " ${SOURCES})" << '\n';
   } else {
      myCmakeStream << "# Enable PIC for shared libraries\nset(CMAKE_POSITION_INDEPENDENT_CODE ON)\nadd_library("
                    << main_file_name << " SHARED ${SOURCES})" << '\n';
   }
   myCmakeStream.close();
}

void CodeGeneratingVisitor::visit(const ir::UnpackingAssignment* ua) {
   std::string names;
   for (const std::string& name : ua->getNames()) {
      names += (names.empty() ? "" : ", ") + name;
   }
   if (ua->getHow() == ir::Unpacking::Swap) {
      *currentStream.top() << "std::swap(" << names << ')';
      return;
   }
   if (ua->getHow() == ir::Unpacking::Tie) {
      *currentStream.top() << "std::tie(" << names << ") = ";
   } else {
      //a leading underscore says that part is there to be ignored, as it does in a for loop
      const bool isIgnored
         = std::ranges::any_of(ua->getNames(), [](const auto& name) { return name.starts_with('_'); });
      *currentStream.top() << (isIgnored ? "[[maybe_unused]] " : "") << "auto [" << names << "] = ";
   }
   ua->getValue()->accept(this);
}

void CodeGeneratingVisitor::visit(const ir::DelStatement* ds) {
   //python's 'del d[key]' raises KeyError when the key is absent, which is what
   //fastidious::dict::erase does too - the plain container erase would say nothing
   ds->getContainer()->accept(this);
   *currentStream.top() << ".erase(";
   ds->getKey()->accept(this);
   *currentStream.top() << ')';
}

void CodeGeneratingVisitor::visit(const ir::ForStatementNode* fsn) {
   //a leading underscore says the name is there to be ignored, which is what it was
   //accepted on, so the declaration has to say the same
   const std::vector<std::string>& unpacked = fsn->getUnpackedVariables();
   const bool isIgnored = fsn->getLoopVariableName().starts_with('_')
                       || std::ranges::any_of(unpacked, [](const auto& name) { return name.starts_with('_'); })
                       || fsn->areVariablesReadOnlyByAsserts();
   const std::string ignored = isIgnored ? "[[maybe_unused]] " : "";
   //names that unpack each element are a structured binding
   if (!unpacked.empty()) {
      std::string names;
      for (const std::string& name : unpacked) {
         names += (names.empty() ? "" : ", ") + name;
      }
      *currentStream.top() << "for (" << ignored << "const auto& [" << names << "] : ";
   } else {
      *currentStream.top() << "for (" << ignored << "const auto& " << fsn->getLoopVariableName() << " : ";
   }
   const ir::ExpressionNode* iterable = fsn->getIterable();
   if (iterable->getType().is(BuiltinType::Str)) {
      //walking a string literal directly would walk its terminating zero as well
      *currentStream.top() << "std::string(";
      iterable->accept(this);
      *currentStream.top() << ')';
   } else {
      iterable->accept(this);
   }
   *currentStream.top() << ") {";
   writeTrailingComment(fsn->getComment());
   current_symbol_table = fsn->getStatements()->getSymbolTable();
   fsn->getStatements()->accept(this);
   *currentStream.top() << "}\n";
}

void CodeGeneratingVisitor::visit(const ir::CountedForStatement* cfs) {
   const std::string& variable = cfs->getLoopVariableName();
   *currentStream.top() << "for (" << type_to_string(cfs->getCounterType()) << " " << variable << " = ";
   cfs->getStart()->accept(this);
   *currentStream.top() << "; " << variable << " < ";
   cfs->getStop()->accept(this);
   *currentStream.top() << "; ";
   const auto* const step = dynamic_cast<const ir::NumberExpr*>(cfs->getStep());
   if (step != nullptr && step->wholeNumber() == 1) {
      *currentStream.top() << "++" << variable; //the usual case, written the usual way
   } else {
      *currentStream.top() << variable << " += ";
      cfs->getStep()->accept(this);
   }
   *currentStream.top() << ") {";
   writeTrailingComment(cfs->getComment());
   current_symbol_table = cfs->getStatements()->getSymbolTable();
   cfs->getStatements()->accept(this);
   *currentStream.top() << "}\n";
}

void CodeGeneratingVisitor::visit(const ir::LineForStatement* lfs) {
   //c++ has no iterator over a stream's lines, so this is the getline idiom. Note it
   //strips the newline where python's 'for line in f' keeps it - see
   //tests/extensions/file_lines_lose_the_newline.py
   *currentStream.top() << "for (std::string " << lfs->getLoopVariableName() << "; std::getline(";
   lfs->getFile()->accept(this);
   *currentStream.top() << ", " << lfs->getLoopVariableName() << ");) {";
   writeTrailingComment(lfs->getComment());
   current_symbol_table = lfs->getStatements()->getSymbolTable();
   lfs->getStatements()->accept(this);
   *currentStream.top() << "}\n";
}

void CodeGeneratingVisitor::visit(const ir::FstringMiddleList* fml) {
   const std::vector<std::unique_ptr<ir::FstringMiddleNode>>& nodes = fml->getMiddleNodes();
   bool isFirst = true;
   for (const auto& node : nodes) {
      if (!isFirst) {
         *currentStream.top() << " + ";
      }
      isFirst = false;
      node->accept(this);
   }
}

void CodeGeneratingVisitor::visit(const ir::FstringMiddleNode* fmn) {
   const ir::ExpressionNode* expression = fmn->getExpression();
   if (expression != nullptr && !fmn->getFormatSpec().empty()) {
      //python's format spec and c++'s are the same language - std::format's was
      //modelled on python's - so the text after the colon is passed through as it
      //stands. A spec c++ does not accept becomes a compile error in the generated
      //code, since the format string is a literal and std::format checks it.
      //python formats a whole number with '.2f' as 3.00; c++ refuses a precision for
      //an integer type outright, so the value is made the double the spec asks for
      const std::string& spec = fmn->getFormatSpec();
      const Type held = expression->getType();
      const bool asksForAFloat = spec.find_first_of("aAeEfFgG") != std::string::npos
                              || (spec.find('.') != std::string::npos && !held.is(BuiltinType::Float));
      const bool isWholeNumber = held.is(BuiltinType::Int) || held.is(BuiltinType::Bool);
      *currentStream.top() << "std::format(\"{:" << spec << "}\", ";
      if (asksForAFloat && isWholeNumber) {
         *currentStream.top() << "static_cast<double>(";
         expression->accept(this);
         *currentStream.top() << ')';
      } else {
         expression->accept(this);
      }
      *currentStream.top() << ')';
   } else if (expression != nullptr) {
      //'?:' binds looser than both the + and the << a piece is written between. Any
      //other kind is written inside the call that converts it
      const bool needsBrackets = dynamic_cast<const ir::ConditionalExpr*>(expression) != nullptr
                              && expression->getType().is(BuiltinType::Str);
      *currentStream.top() << (needsBrackets ? "(" : "");
      writeExpression(expression, true); //only strings can be concatenated
      *currentStream.top() << (needsBrackets ? ")" : "");
   }
   const std::string& str(fmn->getString());
   if (!str.empty()) {
      writeStringLiteral(str);
   }
}

static std::string type_to_string(const Type& t);

/**
 * A Callable. A parameter only calls what it is given while the caller waits, which a
 * std::function_ref is for; anything else owns what it holds. What it is called with is
 * passed as a function's parameters are.
 */
static std::string callableToString(const Type& callable, bool asAParameter = false) {
   std::string arguments;
   for (const Type& argument : callable.getArgumentTypes()) {
      arguments
         += (arguments.empty() ? "" : ", ")
          + (parameterPassedByValue(argument) ? type_to_string(argument) : "const " + type_to_string(argument) + "&");
   }
   return std::string(asAParameter ? "std::function_ref<" : "std::copyable_function<")
        + type_to_string(callable.getAnsweredType()) + "(" + arguments + ")>";
}

/**
 * The c++ spelling of a type. A parameterised type is only spelled out when its
 * parameters are known: a bare 'list' says nothing about what it holds, and
 * std::vector<auto> is not a type, so the whole thing falls back to auto.
 */
static std::string type_to_string(const Type& t) {
   if (!t.getCppName().empty()) {
      return t.getCppName(); //the author said which one, so do not guess
   }
   const std::vector<Type>& parameters = t.getParameters();
   if (std::ranges::any_of(parameters, [](const Type& i) { return i.getKind() == BuiltinType::Unknown; })) {
      return "auto"; //std::vector<auto> is not a type
   }
   const auto parametersAsString = [&parameters]() {
      std::string retval;
      for (const auto& i : parameters) {
         if (!retval.empty()) {
            retval += ", ";
         }
         retval += type_to_string(i);
      }
      return retval;
   };

   switch (t.getKind()) {
      case BuiltinType::Bool:
         return "bool";
      case BuiltinType::Float:
         return "double";
      case BuiltinType::Int:
         return "int";
      case BuiltinType::None:
         return "void";
      case BuiltinType::Str:
         return "std::string";
      case BuiltinType::Dict:
         //not std::map: python walks a dict in insertion order, which std::map (sorted)
         //and std::unordered_map (arbitrary) both fail to do. fastidious::dict keeps
         //both properties - see usr/include/fastidious/dict.hpp
         return parameters.size() == 2 ? "fastidious::dict<" + parametersAsString() + ">" : "auto";
      case BuiltinType::List:
         return parameters.size() == 1 ? "std::vector<" + parametersAsString() + ">" : "auto";
      case BuiltinType::Iterator:
         return parameters.size() == 1 ? "std::generator<" + parametersAsString() + ">" : "auto";
      case BuiltinType::Callable:
         return callableToString(t);
      case BuiltinType::Set:
         if (parameters.size() != 1) {
            return "auto";
         }
         return "std::unordered_set<" + parametersAsString() + (t.hashesWithTheRuntime() ? ", fastidious::hash>" : ">");
      case BuiltinType::Tuple:
         //no parameters can only mean an empty tuple: a tuple literal records the
         //type of every element it has, so there is nothing else it could be
         return "std::tuple<" + parametersAsString() + ">";
      case BuiltinType::Optional:
         return parameters.size() == 1 ? "std::optional<" + parametersAsString() + ">" : "auto";
      case BuiltinType::File:
         //unreachable: the mode decides the stream, and Type::fileOpenedFor writes that
         //spelling onto the type itself, which the first line of this function answers
         //with. The arm stays so that -Werror=switch keeps enumerating every kind
         return "std::ifstream";
      case BuiltinType::Instance:
         return t.getClassName();
      case BuiltinType::Unknown:
         return "auto";
   }
   return "auto";
}

void CodeGeneratingVisitor::visit(const ir::FunctionDefNode* fdn) {
   //the comment was written above the def, so it goes above the docstring too
   writeLeadingComment(fdn->getComment());
   if (!fdn->getDocString().empty()) {
      writeDocComment(fdn->getDocString());
   }
   if (fdn->isLocal()) {
      writeLambda(*fdn);
      return;
   }
   writeFunctionDefinition(fdn);
}

/**
 * @brief A nested function, as the lambda a local of the enclosing function holds.
 *
 * c++ has no function inside a function. A lambda is the local python's def binds,
 * and a return in its body leaves the lambda, never the main it may stand in. It
 * captures by reference, since python reads such a name when the call is made.
 */
void CodeGeneratingVisitor::writeLambda(const ir::FunctionDefNode& fdn) {
   *currentStream.top() << "const auto " << fdn.getName() << " = ";
   const SymbolTable* const enclosing = fdn.getStatements()->getSymbolTable()->getParent();
   writeCaptures(enclosing == nullptr ? nullptr : enclosing->lookupInThisScope(fdn.getName()), enclosing);
   *currentStream.top() << "(";
   if (fdn.getParameters() != nullptr) {
      fdn.getParameters()->accept(this);
   }
   *currentStream.top() << ") -> " << type_to_string(fdn.getReturnType()) << " {\n";
   const bool enclosingInsideMain = std::exchange(isInsideMain, false);
   const Type enclosingReturnType = std::exchange(currentReturnType, fdn.getReturnType());
   SymbolTable* const enclosingTable = current_symbol_table;
   current_symbol_table = fdn.getStatements()->getSymbolTable();
   fdn.getStatements()->accept(this);
   current_symbol_table = enclosingTable;
   currentReturnType = enclosingReturnType;
   isInsideMain = enclosingInsideMain;
   *currentStream.top() << "\n}";
}

/** A lambda's capture list, brackets included: what the symbol says it uses of the scope around it. */
void CodeGeneratingVisitor::writeCaptures(const Symbol* owner, const SymbolTable* around) {
   *currentStream.top() << "[";
   if (owner != nullptr && around != nullptr) {
      //one that is returned outlives what it uses, so it keeps copies
      const std::string by = owner->outlivesItsFunction() ? "" : "&";
      const char* separator = "";
      for (const std::string& captured : owner->getCaptures()) {
         const Symbol* const symbol = around->lookup(captured);
         if (staticConstants.contains(symbol)) {
            continue;
         }
         //a view a comprehension's lambda returns outlives the parameter it was handed
         const bool copied
            = symbol != nullptr && symbol->isWalkedByAComprehension() && parameterPassedByValue(symbol->getType());
         *currentStream.top() << separator << (captured == "self" ? "this" : (copied ? "" : by) + captured);
         separator = ", ";
      }
   }
   *currentStream.top() << "]";
}

/**
 * @brief A python lambda, as the c++ one it already is.
 *
 * A parameter the body never reads is left unnamed, which is how c++ says so.
 */
void CodeGeneratingVisitor::visit(const ir::LambdaExpr* le) {
   const SymbolTable* const scope = le->getSymbolTable();
   writeCaptures(scope->lookupInThisScope(ir::LambdaExpr::ownSymbol), scope->getParent());
   *currentStream.top() << "(";
   const char* separator = "";
   for (std::size_t i = 0; i < le->getParameterNames().size(); ++i) {
      const Type& type = le->getParameterTypes()[i];
      *currentStream.top() << separator
                           << (parameterPassedByValue(type) ? type_to_string(type)
                                                            : "const " + type_to_string(type) + "&");
      const Symbol* const parameter = scope->lookupInThisScope(le->getParameterNames()[i]);
      if (!le->getUnpackedNames().empty() || (parameter != nullptr && parameter->wasRead())) {
         *currentStream.top() << " " << le->getParameterNames()[i];
      }
      separator = ", ";
   }
   *currentStream.top() << ") { ";
   if (!le->getUnpackedNames().empty()) {
      //a structured binding warns only where none of its names is read
      const bool unread = std::ranges::none_of(le->getUnpackedNames(), [scope](const std::string& name) {
         const Symbol* const part = scope->lookupInThisScope(name);
         return part != nullptr && part->wasRead();
      });
      *currentStream.top() << (unread ? "[[maybe_unused]] " : "") << "const auto& [";
      separator = "";
      for (const std::string& name : le->getUnpackedNames()) {
         *currentStream.top() << separator << name;
         separator = ", ";
      }
      *currentStream.top() << "] = " << le->getParameterNames().front() << "; ";
   }
   *currentStream.top() << "return ";
   le->getBody()->accept(this);
   *currentStream.top() << "; }";
}

/**
 * @brief A generator expression, as the algorithm the builtin it is handed to is in c++.
 *
 * any(), all() and a counting sum() are given the element as what they ask of each
 * value, where the rest walk a view of the elements. min() and max() go through the
 * runtime header's, which raises where std::ranges::min of an empty range has no answer,
 * and so does a sum of floats, which python adds with a compensation. Several 'for's
 * flatten the views of the later ones.
 */
void CodeGeneratingVisitor::visit(const ir::GeneratorExpr* ge) {
   std::ostream& out = *currentStream.top();
   const ir::Consumer consumer = ge->getConsumer();
   const auto walked = [this, ge, &out](bool filtered) {
      ge->getWalked()->accept(this);
      if (filtered && ge->getCondition() != nullptr) {
         out << " | std::views::filter(";
         ge->getCondition()->accept(this);
         out << ")";
      }
   };
   const auto transformed = [this, ge, &out, &walked] {
      walked(true);
      if (ge->getElement() != nullptr) {
         out << " | std::views::transform(";
         ge->getElement()->accept(this);
         out << ")";
      }
      if (ge->flattens()) {
         out << " | std::views::join";
      }
   };
   switch (consumer) {
      case ir::Consumer::Any:
      case ir::Consumer::All:
         out << (consumer == ir::Consumer::Any ? "std::ranges::any_of(" : "std::ranges::all_of(");
         if (ge->flattens()) {
            //the last 'for' answers the truth, which the flattened view hands on
            transformed();
            out << ", std::identity {}";
            break;
         }
         walked(true);
         out << ", ";
         ge->getElement()->accept(this);
         break;
      case ir::Consumer::Count:
         out << "static_cast<" << type_to_string(ge->getType()) << ">(std::ranges::count_if(";
         walked(false);
         out << ", ";
         ge->getCondition()->accept(this);
         out << ")";
         break;
      case ir::Consumer::Sum:
         if (ge->getType().is(BuiltinType::Float)) {
            //python carries the error of each float addition to the end, as the runtime's does
            out << "fastidious::sum(";
            transformed();
            break;
         }
         out << "std::ranges::fold_left(";
         transformed();
         out << ", 0, std::plus())";
         return;
      case ir::Consumer::Min:
      case ir::Consumer::Max:
         out << (consumer == ir::Consumer::Min ? "fastidious::min(" : "fastidious::max(");
         transformed();
         break;
      case ir::Consumer::Join:
         out << "fastidious::join(";
         ge->getSeparator()->accept(this);
         out << ", ";
         transformed();
         break;
      case ir::Consumer::Collect:
         //the type is named, as a str literal is a const char* to c++ and the list holds std::string.
         //A dict is a range of its own entries, which std::ranges::to would build one of each from
         if (ge->getType().is(BuiltinType::Dict)) {
            out << type_to_string(ge->getType()) << "(std::from_range, ";
         } else {
            out << "std::ranges::to<" << type_to_string(ge->getType()) << ">(";
         }
         transformed();
         break;
      case ir::Consumer::View:
         if (ge->getCondition() == nullptr && ge->getElement() == nullptr && !ge->flattens()) {
            //a range the lambda hands back as it is would be copied
            out << "std::views::all(";
            ge->getWalked()->accept(this);
            break;
         }
         transformed();
         return;
   }
   out << ")";
}

/**
 * @brief Main's body, with the vector it reads sys.argv through in front of it.
 *
 * python's sys.argv is a list of str where main is handed a char**, so the list has to
 * be built. Building it where it is read copies the whole of argv for every access -
 * and g++ 16 at -O2 reports a free-nonheap-object for the temporary, which the
 * generated project's own -Werror makes fatal, so such a program cannot be built there
 * at all.
 *
 * **Whether the body reads it is only known once the body has been written.** The
 * count is handed to main as argc, so a program asking only how many arguments there
 * were never names the vector, and declaring one anyway leaves a variable nothing
 * reads - which cppcheck reports over the generated project. Rendering the body first
 * is what lets the declaration follow what it turned out to need, where the alternative
 * is a second question threaded through every node that can hold an expression.
 *
 * The name is the symbol table's to choose: a program may bind one spelled the same.
 */
std::string CodeGeneratingVisitor::renderedMainBody(const ir::StatementList& body, const SymbolTable* scope) {
   argumentsName = scope == nullptr ? "arguments" : scope->nameNoScopeDeclares("arguments");
   argumentsWereRead = false;
   currentStream.push(std::make_unique<std::ostringstream>());
   body.accept(this);
   const auto* const held = dynamic_cast<const std::ostringstream*>(currentStream.top().get());
   std::string written = held == nullptr ? std::string() : held->str();
   currentStream.pop();
   //cppcheck folds this to always false: it sees the assignment that clears the flag
   //and not the one that sets it, because that one is in visit(ir::MemberAccessExpr),
   //reached through the accept() above. The evidence the value does change is the
   //generated code - a body that reads sys.argv as a list is given the vector and one
   //asking only how many arguments there were is not, and a test pins each. Remove
   //this when cppcheck follows a visitor callback, and check the warning has really
   //gone rather than assuming it has.
   //cppcheck-suppress knownConditionTrueFalse
   if (argumentsWereRead) {
      written.insert(0, "const std::vector<std::string> " + argumentsName + "(argv, argv + argc);\n");
   }
   return written;
}

/**
 * @brief A constructor's base and members, built before its body runs.
 *
 * The members go in the order the class declares them, the public ones first, which
 * is the order c++ builds them in whatever is written and what -Wreorder asks for.
 */
void CodeGeneratingVisitor::writeInitialisers(const ir::FunctionDefNode& fdn) {
   const char* separator = ": ";
   if (!fdn.getBaseName().empty()) {
      *currentStream.top() << '\n';
      writeLeadingComment(fdn.getBaseComment());
      *currentStream.top() << separator << fdn.getBaseName() << '(';
      fdn.getBaseArguments()->accept(this);
      *currentStream.top() << ')';
      separator = ", ";
   }
   for (const bool wantPrivate : {false, true}) {
      for (const ir::MemberInitialiser& initialiser : fdn.getMemberInitialisers()) {
         if (initialiser.isPrivate != wantPrivate) {
            continue;
         }
         *currentStream.top() << '\n';
         writeLeadingComment(initialiser.comment);
         *currentStream.top() << separator << initialiser.member << '(';
         initialiser.value->accept(this);
         *currentStream.top() << ')';
         separator = ", ";
      }
   }
}

void CodeGeneratingVisitor::writeFunctionDefinition(const ir::FunctionDefNode* fdn) {
   //a body is not module level, however it was reached
   const bool enclosingModuleLevel = writingModuleLevel;
   writingModuleLevel = false;
   if (fdn->isMain()) {
      hasProperMainFunction = true;
      isInsideMain = true;
   }
   const ir::StatementList* statements = fdn->getStatements();
   current_symbol_table = statements->getSymbolTable();
   const bool wantsArguments = fdn->isMain() && fdn->isUsingCommandLineArguments();
   const Type enclosingReturnType = currentReturnType;
   currentReturnType = fdn->getReturnType();
   const std::string body
      = wantsArguments ? renderedMainBody(*statements, statements->getSymbolTable()) : std::string();
   const std::string enclosingStream = streamName;
   const std::string enclosingSelf = selfName;
   if (fdn->isStreamOperator()) {
      std::tie(streamName, selfName) = streamOperatorNames(*fdn);
   }
   writeFunctionSignature(fdn);
   writeInitialisers(*fdn);
   *currentStream.top() << " {\n";
   if (!fdn->getInertFlag().empty()) {
      //this object was moved from: it holds nothing now, and python runs __del__ once
      *currentStream.top() << "if (" << fdn->getInertFlag() << ") {\nreturn;\n}\n";
   }
   if (wantsArguments) {
      *currentStream.top() << body;
   } else {
      statements->accept(this);
   }
   currentReturnType = enclosingReturnType;
   streamName = enclosingStream;
   selfName = enclosingSelf;
   isInsideMain = false;
   writingModuleLevel = enclosingModuleLevel;
   *currentStream.top() << "\n}\n\n";
}

namespace {
   /**
    * @brief main's parameters, as its body turned out to need them.
    *
    * main cannot take argc without argv, so a program that asks only how many
    * arguments there were leaves argv unread - and the generated project is built with
    * -Werror. Where the body gathered them into a vector instead, both are read and
    * there is nothing to mark.
    */
   std::string mainParameters(bool argumentsWereRead) {
      return argumentsWereRead ? "int argc, char** argv" : "int argc, [[maybe_unused]] char** argv";
   }
}

namespace {
   /**
    * @brief Whether a block binds no name of its own.
    *
    * fastidious scopes a name to the block that binds it, so statements lifted out of
    * one land in the enclosing scope - where a later statement may bind the same name,
    * and c++ would then see it declared twice. A block that declares nothing can be
    * lifted; one that declares anything keeps its braces.
    */
   bool declaresNoName(const ir::StatementList& statements) {
      return std::ranges::none_of(statements.getStatements(), [](const auto& statement) {
         const auto* const assignment = dynamic_cast<const ir::AssignStatementNode*>(statement.get());
         return (assignment != nullptr && assignment->hasTypeDeclaration())
             || dynamic_cast<const ir::ConstructStatement*>(statement.get()) != nullptr;
      });
   }
}

void CodeGeneratingVisitor::visit(const ir::IfStatement* ifs) {
   //the guard's block is main's body, which is not module level either
   const bool enclosingModuleLevel = writingModuleLevel;
   writingModuleLevel = false;
   if (!hasProperMainFunction && ifs->isMain()) {
      const ir::StatementList* thenStatements = ifs->getThenStatements();
      isInsideMain = true;
      current_symbol_table = thenStatements->getSymbolTable();
      const bool wantsArguments = ifs->isUsingCommandLineArguments();
      const std::string body
         = wantsArguments ? renderedMainBody(*thenStatements, thenStatements->getSymbolTable()) : std::string();
      *currentStream.top() << (wantsArguments ? "int main(" + mainParameters(argumentsWereRead) + ") {"
                                              : std::string("int main() {"))
                           << '\n';
      if (wantsArguments) {
         *currentStream.top() << body;
      } else {
         thenStatements->accept(this);
      }
      if (!thenStatements->isLastStatementReturn()) {
         *currentStream.top() << currentIndent << "return 0;";
      }
      *currentStream.top() << "\n}" << '\n';
      isInsideMain = false;
   }
   if (!ifs->isMain()) {
      *currentStream.top() << "if (";
      ifs->getExpression()->accept(this);
      *currentStream.top() << ") {";
      //as for a while or a for: the comment goes after the brace, where python had it
      writeTrailingComment(ifs->getComment());
      current_symbol_table = ifs->getThenStatements()->getSymbolTable();
      ifs->getThenStatements()->accept(this);
      *currentStream.top() << "}";
      const ir::IfStatement* elseIf = ifs->getElseIf();
      if (elseIf != nullptr) {
         //'else if' is a nested if in c++ too, so printing it inline is the whole
         //translation - and the nested visit ends the line itself
         *currentStream.top() << " else ";
         elseIf->accept(this);
      } else {
         const ir::StatementList* sl = ifs->getElseStatements();
         if (sl != nullptr) {
            //a branch that has returned leaves an 'else' with nothing to be the
            //alternative to, and c++ reads better without one. python said 'else'
            //because sys.exit() is how it returns from main, so this shape is as often
            //the transpiler's doing as the author's
            if (ifs->getThenStatements()->isLastStatementReturn() && declaresNoName(*sl)) {
               *currentStream.top() << "\n";
               current_symbol_table = sl->getSymbolTable();
               sl->accept(this);
            } else {
               *currentStream.top() << " else {\n";
               current_symbol_table = sl->getSymbolTable();
               sl->accept(this);
               *currentStream.top() << "}";
            }
         }
         *currentStream.top() << "\n";
      }
   }
   current_symbol_table = ifs->getThenStatements()->getSymbolTable()->getParent();
   writingModuleLevel = enclosingModuleLevel;
}

void CodeGeneratingVisitor::visit([[maybe_unused]] const ir::ImportStatement* node) {
   // no action required here. the includes are generated elsewhere
}

void CodeGeneratingVisitor::visit(const ir::JoinedStringExpr* jse) {
   jse->getMiddleList()->accept(this);
}

void CodeGeneratingVisitor::visit(const ir::ListExpr* le) {
   //an empty [] carries no element type, so the declaration has to supply it:
   //'std::vector<int> empty = {};' rather than an unspellable std::vector<auto>{}.
   //The same rule an empty set() already followed
   if (le->getElements() == nullptr || le->getElements()->begin() == le->getElements()->end()) {
      *currentStream.top() << "{}";
      return;
   }
   if (!le->isAnInitializerList()) {
      *currentStream.top() << "std::vector<" << type_to_string(le->getElementType()) << ">";
   }
   *currentStream.top() << "{";
   bool isFirst = true;
   for (const auto& i : *le->getElements()) {
      if (!isFirst) {
         *currentStream.top() << ", ";
      }
      i->accept(this);
      isFirst = false;
   }
   *currentStream.top() << "}";
}

/** The stream and the object a class's operator<< is given, named as no scope of the module names anything. */
std::pair<std::string, std::string> CodeGeneratingVisitor::streamOperatorNames(const ir::FunctionDefNode& fdn) const {
   std::string object;
   for (const char letter : currentClassName) {
      const auto byte = static_cast<unsigned char>(letter);
      if (std::isupper(byte) != 0 && !object.empty()) {
         object += '_';
      }
      object += static_cast<char>(std::tolower(byte));
   }
   const SymbolTable* const scope = fdn.getStatements()->getSymbolTable();
   if (scope == nullptr) {
      return {"out", object};
   }
   return {scope->nameNoScopeDeclares("out"), scope->nameNoScopeDeclares(object)};
}

void CodeGeneratingVisitor::writeFunctionSignature(const ir::FunctionDefNode* fdn) {
   if (fdn->isStreamOperator()) {
      //a friend, not a member: the stream is the left operand of <<
      const auto [stream, object] = streamOperatorNames(*fdn);
      *currentStream.top() << (writingOutOfLine ? "" : "friend ") << "std::ostream& operator<<(std::ostream& " << stream
                           << ", const " << currentClassName << "& " << object << ")";
      return;
   }
   //a definition written outside the class names the class it belongs to; 'explicit'
   //and 'static' belong to the declaration alone, which is where c++ wants them
   const std::string qualifier(writingOutOfLine ? currentClassName + "::" : "");
   if (fdn->isDestructor()) {
      //__del__ runs as the object ends and __exit__ however the block is left, which is
      //the one thing a destructor does. Whatever parameters either declared go with
      //them: a destructor is called with nothing
      *currentStream.top() << qualifier << "~" << currentClassName << "()";
      return;
   }
   if (fdn->isConstructor()) {
      //python never converts implicitly, so neither should the class it becomes:
      //'explicit' is both the idiomatic c++ and the faithful translation
      if (!writingOutOfLine) {
         *currentStream.top() << "explicit ";
      }
      *currentStream.top() << qualifier << currentClassName;
   } else {
      if (fdn->isStatic() && !writingOutOfLine) {
         *currentStream.top() << "static ";
      }
      if (fdn->isVirtual() && !writingOutOfLine) {
         *currentStream.top() << "virtual ";
      }
      *currentStream.top() << type_to_string(fdn->isMain() ? BuiltinType::Int : fdn->getReturnType()) << " "
                           << qualifier << fdn->getName();
   }
   *currentStream.top() << "(";
   if (fdn->isMain() && fdn->isUsingCommandLineArguments()) {
      //fastidious forbids parameters on main, so these are the only ones it can have,
      //and they appear exactly when the body asked for sys.argv
      *currentStream.top() << mainParameters(argumentsWereRead);
   }
   const ir::ParameterList* pl = fdn->getParameters();
   if (pl != nullptr) {
      parametersPassedByValue = fdn->getReturnType().is(BuiltinType::Iterator);
      pl->accept(this);
      parametersPassedByValue = false;
   }
   *currentStream.top() << ")";
   //a method that writes nothing of its instance is const, which is what lets a const
   //reference call it - and an instance is passed by const reference. A constructor is
   //building the instance and a destructor is ending it, so neither can promise it;
   //a static member function has no instance at all. Lowering answers the last of
   //those, so onlyReads is already false for one
   if (fdn->onlyReads() && !fdn->isMain() && !fdn->isConstructor()) {
      *currentStream.top() << " const";
   }
   if (fdn->overrides() && !writingOutOfLine) {
      *currentStream.top() << " override";
   }
}

void CodeGeneratingVisitor::visit(const ir::ModuleHeader* mh) {
   *currentStream.top() << "#pragma once\n\n";
   writeSourceIncludes(mh->getSourceIncludes());
   *currentStream.top() << '\n';
   writeDocComment(mh->getDocString());
   //a constant is written out here rather than declared: 'inline' is what gives it one
   //definition however many files include this header
   if (mh->getConstants() != nullptr) {
      for (const auto& i : mh->getConstants()->getStatements()) {
         const auto* const constant = dynamic_cast<const ir::AssignStatementNode*>(i.get());
         const bool known = constant != nullptr && constant->isCompileTimeConstant();
         *currentStream.top() << (known ? "inline constexpr " : "inline const ");
         //a constexpr str is a string_view here as much as in a class body, and this
         //is where a module's constants are written - a local keeps its std::string,
         //which it can be given a new value and added to
         writingAConstantDeclaration = known;
         i->accept(this);
         writingAConstantDeclaration = false;
         *currentStream.top() << ";\n";
      }
   }
   writingADeclaration = true;
   for (const auto& i : *mh->getFunctions()) {
      writeFunctionSignature(i.get());
      *currentStream.top() << ";\n";
   }
   writingADeclaration = false;
}

void CodeGeneratingVisitor::visit(const ir::MemberAccessExpr* mae) {
   const auto* const left = dynamic_cast<const ir::NameExpr*>(mae->getLeftExpression());
   const auto* const right = dynamic_cast<const ir::NameExpr*>(mae->getRightExpression());
   if (left != nullptr && right != nullptr && left->getName() == "sys") {
      const std::string& lastName = right->getName();
      if (lastName == "argv") {
         //built once at the top of main, where building it here copied the whole of
         //argv for every access
         argumentsWereRead = true;
         *currentStream.top() << argumentsName;
         if (right->getSubscript() != nullptr) {
            //and one element of it is read through at(), because 'argv[3]' with three
            //arguments reads whatever follows argv in memory - the environment block,
            //measured - where python raises IndexError
            *currentStream.top() << ".at(";
            right->getSubscript()->accept(this);
            *currentStream.top() << ")";
         }
         return;
      }
      if (lastName == "exit") {
         //the brackets round the argument are the call's to write, below - naming one
         //here as well is what made 'std::exit((code);', which is not even syntax
         *currentStream.top() << (isInsideMain ? "return " : "std::exit");
         return;
      }
   }
   if (left != nullptr && left->getName() == "self") {
      //a member function is already bound to its object, so 'self' becomes 'this'
      *currentStream.top() << (selfName.empty() ? std::string("this->") : selfName + '.');
      mae->getRightExpression()->accept(this);
      return;
   }
   if (mae->isThroughClassName()) {
      //a class attribute is a static data member, which c++ reaches through the scope
      //operator - there is no object to reach it through. Lowering decided this, the
      //ir having no symbol table to ask
      mae->getLeftExpression()->accept(this);
      *currentStream.top() << "::";
      mae->getRightExpression()->accept(this);
      return;
   }
   //a member binds tighter than any operator, so an expression is bracketed to be asked
   const bool bracketed = dynamic_cast<const ir::BinaryExpr*>(mae->getLeftExpression()) != nullptr
                       || dynamic_cast<const ir::ConditionalExpr*>(mae->getLeftExpression()) != nullptr;
   if (bracketed) {
      *currentStream.top() << '(';
   }
   mae->getLeftExpression()->accept(this);
   if (bracketed) {
      *currentStream.top() << ')';
   }
   *currentStream.top() << '.';
   mae->getRightExpression()->accept(this);
}

void CodeGeneratingVisitor::visit(const ir::NameExpr* ne) {
   *currentStream.top() << ne->getName();
   const ir::ExpressionNode* subscript = ne->getSubscript();
   if (subscript == nullptr) {
      return;
   }
   //at() answers an index or a key that is not there the way python does, by raising,
   //where '[]' reads whatever lies at that address - undefined behaviour for a vector
   //or a str, and a silently created entry for a dict. One subscript keeps '[]': the
   //target of an assignment into a dict, where python puts the entry there too
   const bool creates = ne->subscriptCreates();
   *currentStream.top() << (creates ? "[" : ".at(");
   writeUnwrapped(subscript);
   *currentStream.top() << (creates ? "]" : ")");
}

/**
 * @brief A slice, as the container its elements are copied into.
 *
 * Called rather than piped into, so that nothing written around it can bind more
 * tightly than the pipe: `==` does.
 */
void CodeGeneratingVisitor::visit(const ir::SliceExpr* se) {
   std::ostream& out = *currentStream.top();
   out << (se->getType().is(BuiltinType::Str) ? "std::ranges::to<std::string>(" : "std::ranges::to<std::vector>(");
   se->getContainer()->accept(this);
   if (se->getDropped().has_value()) {
      out << " | std::views::drop(" << *se->getDropped() << ")";
   }
   if (se->getTaken().has_value()) {
      out << " | std::views::take(" << *se->getTaken() << ")";
   }
   if (se->isReversed()) {
      out << " | std::views::reverse";
   }
   out << ")";
}

void CodeGeneratingVisitor::visit(const ir::SubscriptExpr* se) {
   //at(), as for a subscripted name: python raises for an index or a key that is not there
   se->getContainer()->accept(this);
   const bool creates = se->subscriptCreates();
   *currentStream.top() << (creates ? "[" : ".at(");
   writeUnwrapped(se->getIndex());
   *currentStream.top() << (creates ? "]" : ")");
}

void CodeGeneratingVisitor::visit(const ir::NoneExpr*) {
   //'return None' never gets here - visit(ir::ReturnStatement) writes a bare 'return'
   //for it. The only other place a None survives to codegen is where the thing it is
   //given to is a std::optional, everything else having been refused, and there it is
   //the empty one
   *currentStream.top() << "std::nullopt";
}

void CodeGeneratingVisitor::visit(const ir::NumberExpr* ne) {
   if (!ne->getSpelling().empty()) {
      *currentStream.top() << ne->getSpelling();
      return;
   }
   std::visit([this](auto&& arg) {
      //NOT operator<<, which gives a double six significant digits and silently
      //rounds the literal away: 1.23456789012 would be written as 1.23457. The
      //value is known here, so the shortest text that reads back as the same
      //double is written instead.
      const std::string written = std::format("{}", arg);
      *currentStream.top() << written;
      //the shortest text for a whole double is '1', which c++ reads as an int - so
      //'x = 1.0' would declare one, and python's 1.0 would print as 1 and divide as
      //an integer. The point says in c++ what the python said
      if (std::is_floating_point_v<std::remove_cvref_t<decltype(arg)>>
          && written.find_first_of(".eEni") == std::string::npos) {
         *currentStream.top() << ".0";
      }
   }, ne->getNumber());
}

void CodeGeneratingVisitor::visit(const ir::OutputFile* of) {
   const std::filesystem::path file_path(output_path / of->getFilePath());
   create_directory(file_path.parent_path());
   currentStream.push(std::make_unique<std::ofstream>(file_path, std::ofstream::out));
   of->getContent()->accept(this);
   currentStream.pop();
   assert(currentStream.empty());
   if (hasErrors) {
      return;
   }

   //what is written is already valid c++, so skipping this costs the reader and
   //nothing else
   if (!formatsTheOutput) {
      return;
   }
   std::string command("clang-format -i --style=Chromium ");
   command.append(file_path.native());
   const int result = safe_system(command.c_str());

   if (result == 0) {
#ifndef NDEBUG
      std::cout << "clang-format executed successfully.\n";
#endif
   } else {
      std::cerr << "Failed to run clang-format\n ";
   }
}

void CodeGeneratingVisitor::visit(const ir::ParameterList* pl) {
   bool isFirst = true;
   for (auto const& i : pl->getParameters()) {
      if (!isFirst) {
         *currentStream.top() << ", ";
      }
      isFirst = false;
      i->accept(this);
   }
}

void CodeGeneratingVisitor::visit(const ir::ParameterNode* pn) {
   //a leading underscore is python's way of saying a parameter is there to be ignored,
   //and pylint reads it that way too - so the generated c++ says the same thing rather
   //than drawing -Wunused-parameter, which the author could do nothing about
   if (pn->getName().starts_with('_') || pn->isReadOnlyByAsserts()) {
      *currentStream.top() << "[[maybe_unused]] ";
   }
   const Type& type = pn->getType();
   //python hands a function the caller's own container, so a reference is the faithful
   //translation as well as the cheap one - and const unless the body really does change
   //it, which is what says in the signature whether the caller's value can come back
   //different
   if (type.is(BuiltinType::Callable)) {
      *currentStream.top() << callableToString(type, true);
   } else if (parameterPassedByValue(type) || parametersPassedByValue) {
      *currentStream.top() << type_to_string(type);
   } else if (pn->isChangedInPlace()) {
      *currentStream.top() << type_to_string(type) << "&";
   } else {
      *currentStream.top() << "const " << type_to_string(type) << "&";
   }
   *currentStream.top() << " " << pn->getName();
   //c++ takes a default argument once per translation unit, and the declaration is
   //where a reader looks for it - so the definition below it writes the name alone
   if (writingADeclaration && pn->getDefaultValue() != nullptr) {
      *currentStream.top() << " = ";
      pn->getDefaultValue()->accept(this);
   }
}

void CodeGeneratingVisitor::visit([[maybe_unused]] const ir::BreakStatement* node) {
   *currentStream.top() << "break";
}

void CodeGeneratingVisitor::visit([[maybe_unused]] const ir::ContinueStatement* node) {
   *currentStream.top() << "continue";
}

void CodeGeneratingVisitor::visit([[maybe_unused]] const ir::PassStatement* node) {
   //this is an empty statement
}

void CodeGeneratingVisitor::streamExpression(const ir::ExpressionNode* expression, bool concatenated) {
   const auto* const binary = dynamic_cast<const ir::BinaryExpr*>(expression);
   if (binary != nullptr && binary->getOperation() == BinaryOperation::Plus && binary->getType().is(BuiltinType::Str)) {
      streamExpression(binary->getLeftExpression(), true);
      streamExpression(binary->getRightExpression(), true);
      return;
   }
   //a str was wrapped in a std::string so it could be stored; streaming it needs no
   //copy, std::cout taking a view, a literal and a char as they are. The char is the
   //last argument of 'std::string(1, c)'
   const auto* const owning = dynamic_cast<const ir::CallExpr*>(expression);
   if (owning != nullptr && owning->ownsACopy() && owning->getArguments() != nullptr
       && !owning->getArguments()->getArguments().empty()) {
      streamExpression(owning->getArguments()->getArguments().back().get(), concatenated);
      return;
   }
   //a piece of a concatenation is a value rather than something being printed, so an
   //optional is unwrapped here where a printed one answers None: python raises on
   //'None + "!"' and prints None for 'print(None)'
   if (concatenated && expression->getType().is(BuiltinType::Optional)) {
      *currentStream.top() << " << ";
      writeUnwrapped(expression);
      return;
   }
   const auto* const joined = dynamic_cast<const ir::JoinedStringExpr*>(expression);
   if (joined != nullptr) {
      for (const auto& node : joined->getMiddleList()->getMiddleNodes()) {
         *currentStream.top() << " << ";
         node->accept(this);
      }
      return;
   }
   *currentStream.top() << " << ";
   //c++ binds << tighter than a comparison, so 'std::cout << a == b' reads as
   //'(std::cout << a) == b' - which is not what python's print(a == b) asks, and does
   //not compile either. The same reasoning brackets a binary operand of ! and unary -
   const bool needsBrackets = needsBracketsAsOperand(BinaryOperation::StreamInsertion, expression, true);
   if (needsBrackets) {
      *currentStream.top() << '(';
   }
   writeExpression(expression, false);
   if (needsBrackets) {
      *currentStream.top() << ')';
   }
}

namespace {
   /** Whether this is the empty str literal, which streams nothing. */
   bool isNothingWrittenOut(const ir::ExpressionNode* expression) {
      const auto* const text = dynamic_cast<const ir::StringExpr*>(expression);
      return text != nullptr && text->getString().empty();
   }
}

/** print()'s separator or end, or what python writes where none was given. */
void CodeGeneratingVisitor::streamAroundPrinted(const ir::ExpressionNode* given, const char* byDefault) {
   if (given == nullptr) {
      *currentStream.top() << " << " << byDefault;
   } else if (!isNothingWrittenOut(given)) {
      streamExpression(given, false);
   }
}

void CodeGeneratingVisitor::visit(const ir::PrintStatement* ps) {
   *currentStream.top() << "std::cout";
   bool isFirst = true;
   for (const auto& expression : ps->getExpressions()) {
      if (!isFirst) {
         streamAroundPrinted(ps->getSeparator(), "\" \"");
      }
      isFirst = false;
      streamExpression(expression.get(), false);
   }
   streamAroundPrinted(ps->getEnd(), "'\\n'");
}

void CodeGeneratingVisitor::visit(const ir::ReturnStatement* rs) {
   const ir::ExpressionNode* en = rs->getExpression();
   //'return None' in a function declared -> None is python's way of writing a bare
   //return, so that is what it becomes. Writing the None out would give 'return ;'
   //
   //**Unless the function returns an optional**, where the very same words mean the
   //empty one and a bare return does not compile at all: 'return-statement with no
   //value, in function returning std::optional<int>'. Letting it fall through writes
   //'return std::nullopt', visit(ir::NoneExpr) already spelling a None that way.
   if (currentReturnType.is(BuiltinType::Iterator)) {
      *currentStream.top() << "co_return";
      return;
   }
   if (!streamName.empty() && en != nullptr) {
      //what __str__ answers is written to the stream, which is what operator<< answers
      *currentStream.top() << "return " << streamName;
      streamExpression(en, false);
      return;
   }
   const bool returnsAnOptional = currentReturnType.is(BuiltinType::Optional);
   if (en == nullptr || (dynamic_cast<const ir::NoneExpr*>(en) != nullptr && !returnsAnOptional)) {
      //main() is declared -> None in python and is 'int main' in c++, which has to
      //answer something when it leaves early
      *currentStream.top() << (isInsideMain ? "return 0" : "return");
      return;
   }
   //a constant str is held as a string_view, which does not convert to a std::string
   //by itself - so a function declared to answer one says so here
   const bool asAString = currentReturnType.is(BuiltinType::Str) && currentReturnType.getCppName().empty()
                       && en->getType().getCppName() == "std::string_view";
   *currentStream.top() << "return ";
   if (asAString) {
      *currentStream.top() << "std::string(";
   }
   en->accept(this);
   if (asAString) {
      *currentStream.top() << ')';
   }
}

void CodeGeneratingVisitor::visit(const ir::AssertStatement* as) {
   const ir::ExpressionNode* const message = as->getMessage();
   if (as->isStatic()) {
      *currentStream.top() << "static_assert(";
      as->getCondition()->accept(this);
      if (message != nullptr) {
         *currentStream.top() << ", ";
         message->accept(this);
      }
      *currentStream.top() << ')';
      return;
   }
   //assert() takes one argument, so a message rides along as a string that is always
   //true, and the failure report prints the whole expression - message included
   const auto* const binary = dynamic_cast<const ir::BinaryExpr*>(as->getCondition());
   const bool bracketed = message != nullptr && binary != nullptr && binary->getOperation() == BinaryOperation::Or;
   *currentStream.top() << "assert(" << (bracketed ? "(" : "");
   as->getCondition()->accept(this);
   if (message != nullptr) {
      *currentStream.top() << (bracketed ? ")" : "") << " && ";
      message->accept(this);
   }
   *currentStream.top() << ')';
}

void CodeGeneratingVisitor::visit(const ir::YieldStatement* ys) {
   const ir::ExpressionNode* const yielded = ys->getExpression();
   //a constant str is a std::string_view, which a generator of std::string will not
   //take without being asked
   const bool asAString = yielded->getType().getCppName() == "std::string_view";
   *currentStream.top() << "co_yield ";
   if (asAString) {
      *currentStream.top() << "std::string(";
   }
   yielded->accept(this);
   if (asAString) {
      *currentStream.top() << ')';
   }
}

void CodeGeneratingVisitor::visit(const ir::SetExpr* se) {
   //std::unordered_set is the like-for-like translation, python's set being a hash
   //table too. The iteration order is therefore as unspecified here as it is there,
   //and fastidious::to_string prints it in that order rather than sorting - a program
   //that wants an order asks for one with sorted(), in both languages
   //an empty set() carries no element type, so the declaration has to supply it:
   //'std::unordered_set<int> seen = {};' rather than an unspellable one over 'auto'
   if (se->getElements() == nullptr || se->getElements()->begin() == se->getElements()->end()) {
      *currentStream.top() << "{}";
      return;
   }
   *currentStream.top() << type_to_string(Type::setOf(se->getElementType())) << "{";
   bool isFirst = true;
   for (const auto& element : *se->getElements()) {
      if (!isFirst) {
         *currentStream.top() << ", ";
      }
      element->accept(this);
      isFirst = false;
   }
   *currentStream.top() << "}";
}

void CodeGeneratingVisitor::visit(const ir::Block* block) {
   *currentStream.top() << "{\n";
   SymbolTable* const enclosing = std::exchange(current_symbol_table, block->getStatements()->getSymbolTable());
   block->getStatements()->accept(this);
   current_symbol_table = enclosing;
   *currentStream.top() << "}";
}

void CodeGeneratingVisitor::visit(const ir::StatementList* sl) {
   for (const auto& item : sl->getStatements()) {
      item->accept(this);
      if (item->needsStatementTerminator()) {
         *currentStream.top() << ";";
         if (!item->getComment().empty()) {
            *currentStream.top() << " " << lineComment(item->getComment());
         }
      }
      *currentStream.top() << "\n";
   }
}

/**
 * @brief Writes a python string as a c++ string literal, quotes and all.
 *
 * The text arrives as it was written in python, escapes and all, so what python
 * escaped stays escaped and needs no help. What does need help is a bare double
 * quote, which only a single-quoted python string can contain: 'say "hi"' would
 * otherwise be written as "say "hi"" and not compile.
 *
 * Whether a quote is bare depends on how many backslashes precede it - an even
 * number leaves it bare, an odd number has already escaped it.
 *
 * **A literal string reaches codegen by two roads**, as a StringExpr and as the text
 * between an f-string's placeholders, so this is one function rather than the same
 * loop written twice - which is how the f-string half came to be missing it.
 */
void CodeGeneratingVisitor::writeStringLiteral(const std::string& text) {
   *currentStream.top() << '"';
   std::size_t backslashes = 0;
   for (const char character : text) {
      if (character == '"' && backslashes % 2 == 0) {
         *currentStream.top() << '\\';
      }
      backslashes = character == '\\' ? backslashes + 1 : 0;
      *currentStream.top() << character;
   }
   *currentStream.top() << '"';
}

void CodeGeneratingVisitor::visit(const ir::StringExpr* se) {
   if (se->isACharacter()) {
      *currentStream.top() << '\'' << se->getString() << '\'';
      return;
   }
   writeStringLiteral(se->getString());
}

void CodeGeneratingVisitor::visit(const ir::TupleExpr* te) {
   //the element types are spelled out rather than left to std::make_tuple, which
   //would deduce const char* for a string literal where python has a str
   *currentStream.top() << type_to_string(te->getType()) << "{";
   bool isFirst = true;
   for (const auto& element : *te->getElements()) {
      if (!isFirst) {
         *currentStream.top() << ", ";
      }
      element->accept(this);
      isFirst = false;
   }
   *currentStream.top() << "}";
}

void CodeGeneratingVisitor::visit(const ir::UnaryExpr* ue) {
   switch (ue->getOperation()) {
      case UnaryOperation::Invert:
         *currentStream.top() << '~';
         break;
      case UnaryOperation::Minus:
         *currentStream.top() << '-';
         break;
      case UnaryOperation::Not:
         //always a plain '!': a container operand was turned into a call to empty()
         //during lowering, so by here every operand is something c++ can negate
         *currentStream.top() << '!';
         break;
   }
   //'not a == b' is 'not (a == b)' in python, and c++ binds ! tighter than == - so
   //without the brackets it would read as '(!a) == b', which compiles and answers a
   //different question. The same holds for '-(a + b)'.
   //
   //A unary operand needs them for a plainer reason: '- -75197' written without them is
   //'--75197', which c++ reads as a decrement of something that cannot be decremented
   const bool needsBrackets = dynamic_cast<const ir::BinaryExpr*>(ue->getExpression()) != nullptr
                           || dynamic_cast<const ir::UnaryExpr*>(ue->getExpression()) != nullptr
                           || dynamic_cast<const ir::ConditionalExpr*>(ue->getExpression()) != nullptr;
   if (needsBrackets) {
      *currentStream.top() << '(';
   }
   //only a negation needs the value: '!' takes an optional as it stands, c++ giving
   //one an explicit operator bool that answers exactly what python's 'not' asks
   if (ue->getOperation() == UnaryOperation::Minus) {
      writeUnwrapped(ue->getExpression());
   } else {
      ue->getExpression()->accept(this);
   }
   if (needsBrackets) {
      *currentStream.top() << ')';
   }
}

void CodeGeneratingVisitor::visit(const ir::RaiseStatement* rs) {
   *currentStream.top() << "throw";
   //a bare one throws again what the handler caught
   if (rs->getRaised() != nullptr) {
      *currentStream.top() << ' ';
      rs->getRaised()->accept(this);
   }
}

/**
 * A finally block becomes the action of a guard declared before the try, in a scope
 * of its own, so that it runs however that scope is left - after a handler, too.
 */
void CodeGeneratingVisitor::visit(const ir::TryStatement* ts) {
   SymbolTable* const enclosing = current_symbol_table;
   const auto& cleanup = ts->getFinally();
   if (cleanup.has_value()) {
      *currentStream.top() << "{";
      writeTrailingComment(ts->getComment());
      //a guard inside another one's scope would shadow it, which -Wshadow refuses
      std::string guard = current_symbol_table->nameNoScopeDeclares("cleanup");
      while (std::ranges::contains(finallyGuards, guard)) {
         guard = current_symbol_table->nameNoScopeDeclares(guard + "_");
      }
      finallyGuards.push_back(guard);
      *currentStream.top() << "const auto " << guard << " = fastidious::finally([&] {";
      writeTrailingComment(cleanup->comment);
      current_symbol_table = cleanup->statements->getSymbolTable();
      cleanup->statements->accept(this);
      current_symbol_table = enclosing;
      *currentStream.top() << "});\n";
   }
   if (ts->getHandlers().empty()) {
      current_symbol_table = ts->getStatements()->getSymbolTable();
      ts->getStatements()->accept(this);
      current_symbol_table = enclosing;
      finallyGuards.pop_back();
      *currentStream.top() << "}\n";
      return;
   }
   *currentStream.top() << "try {";
   if (!cleanup.has_value()) {
      writeTrailingComment(ts->getComment());
   }
   current_symbol_table = ts->getStatements()->getSymbolTable();
   ts->getStatements()->accept(this);
   for (const auto& i : ts->getHandlers()) {
      //caught by reference, so an object of a derived class arrives whole
      *currentStream.top() << "} catch (const " << i.className << '&' << (i.variable.empty() ? "" : " " + i.variable)
                           << ") {";
      writeTrailingComment(i.comment);
      current_symbol_table = i.statements->getSymbolTable();
      i.statements->accept(this);
   }
   current_symbol_table = enclosing;
   *currentStream.top() << "}\n";
   if (cleanup.has_value()) {
      finallyGuards.pop_back();
      *currentStream.top() << "}\n";
   }
}

void CodeGeneratingVisitor::visit(const ir::WhileStatement* ws) {
   *currentStream.top() << "while (";
   ws->getExpression()->accept(this);
   *currentStream.top() << ") {";
   //a comment written on the 'while' line goes after the brace, where python had it -
   //the same placement a for loop already used
   writeTrailingComment(ws->getComment());
   current_symbol_table = ws->getStatements()->getSymbolTable();
   ws->getStatements()->accept(this);
   *currentStream.top() << "}\n";
}

void CodeGeneratingVisitor::visit(const ir::WithStatement* ws) {
   //a bare scope is the whole of it: the stream's destructor closes the file however
   //the block is left, which is what python's __exit__ does here. A try/catch would
   //add nothing but noise
   *currentStream.top() << "{";
   writeTrailingComment(ws->getComment());
   *currentStream.top() << type_to_string(ws->getType()) << " " << ws->getVariableName();
   //'Guard guard();' would declare a function rather than build anything, so a manager
   //whose constructor takes nothing is handed nothing at all - and braces rather than
   //parentheses for the same reason one step further on: a lone 'std::ofstream
   //handle(std::string(name))' declares a function taking a std::string called name.
   //Nothing opened here has a constructor taking an initializer_list, so the braces
   //choose what the parentheses chose
   if (!ws->getArguments()->getArguments().empty() || ws->appends()) {
      *currentStream.top() << "{";
      ws->getArguments()->accept(this);
      if (ws->appends()) {
         //'a' adds to the file; without the flag an ofstream would truncate it
         *currentStream.top() << ", std::ios::app";
      }
      *currentStream.top() << "}";
   }
   *currentStream.top() << ";\n";
   if (ws->getErrorMessage() != nullptr) {
      //python raises FileNotFoundError; a stream only sets failbit and reads or writes
      //nothing, so saying so is left to the generated code. A manager of the author's
      //own has no such failure, and gets no check
      *currentStream.top() << "if (!" << ws->getVariableName() << ") {\nthrow std::runtime_error(";
      ws->getErrorMessage()->accept(this);
      *currentStream.top() << ");\n}\n";
   }
   current_symbol_table = ws->getStatements()->getSymbolTable();
   ws->getStatements()->accept(this);
   *currentStream.top() << "}\n";
}
