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

%option nodefault nounput noinput noyywrap stack

%{

#include <algorithm>   //find_if_not
#include <cctype>      //std::tolower
#include <cstddef>     //std::size_t
#include <limits>
#include <string>

#include "driver.hpp"
#include "builtins.hpp"

#define YYLTYPE yyltype   // Use Flex's built-in location type
// flex declares yyleng as a plain int on some installations and as an unsigned
// yy_size_t on others, so the length is narrowed here rather than at each use.
#define MATCHED_LENGTH (static_cast<int>(yyleng))

#define YY_USER_ACTION                                      \
    driver.location.step();                                 \
    driver.location.columns(MATCHED_LENGTH);

#define YY_DECL yy::parser::symbol_type yylex(Driver& driver)

#define yyterminate() \
   return yy::parser::symbol_type(0, driver.location);
%}

%x FSTRING_DOUBLE_QUOTED
%x FSTRING_EXPR
%x FSTRING_FORMAT
%x FSTRING_SINGLE_QUOTED
%x BOL
%x DECORATOR_NAME

STRING       \"([^"\\\n\r]|\\.)*\"|\'([^'\\\n\r]|\\.)*\'
NAME         [a-zA-Z_][a-zA-Z0-9_]*
WHITESPACE   [ ]
NEWLINE      \n
COMMENT      \#[^\n\r]*
DIGIT       [0-9]
EXPONENT    [eE][+-]?{DIGIT}+
INTEGER     {DIGIT}+
FRACTION    ({DIGIT}+"."{DIGIT}*|{DIGIT}*"."{DIGIT}+)

%%

%{
if (!driver.lexer_state.indent_stack.size())
{
    driver.lexer_state.indent_stack.push(0);
}
%}

\t {
   driver.report_error("Tabs are not permitted. Please use spaces instead");
   return yy::parser::make_YYerror(driver.location);
}

 /* Everything up to the closing triple quote. The body is spelled out this way -
  * nothing, one quote or two, followed by either an ordinary character or a
  * backslash and whatever it escapes - so that the text may contain quotes of its
  * own, which a plain [^"]+ could never allow, while a backslash always takes the
  * character after it. That is what stops `cas\""" ` from closing: python reads the
  * backslash as escaping the first of those quotes, leaving two, which close nothing.
  * A docstring ending in a quote is still out of reach, as it is in python itself.
  */
\"\"\"([^\"\\]|\\(.|\n)|\"[^\"\\]|\"\\(.|\n)|\"\"[^\"\\]|\"\"\\(.|\n))*\"\"\" {
   //the delimiters are exactly three quotes at each end, so they are removed by
   //count. Stripping by character class instead would eat a quote belonging to the
   //text, as in a docstring that ends by quoting a word.
   std::string ret_str(yytext + 3, static_cast<std::size_t>(yyleng) - 6);
   const std::size_t firstCharacter = ret_str.find_first_not_of(" \t\r\n");
   if (firstCharacter == std::string::npos) {
      ret_str.clear(); //nothing but layout between the quotes
   } else {
      const std::size_t lastCharacter = ret_str.find_last_not_of(" \t\r\n");
      ret_str = ret_str.substr(firstCharacter, lastCharacter - firstCharacter + 1);
   }
   if (ret_str.empty()) {
      driver.report_error("empty docstring found. please add a descriptive comment");
   }
   //YY_USER_ACTION counted the whole docstring as columns of one line, so without
   //this every diagnostic below a multi-line docstring points that many lines too
   //high
   const yy::location docstring_location = driver.location;
   const std::ptrdiff_t newlines = std::count(yytext, yytext + yyleng, '\n');
   if (newlines > 0) {
      driver.location.lines(static_cast<int>(newlines));
      driver.location.step();
   }
   return yy::parser::make_DOCSTRING(ret_str, docstring_location);
}

 /* A triple quote that opens a docstring the rule above cannot close. It matches the
  * three characters and nothing more, so a docstring that does close is always the
  * longer match and wins - the shape the unterminated single-line string already uses.
  */
\"\"\" {
   driver.report_error("unterminated string literal: a backslash before the closing "
                       "quotes escapes one of them, so they close nothing");
   return yy::parser::make_YYerror(driver.location);
}

