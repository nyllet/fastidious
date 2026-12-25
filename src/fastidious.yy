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

%require "3.8.2"

%skeleton "lalr1.cc"
%language "c++"

%define api.namespace {yy}
%define api.parser.class {parser}

%define api.value.type variant
%define api.value.automove
%define api.token.constructor

%define parse.error verbose

%locations

%code requires
{
    #include <functional> // whether this standard library has std::function_ref
    #include <memory> // for unique_ptr
    #include <string>
    #include <variant>
    #include "builtin_types.hpp"
    #include "dict_entry.hpp"
    #include "ast/argument_list_node.hpp"
    #include "ast/assert_statement.hpp"
    #include "ast/assign_statement_node.hpp"
    #include "ast/unpacking_assignment.hpp"
    #include "ast/binary_expr.hpp"
    #include "ast/bool_expr.hpp"
    #include "ast/call_expr.hpp"
    #include "ast/break_statement.hpp"
    #include "ast/class_def.hpp"
    #include "ast/continue_statement.hpp"
    #include "ast/comment_node.hpp"
    #include "ast/conditional_expr.hpp"
    #include "ast/del_statement.hpp"
    #include "ast/dict_expr.hpp"
    #include "ast/expression_list.hpp"
    #include "ast/expression_node.hpp"
    #include "ast/expression_statement.hpp"
    #include "ast/fast_module_node.hpp"
    #include "ast/for_statement_node.hpp"
    #include "ast/fstring_middle_list.hpp"
    #include "ast/fstring_middle_node.hpp"
    #include "ast/function_def_node.hpp"
    #include "ast/if_statement.hpp"
    #include "ast/import_statement.hpp"
    #include "ast/joined_string_expr.hpp"
    #include "ast/keyword_argument.hpp"
    #include "ast/list_expr.hpp"
    #include "ast/member_access_expr.hpp"
    #include "ast/name_expr.hpp"
    #include "ast/none_expr.hpp"
    #include "ast/number_expr.hpp"
    #include "ast/parameter_list.hpp"
    #include "ast/parameter_node.hpp"
    #include "ast/lambda_expr.hpp"
    #include "ast/generator_expr.hpp"
    #include "ast/nonlocal_statement.hpp"
    #include "ast/pass_statement.hpp"
    #include "ast/positional_argument.hpp"
    #include "ast/return_statement.hpp"
    #include "ast/set_expr.hpp"
    #include "ast/statement_list.hpp"
    #include "ast/statement_node.hpp"
    #include "ast/string_expr.hpp"
    #include "ast/tuple_expr.hpp"
    #include "ast/slice_expr.hpp"
    #include "ast/subscript_expr.hpp"
    #include "ast/unary_expr.hpp"
    #include "ast/try_statement.hpp"
    #include "ast/while_statement.hpp"
    #include "ast/with_statement.hpp"
    #include "symbol_table.hpp"
   class Driver;
   using DictEntryList = std::vector<std::unique_ptr<DictEntry>>;
   using FunctionDefList = std::vector<std::unique_ptr<FunctionDefNode>>;
}

%lex-param { Driver& driver }
%parse-param { Driver& driver }

%code provides
{
   yy::parser::symbol_type yylex(Driver& driver);
}

