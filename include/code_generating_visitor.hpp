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

#include <filesystem>
#include <fstream>
#include <sstream>
#include <set>
#include <mutex>
#include <stack>
#include <string>
#include <utility>
#include <vector>
#include "ast/function_def_node.hpp"
#include "cpp_node_visitor.hpp"
#include "symbol.hpp"
#include "symbol_table.hpp"

//an opaque declaration is enough: the operator only names which spelling to write,
//and the enumerators are compared where the writing happens
enum class BinaryOperation;

namespace ir {
   struct ClassAttribute;
   class ExpressionNode;
   class ArgumentListNode;
   class AssignStatementNode;
   class BinaryExpr;
   class Block;
   class BoolExpr;
   class CallExpr;
   class ClassDef;
   class ClassSource;
   class CommentNode;
   class ConstructStatement;
   class PushedListStatement;
   class DelStatement;
   class UnpackingAssignment;
   class GeneratorExpr;
   class CountedForStatement;
   class DictExpr;
   class ExpressionNode;
   class ExpressionStatement;
   class FastModuleNode;
   class ForStatementNode;
   class FstringMiddleList;
   class FstringMiddleNode;
   class FunctionDefNode;
   class IfStatement;
   class ImportStatement;
   class JoinedStringExpr;
   class LineForStatement;
   class ListExpr;
   class MemberAccessExpr;
   class ModuleHeader;
   class NameExpr;
   class NoneExpr;
   class NumberExpr;
   class OutputFile;
   class ParameterList;
   class ParameterNode;
   class BreakStatement;
   class ContinueStatement;
   class PassStatement;
   class PrintStatement;
   class AssertStatement;
   class ReturnStatement;
   class YieldStatement;
   class SetExpr;
   class StatementList;
   class StatementNode;
   class StringExpr;
   class TupleExpr;
   class LambdaExpr;
   class SliceExpr;
   class SubscriptExpr;
   class UnaryExpr;
   class RaiseStatement;
   class TryStatement;
   class WhileStatement;
   class WithStatement;
}