<INITIAL>"f\"" {
   yy_push_state(FSTRING_DOUBLE_QUOTED);
   return yy::parser::make_FSTRING_START(driver.location);
}

<INITIAL>"f\'" {
   yy_push_state(FSTRING_SINGLE_QUOTED);
   return yy::parser::make_FSTRING_START(driver.location);
}

<FSTRING_DOUBLE_QUOTED>[^{}\"\n\r]+ {
    return yy::parser::make_FSTRING_MIDDLE(yytext, driver.location);
}

<FSTRING_SINGLE_QUOTED>[^{}\'\n\r]+ {
    return yy::parser::make_FSTRING_MIDDLE(yytext, driver.location);
}

 /**
  * Text ending in a doubled brace, which is how python writes one of them as text. The
  * pair stands for a single character, and the run ends there - which is where CPython
  * ends its own token, so the two tokenizers agree.
  *
  * The text of an f-string becomes an ordinary c++ string literal - only a format spec
  * reaches std::format - so the character needs no escaping again after this, and
  * carrying the pair through unchanged is what would print it twice.
  *
  * Longest match is what keeps this above the plain run below and above the rule that
  * opens a placeholder.
  */
<FSTRING_DOUBLE_QUOTED>[^{}\"\n\r]*(\{\{|\}\}) {
    std::string text(yytext);
    text.pop_back();
    return yy::parser::make_FSTRING_MIDDLE(text, driver.location);
}

<FSTRING_SINGLE_QUOTED>[^{}\'\n\r]*(\{\{|\}\}) {
    std::string text(yytext);
    text.pop_back();
    return yy::parser::make_FSTRING_MIDDLE(text, driver.location);
}

 /** A closing brace with no placeholder to close, which python names exactly so. */
<FSTRING_DOUBLE_QUOTED,FSTRING_SINGLE_QUOTED>\} {
    driver.report_error("f-string: single '}' is not allowed: write '}}' where the text is meant to hold one");
    return yy::parser::make_YYerror(driver.location);
}

<FSTRING_DOUBLE_QUOTED,FSTRING_SINGLE_QUOTED>\{ {
    driver.lexer_state.brace_depth = 1;
    yy_push_state(FSTRING_EXPR);
    return yy::parser::make_LBRACE(driver.location);
}


<FSTRING_EXPR>\{ {
    ++driver.lexer_state.brace_depth;
    return yy::parser::make_LBRACE(driver.location);
}

\{ {
   ++driver.lexer_state.brace_depth;
     return yy::parser::make_LBRACE(driver.location);
}

<FSTRING_EXPR>\} {
    --driver.lexer_state.brace_depth;

    if (driver.lexer_state.brace_depth == 0) {
        yy_pop_state();
    }

    return yy::parser::make_RBRACE(driver.location);
}

 /* the conversion of a placeholder, as in f"{name!r}": the letter after it is a NAME */
<FSTRING_EXPR>"!" {
    return yy::parser::make_EXCLAMATION(driver.location);
}

 /* everything after the ':' of a placeholder is a format specification rather
  * than an expression, so it is taken as literal text */
<FSTRING_EXPR>":" {
    yy_push_state(FSTRING_FORMAT);
    return yy::parser::make_COLON(driver.location);
}

<FSTRING_FORMAT>[^}\n\r]+ {
    return yy::parser::make_FSTRING_MIDDLE(yytext, driver.location);
}

<FSTRING_FORMAT>\} {
    yy_pop_state();
    --driver.lexer_state.brace_depth;

    if (driver.lexer_state.brace_depth == 0) {
        yy_pop_state();
    }

    return yy::parser::make_RBRACE(driver.location);
}

\} {
   --driver.lexer_state.brace_depth;
    return yy::parser::make_RBRACE(driver.location);
}

<FSTRING_DOUBLE_QUOTED>"\"" {
   yy_pop_state();
   return yy::parser::make_FSTRING_END(driver.location);
}

<FSTRING_SINGLE_QUOTED>"\'" {
   yy_pop_state();
   return yy::parser::make_FSTRING_END(driver.location);
}

"@" {
   //what follows is the name of a decorator rather than anything to evaluate, and the
   //state is what says so: the bare word 'staticmethod' is refused as the builtin it
   //is, and '@staticmethod' is not that call. CPython reads the two as '@' and a name
   //as well, which is what keeps the token streams the same
   yy_push_state(DECORATOR_NAME);
   return yy::parser::make_AT(driver.location);
}