%code
{
   #include "builtins.hpp" //to tell a stdlib module from one of our own
   #include <version> //for __cpp_lib_generator
   #include <algorithm>
   #include <iterator>
   #include <set>
   #include <vector>
   #include "diagnostic_colour.hpp" //a parse error is coloured only on a terminal

   namespace {
      /**
       * @brief Refuses a keyword written hard against what stands beside it.
       *
       * A keyword is a word, so '"alpha"in words' runs two of them into one and has to be
       * read apart before it can be read at all. Two locations that meet are what say so:
       * nothing at all was written between them.
       */
      bool meets(const yy::position& end, const yy::position& begin) {
         //both come from the one parse of the one file, so where they are is the whole question
         return end.line == begin.line && end.column == begin.column;
      }

      void requireSpaceAround(yy::parser& parser, const yy::location& left, const yy::location& keyword,
                              const std::string& spelling, const yy::location& right) {
         if (meets(left.end, keyword.begin) || meets(keyword.end, right.begin)) {
            parser.error(keyword, "missing whitespace around '" + spelling + "'");
         }
      }

      /**
       * @brief The target of '+=' or '-=' read again, for the '+' or '-' it stands for.
       *
       * Only what reads the same the second time is built again: a name, an attribute,
       * a literal, arithmetic on those, and an element whose every index is one of
       * those. Anything else answers nothing, a call being worked out twice.
       */
      std::unique_ptr<ExpressionNode> readAgain(const ExpressionNode& target, const yy::location& loc,
                                                SymbolTable* const table) {
         if (const auto* const name = dynamic_cast<const NameExpr*>(&target); name != nullptr) {
            auto copy = std::make_unique<NameExpr>(loc, table, name->getName());
            if (name->getSubscript() != nullptr) {
               std::unique_ptr<ExpressionNode> index = readAgain(*name->getSubscript(), loc, table);
               if (index == nullptr) {
                  return nullptr;
               }
               copy->setSubscript(std::move(index));
            }
            return copy;
         }
         if (const auto* const member = dynamic_cast<const MemberAccessExpr*>(&target); member != nullptr) {
            const auto* const owner = dynamic_cast<const NameExpr*>(member->getLeftExpression());
            const auto* const field = dynamic_cast<const NameExpr*>(member->getRightExpression());
            if (owner == nullptr || field == nullptr || owner->getSubscript() != nullptr) {
               return nullptr;
            }
            std::unique_ptr<ExpressionNode> attribute = readAgain(*field, loc, table);
            if (attribute == nullptr) {
               return nullptr;
            }
            return std::make_unique<MemberAccessExpr>(loc, std::make_unique<NameExpr>(loc, table, owner->getName()),
                                                      std::move(attribute));
         }
         if (const auto* const element = dynamic_cast<const SubscriptExpr*>(&target); element != nullptr) {
            std::unique_ptr<ExpressionNode> container = readAgain(*element->getContainer(), loc, table);
            std::unique_ptr<ExpressionNode> index = readAgain(*element->getIndex(), loc, table);
            if (container == nullptr || index == nullptr) {
               return nullptr;
            }
            return std::make_unique<SubscriptExpr>(loc, std::move(container), std::move(index));
         }
         if (const auto* const number = dynamic_cast<const NumberExpr*>(&target); number != nullptr) {
            return std::make_unique<NumberExpr>(loc, number->getNumber(), number->getSpelling());
         }
         if (const auto* const arithmetic = dynamic_cast<const BinaryExpr*>(&target);
             arithmetic != nullptr && !isAComparison(arithmetic->getOperation())
             && arithmetic->getOperation() != BinaryOperation::And && arithmetic->getOperation() != BinaryOperation::Or) {
            std::unique_ptr<ExpressionNode> left = readAgain(*arithmetic->getLeftExpression(), loc, table);
            std::unique_ptr<ExpressionNode> right = readAgain(*arithmetic->getRightExpression(), loc, table);
            if (left == nullptr || right == nullptr) {
               return nullptr;
            }
            auto copy = std::make_unique<BinaryExpr>(loc, std::move(left), arithmetic->getOperation(), std::move(right));
            if (arithmetic->isBracketed()) {
               copy->markBracketed();
            }
            return copy;
         }
         if (const auto* const text = dynamic_cast<const StringExpr*>(&target); text != nullptr) {
            return std::make_unique<StringExpr>(loc, text->getString());
         }
         if (const auto* const negated = dynamic_cast<const UnaryExpr*>(&target); negated != nullptr) {
            std::unique_ptr<ExpressionNode> operand = readAgain(*negated->getExpression(), loc, table);
            return operand == nullptr ? nullptr
                                      : std::make_unique<UnaryExpr>(loc, negated->getOperation(), std::move(operand));
         }
         return nullptr;
      }

      /**
       * The last comparison of a chain the left operand ends, or nullptr where it ends
       * none. Brackets make a comparison one operand, and an 'and' can only stand here
       * unbracketed where a chain built it.
       */
      const BinaryExpr* lastLinkOf(const ExpressionNode& left) {
         const auto* const binary = dynamic_cast<const BinaryExpr*>(&left);
         if (binary == nullptr || binary->isBracketed()) {
            return nullptr;
         }
         if (binary->getOperation() == BinaryOperation::And) {
            return dynamic_cast<const BinaryExpr*>(binary->getRightExpression());
         }
         return isAComparison(binary->getOperation()) ? binary : nullptr;
      }

      /**
       * @brief 'left op right', where the left may end a chain of comparisons.
       *
       * python reads 'a < b < c' as 'a < b and b < c' with b worked out once, so a
       * chain is that 'and', the middle read again as an augmented target is.
       */
      std::unique_ptr<ExpressionNode> compared(yy::parser& parser, SymbolTable* const table, const yy::location& loc,
                                               std::unique_ptr<ExpressionNode> left, BinaryOperation operation,
                                               std::unique_ptr<ExpressionNode> right) {
         const BinaryExpr* const link = lastLinkOf(*left);
         if (link == nullptr) {
            return std::make_unique<BinaryExpr>(loc, std::move(left), operation, std::move(right));
         }
         const ExpressionNode& middle = *link->getRightExpression();
         std::unique_ptr<ExpressionNode> read = readAgain(middle, middle.getLocation(), table);
         if (read == nullptr) {
            parser.error(middle.getLocation(), "python works out the middle of a chained comparison once, and c++ "
                                               "would twice: put it in a name first");
            return std::make_unique<BinaryExpr>(loc, std::move(left), operation, std::move(right));
         }
         const yy::location linked(middle.getLocation().begin, right->getLocation().end);
         std::unique_ptr<ExpressionNode> next
            = std::make_unique<BinaryExpr>(linked, std::move(read), operation, std::move(right));
         return std::make_unique<BinaryExpr>(loc, std::move(left), BinaryOperation::And, std::move(next));
      }

      /**
       * 'width, height = 16, 9': new names given the values written out beside them,
       * which c++ declares one to a line. Anything else is one UnpackingAssignment -
       * names that hold a value already are given new ones together, since the whole
       * tuple has to be built before any of them changes.
       */
      std::vector<std::unique_ptr<StatementNode>> unpackedWrittenOut(yy::parser& parser, SymbolTable* const table,
                                                                     const yy::location& loc,
                                                                     std::vector<UnpackedName> names,
                                                                     const yy::location& written,
                                                                     std::unique_ptr<ExpressionList> values) {
         std::set<std::string> distinct;
         const bool everyNameIsNew = std::ranges::all_of(names, [&](const UnpackedName& target) {
            return table->lookup(target.name) == nullptr && distinct.insert(target.name).second;
         });
         std::vector<std::unique_ptr<StatementNode>> statements;
         if (!everyNameIsNew || std::ranges::distance(*values) != std::ranges::ssize(names)) {
            statements.push_back(std::make_unique<UnpackingAssignment>(
               &parser, table, loc, std::move(names), std::make_unique<TupleExpr>(written, std::move(values))));
            return statements;
         }
         auto value = values->begin();
         for (UnpackedName& target : names) {
            auto declaration = std::make_unique<AssignStatementNode>(
               &parser, table, target.location,
               std::make_unique<NameExpr>(target.location, table, std::move(target.name)), std::move(*value));
            declaration->setNamesUnpackedAlongside(distinct);
            statements.push_back(std::move(declaration));
            ++value;
         }
         return statements;
      }

      /**
       * `container[index]`. A name or an attribute holds its own index, which is what
       * everything that asks about a subscript reads; anything else, a literal, a call
       * or a subscript already, is subscripted by a node of its own.
       */
      std::unique_ptr<ExpressionNode> subscripted(std::unique_ptr<ExpressionNode> container,
                                                  std::unique_ptr<ExpressionNode> index, const yy::location& loc) {
         NameExpr* const named = container->isBracketed() ? nullptr : container->nameAwaitingASubscript();
         if (named != nullptr) {
            named->setSubscript(std::move(index));
            return container;
         }
         return std::make_unique<SubscriptExpr>(loc, std::move(container), std::move(index));
      }

      /** Whether a target is written into through a subscript of its own. */
      bool isAnElement(const ExpressionNode& target) {
         const auto* const member = dynamic_cast<const MemberAccessExpr*>(&target);
         const ExpressionNode* const written = member == nullptr ? &target : member->getRightExpression();
         const auto* const name = dynamic_cast<const NameExpr*>(written);
         return dynamic_cast<const SubscriptExpr*>(written) != nullptr
             || (name != nullptr && name->getSubscript() != nullptr);
      }

      /** 'target += value' as the assignment of 'target + value' it is, marked as augmented. */
      std::unique_ptr<AssignStatementNode> augmented(yy::parser& parser, SymbolTable* const table,
                                                     const yy::location& loc, std::unique_ptr<ExpressionNode> target,
                                                     BinaryOperation operation, std::unique_ptr<ExpressionNode> value) {
         std::unique_ptr<ExpressionNode> read = readAgain(*target, loc, table);
         if (read == nullptr) {
            parser.error(loc, isAnElement(*target)
                                 ? "python works out the index of an augmented assignment once, and the c++ may "
                                   "work it out twice: put it in a name first"
                                 : "an augmented assignment is understood for a name, an attribute of self and an "
                                   "element, and not yet for this: write it out, as in 'x = x + value'");
            return std::make_unique<AssignStatementNode>(&parser, table, loc, std::move(target), std::move(value));
         }
         const auto* const name = dynamic_cast<const NameExpr*>(target.get());
         if (name != nullptr && table->lookup(name->getName()) == nullptr) {
            parser.error(loc, "'" + name->getName() + "' has not been declared, so there is nothing to add to");
         }
         std::unique_ptr<AssignStatementNode> assignment = std::make_unique<AssignStatementNode>(
            &parser, table, loc, std::move(target), std::make_unique<BinaryExpr>(loc, std::move(read), operation, std::move(value)));
         assignment->markAugmented();
         return assignment;
      }

      /** A 'for' of a generator expression or a comprehension, with the scopes that hold its names. */
      ForClause openedClause(SymbolTable* around, const std::vector<UnpackedName>& names, const yy::location& keyword) {
         const auto opened = [&] {
            auto own = std::make_unique<SymbolTable>("", around);
            SymbolTable* const scope = own.get();
            around->addChild(std::move(own));
            scope->insert(keyword, LambdaExpr::ownSymbol);
            for (const UnpackedName& name : names) {
               scope->insert(name.location, name.name)->markWalkedByAComprehension();
            }
            return scope;
         };
         SymbolTable* const body = opened();
         SymbolTable* const conditionScope = opened();
         std::vector<std::string> spelled(names.size());
         std::ranges::transform(names, spelled.begin(), &UnpackedName::name);
         return ForClause {.names = std::move(spelled),
                           .walked = nullptr,
                           .conditions = {},
                           .body = body,
                           .conditionScope = conditionScope};
      }

      /** The 'for' once what it walks and its 'if's are read. */
      ForClause walking(ForClause opened, std::unique_ptr<ExpressionNode> walked,
                        std::vector<std::unique_ptr<ExpressionNode>> conditions) {
         opened.walked = std::move(walked);
         opened.conditions = std::move(conditions);
         return opened;
      }

      /**
       * The scope around a generator expression, current again once its last 'for' is read.
       *
       * The element is read before the names it is in the scope of are declared, so the
       * scope of what comes after the last 'for' covers where it was written, and takes the
       * scopes opened there, by a lambda or a generator expression inside it.
       */
      void closedClauses(Driver& driver, const std::vector<ForClause>& clauses, const yy::location& element) {
         SymbolTable* const around = clauses.front().body->getParent();
         around->cover(clauses.back().body, element);
         around->handOver(element, LambdaExpr::ownSymbol, clauses.back().body);
         driver.setCurrentSymbolTable(around);
      }
   }
}

%token <std::string> COMMENT
%token <std::string> DOCSTRING
%token <std::string> FSTRING_MIDDLE
%token <SymbolTable*> INDENT
%token <std::string> NAME
%token <NumberLiteral> NUMBER
%token <std::string> STRING

%token AMPER AMPEREQUAL AND AS ASSERT AT
%token BREAK
%token CIRCUMFLEX CIRCUMFLEXEQUAL CLASS COLON COMMA CONTINUE EXCLAMATION
%token DEL
%token DEDENT DEF DOT DOUBLESLASH DOUBLESLASHEQUAL DOUBLESTAR
%token ELIF ELSE EQEQUAL EQUAL
%token FALSE FOR FROM FSTRING_START FSTRING_END
%token GREATER GREATEREQUAL
%token IF IMPORT IN IS
%token LAMBDA LBRACE LEFTSHIFT LEFTSHIFTEQUAL LESS LESSEQUAL LSQB LPAR
%token MINEQUAL MINUS
%token NEWLINE NL NONE NONLOCAL NOT NOTEQUAL
%token OR
%token PASS PERCENT PERCENTEQUAL PLUS PLUSEQUAL
%token RARROW RBRACE RIGHTSHIFT RIGHTSHIFTEQUAL RSQB RETURN RPAR
%token SLASH SLASHEQUAL STAR STAREQUAL
%token TILDE TRUE
%token VBAR VBAREQUAL
%token WHILE WITH
%token YIELD
%token EXCEPT FINALLY RAISE TRY