class CodeGeneratingVisitor : public CppNodeVisitor {
public:
   CodeGeneratingVisitor(SymbolTable*, const std::string&, std::string, bool formatTheOutput = true);
   bool has_errors() const;
   void setSymbolTable(SymbolTable*);
   /** Every header any module of the project includes, which only the caller can see. */
   void setProjectIncludes(std::set<std::string>);
   int safe_system(const char*);
   void visit(const ir::ArgumentListNode*) override;
   void visit(const ir::AssignStatementNode*) override;
   void writeUnwrapped(const ir::ExpressionNode*);
   void writeOperandOf(BinaryOperation, const ir::ExpressionNode*, bool isRightOperand);
   bool writeAugmentedValue(const ir::AssignStatementNode& assignment);
   void visit(const ir::BinaryExpr*) override;
   void visit(const ir::BoolExpr*) override;
   void visit(const ir::CallExpr*) override;
   void visit(const ir::ClassDef*) override;
   void visit(const ir::ClassSource*) override;
   void visit(const ir::CommentNode*) override;
   void visit(const ir::ConditionalExpr*) override;
   void visit(const ir::ConstructStatement*) override;
   void visit(const ir::PushedListStatement*) override;
   void visit(const ir::DelStatement*) override;
   void visit(const ir::UnpackingAssignment*) override;
   void visit(const ir::GeneratorExpr*) override;
   void visit(const ir::CountedForStatement*) override;
   void visit(const ir::DictExpr*) override;
   void visit(const ir::ExpressionStatement*) override;
   void visit(const ir::FastModuleNode*) override;
   void visit(const ir::ForStatementNode*) override;
   void visit(const ir::FstringMiddleList*) override;
   void visit(const ir::FstringMiddleNode*) override;
   void visit(const ir::FunctionDefNode*) override;
   void visit(const ir::IfStatement*) override;
   void visit(const ir::ImportStatement*) override;
   void visit(const ir::JoinedStringExpr*) override;
   void visit(const ir::LineForStatement*) override;
   void visit(const ir::ListExpr*) override;
   void visit(const ir::MemberAccessExpr*) override;
   void visit(const ir::ModuleHeader*) override;
   void visit(const ir::NameExpr*) override;
   void visit(const ir::NoneExpr*) override;
   void visit(const ir::NumberExpr*) override;
   void visit(const ir::OutputFile*) override;
   void visit(const ir::ParameterList*) override;
   void visit(const ir::ParameterNode*) override;
   void visit(const ir::BreakStatement*) override;
   void visit(const ir::ContinueStatement*) override;
   void visit(const ir::PassStatement*) override;
   void visit(const ir::PrintStatement*) override;
   void visit(const ir::AssertStatement*) override;
   void visit(const ir::ReturnStatement*) override;
   void visit(const ir::YieldStatement*) override;
   void visit(const ir::SetExpr*) override;
   void visit(const ir::StatementList*) override;
   void visit(const ir::Block*) override;
   void visit(const ir::StringExpr*) override;
   void visit(const ir::TupleExpr*) override;
   void visit(const ir::LambdaExpr*) override;
   void visit(const ir::SliceExpr*) override;
   void visit(const ir::SubscriptExpr*) override;
   void visit(const ir::UnaryExpr*) override;
   void visit(const ir::RaiseStatement*) override;
   void visit(const ir::TryStatement*) override;
   void visit(const ir::WhileStatement*) override;
   void visit(const ir::WithStatement*) override;

private:
   void copyRuntimeHeader(const std::string& include);
   void create_directory(const std::filesystem::path& dir_to_create);
   static std::string commentSafe(const std::string& text);
   static std::string lineComment(const std::string& text);
   //set while a module's constants are written, where a str is spelled as the view a
   //constexpr one has to be
   bool writingAConstantDeclaration {false};
   bool writingModuleLevel {false};
   void writeStringLiteral(const std::string& text);
   void writeDocComment(const std::string& docstring);
   void writeMemberFunctions(const ir::ClassDef*, bool wantPrivate);
   void writeMoveConstructor(const ir::ClassDef*);
   void writeVirtualDestructor(const ir::ClassDef*);
   void writeInheritedConstructors(const ir::ClassDef*);
   void writeClassAttribute(const ir::ClassAttribute&);
   void writeLeadingComment(const std::string&);
   void writeTrailingComment(const std::string&);
   void writeExpression(const ir::ExpressionNode*, bool forConcatenation);
   /** The declarations a file writes before it defines anything. */
   void writeDeclarations(const ir::FunctionDefList*);
   void writeDeclarationOf(const ir::AssignStatementNode&, const ir::NameExpr& target);
   void writeFunctionDefinition(const ir::FunctionDefNode*);
   void writeInitialisers(const ir::FunctionDefNode&);
   void writeLambda(const ir::FunctionDefNode&);
   void writeCaptures(const Symbol* owner, const SymbolTable* around);
   void writeFunctionSignature(const ir::FunctionDefNode*);
   [[nodiscard]] std::pair<std::string, std::string> streamOperatorNames(const ir::FunctionDefNode&) const;
   std::string renderedMainBody(const ir::StatementList& body, const SymbolTable* scope);
   void writeSourceIncludes(const std::set<std::string>& includes);
   void streamExpression(const ir::ExpressionNode*, bool concatenated);
   void streamAroundPrinted(const ir::ExpressionNode* given, const char* byDefault);
   SymbolTable* current_symbol_table;
   //the guards of the finally blocks whose scope is being written
   std::vector<std::string> finallyGuards;
   bool hasErrors;
   std::stack<std::unique_ptr<std::ostream>> currentStream;
   std::filesystem::path output_path;
   //whether each written file is handed to clang-format. '--skip-clang-format' turns
   //it off, which is what a machine with no clang-format installed wants: without it
   //every output file reports a failure nobody can act on
   bool formatsTheOutput {true};
   std::set<std::string> projectIncludes;
   std::string main_file_name;
   std::string currentClassName;
   /** A method written outside its class names it, and drops 'explicit'. */
   bool writingOutOfLine {false};
   /** A default argument belongs to the declaration, and c++ allows it only once. */
   bool writingADeclaration {false};
   std::string currentIndent;
   bool hasProperMainFunction;
   bool isInsideMain;
   //what main calls the vector it builds from argv. Picked before its body is
   //written, so that a program binding a name of its own spelled the same is given
   //way to, and read again wherever sys.argv stands
   std::string argumentsName;
   //whether the body turned out to read that vector. The count is handed to main as
   //argc, so a program asking only how many arguments there were never names it
   bool argumentsWereRead {false};
   //captured constants written static, which a lambda reaches without capturing them
   std::set<const Symbol*> staticConstants;
   //inside a class's operator<<, the stream it writes to and the object it writes,
   //which 'self' stands for there: a friend has no 'this'
   std::string streamName;
   std::string selfName;
   //What the function being written returns. 'return None' is python's way of writing
   //a bare return in a '-> None' function, but the same words in a '-> int | None' one
   //mean the empty optional - and the statement cannot tell which without this.
   Type currentReturnType;
   //a coroutine's parameters are copied into its frame, so a reference one would
   //outlive what it refers to as soon as the caller's argument was a temporary
   bool parametersPassedByValue {false};
   std::mutex system_mutex;
};
