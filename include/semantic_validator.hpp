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
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <span>
#include <vector>

#include "fastidious_node_visitor.hpp"
#include "symbol_table.hpp"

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
class ExceptClause;
class RaiseStatement;
class FinallyClause;
class TryStatement;
class WhileStatement;
class WithStatement;

class SemanticValidator : public FastidiousNodeVisitor {
public:
   /** A name a block declares, held back until the rest of the function has been walked. */
   struct DeclaredName {
      std::string name;
      yy::location where;
      //a value fastidious can work out while compiling is one the program never
      //works out at all, so dropping the statement holding it cannot change what
      //the program does - which is what the two shapes of the message turn on
      bool valueDoesNothing {false};
   };
   SemanticValidator(SymbolTable*, const std::string&);
   bool has_errors() const;
   void report_error(const yy::location& loc, const std::string&);
   void validateType(const Type&, const yy::location&, BuiltinType storedBy = BuiltinType::Unknown,
                     bool returned = false);
   void refuseMisplacedIterator(const yy::location&, bool returned);
   void refuseMisplacedCallable(const yy::location&, bool asAParameterOrReturned);
   //the annotation of the parameter being validated, the one place a Callable may stand
   const Type* parameterAnnotation {nullptr};
   void welcomeCallableArguments(const CallExpr&, const Symbol* callee);
   bool refuseDunderWithNoCppMeaning(const NameExpr& name);
   void refuseCLibraryName(const FunctionDefNode& function);
   void refuseInstanceBoundOverAnother(const AssignStatementNode& assignment, const NameExpr* target);
   void validateTrailingComment(const StatementNode&);
   void visit(const ArgumentListNode*) override;
   void visit(const AssignStatementNode*) override;
   void visit(const BinaryExpr*) override;
   void visit(const BoolExpr*) override;
   void visit(const CallExpr*) override;
   void visit(const ClassDef*) override;
   void visit(const CommentNode*) override;
   void visit(const ConditionalExpr*) override;
   void visit(const DelStatement*) override;
   void visit(const UnpackingAssignment*) override;
   void visit(const GeneratorExpr*) override;
   void visit(const DictExpr*) override;
   void visit(const ExpressionList*) override;
   void visit(const ExpressionStatement*) override;
   void visit(const FastModuleNode*) override;
   void visit(const ForStatementNode*) override;
   void visit(const FstringMiddleList*) override;
   void visit(const FstringMiddleNode*) override;
   void visit(const FunctionDefNode*) override;
   void visit(const IfStatement*) override;
   void visit(const ImportStatement*) override;
   void visit(const JoinedStringExpr*) override;
   void visit(const KeywordArgument*) override;
   //every name the body mentions, so that a parameter nothing mentions can be found.
   //Filled by visit(NameExpr), saved and cleared around each function body - the same
   //shape as selfWasUsed, and reliable for the same reason: the "has not been declared"
   //rule has to see every name use, so the walk that feeds this is already complete
   //whether the walk is inside 'if __name__ == "__main__":', which is the one place a
   //call to main() means something - and the one place codegen does not generate it
   bool insideTheMainGuard {false};
   std::set<std::string> namesUsed;
   //a name reported as not declared where it is read, so the block that wrote it is
   //not told separately that nothing reads it - one mistake, one message
   std::set<std::string> namesReportedUndeclared;
   std::vector<DeclaredName> unreadLocals;
   //namesUsed is cleared for each function body, where an import is read as readily as
   //anywhere else - so whether an import was ever used is a question about the module
   std::set<std::string> namesUsedAnywhere;
   //where each local of the function being walked is declared and read, as the blocks
   //leading to it: one read only inside a smaller block could be declared there
   struct DeclaredLocal {
      const AssignStatementNode* statement {nullptr};
      const FunctionDefNode* function {nullptr};
      std::vector<const StatementList*> path;
   };
   std::vector<const StatementList*> blockPath;
   bool walkingAFunctionBody {false};
   std::map<const Symbol*, DeclaredLocal> localsDeclared;
   std::map<const Symbol*, std::vector<std::vector<const StatementList*>>> localsRead;
   void noteLocalDeclared(const AssignStatementNode&, const NameExpr* target);
   void noteLocalRead(const Symbol*);
   void noteNestedFunctionDeclared(const FunctionDefNode&);
   //the nested functions being walked, outermost first
   struct NestedFunction {
      const SymbolTable* scope {nullptr};
      Symbol* symbol {nullptr};
      std::string name;
      yy::location where;
      std::set<std::string> nonlocals;
   };
   //where a name used inside the nested functions was found, and how many of them, innermost
   //first, it is outside of
   struct FoundOutside {
      Symbol* symbol {nullptr};
      const SymbolTable* scope {nullptr};
      std::size_t left {0};
   };
   FoundOutside findFromTheNestedFunctions(const std::string& name) const;
   std::string nonlocalProblem(const std::string& name, const yy::location& where) const;
   std::vector<NestedFunction> nestedFunctions;
   std::set<std::string> namesReachedFromInside;
   void enterNestedFunction(const FunctionDefNode&);
   void leaveNestedFunction();
   void captureNameOfTheEnclosingFunction(const std::string& name, const yy::location& where, bool assigning);
   void refuseOrCapture(Symbol& found, const yy::location& where, bool assigning,
                        std::span<const NestedFunction> capturing);
   void refuseNestedFunctionUsedBeforeItsDef(const NameExpr&);
   void refuseScopeThatCanBeReduced();
   void refuseAttributeThatIsNotAName(const MemberAccessExpr& access);
   void refuseAttributeOfAModuleFunction(const MemberAccessExpr& access);
   void refuseBlockWithNoStatement(const StatementList* body, const yy::location& where, const std::string& opener);
   void refusePassInADocumentedBody(const FunctionDefNode& function);
   void refuseModuleFunctionAsAValue(const MemberAccessExpr& access);
   void refuseAttributesNotSetInTheConstructor(const ClassDef& definition);
   void refuseUnusedPrivateAttributes(const ClassDef& definition);
   void refuseHalfAContextManager(const ClassDef& definition);
   void refuseTwoDestructors(const ClassDef& definition);
   void refuseUnwritableTextForm(const ClassDef& definition);
   void refuseDiscardedObject(const ExpressionStatement&);
   void refuseMixedElements(const ExpressionList* elements, const Type& declared, const yy::location& where,
                            const std::string& what);
   void refuseStatementWithoutEffect(const ExpressionStatement&);
   bool refuseUnknownEscape(const std::string& text, const yy::location& where);
   bool refuseTruncatedEscape(const std::string& text, const yy::location& where);
   void refuseLooseBackslash(const std::string& text, const yy::location& where);
   void refuseArithmeticNoIntegerCanHold(const BinaryExpr& arithmetic);
   void validateMainGuard(const IfStatement& guard, bool declaresItsOwnMain, bool guardAlreadySeen);
   void reportUnreadLocals();
   void refuseReadBeforeAssignment(const NameExpr& name, const Symbol& symbol);
   void refuseLocalsNothingReads(const StatementList& body);
   void refuseUnusedImports(const StatementList& statements);
   void refuseLoopVariablesNothingReads(const ForStatementNode& loop);
   void validateSubscriptedTarget(const AssignStatementNode& assignment);
   void refuseSecondDeclaration(const AssignStatementNode& assignment, std::set<std::string>& declared,
                                const std::string& where);
   void refuseParametersNothingUses(const FunctionDefNode& function);
   void refuseEndlessRecursion(const FunctionDefNode& function);
   void refuseComparisonOfConstants(const BinaryExpr& be);
   void refuseCallOfSomethingThatIsNotAFunction(const CallExpr&);
   void refuseMethodCalledOnTheClass(const CallExpr&);
   void refuseWrongArityForRemove(const CallExpr&, const NameExpr*);
   void refusePrintingNone(const CallExpr&);
   void refuseUnnecessaryStr(const CallExpr&);
   void validateCall(const CallExpr&);
   bool validateKeywordArguments(const CallExpr&, const std::string& calleeName);
   void validateEncoding(const KeywordArgument&);
   void validateKeyKeyword(const KeywordArgument&, const std::string& function);
   void validatePrintKeyword(const KeywordArgument&);
   void refusePrintingNothing(const CallExpr&);
   //what a key= lets stand where nothing else may: a lambda, by the function it is the
   //key of, and a function used as a value
   std::map<const ExpressionNode*, std::string> welcomedLambdas;
   //a lambda refused already, in pylint's words for where it stands
   std::set<const ExpressionNode*> lambdasRefusedWhereTheyStand;
   //the generator expressions handed to a builtin that lowers one
   std::set<const GeneratorExpr*> welcomedGenerators;
   void welcomeGenerator(const CallExpr& call);
   void refuseUnnecessaryComprehension(const GeneratorExpr& comprehension);
   void validateForClause(const GeneratorExpr& ge, std::size_t at);
   void refuseHidingAnOuterName(const std::string& name, const yy::location& where, const std::string& what);
   //what nothing but a closing bracket, a colon or the end of the line follows, which
   //is where pylint calls brackets right after 'not' superfluous
   std::set<const ExpressionNode*> nothingFollows;
   //the IfStatements that are an elif of the one before them
   std::set<const IfStatement*> elifs;
   void refuseSuperfluousParens(const ExpressionNode* bracketed, const std::string& keyword);
   void noteNothingFollows(const ExpressionNode* expression);
   //a lambda handed to a Callable parameter, by the parameter's type
   std::map<const ExpressionNode*, Type> lambdasGivenToACallable;
   std::set<const ExpressionNode*> lambdasGivenToAMethod;
   void welcomeForTheMethod(const ExpressionNode&);
   void refuseUnnecessaryLambda(const LambdaExpr&);
   std::set<const ExpressionNode*> namesWelcomedAsValues;
   void validateLifetimeDunder(const FunctionDefNode&);
   void permitBaseInitialiser(const FunctionDefNode&);
   void noteClassNamed(const std::string& name);
   bool answeredAsSuper(const NameExpr&);
   void permitSuperMethodCall(const CallExpr&);
   void refuseUnreachableHandlers(const TryStatement&);
   void refuseComparisonWithItself(const BinaryExpr&);
   void noteMentionInFinally(const std::string& name);
   void noteTargetInFinally(const ExpressionNode* target);
   void refuseReturnedObjectTheFinallyUses(const std::vector<const ReturnStatement*>& returns);
   void visitFinally(const FinallyClause&, const std::vector<const ReturnStatement*>& returns);
   void refuseBroadHandler(const ExceptClause&);
   void refuseMissingBaseInitialiser(const FunctionDefNode&);
   void refuseUnannotatedParameters(const FunctionDefNode&);
   void validateDelMethod(const FunctionDefNode&);
   void validateManagedWith(const WithStatement&);
   void validateWith(const WithStatement&);
   void visit(const ListExpr*) override;
   void visit(const MemberAccessExpr*) override;
   void visit(const NameExpr*) override;
   void visit(const NoneExpr*) override;
   void visit(const NumberExpr*) override;
   void visit(const BreakStatement*) override;
   void visit(const ContinueStatement*) override;
   void visit(const NonlocalStatement*) override;
   void visit(const PassStatement*) override;
   void visit(const PositionalArgument*) override;
   void visit(const AssertStatement*) override;
   void visit(const ReturnStatement*) override;
   void visit(const YieldStatement*) override;
   void visit(const SetExpr*) override;
   void visit(const StatementList*) override;
   void visit(const StringExpr*) override;
   void visit(const TupleExpr*) override;
   void visit(const LambdaExpr*) override;
   void visit(const SliceExpr*) override;
   void visit(const SubscriptExpr*) override;
   void visit(const UnaryExpr*) override;
   void visit(const RaiseStatement*) override;
   void visit(const TryStatement*) override;
   void visit(const WhileStatement*) override;
   void visit(const WithStatement*) override;

private:
   SymbolTable* current_symbol_table;
   bool hasErrors;
   bool hasProperMainFunction;
   void requireEnclosingLoop(const yy::location&, const std::string& keyword);
   bool isInsideMain;
   //how many loops enclose the statement being visited, so that a break can tell
   //whether it has one to leave
   unsigned int loopDepth {0};
   /** Whether the method being walked has mentioned 'self' yet. */
   bool selfWasUsed {false};
   /** The private attributes read anywhere in the class being walked. */
   std::set<std::string> privateAttributesRead;
   //what the statement says a container literal is to hold, while that literal is walked.
   //Unknown where nothing was declared, which is what tells the two complaints apart
   Type declaredForTheLiteral;
   /** Whether the expression being walked is the one a for loop walks, where range belongs. */
   bool walkingWhatAForWalks {false};
   //the call to open() that the enclosing 'with' opens, so that the rule against
   //open() anywhere else can tell the two apart
   const CallExpr* withResourceCall {nullptr};
   //the call a statement is made of, so that a print can tell being a statement from
   //standing where a value is wanted
   const CallExpr* printAsAStatement {nullptr};
   //the 'str' of a str() a print was given, reported as unnecessary before the
   //arguments are walked - so the rule about a builtin with no c++ meaning can leave
   //it alone and one mistake draws one message
   std::set<const NameExpr*> unnecessaryStrNames;
   //__exit__'s exception parameters while its body is being walked: they vanish into
   //a destructor that takes none, so naming one is the shape fastidious refuses
   std::vector<std::string> forbiddenNames;
   //the stdlib modules 'import x' has bound a name for. A module declares no symbol,
   //so this is the only record that the name stands for something
   std::set<std::string> importedModules;
   //the name being called, while visit(CallExpr) walks it. A function's name means the
   //call everywhere else, and the two have to be told apart at the one node
   const NameExpr* calleeBeingWalked {nullptr};
   //the 'super' of the constructor's 'super().__init__(...)', the one place it means something
   const NameExpr* superOfTheBaseInitialiser {nullptr};
   //the 'super' of each 'super().method(...)' in a method of a derived class
   std::set<const NameExpr*> supersOfABaseMethodCall;
   //'self' as the object of 'Animal.speak(self)', where it is the one thing it may be
   std::set<const NameExpr*> selvesRunOnThroughTheClass;
   //'self' handed to copy.copy or copy.deepcopy, which c++ copies as '*this'
   std::set<const NameExpr*> selvesCopied;
   //whether a 'super()' in the body being walked was refused already, which says all
   //there is to say about a base initialiser standing anywhere but first
   bool superWasRefused {false};
   //how many except handlers the statement being walked stands in, which is where a
   //bare 'raise' has something to raise again
   unsigned int handlerDepth {0};
   //whether the statement being walked stands in a finally block
   bool insideFinally {false};
   //whether the function being walked is declared '-> Iterator[...]', and whether its
   //body has yielded yet: the two have to agree by the time the body ends
   bool insideAGenerator {false};
   //what the function being walked is declared to return, where that is a Callable
   Type returnedCallable;
   void welcomeReturnedFunction(const ExpressionNode&);
   bool sawAYield {false};
   //the names the finally block being walked mentions
   std::set<std::string> namesAFinallyMentions;
   //for each try with a finally being walked, the returns its finally block will follow
   std::vector<std::vector<const ReturnStatement*>> returnsAFinallyFollows;
   //the name of one of python's own exceptions while the raise building it is walked
   const NameExpr* pythonsOwnBeingRaised {nullptr};
   const MemberAccessExpr* reachedCalleeBeingWalked {nullptr};
   const MemberAccessExpr* reachedReceiverBeingWalked {nullptr};
   //the receiver a member access is about, while its left side is walked. 'self' means
   //the instance everywhere in python and 'this->' only in front of a member here, so
   //the two positions have to be told apart at the one node
   const NameExpr* receiverBeingWalked {nullptr};
   //the names an assignment declares, while its own right hand side is walked. The
   //value is worked out before the names exist, so a mention of one there is a read of
   //nothing - and it is on the same line as the declaration, where a comparison of
   //lines cannot tell the two apart
   std::set<std::string> namesBeingDeclared;
   //whether the method being walked is __enter__, whose 'return self' lowering drops -
   //a constructor has nothing to return, the object being self
   bool insideTheEnterMethod {false};
   std::filesystem::path main_file_name;
};