<DECORATOR_NAME>{WHITESPACE}+ {
}

<DECORATOR_NAME>{NAME} {
   yy_pop_state();
   return yy::parser::make_NAME(yytext, driver.location);
}

<DECORATOR_NAME>.|\n {
   //no name is here, so the state has nothing left to do. The match is given back for
   //the ordinary rules to read, and its columns with it - YY_USER_ACTION has counted
   //them already and the rescan counts them again
   yy_pop_state();
   driver.location.end = driver.location.begin;
   yyless(0);
}

"["  {
   driver.lexer_state.bracket_depth++;
    return yy::parser::make_LSQB(driver.location);
}

"|" {
    return yy::parser::make_VBAR(driver.location);
}

"|=" {
    return yy::parser::make_VBAREQUAL(driver.location);
}

"&" {
    return yy::parser::make_AMPER(driver.location);
}

"&=" {
    return yy::parser::make_AMPEREQUAL(driver.location);
}

"^" {
    return yy::parser::make_CIRCUMFLEX(driver.location);
}

"^=" {
    return yy::parser::make_CIRCUMFLEXEQUAL(driver.location);
}

"~" {
    return yy::parser::make_TILDE(driver.location);
}

"<<" {
    return yy::parser::make_LEFTSHIFT(driver.location);
}

"<<=" {
    return yy::parser::make_LEFTSHIFTEQUAL(driver.location);
}

">>" {
    return yy::parser::make_RIGHTSHIFT(driver.location);
}

">>=" {
    return yy::parser::make_RIGHTSHIFTEQUAL(driver.location);
}