%type <std::unique_ptr<ArgumentListNode>> argument_list optional_argument_list
%type <std::unique_ptr<AssignStatementNode>> assign_statement
%type <std::vector<UnpackedName>> unpacked_names
%type <std::vector<std::unique_ptr<StatementNode>>> unpacking
%type <Type> type_hint optional_type_hint
%type <std::vector<Type>> type_hint_list optional_type_hint_list
%type <std::unique_ptr<ClassDef>> class_def
%type <std::unique_ptr<DictEntry>> dict_entry
%type <std::unique_ptr<DictEntryList>> dict_entry_list optional_dict_entry_list
%type <std::unique_ptr<DictExpr>> dict_literal
%type <std::unique_ptr<ExpressionList>> expression_list optional_expression_list
%type <std::unique_ptr<ExpressionNode>> argument expression or_expression and_expression not_expression power_expression postfix_expression multiplicative_expression primary_expression equality_expression additive_expression unary_expression bitwise_or_expression bitwise_xor_expression bitwise_and_expression shift_expression
%type <std::unique_ptr<FastModuleNode>> fast_module
%type <ForClause> for_clause
%type <std::vector<ForClause>> for_clauses
%type <std::vector<std::unique_ptr<ExpressionNode>>> generator_conditions
%type <std::unique_ptr<FstringMiddleNode>> fstring_middle
%type <std::unique_ptr<FstringMiddleList>> fstring_middles
%type <ClassBody> class_body
%type <std::unique_ptr<FunctionDefNode>> function_def
%type <std::unique_ptr<ImportStatement>> import_statement
%type <std::vector<std::string>> names lambda_parameters
%type <std::unique_ptr<JoinedStringExpr>> joined_string
%type <std::unique_ptr<ExpressionNode>> list_literal
%type <std::unique_ptr<SliceExpr>> slice
%type <std::unique_ptr<ExpressionNode>> slice_bound
%type <std::unique_ptr<ParameterNode>> parameter
%type <std::unique_ptr<ParameterList>> parameter_list optional_parameter_list
%type <std::unique_ptr<SetExpr>> set_literal
%type <std::unique_ptr<ExpressionNode>> braced_comprehension
%type <std::unique_ptr<StatementNode>> statement assert_statement
%type <std::unique_ptr<StatementNode>> for_statement if_statement with_statement program_statement while_statement try_statement
%type <std::unique_ptr<ExceptClause>> except_clause
%type <std::unique_ptr<FinallyClause>> finally_clause
%type <std::vector<std::unique_ptr<ExceptClause>>> except_clauses
%type <std::unique_ptr<IfStatement>> elif_clause
%type <std::string> optional_leading_comments
%type <std::unique_ptr<StatementList>> statements optional_program_statements
%type <std::string> optional_docstring end_of_line optional_decorator optional_base_class
%type <std::unique_ptr<TupleExpr>> tuple_literal


%start rootProduction
%%

rootProduction:
    fast_module {
   driver.set_program_ast(std::move($1));
    }
;

fast_module:
   optional_leading_comments DOCSTRING NEWLINE optional_program_statements {
      $$ = std::make_unique<FastModuleNode>(@2, std::move($1), std::move($2), std::move($4));
   }
;

/**
 * Whatever stands above the module docstring. Almost every real source file opens
 * with a licence or copyright header, so this is the common case rather than an
 * exotic one - and the comments are carried into the generated c++, where such a
 * header belongs just as much.
 */
optional_leading_comments:
     %empty {
        $$ = std::string();
     }
   | optional_leading_comments COMMENT NEWLINE {
        $$ = std::move($1);
        if (!$$.empty()) {
           $$ += '\n';
        }
        $$ += $2;
     }
;

fstring_middle:
     FSTRING_MIDDLE {
        $$ = std::make_unique<FstringMiddleNode>(@1, std::move($1));
     }
    | LBRACE expression RBRACE {
        $$ = std::make_unique<FstringMiddleNode>(@1, std::move($2));
     }
    | LBRACE expression COLON FSTRING_MIDDLE RBRACE {
        //a format spec, as in f"{e:.9f}". c++'s std::format spec was modelled on
        //python's, so the text after the colon carries over unchanged
        $$ = std::make_unique<FstringMiddleNode>(@1, std::move($2), std::move($4));
     }
    | LBRACE expression EXCLAMATION NAME RBRACE {
        $$ = std::make_unique<FstringMiddleNode>(@1, std::move($2));
        const std::string letter = $4;
        if (const std::string problem = FstringMiddleNode::conversionProblem(letter); !problem.empty()) {
           error(@4, problem);
        }
        $$->setConversion(letter);
     }
    | LBRACE expression EXCLAMATION NAME COLON FSTRING_MIDDLE RBRACE {
        $$ = std::make_unique<FstringMiddleNode>(@1, std::move($2), std::move($6));
        const std::string letter = $4;
        if (const std::string problem = FstringMiddleNode::conversionProblem(letter); !problem.empty()) {
           error(@4, problem);
        }
        $$->setConversion(letter);
     }
;

fstring_middles:
    fstring_middle {
       $$ = std::make_unique<FstringMiddleList>(@1, std::move($1));
    }
    | fstring_middles fstring_middle {
       $$ = std::move($1);
       $$->append(std::move($2));
    }
;

joined_string:
  FSTRING_START fstring_middles FSTRING_END {
     $$ = std::make_unique<JoinedStringExpr>(@1, std::move($2));
  }
;


optional_program_statements:
      %empty {
         $$ = std::make_unique<StatementList>();
     }
     | optional_program_statements program_statement {
         $$ = std::move($1);
         $$->append(std::move($2));
    }
;

program_statement:
     import_statement {
        $$ = std::move($1);
     }
   | assert_statement {
      //a module may check its constants, which c++ does with a static_assert at
      //namespace scope; one that has to wait for the program to run is refused later
      $$ = std::move($1);
   }
   | class_def {
      $$ = std::move($1);
    }
    | function_def {
       $$ = std::move($1);
    }
    | assign_statement end_of_line{
       $$ = std::move($1);
    }
    | COMMENT NEWLINE {
       $$ = std::make_unique<CommentNode>(@1, std::move($1));
    }
    | if_statement {
       //only the main guard belongs here, and SemanticValidator is what says so: at
       //this point the condition has been built but not read
        $$ = std::move($1);
    }
    | postfix_expression end_of_line {
       //a module holds declarations, and a statement that runs belongs in a function.
       //The grammar takes it only so the message can say that - without this rule the
       //parser has read a whole call and is waiting for '=', and reports a missing one
       error(@1, "a module holds declarations, so this statement has to be inside a function - put it in main()");
       $$ = std::make_unique<ExpressionStatement>(@1, std::move($1));
       $$->add_comment(std::move($2));
    }
    | NONLOCAL names end_of_line {
       error(@1, "nonlocal declaration not allowed at module level");
       $$ = nullptr;
    }
    | unpacked_names EQUAL expression end_of_line {
       error(@1, "a module level tuple is not unpacked into names yet: give each constant a line of its own");
       $$ = nullptr;
    }
    | unpacked_names EQUAL expression COMMA expression_list end_of_line {
       error(@1, "a module level tuple is not unpacked into names yet: give each constant a line of its own");
       $$ = nullptr;
    }
;


import_statement:
   IMPORT NAME NEWLINE {
      const std::string module($2);
      if (!python::builtins::is_builtin_module(module)) {
         if (Symbol* const imported = driver.getCurrentSymbolTable()->insert(@2, module); imported != nullptr) {
            imported->markProjectModule();
         }
      }
      $$ = std::make_unique<ImportStatement>(@1, module);
   }
   | FROM NAME IMPORT NAME NEWLINE {
      const std::string module($2);
      const std::string imported($4);
      //the imported NAME is declared whatever it came from - 'from os import getenv'
      //brings getenv into scope exactly as 'from my_module import greet' does. The
      //module check above is about the module's own name, not about what it exports
      Symbol* const brought_in = driver.getCurrentSymbolTable()->insert(@4, imported);
      //and it remembers which module, so that a lowering can recognise os.remove by
      //where it came from rather than by its spelling
      if (brought_in != nullptr) {
         brought_in->setImportedFrom(module);
      }
      $$ = std::make_unique<ImportStatement>(@1, module, imported);
   }
   | FROM NAME DOT NAME IMPORT NAME NEWLINE {
      //a module inside a package: 'from collections.abc import Iterator'
      const std::string module(std::string($2) + "." + std::string($4));
      const std::string imported($6);
      Symbol* const brought_in = driver.getCurrentSymbolTable()->insert(@6, imported);
      if (brought_in != nullptr) {
         brought_in->setImportedFrom(module);
      }
      $$ = std::make_unique<ImportStatement>(@1, module, imported);
   }
;

expression:
     or_expression {
        $$ = std::move($1);
     }
   | or_expression IF or_expression ELSE expression {
        requireSpaceAround(*this, @1, @2, "if", @3);
        requireSpaceAround(*this, @3, @4, "else", @5);
        $$ = std::make_unique<ConditionalExpr>(@$, std::move($1), std::move($3), std::move($5));
     }
   | LAMBDA lambda_parameters COLON <std::vector<std::string>>{
        //the parameters go into a table of the lambda's own before the body is read, so
        //the names in the body find them
        std::vector<std::string> parameters($2);
        SymbolTable* const around = driver.getCurrentSymbolTable();
        auto own = std::make_unique<SymbolTable>("", around);
        SymbolTable* const scope = own.get();
        around->addChild(std::move(own));
        driver.setCurrentSymbolTable(scope);
        scope->insert(@1, LambdaExpr::ownSymbol);
        for (const std::string& parameter : parameters) {
           if (Symbol* const declared = scope->insert(@2, parameter); declared != nullptr) {
              declared->markAsParameter();
           }
        }
        $$ = std::move(parameters);
     } expression {
        SymbolTable* const scope = driver.getCurrentSymbolTable();
        driver.setCurrentSymbolTable(scope->getParent());
        $$ = std::make_unique<LambdaExpr>(@1, std::move($4), std::move($5), scope);
     }
