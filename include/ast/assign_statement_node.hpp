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

#include <memory>
#include <set>
#include <string>
#include "builtin_types.hpp"
#include "ast/expression_list.hpp"
#include "ast/statement_node.hpp"

class ExpressionNode;
class SymbolTable;

namespace yy {
   class parser;
}

namespace ir {
   class ArgumentListNode;
   class ExpressionNode;
}

class AssignStatementNode : public StatementNode {
public:
   AssignStatementNode(yy::parser* const, SymbolTable* const, const yy::location&, std::unique_ptr<ExpressionNode>,
                       std::unique_ptr<ExpressionNode>);
   AssignStatementNode(yy::parser* const, SymbolTable* const, const yy::location&, std::unique_ptr<ExpressionNode>,
                       std::unique_ptr<ExpressionNode>, Type annotation);
   /** The type the author wrote after the name, Unknown when there was none. */
   const Type& getAnnotation() const;
   void accept(SemanticValidator*) const override;
   void accept(TypeInferenceVisitor*) const override;
   std::unique_ptr<ir::StatementNode> cloneAsIr() const override;
   /** The c++ type a '# fastidious_type:' directive asks for, or Unknown where there is none. */
   Type getDirectiveType() const;
   bool declaresTarget() const;
   /** Whether the generated declaration is constexpr: a value written out, bound to a name once. */
   bool declaresACompileTimeConstant() const;
   /** The type asked for by a '# fastidious_type:' comment, Unknown when there is none. */
   Type getDeclaredType() const;
   const ExpressionNode* getLeftExpression() const;
   const ExpressionNode* getRightExpression() const;
   /** Whether this was written '+=' or '-=', its value being the sum or difference. */
   bool isAugmented() const;
   void markAugmented();
   /** What `values += added` appends to a list, which python extends in place; null for the rest. */
   const ExpressionNode* addedToAList() const;
   /** The other names of 'width, height = 16, 9', which this one was split from. */
   const std::set<std::string>& getNamesUnpackedAlongside() const;
   void setNamesUnpackedAlongside(std::set<std::string> names);

private:
   std::unique_ptr<ExpressionNode> leftExpression;
   std::unique_ptr<ExpressionNode> rightExpression;
   Type myAnnotation;
   bool myIsAugmented {false};
   std::set<std::string> myNamesUnpackedAlongside;
};

namespace ir {

   class AssignStatementNode : public ir::StatementNode {
   public:
      AssignStatementNode(const ::ExpressionNode* leftExpression, const ::ExpressionNode* rightExpression,
                          bool declaresTarget, Type declaredType, bool augmented);
      void accept(CodeGeneratingVisitor*) const override;
      const ir::ExpressionNode* getLeftExpression() const;
      const ir::ExpressionNode* getRightExpression() const;
      std::set<std::string> getSourceIncludes() const override;
      /** The type to declare the target with, Unknown to let c++ deduce it. */
      const Type& getDeclaredType() const;
      bool hasTypeDeclaration() const;
      bool isUsingCommandLineArguments() const override;
      /** Whether a module header may write this one 'constexpr' rather than 'const'. */
      bool isCompileTimeConstant() const;
      /** Whether only an assert() reads the name declared, so NDEBUG would leave it unused. */
      bool isReadOnlyByAsserts() const;
      /** Whether this statement is the only one that binds the name. */
      bool bindsTheNameOnce() const;
      /** Whether the target is declared a const reference to what it reads, rather than a copy. */
      bool bindsAReference() const;
      /** Whether this was written '+=' or '-=', its value being the sum or difference. */
      bool isAugmented() const;
      /** Whether a lowering took this value, leaving the declaration read by nothing. */

   private:
      std::unique_ptr<ExpressionNode> leftExpression;
      std::unique_ptr<ExpressionNode> rightExpression;
      bool myDeclaresTarget;
      Type myDeclaredType;
      bool myIsCompileTimeConstant;
      bool myBindsTheNameOnce;
      bool myBindsAReference;
      bool myIsReadOnlyByAsserts;
      bool myIsAugmented {false};
   };

   /**
    * @brief A list built one element at a time, which is how a list of what cannot be
    * copied is written.
    *
    * A braced literal goes through std::initializer_list, whose elements are const and
    * are copied out of it - so a class that ends, having no copies, reaches a vector
    * only by each object being moved in. python builds the objects and then the list,
    * which is the order written here.
    */
   class PushedListStatement : public ir::StatementNode {
   public:
      PushedListStatement(Type listType, std::string variable, std::unique_ptr<ExpressionList> elements);
      void accept(CodeGeneratingVisitor*) const override;
      const ExpressionList* getElements() const;
      const Type& getListType() const;
      std::set<std::string> getSourceIncludes() const override;
      const std::string& getVariableName() const;
      bool isUsingCommandLineArguments() const override;

   private:
      Type myListType;
      std::string myVariable;
      std::unique_ptr<ExpressionList> myElements;
   };

   /**
    * @brief An object built where it is named: `Circle circle("the only one");`
    *
    * That is how c++ builds one. `auto circle = Circle(...)` says the same thing
    * through a copy the reader has to look past, and a class whose copies are
    * deleted cannot be written that way at all.
    */
   class ConstructStatement : public ir::StatementNode {
   public:
      ConstructStatement(std::string className, std::string variable, std::unique_ptr<ArgumentListNode> arguments);
      void accept(CodeGeneratingVisitor*) const override;
      /** What the constructor is handed, empty when it is handed nothing. */
      const ArgumentListNode* getArguments() const;
      const std::string& getClassName() const;
      std::set<std::string> getSourceIncludes() const override;
      const std::string& getVariableName() const;
      bool isUsingCommandLineArguments() const override;

   private:
      std::string myClassName;
      std::string myVariable;
      std::unique_ptr<ArgumentListNode> myArguments;
   };
}