"assert" {
   static_assert(python::builtins::is_keyword("assert"), std::string("'assert' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_ASSERT(driver.location);
}

"break" {
   static_assert(python::builtins::is_keyword("break"), std::string("'break' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
   return yy::parser::make_BREAK(driver.location);
}

"continue" {
   static_assert(python::builtins::is_keyword("continue"), std::string("'continue' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
   return yy::parser::make_CONTINUE(driver.location);
}

"except" {
   static_assert(python::builtins::is_keyword("except"), std::string("'except' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_EXCEPT(driver.location);
}

"finally" {
   static_assert(python::builtins::is_keyword("finally"), std::string("'finally' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_FINALLY(driver.location);
}

"raise" {
   static_assert(python::builtins::is_keyword("raise"), std::string("'raise' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_RAISE(driver.location);
}

"try" {
   static_assert(python::builtins::is_keyword("try"), std::string("'try' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_TRY(driver.location);
}

"del" {
   static_assert(python::builtins::is_keyword("del"), std::string("'del' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_DEL(driver.location);
}

"class" {
   static_assert(python::builtins::is_keyword("class"), std::string("'class' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
   driver.lexer_state.isOpeningClassSymbolTable = true;
   return yy::parser::make_CLASS(driver.location);
}

"classmethod" {
   driver.report_error("Built-in function 'classmethod' not supported. Please use the '@classmethod' decorator instead of calling it");
   return yy::parser::make_YYerror(driver.location);
}


"def" {
   static_assert(python::builtins::is_keyword("def"), std::string("'def' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_DEF(driver.location);
}

"elif" {
    static_assert(python::builtins::is_keyword("elif"), std::string("'elif' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_ELIF(driver.location);
}

"if" {
   static_assert(python::builtins::is_keyword("if"), std::string("'if' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_IF(driver.location);
}

"=" {
    return yy::parser::make_EQUAL(driver.location);
}

"==" {
    return yy::parser::make_EQEQUAL(driver.location);
}

"-=" {
    return yy::parser::make_MINEQUAL(driver.location);
}

"!=" {
    return yy::parser::make_NOTEQUAL(driver.location);
}

"<" {
    return yy::parser::make_LESS(driver.location);
}

"<=" {
    return yy::parser::make_LESSEQUAL(driver.location);
}

">" {
    return yy::parser::make_GREATER(driver.location);
}

">=" {
    return yy::parser::make_GREATEREQUAL(driver.location);
}

"+=" {
    return yy::parser::make_PLUSEQUAL(driver.location);
}

<INITIAL,FSTRING_EXPR>"," {
    return yy::parser::make_COMMA(driver.location);
}

<*>":" {
    return yy::parser::make_COLON(driver.location);
}

<*>"(" {
   driver.lexer_state.paren_depth++;
    return yy::parser::make_LPAR(driver.location);
}

<*>")" {
   driver.lexer_state.paren_depth--;
    return yy::parser::make_RPAR(driver.location);
}

"-" {
    return yy::parser::make_MINUS(driver.location);
}

"+" {
    return yy::parser::make_PLUS(driver.location);
}

"*" {
    return yy::parser::make_STAR(driver.location);
}

"*=" {
    return yy::parser::make_STAREQUAL(driver.location);
}

"**" {
    return yy::parser::make_DOUBLESTAR(driver.location);
}

"/" {
    return yy::parser::make_SLASH(driver.location);
}

"/=" {
    return yy::parser::make_SLASHEQUAL(driver.location);
}

"//" {
    return yy::parser::make_DOUBLESLASH(driver.location);
}

"//=" {
    return yy::parser::make_DOUBLESLASHEQUAL(driver.location);
}

"%" {
    return yy::parser::make_PERCENT(driver.location);
}

"%=" {
    return yy::parser::make_PERCENTEQUAL(driver.location);
}

 /**
  * A quote that opens a string the line never closes. The STRING pattern above wants
  * the closing one on the same line, which is what python wants too - a carriage
  * return counts as the end of the line for both, so a string written across one is
  * unterminated to each of them.
  *
  * Longest match is what keeps this from taking a well formed string: that one carries
  * its closing quote and is a character longer.
  */
<INITIAL,FSTRING_EXPR>\"([^"\\\n\r]|\\.)*|\'([^'\\\n\r]|\\.)* {
   driver.report_error("unterminated string literal: a string is closed on the line it was opened on");
   return yy::parser::make_YYerror(driver.location);
}

<INITIAL,FSTRING_EXPR>{STRING} {
   std::string tmp(yytext);
   if (tmp.size() >= 2 && tmp.front() == '"' && tmp.back() == '"') {
      return yy::parser::make_STRING(tmp.substr(1, tmp.size() - 2), driver.location);
    }
   if (tmp.size() >= 2 && tmp.front() == '\'' && tmp.back() == '\'') {
      return yy::parser::make_STRING(tmp.substr(1, tmp.size() - 2), driver.location);
   }
   return yy::parser::make_STRING(yytext, driver.location);
}

"and" {
   static_assert(python::builtins::is_keyword("and"), std::string("'and' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_AND(driver.location);
}

"as" {
   static_assert(python::builtins::is_keyword("as"), std::string("'as' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_AS(driver.location);
}

"else" {
   static_assert(python::builtins::is_keyword("else"), std::string("'else' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_ELSE(driver.location);
}

"eval"|"exec" {
   driver.report_error("dynamic code execution is not permitted");
   return yy::parser::make_YYerror(driver.location);
}

"False" {
   static_assert(python::builtins::is_keyword("False"), std::string("'False' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_FALSE(driver.location);
}

"for" {
   static_assert(python::builtins::is_keyword("for"), std::string("'for' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_FOR(driver.location);
}

"from" {
   static_assert(python::builtins::is_keyword("from"), std::string("'from' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_FROM(driver.location);
}


 /* the optional tail is what lets a bare 'global' reach this message too. A name
  * beginning with the word - 'globals' - is matched longer by {NAME} and is unaffected */
"global"([ \t][^\n]*)? {
   driver.report_error("global variables not permitted");
   return yy::parser::make_YYerror(driver.location);
}

"in" {
   static_assert(python::builtins::is_keyword("in"), std::string("'in' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_IN(driver.location);
}

"is" {
   static_assert(python::builtins::is_keyword("is"), std::string("'is' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_IS(driver.location);
}

"import" {
   static_assert(python::builtins::is_keyword("import"), std::string("'import' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_IMPORT(driver.location);
}

"None" {
   static_assert(python::builtins::is_keyword("None"), std::string("'None' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_NONE(driver.location);
}

"not" {
   static_assert(python::builtins::is_keyword("not"), std::string("'not' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_NOT(driver.location);
}

"or" {
   static_assert(python::builtins::is_keyword("or"), std::string("'or' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_OR(driver.location);
}

"lambda" {
   static_assert(python::builtins::is_keyword("lambda"), std::string("'lambda' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_LAMBDA(driver.location);
}

"nonlocal" {
   static_assert(python::builtins::is_keyword("nonlocal"), std::string("'nonlocal' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_NONLOCAL(driver.location);
}

"pass" {
   static_assert(python::builtins::is_keyword("pass"), std::string("'pass' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_PASS(driver.location);
}

"]"  {
   driver.lexer_state.bracket_depth--;
    return yy::parser::make_RSQB(driver.location);
}


"return" {
   static_assert(python::builtins::is_keyword("return"), std::string("'return' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_RETURN(driver.location);
}


"staticmethod" {
   driver.report_error("Built-in function 'staticmethod' not supported. Please use the '@staticmethod' decorator instead of calling it");
   return yy::parser::make_YYerror(driver.location);
}

"True" {
   static_assert(python::builtins::is_keyword("True"), std::string("'True' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_TRUE(driver.location);
}

"while" {
   static_assert(python::builtins::is_keyword("while"), std::string("'while' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_WHILE(driver.location);
}

"with" {
    return yy::parser::make_WITH(driver.location);
}

"yield" {
   static_assert(python::builtins::is_keyword("yield"), std::string("'yield' is no longer a keyword in python ") + std::string(python::builtins::python_version) + " and therefore not in fastidious either");
    return yy::parser::make_YIELD(driver.location);
}


<INITIAL,FSTRING_EXPR>"async"|"await" {
   //no c++ standard library ships std::execution yet, and nothing else is to run them
   driver.report_error("'" + std::string(yytext) + "' is not supported yet. It will be written with c++26's "
                       "std::execution once the c++ standard libraries ship it");
   return yy::parser::make_YYerror(driver.location);
}

<INITIAL,FSTRING_EXPR>{NAME} {
   if (python::builtins::is_keyword(yytext)) {
      //a python keyword with no rule of its own above. Telling the author this is an
      //internal error was wrong twice over: the file is ordinary python, and there is
      //nothing here for anyone to report - the keyword simply has no translation yet
      driver.report_error("'" + std::string(yytext) + "' is a python keyword fastidious does not support yet");
      return yy::parser::make_YYerror(driver.location);
   }
    return yy::parser::make_NAME(yytext, driver.location);
}

 /* whatever a placeholder expression can be made of is excluded here, because
  * this rule matches longer and would otherwise swallow it whole: '.' for an
  * attribute, and the rest for a call */
<FSTRING_EXPR>[^{\'\n\"}:.,()0-9 !]+ {
    return yy::parser::make_FSTRING_MIDDLE(yytext, driver.location);
}

<BOL>[ \t]+\n {
    //the whitespace is on the line being left, not on the one about to start, so the
    //error is reported before the location moves on. The match takes the newline with
    //it, which is not a column of either line
    driver.location.columns(-1);
    driver.report_error("Trailing whitespace.");
    driver.location.lines(1);
    driver.location.step();
    return yy::parser::make_YYerror(driver.location);
}

<BOL>\n {
    driver.location.lines(1);
    driver.location.step();
    if (driver.lexer_state.reportNonLogicalNewlines) {
       return yy::parser::make_NL(driver.location);
    }
}

<BOL>[ ]+ {
    int current_indent = MATCHED_LENGTH;
    int previous_indent = driver.lexer_state.indent_stack.top();
    if (current_indent % 4 != 0) {
       driver.report_error("Use 4 spaces per indentation level");
    }

    if (current_indent > previous_indent)
    {
        driver.lexer_state.indent_stack.push(current_indent);
        yy_pop_state();
        SymbolTable* st = driver.getCurrentSymbolTable();
        std::unique_ptr<SymbolTable> new_st = std::make_unique<SymbolTable>("", st);
        if (driver.lexer_state.isOpeningClassSymbolTable) {
           new_st->setClass(true);
           driver.lexer_state.isOpeningClassSymbolTable = false;
           if (!driver.lexer_state.baseOfClassBeingOpened.empty()) {
              new_st->setBaseClass(st->findClass(driver.lexer_state.baseOfClassBeingOpened));
              new_st->setBaseClassName(driver.lexer_state.baseOfClassBeingOpened);
           }
        }
        SymbolTable* new_st_raw = new_st.get();
        st->addChild(std::move(new_st));
        driver.setCurrentSymbolTable(new_st_raw);
        return yy::parser::make_INDENT(new_st_raw, driver.location);
    }

    if (current_indent < previous_indent) {
        while (driver.lexer_state.indent_stack.size() > 1 &&
               current_indent < driver.lexer_state.indent_stack.top()) {
           driver.lexer_state.indent_stack.pop();
           auto tok = yy::parser::make_DEDENT(driver.location);
           driver.lexer_state.pending_tokens.push(std::move(tok));
        }
        if (current_indent != driver.lexer_state.indent_stack.top()) {
           driver.report_error("unindent does not match any outer indentation level");
        }
        //yyless(0) gives the match back to be scanned again, and YY_USER_ACTION has
        //already counted its columns. Without rewinding the location to match, the
        //rescan counts them a second time and every column on this line is reported
        //one indent too far
        driver.location.end = driver.location.begin;
        yyless(0);

        auto tok = std::move(driver.lexer_state.pending_tokens.front());
        driver.lexer_state.pending_tokens.pop();
        if (driver.lexer_state.pending_tokens.empty()) {
           yy_pop_state();
        }
        if (tok.kind() == yy::parser::symbol_kind::S_DEDENT) {
           SymbolTable* st = driver.getCurrentSymbolTable();
           driver.setCurrentSymbolTable(st->getParent());
        }
        return tok;
    }
    if (!driver.lexer_state.pending_tokens.empty()) {
       auto tok = std::move(driver.lexer_state.pending_tokens.front());
        driver.lexer_state.pending_tokens.pop();
        if (driver.lexer_state.pending_tokens.empty()) {
           yy_pop_state();
        }
        //yyless(0) gives the match back to be scanned again, and YY_USER_ACTION has
        //already counted its columns. Without rewinding the location to match, the
        //rescan counts them a second time and every column on this line is reported
        //one indent too far
        driver.location.end = driver.location.begin;
        yyless(0);
        if (tok.kind() == yy::parser::symbol_kind::S_DEDENT) {
           SymbolTable* st = driver.getCurrentSymbolTable();
           driver.setCurrentSymbolTable(st->getParent());
        }
        return tok;
    }
    yy_pop_state();
}

<BOL>[^ \n] {
    //yyless(0) gives the match back to be scanned again, and YY_USER_ACTION has
    //already counted its columns. Without rewinding the location to match, the
    //rescan counts them a second time and every column on this line is reported
    //one indent too far
    driver.location.end = driver.location.begin;
    yyless(0);
    if (driver.lexer_state.pending_tokens.empty()) {
       int current_indent = 0;
       while (driver.lexer_state.indent_stack.size() > 1 && current_indent < driver.lexer_state.indent_stack.top()) {
          driver.lexer_state.indent_stack.pop();
          auto tok = yy::parser::make_DEDENT(driver.location);
          driver.lexer_state.pending_tokens.push(std::move(tok));
       }
        if (current_indent != driver.lexer_state.indent_stack.top()) {
           driver.report_error("unindent does not match any outer indentation level");
        }
    }
    if (!driver.lexer_state.pending_tokens.empty()) {
       auto tok = std::move(driver.lexer_state.pending_tokens.front());
        driver.lexer_state.pending_tokens.pop();
        if (tok.kind() == yy::parser::symbol_kind::S_DEDENT) {
           SymbolTable* st = driver.getCurrentSymbolTable();
           driver.setCurrentSymbolTable(st->getParent());
        }
        return tok;
    } else {
       yy_pop_state();
    }
}

^[ ]*\n {
    driver.location.lines(1);
    driver.location.step();

    if (driver.lexer_state.reportNonLogicalNewlines) {
       return yy::parser::make_NL(driver.location);
    }
}


"->" {
     return yy::parser::make_RARROW(driver.location);
}


<INITIAL>\n {
    driver.location.lines(1);
    driver.location.step();
    if (!driver.lexer_state.insideBrackets()) {
       yy_push_state(BOL);
       return yy::parser::make_NEWLINE(driver.location);
    }
    //inside brackets this newline joins the lines rather than ending the statement, so
    //BOL is deliberately not entered either - no INDENT or DEDENT comes of a
    //continuation line, which is what CPython does too. The token itself is only handed
    //over for the tokenizer cross-check; the parser is given nothing and reads on
    if (driver.lexer_state.reportNonLogicalNewlines) {
       return yy::parser::make_NL(driver.location);
    }
}

<*>{NEWLINE} {
    //every other state takes its newline itself, so this is an f-string the line ended
    //inside of. python's words for it
    driver.report_error("unterminated f-string literal");
    driver.location.lines(1);
    driver.location.step();
    return yy::parser::make_YYerror(driver.location);
}

{COMMENT} {
// Find the first character that is not a whitespace
   std::string ret_str(yytext);
   auto start = std::find_if_not(ret_str.begin(), ret_str.end(), [](unsigned char c) {
      return std::isspace(c) || c == '#';
   });

   // Erase the leading whitespace
   ret_str.erase(ret_str.begin(), start);
   const int thisLine = static_cast<int>(driver.location.begin.line);
   //a bare '#' directly under another comment is a paragraph break, which is how
   //every licence header in the world separates its paragraphs. One standing alone
   //is the stray the check was written for.
   const bool continuesABlock = driver.lexer_state.lastCommentLine == thisLine - 1;
   if (ret_str.empty() && !continuesABlock) {
      driver.report_error("empty comment found. please add a descriptive comment or remove the '#' sign");
   }
   driver.lexer_state.lastCommentLine = thisLine;
   return yy::parser::make_COMMENT(ret_str, driver.location);
}

<*>{WHITESPACE} {
    /* ignore inline whitespace
   if (yyget_debug()) {
      std::cout << "found a whitespace at " << driver.location << '\n';
   }
    */
}

<<EOF>> {

    while (driver.lexer_state.indent_stack.size() > 1) {
       driver.lexer_state.indent_stack.pop();
       auto tok = yy::parser::make_DEDENT(driver.location);
       driver.lexer_state.pending_tokens.push(std::move(tok));
    }
    if (0 != driver.lexer_state.indent_stack.top()) {
       driver.report_error("unindent does not match any outer indentation level");
    }

    if (!driver.lexer_state.pending_tokens.empty())
    {
       auto tok = std::move(driver.lexer_state.pending_tokens.front());
        driver.lexer_state.pending_tokens.pop();
        if (tok.kind() == yy::parser::symbol_kind::S_DEDENT) {
           SymbolTable* st = driver.getCurrentSymbolTable();
           driver.setCurrentSymbolTable(st->getParent());
        }
        return tok;
    }
    //python's words for it
    if (driver.lexer_state.brace_depth != 0) {
       driver.report_error("'{' was never closed");
    }
    if (driver.lexer_state.bracket_depth != 0) {
       driver.report_error("'[' was never closed");
    }
    if (driver.lexer_state.paren_depth != 0) {
       driver.report_error("'(' was never closed");
    }
    return yy::parser::symbol_type(0, driver.location);
}

<INITIAL,FSTRING_EXPR>0+|[1-9][0-9]* {
   //an int holds almost every literal anyone writes, and is what fastidious spells a
   //whole number as. A wider one is reached for only where the value needs it, and
   //std::atoi would have wrapped it silently - a different number rather than an error
   try {
        return yy::parser::make_NUMBER(NumberLiteral {std::stoi(yytext), {}}, driver.location);
    } catch (const std::out_of_range&) {
    }
   try {
        return yy::parser::make_NUMBER(NumberLiteral {std::stoll(yytext), {}}, driver.location);
    } catch (const std::out_of_range&) {
      driver.report_error("'" + std::string(yytext) + "' does not fit a c++ long long. python counts "
                          "without a limit; fastidious refuses rather than quietly changing the value");
    }
   return yy::parser::make_YYerror(driver.location);
}

 /**
  * A whole number in hex, binary or octal. c++ writes the first two the same way and
  * keeps them as written; its octal is a bare leading zero, which reads as a mistake,
  * so octal is written in decimal. A value too wide for an int is suffixed LL, where
  * c++ would otherwise make an unsigned of it.
  */
<INITIAL,FSTRING_EXPR>0[xX][0-9a-fA-F]+|0[bB][01]+|0[oO][0-7]+ {
   const std::string written(yytext);
   const char base = static_cast<char>(std::tolower(static_cast<unsigned char>(written[1])));
   const int radix = base == 'x' ? 16 : base == 'b' ? 2 : 8;
   try {
      const long long value = std::stoll(written.substr(2), nullptr, radix);
      const bool fitsAnInt = value <= std::numeric_limits<int>::max();
      std::string spelling = radix == 8 ? std::string() : fitsAnInt ? written : written + "LL";
      if (fitsAnInt) {
         return yy::parser::make_NUMBER(NumberLiteral {static_cast<int>(value), std::move(spelling)}, driver.location);
      }
      return yy::parser::make_NUMBER(NumberLiteral {value, std::move(spelling)}, driver.location);
   } catch (const std::out_of_range&) {
      driver.report_error("'" + written + "' does not fit a c++ long long. python counts "
                          "without a limit; fastidious refuses rather than quietly changing the value");
   }
   return yy::parser::make_YYerror(driver.location);
}

 /**
  * A whole number written with a zero in front of it, which python refuses outright.
  *
  * It has to sit above the float rule, which matches the same characters and would
  * otherwise take them on a tie and answer a double - 008551 quietly becoming 8551.0.
  * A float may carry leading zeros and is untouched: 0085.5 is a longer match for the
  * rule below, and so is 0e3. All zeros is the number nought and is python's to accept.
  *
  * python advises an 0o prefix for octal, and so does this, after the same number
  * without the zeros, which is far likelier to be what was meant.
  */
<INITIAL,FSTRING_EXPR>0[0-9]*[1-9][0-9]* {
   std::string digits(yytext);
   digits.erase(0, digits.find_first_not_of('0'));
   driver.report_error("leading zeros in a decimal integer are not permitted: write '" + digits
                       + "', or use an 0o prefix for an octal integer");
   return yy::parser::make_YYerror(driver.location);
}

({FRACTION}{EXPONENT}?|{INTEGER}{EXPONENT}?) {
   try {
        double num = std::stod(yytext);
        return yy::parser::make_NUMBER(NumberLiteral {num, {}}, driver.location);
    } catch (const std::invalid_argument& e) {
      std::cerr << "Invalid argument: " << e.what() << ". " << yytext << " is not a float. This is an internal error in the fastidious lexer. Please send us a bug report" << '\n';
      driver.report_error("The lexer failed to recognize '" + std::string(yytext) + "' as a fastidious token. It is definitely not a float");
    } catch (const std::out_of_range& e) {
      //through report_error like the sibling above, so it carries a location and reads
      //like a diagnostic rather than like a note about std::stod
      driver.report_error("'" + std::string(yytext) + "' does not fit a c++ double. python answers inf for it; fastidious refuses rather than quietly changing the value");
    }
   return yy::parser::make_YYerror(driver.location);
}

<*>"\." {
      return yy::parser::make_DOT(driver.location);
}

 /* A carriage return means windows line endings, and saying so is far more use than
  * the "unexpected input: '^M'" the catch-all below would print - a control character
  * echoed back at someone who cannot see it in their editor either. Lexing stops here:
  * every line of such a file ends the same way, so carrying on would report the same
  * thing once per line.
  */
<*>\r/\n {
   driver.report_error("this file has windows line endings. fastidious reads unix ones, so convert it first - "
                       "'dos2unix' does it, as does saving the file again from an editor set to unix endings");
   return yy::parser::make_YYerror(driver.location);
}

 /**
  * A carriage return with no newline after it is not a line ending anybody chose. It
  * still ends the line for python's tokenizer, and for the c++ preprocessor the
  * generated comment is handed to - so the three disagree about what follows it, and
  * what follows a '#' becomes a directive rather than more prose.
  */
<*>\r {
   driver.report_error("there is a carriage return in the middle of this line. python ends the line "
                       "there and reads what follows as its own, so remove it - it is not a character "
                       "anything here means to carry");
   return yy::parser::make_YYerror(driver.location);
}

<*>.|\n {
   if (MATCHED_LENGTH < 0) {
      //not sure this could happen. if it does, we are in trouble.
      driver.report_error("Unexpected input: '" + std::string(yytext) +  "'");
      return yy::parser::make_YYerror(driver.location);
   } else {
      driver.report_error("Unexpected input: '" + std::string(yytext, static_cast<std::size_t>(yyleng)) +  "'");
      return yy::parser::make_YYerror(driver.location);
   }
}




%%