;

for_clause:
     FOR NAME IN or_expression <ForClause>{
        $$ = openedClause(driver.getCurrentSymbolTable(), {UnpackedName {.name = $2, .location = @2}}, @1);
        driver.setCurrentSymbolTable($$.conditionScope);
     } generator_conditions {
        requireSpaceAround(*this, @2, @3, "in", @4);
        $$ = walking($5, $4, $6);
        //a later 'for' walks inside the lambda this one becomes
        driver.setCurrentSymbolTable($$.body);
     }
   | FOR unpacked_names IN or_expression <ForClause>{
        $$ = openedClause(driver.getCurrentSymbolTable(), $2, @1);
        driver.setCurrentSymbolTable($$.conditionScope);
     } generator_conditions {
        requireSpaceAround(*this, @2, @3, "in", @4);
        $$ = walking($5, $4, $6);
        driver.setCurrentSymbolTable($$.body);
     }
;

for_clauses:
     for_clause {
        $$.push_back($1);
     }
   | for_clauses for_clause {
        $$ = $1;
        $$.push_back($2);
     }
;

generator_conditions:
     %empty {
        $$ = std::vector<std::unique_ptr<ExpressionNode>>();
     }
   | generator_conditions IF or_expression {
        requireSpaceAround(*this, @2, @2, "if", @3);
        $$ = $1;
        $$.push_back($3);
     }
;

lambda_parameters:
     %empty {
        $$ = std::vector<std::string>();
     }
   | names {
        $$ = std::move($1);
     }
;

/**
 * 'or' binds looser than 'and', which binds looser than 'not' - the order c++ gives
 * '||', '&&' and '!' as well. Each is left associative.
 */
or_expression:
     and_expression {
        $$ = std::move($1);
     }
   | or_expression OR and_expression {
        requireSpaceAround(*this, @1, @2, "or", @3);
        $$ = std::make_unique<BinaryExpr>(@$, std::move($1), BinaryOperation::Or, std::move($3));
     }
;

and_expression:
     not_expression {
        $$ = std::move($1);
     }
   | and_expression AND not_expression {
        requireSpaceAround(*this, @1, @2, "and", @3);
        $$ = std::make_unique<BinaryExpr>(@$, std::move($1), BinaryOperation::And, std::move($3));
     }
;

/**
 * python's 'not' binds LOOSER than every comparison: 'not a == b' means
 * 'not (a == b)'. Sitting it with the unary minus, one level above a primary, would
 * make it bind tighter: 'not a == b' would generate '!a == b', which c++ reads as
 * '(!a) == b' - code that compiles and answers a different question.
 *
 * Having it here is also what lets 'a is not b' be one operator in the grammar: the
 * operand of 'is' cannot begin with 'not', so there is nothing to confuse it with.
 */
not_expression:
     equality_expression {
        $$ = std::move($1);
     }
   | NOT not_expression {
        $$ = std::make_unique<UnaryExpr>(@1, UnaryOperation::Not, std::move($2));
     }
;

equality_expression:
      bitwise_or_expression {
         $$ = std::move($1);
      }
    | equality_expression EQEQUAL bitwise_or_expression {
         $$ = compared(*this, driver.getCurrentSymbolTable(), @$, std::move($1), BinaryOperation::EqEqual, std::move($3));
      }
    | equality_expression NOTEQUAL bitwise_or_expression {
         $$ = compared(*this, driver.getCurrentSymbolTable(), @$, std::move($1), BinaryOperation::NotEqual, std::move($3));
      }
    | equality_expression LESS bitwise_or_expression {
         $$ = compared(*this, driver.getCurrentSymbolTable(), @$, std::move($1), BinaryOperation::Less, std::move($3));
      }
    | equality_expression LESSEQUAL bitwise_or_expression {
         $$ = compared(*this, driver.getCurrentSymbolTable(), @$, std::move($1), BinaryOperation::LessEqual, std::move($3));
      }
    | equality_expression GREATER bitwise_or_expression {
         $$ = compared(*this, driver.getCurrentSymbolTable(), @$, std::move($1), BinaryOperation::Greater, std::move($3));
      }
    | equality_expression GREATEREQUAL bitwise_or_expression {
         $$ = compared(*this, driver.getCurrentSymbolTable(), @$, std::move($1), BinaryOperation::GreaterEqual, std::move($3));
      }
    | equality_expression IS NOT bitwise_or_expression {
         //one operator in python, exactly as 'not in' is, rather than a negated 'is'
         requireSpaceAround(*this, @1, yy::location(@2.begin, @3.end), "is not", @4);
         $$ = compared(*this, driver.getCurrentSymbolTable(), @$, std::move($1), BinaryOperation::IsNot, std::move($4));
     }
    | equality_expression IS bitwise_or_expression {
         requireSpaceAround(*this, @1, @2, "is", @3);
         $$ = compared(*this, driver.getCurrentSymbolTable(), @$, std::move($1), BinaryOperation::Is, std::move($3));
      }
    | equality_expression IN bitwise_or_expression {
         requireSpaceAround(*this, @1, @2, "in", @3);
         $$ = compared(*this, driver.getCurrentSymbolTable(), @$, std::move($1), BinaryOperation::In, std::move($3));
      }
    | equality_expression NOT IN bitwise_or_expression {
         //'not in' is one operator in python, not a negated 'in'
         requireSpaceAround(*this, @1, yy::location(@2.begin, @3.end), "not in", @4);
         $$ = compared(*this, driver.getCurrentSymbolTable(), @$, std::move($1), BinaryOperation::NotIn, std::move($4));
      }
;

/**
 * '**' binds tighter than a minus on its left and looser than one on its right, so
 * '-2 ** 2' is -4 and '2 ** -1' is 0.5. It groups to the right: 2 ** 3 ** 2 is 2 ** 9.
 */
power_expression:
      postfix_expression {
         $$ = std::move($1);
      }
    | postfix_expression DOUBLESTAR unary_expression {
         $$ = std::make_unique<BinaryExpr>(@$, std::move($1), BinaryOperation::Power, std::move($3));
      }
;

multiplicative_expression:
    unary_expression {
       $$ = std::move($1);
    }
    | multiplicative_expression STAR unary_expression {
       $$ = std::make_unique<BinaryExpr>(@$, std::move($1), BinaryOperation::Star, std::move($3));
    }
    | multiplicative_expression SLASH unary_expression {
       $$ = std::make_unique<BinaryExpr>(@$, std::move($1), BinaryOperation::Slash, std::move($3));
    }
    | multiplicative_expression DOUBLESLASH unary_expression {
       $$ = std::make_unique<BinaryExpr>(@$, std::move($1), BinaryOperation::FloorDivide, std::move($3));
    }
    | multiplicative_expression PERCENT unary_expression {
       $$ = std::make_unique<BinaryExpr>(@$, std::move($1), BinaryOperation::Modulo, std::move($3));
    }
;

postfix_expression:
      primary_expression {
         $$ = std::move($1);
      }
    | postfix_expression LPAR optional_argument_list RPAR {
         $$ = std::make_unique<CallExpr>(@1, std::move($1), std::move($3));
      }
    | postfix_expression LPAR expression for_clauses RPAR {
         std::vector<ForClause> clauses = $4;
         closedClauses(driver, clauses, @3);
         yy::location written = @3;
         written.end = @4.end;
         auto generator = std::make_unique<GeneratorExpr>(written, std::move($3), std::move(clauses),
                                                          Comprehension::Generator);
         $$ = std::make_unique<CallExpr>(@1, std::move($1), std::make_unique<ArgumentListNode>(
            @3, std::make_unique<PositionalArgument>(@3, std::move(generator))));
      }
    | postfix_expression DOT primary_expression {
         $$ = std::make_unique<MemberAccessExpr>(@1, std::move($1), std::move($3));
     }
    | postfix_expression LSQB expression RSQB {
         $$ = subscripted(std::move($1), std::move($3), @$);
     }
    | postfix_expression LSQB slice RSQB {
         std::unique_ptr<SliceExpr> sliced = $3;
         sliced->setContainer(std::move($1), @$);
         $$ = std::move(sliced);
     }
;

/**
 * python's bitwise operators bind tighter than a comparison, where c++'s bind looser,
 * so 'a & 1 == 0' groups differently in the two - which the grammar settles here and
 * codegen brackets back.
 */
bitwise_or_expression:
      bitwise_xor_expression {
         $$ = std::move($1);
      }
    | bitwise_or_expression VBAR bitwise_xor_expression {
         $$ = std::make_unique<BinaryExpr>(@$, std::move($1), BinaryOperation::BitOr, std::move($3));
      }
;

bitwise_xor_expression:
      bitwise_and_expression {
         $$ = std::move($1);
      }
    | bitwise_xor_expression CIRCUMFLEX bitwise_and_expression {
         $$ = std::make_unique<BinaryExpr>(@$, std::move($1), BinaryOperation::BitXor, std::move($3));
      }
;

bitwise_and_expression:
      shift_expression {
         $$ = std::move($1);
      }
    | bitwise_and_expression AMPER shift_expression {
         $$ = std::make_unique<BinaryExpr>(@$, std::move($1), BinaryOperation::BitAnd, std::move($3));
      }
