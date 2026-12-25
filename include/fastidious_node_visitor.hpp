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

class ArgumentListNode;
class AssignStatementNode;
class BinaryExpr;
class BoolExpr;
class CallExpr;
class ClassDef;
class CommentNode;
class ConditionalExpr;
class DelStatement;
class UnpackingAssignment;
class GeneratorExpr;
class DictExpr;
class ExpressionList;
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
class KeywordArgument;
class ListExpr;
class MemberAccessExpr;
class NameExpr;
class NoneExpr;
class NumberExpr;
class BreakStatement;
class ContinueStatement;
class NonlocalStatement;
class PassStatement;
class PositionalArgument;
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

class FastidiousNodeVisitor {
protected:
   virtual ~FastidiousNodeVisitor();
   virtual void visit(const ArgumentListNode*) = 0;
   virtual void visit(const AssignStatementNode*) = 0;
   virtual void visit(const BinaryExpr*) = 0;
   virtual void visit(const BoolExpr*) = 0;
   virtual void visit(const CallExpr*) = 0;
   virtual void visit(const ClassDef*) = 0;
   virtual void visit(const CommentNode*) = 0;
   virtual void visit(const ConditionalExpr*) = 0;
   virtual void visit(const DelStatement*) = 0;
   virtual void visit(const UnpackingAssignment*) = 0;
   virtual void visit(const GeneratorExpr*) = 0;
   virtual void visit(const DictExpr*) = 0;
   virtual void visit(const ExpressionList*) = 0;
   virtual void visit(const ExpressionStatement*) = 0;
   virtual void visit(const FastModuleNode*) = 0;
   virtual void visit(const ForStatementNode*) = 0;
   virtual void visit(const FstringMiddleList*) = 0;
   virtual void visit(const FstringMiddleNode*) = 0;
   virtual void visit(const FunctionDefNode*) = 0;
   virtual void visit(const IfStatement*) = 0;
   virtual void visit(const ImportStatement*) = 0;
   virtual void visit(const JoinedStringExpr*) = 0;
   virtual void visit(const KeywordArgument*) = 0;
   virtual void visit(const ListExpr*) = 0;
   virtual void visit(const MemberAccessExpr*) = 0;
   virtual void visit(const NameExpr*) = 0;
   virtual void visit(const NoneExpr*) = 0;
   virtual void visit(const NumberExpr*) = 0;
   virtual void visit(const BreakStatement*) = 0;
   virtual void visit(const ContinueStatement*) = 0;
   virtual void visit(const NonlocalStatement*) = 0;
   virtual void visit(const PassStatement*) = 0;
   virtual void visit(const PositionalArgument*) = 0;
   virtual void visit(const AssertStatement*) = 0;
   virtual void visit(const ReturnStatement*) = 0;
   virtual void visit(const YieldStatement*) = 0;
   virtual void visit(const SetExpr*) = 0;
   virtual void visit(const StatementList*) = 0;
   virtual void visit(const StringExpr*) = 0;
   virtual void visit(const TupleExpr*) = 0;
   virtual void visit(const LambdaExpr*) = 0;
   virtual void visit(const SliceExpr*) = 0;
   virtual void visit(const SubscriptExpr*) = 0;
   virtual void visit(const UnaryExpr*) = 0;
   virtual void visit(const RaiseStatement*) = 0;
   virtual void visit(const TryStatement*) = 0;
   virtual void visit(const WhileStatement*) = 0;
   virtual void visit(const WithStatement*) = 0;
};
