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
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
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
class RaiseStatement;
class TryStatement;
class WhileStatement;
class WithStatement;

class TypeInferenceVisitor : public FastidiousNodeVisitor {
public:
   explicit TypeInferenceVisitor(SymbolTable*);
   bool has_errors() const;
   void report_error(const yy::location& loc, const std::string&);
   void validateCondition(const ExpressionNode&, const std::string& role);
   void validateFileMethod(const CallExpr&);
   void validateStringMethod(const CallExpr&);
   //set while walking the body of 'for <dictLoopVariable> in <dictBeingIterated>:',
   //so that visit(NameExpr) can spot a lookup that .items() would do better
   std::string dictBeingIterated;
   std::string dictLoopVariable;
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
   bool isWrittenOutAsAConstant() const;

   SymbolTable* current_symbol_table;
   //the iterable of the for loop being walked, the one place '.items()' means something
   const ExpressionNode* walkedByAFor {nullptr};
   //what an assert() reads is gone once NDEBUG is defined, where a static_assert stays
   bool insideARuntimeAssert {false};
   //Only an imported module's constants are written into a header, and a str written
   //out there is a view rather than a std::string. A read of such a name has to know
   //that, so the spelling goes on the symbol while the name is being declared.
   bool hasErrors;
   bool hasProperMainFunction;
   bool isInsideMain;
   //An empty container has no element type of its own, so it only means something
   //where a declaration supplies one. Set while walking the right hand side of such a
   //declaration and nowhere else, which is what lets visit(ListExpr) and its siblings
   //tell 'values: list[int] = []' from 'print([])' without looking at their parent.
   bool declarationSuppliesTheType {false};
   //What the function being walked was declared to return, so that a return statement
   //can be compared against it. A return has no other way of knowing.
   Type currentReturnType;
   void refuseUntypedEmptyContainer(const yy::location& loc, const std::string& what, const std::string& written,
                                    const std::string& example);
   void declareOrCheckTarget(const AssignStatementNode& asn, const NameExpr& target, const Type& assigned,
                             bool fitsTheAnnotation);
   bool refuseNoneAssignment(const AssignStatementNode& asn, const Type& annotation);
   void typeInstanceAttribute(const AssignStatementNode& asn);
   void refuseUnknownMember(const MemberAccessExpr& access);
   void refuseMethodAsAValue(const MemberAccessExpr& access);
   //the member access a call is about, while it is walked
   const MemberAccessExpr* methodBeingCalled {nullptr};
   //the sorted(), list.sort(), min() or max() whose arguments are being walked, whose key
   //is called with its elements
   const CallExpr* keyedCallBeingWalked {nullptr};
   //what each lambda handed to a Callable parameter is called with
   std::map<const LambdaExpr*, std::vector<Type>> lambdaParameterTypes;
   void noteLambdasGivenToACallable(const CallExpr&);
   void refuseWrongCallableArguments(const CallExpr&);
   void returnCallable(const ExpressionNode& returned);
   Type callableTypeOf(const ExpressionNode& given, const Type& wanted) const;
   void refuseReturnedFunctionsThatCaptureChanges();
   //a function or lambda returned as a Callable, with the scope it was returned from
   struct ReturnedFunction {
      const Symbol* function;
      const SymbolTable* scope;
      const ExpressionNode* where;
   };
   std::vector<ReturnedFunction> returnedFunctions;
   void refuseFunctionsTheMethodDoesNotTake(const CallExpr&);
   const Symbol* functionCalled(const CallExpr&) const;
   bool refuseIncompatibleCallable(const ExpressionNode& given, const Type& wanted, std::size_t position,
                                   const std::string& named);
   //the list literal a declaration is giving a name to, while its elements are walked.
   //A list of what ends is built one object at a time, which only a statement can do
   const ListExpr* literalBeingDeclared {nullptr};
   //the sum 'values += more' stands for, while it is walked: a list is extended in
   //place, so what it is given has to be what it holds
   const BinaryExpr* extensionBeingWalked {nullptr};
   void refuseUnknownMethod(const MemberAccessExpr& access);
   void refuseAttributeOfABuiltin(const MemberAccessExpr& access);
   void refuseCallOfANonMethod(const MemberAccessExpr& access);
   void refuseComparisonOfDisjointKinds(const BinaryExpr& comparison);
   void refuseUnorderedOperands(const BinaryExpr& comparison);
   void refuseEqualityWithoutAnAnswer(const BinaryExpr& comparison);
   void refuseLengthOfNoLength(const CallExpr& call);
   void refuseUnwritableAsText(const CallExpr& call);
   void refuseGeneratorOutsideAFor(const CallExpr& call);
   void validateZip(const CallExpr& call);
   void validateEnumerate(const CallExpr& call);
   void noteConversionTarget(const AssignStatementNode& asn) const;
   void refuseConversionOutOfRange(const CallExpr& call);
   void refuseOneNameForZip(const ExpressionNode& walked, std::size_t names);
   void walkAssignment(const AssignStatementNode* asn);
   void refuseGeneratorChangingAParameter(const FunctionDefNode& function);
   void refuseBoolAgainstANumber(const BinaryExpr& comparison);
   void refuseElementThatDoesNotFit(const MemberAccessExpr& method, const ArgumentListNode* arguments);
   void validateIdentityComparison(const BinaryExpr& comparison);
   void refuseTupleArgumentThatDoesNotFit(const ExpressionNode& argument, const Type& wanted, const Type& given,
                                          const std::string& named, const std::string& parameter);
   void refuseElementsTheAnnotationCannotHold(const yy::location& where, const Type& annotation, const Type& assigned);
   void refuseMemberOfNothing(const MemberAccessExpr& access);
   void validatePop(const CallExpr& call);
   bool callChangesSomething(const CallExpr& call) const;
   void reportChangesOutOfOrder();
   //the calls that stood beside another part of one expression, held until every
   //function's body has been walked
   //each with the region it stands in, every region numbered as it starts
   std::vector<std::pair<const CallExpr*, std::size_t>> callsInAnUnsequencedRegion;
   std::size_t unsequencedRegion {0};
   //the function whose body is being walked, and what the bodies walked so far do
   const Symbol* functionBeingWalked {nullptr};
   std::set<const Symbol*> functionsThatPrint;
   std::map<const Symbol*, std::set<const Symbol*>> functionsCalled;
   const Symbol* calledFunction(const CallExpr& call) const;
   void enterUnsequencedRegion(bool unsequenced);
   void noteWhatTheCallerDoes(const CallExpr& call);
   bool printsSomething(const Symbol* function, std::set<const Symbol*>& seen) const;
   //the call standing on a line of its own, while it is walked
   const CallExpr* callAsAStatement {nullptr};
   Symbol* methodBeingWalked {nullptr};
   //every class of the module, in the order written, so that whether a method writes
   //the object can be settled across a hierarchy once all of them are known
   std::vector<const ClassDef*> classesWalked;
   void refuseTextFormThatWrites(const ClassDef& definition);
   void settleAcrossTheHierarchy();
   bool refuseObjectOfAnotherClass(const CallExpr&);
   void refuseSlicing(const Type& held, const ExpressionNode& value, const yy::location&);
   bool methodWritesItsObject(const MemberAccessExpr&) const;
   bool refuseExceptionWithoutItsMessage(const CallExpr&);
   //whether what is being walked is a part of an expression whose turn c++ chooses
   bool orderIsUnspecified {false};
   void refuseWrongArity(const CallExpr& call);
   void refuseWideRangeArgument(const ExpressionNode& iterable);
   std::optional<Type> rangeCounterType(const ExpressionNode& walked);
   Type walkedElementType(const GeneratorExpr& ge, const ExpressionNode& walked);
   void inferForClause(const GeneratorExpr& ge, std::size_t at);
   void refuseUnpackingWhatIsNoTuple(const ForStatementNode& loop);
   void refuseUncheckedWalk(const CallExpr& call);
   void refuseCallingAValue(const CallExpr& call);
   void refuseManagerBuiltOutsideAWith(const CallExpr& call);
   //the expression a with header builds its manager from, while it is walked
   const ExpressionNode* withHeaderBeingWalked {nullptr};
   void refuseChangedOptionalParameters(const FunctionDefNode& function);
   void refuseUnwalkableArgument(const CallExpr& call);
   void refuseAbsOfWhatIsNoNumber(const CallExpr& call);
   void refuseWhatCannotBeFolded(const CallExpr& call);
   void refuseWhatCannotBeConverted(const CallExpr& call);
   void refuseWhatCannotBeRounded(const CallExpr& call);
   void refuseWhatCannotBeReadAsANumber(const std::string& name, const CallExpr& call);
   void refuseWhatIsNoCharacter(const CallExpr& call);
   void refuseWhatCannotBeStripped(const std::string& method, const CallExpr& call);
   void refuseWrongStringArguments(const std::string& method, const CallExpr& call);
   void validateContainerMethod(const CallExpr& call);
   void refuseWrongInsertArguments(const CallExpr& call);
   void refuseWhatCannotExtend(const Type& list, const CallExpr& call);
   bool refuseTupleWorkedOutPerElement(const ExpressionNode& added);
   void refuseCopyingWhatEnds(const Type& container, const yy::location& loc);
   void refuseWrongReplaceArguments(const CallExpr& call);
   void refuseWrongSplitArguments(const CallExpr& call);
   void refuseWrongJoinArguments(const CallExpr& call);
   void refuseUnwrittenPrefixes(const NameExpr& method, const ExpressionNode& receiver, const ExpressionNode& prefixes);
   void refuseUnorderableArguments(const CallExpr& call);
   void refuseListSortArguments(const CallExpr& call);
   void refuseWalkingClassInstances(const NameExpr& callee, const std::string& className, const yy::location& loc);
   void refuseMembershipOfAClass(const std::string& className, const yy::location& loc);
   void refuseArgumentThatCannotBeChanged(const ExpressionNode& argument, bool alsoRead, const std::string& called,
                                          const std::string& parameter);
   void noteChangeInPlace(const ExpressionNode* container);
   void refuseChangingAModuleConstant(const NameExpr& named, const Symbol* symbol);
   void refuseChangingAClassAttribute(const MemberAccessExpr& access);
   void noteTheInstanceChanges(const ExpressionNode* changed);
   void noteSiblingReached(const MemberAccessExpr& access);
   void noteRead(const NameExpr& name);
   //the target of a 'del', while it is walked: deleting an entry changes the container
   //rather than reading it, and the name is reached through the ordinary walk
   const NameExpr* changeTargetBeingWalked {nullptr};
   void refuseWrongArgumentTypes(const CallExpr& call, const Symbol& declared, std::size_t carried,
                                 const std::string& named);
   void refuseUnprovenOptional(const ExpressionNode& used);
   void forgetWhatAnAssignmentUndoes(const AssignStatementNode& asn);
   void refuseUnprintableOptional(const ExpressionNode& printed);
   [[nodiscard]] std::string unprintableClassIn(const Type& type, bool asAnElement) const;
   void refuseUnprintableObject(const ExpressionNode& printed);
   void refuseWrongPrintKeyword(const KeywordArgument& keyword);
   void refuseUnwritableRepr(const FstringMiddleNode& placeholder);
   void noteTestedForTruth(const ExpressionNode& tested);
   void visitBooleanOperation(const BinaryExpr& be);
   void visitBranch(const ExpressionNode& branch, const ExpressionNode& condition, bool whereTheConditionHolds);
   void refuseUnprovenBranch(const ExpressionNode& branch, const ExpressionNode& condition,
                             bool whereTheConditionHolds);
   void refuseOperandReadTwice(const BinaryExpr& be);
   void refuseUnprovenOperands(const BinaryExpr& be);
   void refuseWrongRepetitionCount(const BinaryExpr& be);
   void refuseOperandsThatDoNotFit(const BinaryExpr& be);
   void refuseExponentOfUnknownSign(const BinaryExpr& be);
   void refuseDivisionByWrittenOutZero(const BinaryExpr& be);
   void refuseNegativeShiftCount(const BinaryExpr& be);
   void refuseInversionOfWhatIsNoInt(const UnaryExpr& ue);
   void validateSubscript(const Type& container, const ExpressionNode& index, const yy::location& where);
   void refuseCopyThatDiffers(const CallExpr& ce);
   void walkSliceParts(const SliceExpr& se);
   bool refuseSliceOfADict(const SliceExpr& se);
   void refuseSliceIndices(const SliceExpr& se);
   bool validateSliceChange(const SliceExpr& se, const std::string& change);
   void validateSliceAssignment(const SliceExpr& target, const ExpressionNode& value, const yy::location& where);
   void refuseUnusableFormatSpec(const FstringMiddleNode& placeholder);
   //the optionals a condition has proved hold a value, for as long as that proof
   //lasts. A name here may be read as what it holds; one that is not, may not
   std::set<std::string> optionalsProvenPresent;
   //the variables the block being walked has given another value
   std::set<const Symbol*> reassignedInBlock;
   std::set<const Symbol*> enterBlock();
   void leaveBlock(std::set<std::string> provenBefore, std::set<const Symbol*> reassignedBefore,
                   const SymbolTable& outside);
   //the 'and's and 'or's whose answer is asked only whether it is true
   std::set<const BinaryExpr*> testedForTruth;
   void refuseWrongArguments(const CallExpr& call, const Symbol& declared, std::size_t carried,
                             const std::string& named);
   void refuseAppendingWhatEnds(const MemberAccessExpr& method, const ArgumentListNode* arguments);
   void refuseGivingAwayWhatEnds(const ExpressionNode& given, const yy::location& loc);
   void refuseSecondNameForWhatEnds(const AssignStatementNode& assignment, const NameExpr& target);
   void validateListOfWhatEnds(const ListExpr& literal);
   void validateElementAssignment(const NameExpr& target, const Type& assigned, const yy::location& loc);
   void validateWriteInto(const Type& container, const std::string& what, const Type& given, const Type& assigned,
                          const yy::location& loc);
   void validateElementOfAnElementAssignment(const SubscriptExpr& target, const Type& assigned,
                                             const yy::location& loc);
   void validateTupleAssignment(const yy::location& loc, const Type& annotation, const Type& assigned);
};