;

shift_expression:
      additive_expression {
         $$ = std::move($1);
      }
    | shift_expression LEFTSHIFT additive_expression {
         $$ = std::make_unique<BinaryExpr>(@$, std::move($1), BinaryOperation::LeftShift, std::move($3));
      }
    | shift_expression RIGHTSHIFT additive_expression {
         $$ = std::make_unique<BinaryExpr>(@$, std::move($1), BinaryOperation::RightShift, std::move($3));
      }
;

additive_expression:
      multiplicative_expression {
         $$ = std::move($1);
      }
     | additive_expression PLUS multiplicative_expression  {
         $$ = std::make_unique<BinaryExpr>(@$, std::move($1), BinaryOperation::Plus, std::move($3));
      }
     | additive_expression MINUS multiplicative_expression  {
         $$ = std::make_unique<BinaryExpr>(@$, std::move($1), BinaryOperation::Minus, std::move($3));
      }
;

expression_list:
      expression {
         $$ = std::make_unique<ExpressionList>();
         $$->append(std::move($1));
      }
    | expression_list COMMA expression {
          $$ = std::move($1);
          $$->append(std::move($3));
      }
;

optional_expression_list:
      %empty {
         $$ = std::make_unique<ExpressionList>();
      }
    | expression_list {
          $$ = std::move($1);
      }
;

primary_expression:
      NAME {
         $$ = std::make_unique<NameExpr>(@1, driver.getCurrentSymbolTable(), std::move($1));
     }
    | STRING {
         $$ = std::make_unique<StringExpr>(@1, std::move($1));
     }
    | NUMBER {
         NumberLiteral literal = $1;
         $$ = std::make_unique<NumberExpr>(@1, literal.value, std::move(literal.spelling));
     }
    | joined_string {
         $$ = std::move($1);
     }
    | LPAR expression RPAR {
         $$ = std::move($2);
         $$->markBracketed();
     }
    | NONE {
         $$ = std::make_unique<NoneExpr>(@1);
      }
    | TRUE {
         $$ = std::make_unique<BoolExpr>(@1, true);
      }
    | FALSE {
         $$ = std::make_unique<BoolExpr>(@1, false);
     }
    | list_literal {
         $$ = std::move($1);
    }
    | tuple_literal {
         $$ = std::move($1);
      }
    | dict_literal {
         $$ = std::move($1);
      }
    | braced_comprehension {
         $$ = std::move($1);
    }
    | set_literal {
         $$ = std::move($1);
     }
;

unary_expression:
    power_expression {
       $$ = std::move($1);
    }
    | MINUS unary_expression {
       $$ = std::make_unique<UnaryExpr>(@1, UnaryOperation::Minus, std::move($2));
    }
    | TILDE unary_expression {
       $$ = std::make_unique<UnaryExpr>(@1, UnaryOperation::Invert, std::move($2));
    }
    | PLUS unary_expression {
       //'+a' is 'a': the identity for every number, and fastidious has no __pos__ for
       //a class to mean anything else by it. So the operand is handed back as it is
       //and no UnaryExpr is built - see the note on UnaryOperation
       $$ = std::move($2);
    }
;

/** Every shape python's slice notation takes, each of the three parts able to be left out. */
slice:
     slice_bound COLON slice_bound {
        $$ = std::make_unique<SliceExpr>(@$, std::move($1), std::move($3), nullptr);
     }
   | slice_bound COLON slice_bound COLON slice_bound {
        $$ = std::make_unique<SliceExpr>(@$, std::move($1), std::move($3), std::move($5));
     }
;

slice_bound:
     %empty {
        $$ = nullptr;
     }
   | expression {
        $$ = std::move($1);
     }
;

list_literal:
    LSQB RSQB {
       $$ = std::make_unique<ListExpr>(@$);
    }
    | LSQB expression_list RSQB {
       $$ = std::make_unique<ListExpr>(@$, std::move($2));
      }
    | LSQB expression_list COMMA RSQB {
       //a trailing comma, which black writes after the last element of every literal it
       //spreads over several lines
       $$ = std::make_unique<ListExpr>(@$, std::move($2));
      }
    | LSQB expression for_clauses RSQB {
         std::vector<ForClause> clauses = $3;
         closedClauses(driver, clauses, @2);
         $$ = std::make_unique<GeneratorExpr>(@$, std::move($2), std::move(clauses), Comprehension::List);
      }
;

tuple_literal:
      LPAR RPAR {
         $$ = std::make_unique<TupleExpr>(@$);
      }
    | LPAR expression COMMA optional_expression_list RPAR {
         std::unique_ptr<ExpressionList> elems = std::make_unique<ExpressionList>();
         elems->append(std::move($2));

         for (auto &e : *$4) {
            elems->append(std::move(e));
         }
//         std::transform($4->begin(), $4->end(), std::back_inserter(*elems), [](auto& e) { return std::move(e); });

          $$ = std::make_unique<TupleExpr>(@$, std::move(elems));
      }
    | LPAR expression COMMA expression_list COMMA RPAR {
         std::unique_ptr<ExpressionList> elems = std::make_unique<ExpressionList>();
         elems->append(std::move($2));
         for (auto& e : *$4) {
            elems->append(std::move(e));
         }
         $$ = std::make_unique<TupleExpr>(@$, std::move(elems));
      }
;



dict_entry:
    expression COLON expression {
       $$ = std::make_unique<DictEntry>(std::move($1), std::move($3));
    }
;

dict_entry_list:
      dict_entry {
         $$ = std::make_unique<DictEntryList>();
          $$->push_back(std::move($1));
      }
    | dict_entry_list COMMA dict_entry {
          $$ = std::move($1);
          $$->push_back(std::move($3));
      }
;

optional_dict_entry_list:
      %empty {
         $$ = std::make_unique<DictEntryList>();
      }
    | dict_entry_list {
          $$ = std::move($1);
      }
    | dict_entry_list COMMA {
          $$ = std::move($1);
      }
;

dict_literal:
    LBRACE optional_dict_entry_list RBRACE {
       $$ = std::make_unique<DictExpr>(@$, std::move($2));
    }
;

braced_comprehension:
    LBRACE expression for_clauses RBRACE {
         std::vector<ForClause> clauses = $3;
         closedClauses(driver, clauses, @2);
         $$ = std::make_unique<GeneratorExpr>(@$, std::move($2), std::move(clauses), Comprehension::Set);
      }
    | LBRACE expression COLON expression for_clauses RBRACE {
         std::vector<ForClause> clauses = $5;
         yy::location entry = @2;
         entry.end = @4.end;
         closedClauses(driver, clauses, entry);
         $$ = std::make_unique<GeneratorExpr>(@$, std::move($2), std::move(clauses), Comprehension::Dict,
                                              std::move($4));
      }
;

set_literal:
    LBRACE expression_list RBRACE {
       $$ = std::make_unique<SetExpr>(@$, std::move($2));
    }
    | LBRACE expression_list COMMA RBRACE {
       $$ = std::make_unique<SetExpr>(@$, std::move($2));
    }
;


statements:
     statement {
        $$ = std::make_unique<StatementList>(@1, std::move($1));
     }
    | statements statement {
        $$ = std::move($1);
        $$->append(std::move($2));
     }
    | unpacking {
        std::vector<std::unique_ptr<StatementNode>> unpacked = $1;
        $$ = std::make_unique<StatementList>(@1, std::move(unpacked.front()));
        for (auto each = std::next(unpacked.begin()); each != unpacked.end(); ++each) {
           $$->append(std::move(*each));
        }
     }
    | statements unpacking {
        $$ = std::move($1);
        for (auto& each : $2) {
           $$->append(std::move(each));
        }
     }
;

unpacking:
     unpacked_names EQUAL expression end_of_line {
        $$.push_back(std::make_unique<UnpackingAssignment>(this, driver.getCurrentSymbolTable(), @1, std::move($1),
                                                           std::move($3)));
        $$.back()->add_comment(std::move($4));
     }
    | unpacked_names EQUAL expression COMMA expression_list end_of_line {
        std::unique_ptr<ExpressionList> elements = std::make_unique<ExpressionList>();
        elements->append(std::move($3));
        for (auto& element : *$5) {
           elements->append(std::move(element));
        }
        yy::location written = @3;
        written.end = @5.end;
        $$ = unpackedWrittenOut(*this, driver.getCurrentSymbolTable(), @1, std::move($1), written,
                                std::move(elements));
        $$.back()->add_comment(std::move($6));
     }
;

end_of_line:
   NEWLINE {
      $$ = std::string("");
   }
   | COMMENT NEWLINE {
      $$ = std::move($1);
   }
;

