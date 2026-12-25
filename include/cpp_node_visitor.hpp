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

namespace ir {
   class ArgumentListNode;
   class AssignStatementNode;
   class BinaryExpr;
   class Block;
   class BoolExpr;
   class CallExpr;
   class ClassDef;
   class ClassSource;
   class CommentNode;
   class ConditionalExpr;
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

class CppNodeVisitor {
protected:
   //FastidiousNodeVisitor has had one all along, in this same place; this one had not,
   //which is what -Wnon-virtual-dtor names. Protected rather than public on purpose:
   //nothing owns a visitor through a base pointer, so the warning is about the
   //interface being deletable at all rather than about a missing vtable slot
   virtual ~CppNodeVisitor();
   virtual void visit(const ir::ArgumentListNode*) = 0;
   virtual void visit(const ir::AssignStatementNode*) = 0;
   virtual void visit(const ir::BinaryExpr*) = 0;
   virtual void visit(const ir::BoolExpr*) = 0;
   virtual void visit(const ir::CallExpr*) = 0;
   virtual void visit(const ir::ClassDef*) = 0;
   virtual void visit(const ir::ClassSource*) = 0;
   virtual void visit(const ir::CommentNode*) = 0;
   virtual void visit(const ir::ConditionalExpr*) = 0;
   virtual void visit(const ir::ConstructStatement*) = 0;
   virtual void visit(const ir::PushedListStatement*) = 0;
   virtual void visit(const ir::DelStatement*) = 0;
   virtual void visit(const ir::UnpackingAssignment*) = 0;
   virtual void visit(const ir::GeneratorExpr*) = 0;
   virtual void visit(const ir::CountedForStatement*) = 0;
   virtual void visit(const ir::DictExpr*) = 0;
   virtual void visit(const ir::ExpressionStatement*) = 0;
   virtual void visit(const ir::FastModuleNode*) = 0;
   virtual void visit(const ir::ForStatementNode*) = 0;
   virtual void visit(const ir::FstringMiddleList*) = 0;
   virtual void visit(const ir::FstringMiddleNode*) = 0;
   virtual void visit(const ir::FunctionDefNode*) = 0;
   virtual void visit(const ir::IfStatement*) = 0;
   virtual void visit(const ir::ImportStatement*) = 0;
   virtual void visit(const ir::JoinedStringExpr*) = 0;
   virtual void visit(const ir::LineForStatement*) = 0;
   virtual void visit(const ir::ListExpr*) = 0;
   virtual void visit(const ir::MemberAccessExpr*) = 0;
   virtual void visit(const ir::ModuleHeader*) = 0;
   virtual void visit(const ir::NameExpr*) = 0;
   virtual void visit(const ir::NoneExpr*) = 0;
   virtual void visit(const ir::NumberExpr*) = 0;
   virtual void visit(const ir::OutputFile*) = 0;
   virtual void visit(const ir::ParameterList*) = 0;
   virtual void visit(const ir::ParameterNode*) = 0;
   virtual void visit(const ir::BreakStatement*) = 0;
   virtual void visit(const ir::ContinueStatement*) = 0;
   virtual void visit(const ir::PassStatement*) = 0;
   virtual void visit(const ir::PrintStatement*) = 0;
   virtual void visit(const ir::AssertStatement*) = 0;
   virtual void visit(const ir::ReturnStatement*) = 0;
   virtual void visit(const ir::YieldStatement*) = 0;
   virtual void visit(const ir::SetExpr*) = 0;
   virtual void visit(const ir::StatementList*) = 0;
   virtual void visit(const ir::Block*) = 0;
   virtual void visit(const ir::StringExpr*) = 0;
   virtual void visit(const ir::TupleExpr*) = 0;
   virtual void visit(const ir::LambdaExpr*) = 0;
   virtual void visit(const ir::SliceExpr*) = 0;
   virtual void visit(const ir::SubscriptExpr*) = 0;
   virtual void visit(const ir::UnaryExpr*) = 0;
   virtual void visit(const ir::RaiseStatement*) = 0;
   virtual void visit(const ir::TryStatement*) = 0;
   virtual void visit(const ir::WhileStatement*) = 0;
   virtual void visit(const ir::WithStatement*) = 0;
};