statement:
     assign_statement end_of_line {
        $$ = std::move($1);
        $$->add_comment(std::move($2));
     }
    | function_def {
        $$ = std::move($1);
     }
     | postfix_expression end_of_line {
        $$ = std::make_unique<ExpressionStatement>(@1, std::move($1));
        $$->add_comment(std::move($2));
     }
     | COMMENT NEWLINE {
        $$ = std::make_unique<CommentNode>(@1, std::move($1));
     }
     | for_statement {
        $$ = std::move($1);
     }
     | if_statement {
        $$ = std::move($1);
     }
     | BREAK end_of_line {
        $$ = std::make_unique<BreakStatement>(@1);
        $$->add_comment(std::move($2));
     }
     | CONTINUE end_of_line {
        $$ = std::make_unique<ContinueStatement>(@1);
        $$->add_comment(std::move($2));
     }
     | DEL postfix_expression end_of_line {
        $$ = std::make_unique<DelStatement>(@1, std::move($2));
        $$->add_comment(std::move($3));
     }
     | NONLOCAL names end_of_line {
        $$ = std::make_unique<NonlocalStatement>(@1, std::move($2));
        $$->add_comment(std::move($3));
     }
     | PASS end_of_line {
        $$ = std::make_unique<PassStatement>(@1);
        $$->add_comment(std::move($2));
     }
     | RETURN end_of_line {
        //a function declared '-> None' returns this way and no other: 'return None'
        //is refused, so the node carries no expression at all
        $$ = std::make_unique<ReturnStatement>(@1, nullptr);
        $$->add_comment(std::move($2));
     }
     | RETURN expression end_of_line {
        $$ = std::make_unique<ReturnStatement>(@1, std::move($2));
        $$->add_comment(std::move($3));
     }
     | assert_statement {
        $$ = std::move($1);
     }
     | YIELD expression end_of_line {
#ifdef __cpp_lib_generator
        $$ = std::make_unique<YieldStatement>(@1, std::move($2));
        $$->add_comment(std::move($3));
#else
        //a generator is written as a std::generator, so a standard library without one
        //could not build the program. The library fastidious is built with stands in for
        //the one the program will be
        error(@1, "a generator becomes a c++ coroutine returning std::generator, which this c++ standard "
                  "library does not have yet. Generators work where it has one, as libstdc++ does from g++ 14");
        $$ = nullptr;
#endif
     }
     | YIELD end_of_line {
        error(@1, "a bare 'yield' hands None to whoever walks the generator, which an 'Iterator[...]' of "
                  "anything else cannot hold. Yield a value");
        $$ = nullptr;
     }
     | YIELD FROM expression end_of_line {
        error(@2, "'yield from' is not understood yet. Walk it with a for loop and yield each value");
        $$ = nullptr;
     }
     | RAISE end_of_line {
        //what a handler caught, raised again
        $$ = std::make_unique<RaiseStatement>(@1, nullptr);
        $$->add_comment(std::move($2));
     }
     | RAISE expression end_of_line {
        $$ = std::make_unique<RaiseStatement>(@1, std::move($2));
        $$->add_comment(std::move($3));
     }
     | RAISE expression FROM expression end_of_line {
        error(@3, "an exception raised from another is not understood yet. Raise it on its own, with what the "
                  "other one says in its message");
        $$ = std::make_unique<RaiseStatement>(@1, std::move($2));
        $$->add_comment(std::move($5));
     }
     | try_statement {
        $$ = std::move($1);
     }
     | while_statement {
        $$ = std::move($1);
     }
     | with_statement {
        $$ = std::move($1);
     }
;

assert_statement:
     ASSERT expression end_of_line {
        $$ = std::make_unique<AssertStatement>(@1, std::move($2), nullptr);
        $$->add_comment(std::move($3));
     }
   | ASSERT expression COMMA expression end_of_line {
        $$ = std::make_unique<AssertStatement>(@1, std::move($2), std::move($4));
        $$->add_comment(std::move($5));
     }
;

try_statement:
     TRY COLON end_of_line INDENT statements DEDENT except_clauses {
        std::unique_ptr<StatementList> statements(std::move($5));
        statements->setSymbolTable($4);
        $$ = std::make_unique<TryStatement>(@1, std::move(statements), std::move($7), nullptr);
        $$->add_comment(std::move($3));
     }
   | TRY COLON end_of_line INDENT statements DEDENT except_clauses finally_clause {
        std::unique_ptr<StatementList> statements(std::move($5));
        statements->setSymbolTable($4);
        $$ = std::make_unique<TryStatement>(@1, std::move(statements), std::move($7), std::move($8));
        $$->add_comment(std::move($3));
     }
   | TRY COLON end_of_line INDENT statements DEDENT except_clauses ELSE COLON end_of_line INDENT statements DEDENT {
        error(@8, "c++ has no else clause for a try statement. Its statements can end the try body, where the "
                  "handlers may catch what they raise, or follow the try statement, where every handler returns "
                  "or raises");
        std::unique_ptr<StatementList> statements(std::move($5));
        statements->setSymbolTable($4);
        $$ = std::make_unique<TryStatement>(@1, std::move(statements), std::move($7), nullptr);
        $$->add_comment(std::move($3));
     }
   | TRY COLON end_of_line INDENT statements DEDENT finally_clause {
        std::unique_ptr<StatementList> statements(std::move($5));
        statements->setSymbolTable($4);
        $$ = std::make_unique<TryStatement>(@1, std::move(statements), std::vector<std::unique_ptr<ExceptClause>>(),
                                            std::move($7));
        $$->add_comment(std::move($3));
     }
;

finally_clause:
     FINALLY COLON end_of_line INDENT statements DEDENT {
        std::unique_ptr<StatementList> statements(std::move($5));
        statements->setSymbolTable($4);
        $$ = std::make_unique<FinallyClause>(@1, std::move(statements));
        $$->setComment(std::move($3));
     }
;

except_clauses:
     except_clause {
        $$ = std::vector<std::unique_ptr<ExceptClause>>();
        $$.push_back(std::move($1));
     }
   | except_clauses except_clause {
        $$ = std::move($1);
        $$.push_back(std::move($2));
     }
;

except_clause:
     EXCEPT NAME AS NAME COLON end_of_line INDENT statements DEDENT {
        std::unique_ptr<StatementList> statements(std::move($8));
        statements->setSymbolTable($7);
        $$ = std::make_unique<ExceptClause>(@1, std::move($2), std::move($4), std::move(statements));
        $$->setComment(std::move($6));
     }
   | EXCEPT NAME COLON end_of_line INDENT statements DEDENT {
        std::unique_ptr<StatementList> statements(std::move($6));
        statements->setSymbolTable($5);
        $$ = std::make_unique<ExceptClause>(@1, std::move($2), std::string(), std::move(statements));
        $$->setComment(std::move($4));
     }
   | EXCEPT COLON end_of_line INDENT statements DEDENT {
        error(@1, "No exception type(s) specified. Name the exception expected here, as in 'except ValueError:'");
        std::unique_ptr<StatementList> statements(std::move($5));
        statements->setSymbolTable($4);
        $$ = std::make_unique<ExceptClause>(@1, std::string(), std::string(), std::move(statements));
     }
   | EXCEPT LPAR NAME COMMA further_bases RPAR optional_handler_variable COLON end_of_line INDENT statements DEDENT {
        error(@2, "c++ catches one type in each handler, so each exception needs an except clause of its own");
        std::unique_ptr<StatementList> statements(std::move($11));
        statements->setSymbolTable($10);
        $$ = std::make_unique<ExceptClause>(@1, std::move($3), std::string(), std::move(statements));
     }
   | EXCEPT STAR NAME optional_handler_variable COLON end_of_line INDENT statements DEDENT {
        error(@2, "an exception group is not understood: c++ throws one exception at a time");
        std::unique_ptr<StatementList> statements(std::move($8));
        statements->setSymbolTable($7);
        $$ = std::make_unique<ExceptClause>(@1, std::move($3), std::string(), std::move(statements));
     }
   | EXCEPT NAME DOT NAME optional_handler_variable COLON end_of_line INDENT statements DEDENT {
        const std::string module(std::move($2));
        const std::string caught(std::move($4));
        error(@2 + @4, "'" + module + "." + caught + "' is an exception of a module, and fastidious understands "
                       "only Exception, ValueError, IndexError and the program's own exceptions");
        std::unique_ptr<StatementList> statements(std::move($9));
        statements->setSymbolTable($8);
        $$ = std::make_unique<ExceptClause>(@1, caught, std::string(), std::move(statements));
     }
;

optional_handler_variable:
     %empty
   | AS NAME
;

function_def:
   optional_decorator DEF NAME LPAR optional_parameter_list RPAR optional_type_hint COLON end_of_line INDENT
   <std::unique_ptr<ParameterList>>{
      //the parameters go into the table INDENT has just opened - the current one - before
      //the body is read, so an assignment to one in a nested block finds it rather than
      //declaring a name of its own. automove allows one mention of each value, so the
      //list is handed on from here and the table asked of the driver
      std::unique_ptr<ParameterList> parameters($5);
      FunctionDefNode::declareParameters(driver.getCurrentSymbolTable(), *parameters, @2);
      $$ = std::move(parameters);
   } optional_docstring statements DEDENT {
      std::string func_name(std::move($3));
      driver.getCurrentSymbolTable()->insert(@2, func_name);
      $$ = std::make_unique<FunctionDefNode>(this, @2, func_name, std::move($11), $7, $10, std::move($12), std::move($13), $1);
      $$->add_comment(std::move($9));
   }
;

//the decorator is part of the def rather than a statement of its own, so every
//position that takes a function takes a decorated one and the rules about what a
//decorator may say are made in one place. The def line is what every diagnostic
//still points at, whether or not a decorator stands above it
optional_decorator:
   %empty {
      $$ = "";
   }
   | AT NAME end_of_line {
      $$ = std::move($2);
   }
;

optional_docstring:
   %empty {
     $$ = "";
   }
   | DOCSTRING NEWLINE {
      $$ = std::move($1);
   };

optional_type_hint:
 %empty {
    $$ = BuiltinType::Unknown;
   }
   | RARROW type_hint {
    //a type_hint answers Unknown only where it has refused the hint, which is then not
    //also missing - and nothing reads the type once the parse has failed
    Type hint($2);
    $$ = hint.is(BuiltinType::Unknown) ? Type(BuiltinType::None) : std::move(hint);
   };

class_body:
    %empty {
       $$ = ClassBody{std::make_unique<FunctionDefList>(), std::make_unique<ClassAttributeList>(), {}};
    }
   | class_body function_def {
       $$ = std::move($1);
       std::unique_ptr<FunctionDefNode> function(std::move($2));
       function->add_comment($$.takePendingComments());
       $$.functions->push_back(std::move(function));
    }
   | class_body assign_statement end_of_line {
       $$ = std::move($1);
       std::unique_ptr<AssignStatementNode> attribute(std::move($2));
       attribute->add_comment(std::move($3));
       $$.attributes->push_back(ClassAttributeSource{std::move(attribute), $$.takePendingComments()});
    }
   | class_body COMMENT NEWLINE {
       $$ = std::move($1);
       $$.pendingComments.push_back(std::move($2)); //it belongs to whatever comes next
    }
;

class_def:
    //NEWLINE rather than end_of_line: a trailing comment on a class line parses, but
    //nothing writes it out - a ClassDef becomes a header of its own and there is no
    //obvious place for it - and accepting a comment only to drop it is worse than
    //refusing it. Same for an import below. See tests/backlog/README.md
    CLASS NAME optional_base_class COLON NEWLINE INDENT DOCSTRING NEWLINE class_body DEDENT {
       ClassBody body(std::move($9));
       $$ = std::make_unique<ClassDef>(this, @$, std::move($2), std::move($3), @3, $6, std::move($7), std::move(body.functions), std::move(body.attributes));
   }
;

optional_base_class:
    %empty {
       driver.lexer_state.baseOfClassBeingOpened.clear();
       $$ = std::string();
    }
   | LPAR NAME RPAR {
       driver.lexer_state.baseOfClassBeingOpened = $2;
       $$ = driver.lexer_state.baseOfClassBeingOpened;
    }
   | LPAR NAME COMMA further_bases RPAR {
       error(@4, "a class derives from one other class here: deriving from more than one is not understood yet");
       driver.lexer_state.baseOfClassBeingOpened = $2;
       $$ = driver.lexer_state.baseOfClassBeingOpened;
    }
;

names:
    NAME {
       $$ = std::vector<std::string>{std::move($1)};
    }
   | names COMMA NAME {
       $$ = std::move($1);
       $$.push_back(std::move($3));
    }
;

further_bases:
    NAME
   | further_bases COMMA NAME
;

optional_type_hint_list:
  %empty {
     }
  | type_hint_list {
        $$ = $1;
     }
;

type_hint_list:
  type_hint {
     $$ = std::vector<Type>{std::move($1)};
  }
  | type_hint_list COMMA type_hint {
     $$ = std::move($1);
     $$.push_back(std::move($3));
  }
;

type_hint:
   NONE {
        $$ = BuiltinType::None;
     }
   | type_hint VBAR NONE {
        //'T | None' is what python calls an optional value, and std::optional is the
        //faithful match. A union of two real types would be a variant and needs
        //narrowing to go with it, so it is not accepted here
        Type value($1);   //automove hands it over once, so bind it before asking
        if (value.getKind() == BuiltinType::None || value.getKind() == BuiltinType::Optional) {
           error(@1, "'None | None' says nothing. Write the type the value has when it is there");
           $$ = Type();
        } else {
           $$ = Type::optionalOf(std::move(value));
        }
     }
   | NAME {
        std::string arg($1);
        if (arg == "bool") {
           $$ = BuiltinType::Bool;
        } else if (arg == "float") {
           $$ = BuiltinType::Float;
        } else if (arg == "int") {
           $$ = BuiltinType::Int;
        } else if (arg == "str") {
           $$ = BuiltinType::Str;
        } else if (arg == "list" || arg == "tuple" || arg == "dict" || arg == "set") {
           //the elements decide the c++ type, so a container that does not name them
           //has no declaration to give. mypy's words
           error(@1, "Missing type arguments for generic type \"" + arg + "\"");
           $$ = Type();
        } else {
           $$ = Type::instanceOf(arg);
        }
   }
    | NAME LSQB LSQB optional_type_hint_list RSQB COMMA type_hint RSQB {
        const std::string name($1);
        if (name != "Callable") {
           error(@1, std::string("unsupported type hint: ") + name + " with a list of types");
           $$ = Type();
        } else {
#ifdef __cpp_lib_function_ref
           $$ = Type::callableOf($4, $7);
#else
           //a Callable parameter is written as a std::function_ref, as generators are std::generator
           error(@1, "a Callable becomes a c++26 std::function_ref, which this c++ standard library does not "
                     "have yet. Callable works where it has one, as libstdc++ does from g++ 16");
           $$ = Type();
#endif
        }
     }
    | NAME LSQB type_hint_list RSQB {
        const std::string container($1);
        std::vector<Type> parameters(std::move($3));
        if (container == "list" && parameters.size() == 1) {
           $$ = Type::listOf(std::move(parameters.front()));
        } else if (container == "set" && parameters.size() == 1) {
           $$ = Type::setOf(std::move(parameters.front()));
        } else if (container == "Iterator" && parameters.size() == 1) {
           $$ = Type::iteratorOf(std::move(parameters.front()));
        } else if (container == "tuple") {
           $$ = Type::tupleOf(std::move(parameters));
        } else if (container == "dict" && parameters.size() == 2) {
           $$ = Type::dictOf(std::move(parameters.front()), std::move(parameters.back()));
        } else if (container == "list" || container == "set" || container == "Iterator" || container == "dict") {
           const std::size_t wanted = container == "dict" ? 2 : 1;
           error(@1, "\"" + container + "\" expects " + std::to_string(wanted) + " type argument"
                        + (wanted == 1 ? "" : "s") + ", but " + std::to_string(parameters.size()) + " given");
           $$ = Type();
        } else {
           error(@1, std::string("unsupported type hint: ") + container + " with " + std::to_string(parameters.size()) + " parameter(s)");
           $$ = Type();
        }
     }
;

parameter:
     NAME COLON type_hint {
        $$ = std::make_unique<ParameterNode>(@1, std::move($1), $3);
     }
     | NAME COLON type_hint EQUAL expression {
        $$ = std::make_unique<ParameterNode>(@1, std::move($1), $3, std::move($5));
     }
     | NAME { //for special cases such as self
        $$ = std::make_unique<ParameterNode>(@1, std::move($1));
     }
;


argument:
    expression {
       $$ = std::make_unique<PositionalArgument>(@1, std::move($1));
    }
    | NAME EQUAL expression {
       $$ = std::make_unique<KeywordArgument>(@1, std::move($1), std::move($3));
    }
;

argument_list:
    argument {
       $$ = std::make_unique<ArgumentListNode>(@1, std::move($1));
    }
    | argument_list COMMA argument {
       $$ = std::move($1);
       $$->append(std::move($3));
    }
;

optional_argument_list:
    %empty {
       $$ = std::make_unique<ArgumentListNode>();
    }
    | argument_list {
       $$ = std::move($1);
    }
    | argument_list COMMA {
       $$ = std::move($1);
    }
;




/**
 * One or more parameters. Kept separate from the optional wrapper below on purpose:
 * with the recursion written on the *optional* list, 'optional_parameter_list COMMA
 * parameter' could start from the empty alternative, so def f(, a: int) parsed and
 * generated void f(int a) - accepted where python says SyntaxError: invalid syntax.
 */
parameter_list:
    parameter {
       $$ = std::make_unique<ParameterList>(std::move($1));
    }
    | parameter_list COMMA parameter {
       $$ = std::move($1);
       $$->append(std::move($3));
    }
;

optional_parameter_list:
    %empty {
       $$ = std::make_unique<ParameterList>();
    }
    | parameter_list {
       $$ = std::move($1);
    }
    | parameter_list COMMA {
       $$ = std::move($1);
    }
;

unpacked_names:
   NAME COMMA NAME {
      $$.push_back(UnpackedName {.name = std::move($1), .location = @1});
      $$.push_back(UnpackedName {.name = std::move($3), .location = @3});
   }
   | unpacked_names COMMA NAME {
      $$ = std::move($1);
      $$.push_back(UnpackedName {.name = std::move($3), .location = @3});
   }
;

assign_statement:
   postfix_expression EQUAL expression {
      $$ = std::make_unique<AssignStatementNode>(this, driver.getCurrentSymbolTable(), @1, std::move($1), std::move($3));
   }
   | NAME COLON type_hint EQUAL expression {
      std::unique_ptr<ExpressionNode> target = std::make_unique<NameExpr>(@1, driver.getCurrentSymbolTable(), std::move($1));
      $$ = std::make_unique<AssignStatementNode>(this, driver.getCurrentSymbolTable(), @1, std::move(target), std::move($5), std::move($3));
   }
   | postfix_expression DOT NAME COLON type_hint EQUAL expression {
      //'self.squares: list[str] = []', the annotation saying what an attribute holds
      //where its value cannot, as python's PEP 526 has it
      std::unique_ptr<ExpressionNode> attribute = std::make_unique<NameExpr>(@3, driver.getCurrentSymbolTable(), std::move($3));
      std::unique_ptr<ExpressionNode> target = std::make_unique<MemberAccessExpr>(@1, std::move($1), std::move(attribute));
      $$ = std::make_unique<AssignStatementNode>(this, driver.getCurrentSymbolTable(), @1, std::move(target), std::move($7), std::move($5));
   }
   | postfix_expression PLUSEQUAL expression {
      $$ = augmented(*this, driver.getCurrentSymbolTable(), @1, std::move($1), BinaryOperation::Plus, std::move($3));
   }
   | postfix_expression MINEQUAL expression {
      $$ = augmented(*this, driver.getCurrentSymbolTable(), @1, std::move($1), BinaryOperation::Minus, std::move($3));
   }
   | postfix_expression STAREQUAL expression {
      $$ = augmented(*this, driver.getCurrentSymbolTable(), @1, std::move($1), BinaryOperation::Star, std::move($3));
   }
   | postfix_expression SLASHEQUAL expression {
      $$ = augmented(*this, driver.getCurrentSymbolTable(), @1, std::move($1), BinaryOperation::Slash, std::move($3));
   }
   | postfix_expression AMPEREQUAL expression {
      $$ = augmented(*this, driver.getCurrentSymbolTable(), @1, std::move($1), BinaryOperation::BitAnd, std::move($3));
   }
   | postfix_expression VBAREQUAL expression {
      $$ = augmented(*this, driver.getCurrentSymbolTable(), @1, std::move($1), BinaryOperation::BitOr, std::move($3));
   }
   | postfix_expression CIRCUMFLEXEQUAL expression {
      $$ = augmented(*this, driver.getCurrentSymbolTable(), @1, std::move($1), BinaryOperation::BitXor, std::move($3));
   }
   | postfix_expression LEFTSHIFTEQUAL expression {
      $$ = augmented(*this, driver.getCurrentSymbolTable(), @1, std::move($1), BinaryOperation::LeftShift, std::move($3));
   }
   | postfix_expression RIGHTSHIFTEQUAL expression {
      $$ = augmented(*this, driver.getCurrentSymbolTable(), @1, std::move($1), BinaryOperation::RightShift, std::move($3));
   }
   | postfix_expression DOUBLESLASHEQUAL expression {
      $$ = augmented(*this, driver.getCurrentSymbolTable(), @1, std::move($1), BinaryOperation::FloorDivide, std::move($3));
   }
   | postfix_expression PERCENTEQUAL expression {
      $$ = augmented(*this, driver.getCurrentSymbolTable(), @1, std::move($1), BinaryOperation::Modulo, std::move($3));
   }
;

for_statement:
   FOR NAME IN expression COLON end_of_line INDENT statements DEDENT {
      requireSpaceAround(*this, @2, @3, "in", @4);
      std::unique_ptr<StatementList> statements(std::move($8));
      statements->setSymbolTable($7);
      $$ = std::make_unique<ForStatementNode>(@1, std::move($2), std::move($4), std::move(statements));
      $$->add_comment(std::move($6));
   }
   | FOR unpacked_names IN expression COLON end_of_line INDENT statements DEDENT {
      //the names unpack each element, and what an element is made of is known only
      //once there are types
      requireSpaceAround(*this, @2, @3, "in", @4);
      std::unique_ptr<StatementList> statements(std::move($8));
      statements->setSymbolTable($7);
      std::vector<UnpackedName> unpacked = $2;
      std::vector<std::string> names(unpacked.size());
      std::ranges::transform(unpacked, names.begin(), &UnpackedName::name);
      $$ = std::make_unique<ForStatementNode>(@1, std::move(names), std::move($4), std::move(statements));
      $$->add_comment(std::move($6));
   }
   | FOR NAME IN expression COLON end_of_line INDENT statements DEDENT ELSE COLON NEWLINE INDENT statements DEDENT {
      requireSpaceAround(*this, @2, @3, "in", @4);
      std::unique_ptr<StatementList> statements(std::move($8));
      statements->setSymbolTable($7);
      //two complaints, because the else means two different things. With no break it
      //runs whatever happens, which is pylint's useless-else-on-loop and nothing to do
      //with what can be generated; with one, it really does say something c++ cannot
      if (holdsABreak(statements.get())) {
         error(@10, "an else that runs only when a loop was not broken out of has no c++ spelling. Use a flag, or "
                    "move the loop into a function that returns from inside it");
      } else {
         error(@10, "this else runs whatever the loop does, there being no break for it to answer: remove the else "
                    "and move the statements inside it out");
      }
      $$ = std::make_unique<ForStatementNode>(@1, std::move($2), std::move($4), std::move(statements));
   }
;

if_statement:
    IF expression COLON end_of_line INDENT statements DEDENT {
       std::unique_ptr<StatementList> thenStatements(std::move($6));
       thenStatements->setSymbolTable($5);
       $$ = std::make_unique<IfStatement>(@1, std::move($2), std::move(thenStatements));
       $$->add_comment(std::move($4));
    }
   | IF expression COLON end_of_line INDENT statements DEDENT elif_clause {
       //an elif is another if standing where the else would be, which is exactly
       //what 'else if' means in c++ - so the shape needs no lowering, only nesting
       std::unique_ptr<StatementList> thenStatements(std::move($6));
       thenStatements->setSymbolTable($5);
       $$ = std::make_unique<IfStatement>(@1, std::move($2), std::move(thenStatements), std::move($8));
       $$->add_comment(std::move($4));
    }
   | IF expression COLON end_of_line INDENT statements DEDENT ELSE COLON NEWLINE INDENT statements DEDENT {
       //each branch opened its own scope, and both have to be told which, exactly
       //as the branch-less rule above does for its one
       std::unique_ptr<StatementList> thenStatements(std::move($6));
       thenStatements->setSymbolTable($5);
       std::unique_ptr<StatementList> elseStatements(std::move($12));
       elseStatements->setSymbolTable($11);
       $$ = std::make_unique<IfStatement>(@1, std::move($2), std::move(thenStatements), std::move(elseStatements));
       $$->add_comment(std::move($4));
    }
;

elif_clause:
     ELIF expression COLON end_of_line INDENT statements DEDENT {
        std::unique_ptr<StatementList> thenStatements(std::move($6));
        thenStatements->setSymbolTable($5);
        $$ = std::make_unique<IfStatement>(@1, std::move($2), std::move(thenStatements));
        $$->add_comment(std::move($4));
     }
   | ELIF expression COLON end_of_line INDENT statements DEDENT ELSE COLON NEWLINE INDENT statements DEDENT {
        std::unique_ptr<StatementList> thenStatements(std::move($6));
        thenStatements->setSymbolTable($5);
        std::unique_ptr<StatementList> elseStatements(std::move($12));
        elseStatements->setSymbolTable($11);
        $$ = std::make_unique<IfStatement>(@1, std::move($2), std::move(thenStatements), std::move(elseStatements));
        $$->add_comment(std::move($4));
     }
   | ELIF expression COLON end_of_line INDENT statements DEDENT elif_clause {
        std::unique_ptr<StatementList> thenStatements(std::move($6));
        thenStatements->setSymbolTable($5);
        $$ = std::make_unique<IfStatement>(@1, std::move($2), std::move(thenStatements), std::move($8));
        $$->add_comment(std::move($4));
     }
;

while_statement:
     WHILE expression COLON end_of_line INDENT statements DEDENT {
        std::unique_ptr<StatementList> statements(std::move($6));
        statements->setSymbolTable($5);
        $$ = std::make_unique<WhileStatement>(@1, std::move($2), std::move(statements));
        $$->add_comment(std::move($4));
     };

with_statement:
   WITH expression AS NAME COLON end_of_line INDENT statements DEDENT {
      requireSpaceAround(*this, @2, @3, "as", @4);
      std::unique_ptr<StatementList> statements(std::move($8));
      statements->setSymbolTable($7);
      $$ = std::make_unique<WithStatement>(@1, std::move($2), std::move($4), std::move(statements));
      $$->add_comment(std::move($6));
   }
 | WITH expression COLON end_of_line INDENT statements DEDENT {
      std::unique_ptr<StatementList> statements(std::move($6));
      statements->setSymbolTable($5);
      $$ = std::make_unique<WithStatement>(@1, std::move($2), std::string(), std::move(statements));
      $$->add_comment(std::move($4));
   }
;

%%

void yy::parser::error(const location_type& loc, const std::string& msg) {
   driver.set_has_errors();
   std::cerr << loc << " [ERROR] " << diagnostic::red() << msg << diagnostic::plain() << '\n';
}
