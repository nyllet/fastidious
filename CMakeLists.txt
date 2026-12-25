# fastidious - a transpiler from a subset of python to modern c++
# Copyright (C) 2026 Martin Nylin
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program.  If not, see <https://www.gnu.org/licenses/>.

cmake_minimum_required(VERSION 4.3.4)

# VERSION feeds fastidious_version in cmake_version.hpp.in, which --version prints.
# LANGUAGES CXX keeps cmake from probing for a C compiler that nothing here uses.
project(fastidious VERSION 0.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(BISON 3.8.2 REQUIRED)
find_package(FLEX 2.6.4 REQUIRED)

# A floor alone would let flex 2.7 through, and the lexer it writes is a different
# language: yylex and the start-condition stack take a scanner handle, which
# src/fastidious.ll does not pass, and YY_FATAL_ERROR no longer exists. Without this
# the build fails much further on, inside cmake/patch_flex_lexer.py, complaining about
# a patch point - which says nothing a reader can act on.
if(FLEX_VERSION VERSION_GREATER_EQUAL 2.7)
    message(FATAL_ERROR "flex ${FLEX_VERSION} (${FLEX_EXECUTABLE}) generates a reentrant \
scanner, which fastidious does not use: its yylex takes a scanner handle where \
src/fastidious.ll passes none. Use a flex 2.6.x, or point this build at one:
    cmake -B <dir> -S . -DFLEX_EXECUTABLE=/path/to/flex-2.6
and then configure a fresh build directory, since this one has the version cached.")
endif()
# 3.14.4 is what ubuntu 26.04 ships, so this is the floor a user can actually meet
# from their distribution rather than one that forces a hand-built interpreter.
find_package(Python3 3.14.4 REQUIRED COMPONENTS Interpreter)

option(ENABLE_BISON_DEBUG_LOGGING "Use verbose debug logging from the bison parser" OFF)
option(ENABLE_COVERAGE "Instrument the build so the tests' code coverage can be measured" OFF)
option(STOP_AT_FIRST_ERROR "Have the compiler report only the first error, with -fmax-errors=1 or -ferror-limit=1" OFF)

# The project builds fastidious. The tokenizer under tools/ is not part of what
# fastidious ships - it is a lexer dump used only to check the front end against
# CPython while fastidious is being written - so a Release build has no reason to
# produce it. Default it to on for a Debug build, which is what tools/pre-commit.sh
# uses, and off otherwise; -DBUILD_TOKENIZER=ON overrides that anywhere.
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(BUILD_TOKENIZER_DEFAULT ON)
else()
    set(BUILD_TOKENIZER_DEFAULT OFF)
endif()
option(BUILD_TOKENIZER "Build the tokenizer development tool under tools/" ${BUILD_TOKENIZER_DEFAULT})

# Coverage counters are attached to lines, and an optimising build moves, merges and
# deletes lines - so the numbers would describe something other than the source being
# read. Refuse rather than report a comfortable lie.
if(ENABLE_COVERAGE)
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        message(FATAL_ERROR
            "ENABLE_COVERAGE cannot be combined with CMAKE_BUILD_TYPE=Release. "
            "Release inlines and reorders, so the coverage of a line would not be "
            "the coverage of the line you wrote. Configure a separate build "
            "directory with -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=ON.")
    endif()
    if(NOT CMAKE_BUILD_TYPE STREQUAL "Debug")
        message(FATAL_ERROR
            "ENABLE_COVERAGE needs -DCMAKE_BUILD_TYPE=Debug, but this build is "
            "'${CMAKE_BUILD_TYPE}'. Any optimised build gives misleading counts.")
    endif()
endif()

# The same warnings in both branches, so a Debug and a Release configure agree about
# what a grammar conflict is: -Werror -Weverything makes one fail the build either way.
# -Wno-conflicts-sr alone would not have been enough to relax it - -Weverything also
# turns on counterexamples, and bison reports a conflict under that category too - so
# silencing a conflict means silencing both, and then nothing guards the grammar.
# Only the trace flag differs, which is a debugging aid rather than a warning.
set(FLEX_DEBUG_FLAG "")
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(FLEX_DEBUG_FLAG "--debug")
    set(BISON_FLAGS "--debug -Wall -Werror -Weverything -Wno-yacc")
else()
    set(BISON_FLAGS "-Wall -Werror -Weverything -Wno-yacc")
endif()


# ---------------------------------------------------------------------------
# Generated sources
#
# Every file these commands write is declared as an OUTPUT, headers included.
# A generated header cmake is not told about has no rule behind it, so a target
# that only #includes it races the command that writes it - which is why
# 'cmake --build . --target tokenizer' used to fail from a clean tree with
# "builtins.hpp: No such file or directory".
# ---------------------------------------------------------------------------

BISON_TARGET(
    Parser
    ${CMAKE_CURRENT_SOURCE_DIR}/src/fastidious.yy
    ${CMAKE_CURRENT_BINARY_DIR}/parser.cpp
    COMPILE_FLAGS ${BISON_FLAGS}
)

FLEX_TARGET(
    Lexer
    ${CMAKE_CURRENT_SOURCE_DIR}/src/fastidious.ll
    ${CMAKE_CURRENT_BINARY_DIR}/lexer.cpp
    COMPILE_FLAGS "${FLEX_DEBUG_FLAG} --header-file=lexer.h"
)

ADD_FLEX_BISON_DEPENDENCY(Lexer Parser)


set(GENERATED_LEXER ${CMAKE_CURRENT_BINARY_DIR}/lexer.cpp)
set(PATCHED_LEXER   ${CMAKE_CURRENT_BINARY_DIR}/lexer.patched.cpp)
set(FLEX_PATCHER    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/patch_flex_lexer.py)

add_custom_command(
    OUTPUT ${PATCHED_LEXER}

    COMMAND
        ${Python3_EXECUTABLE}
        ${FLEX_PATCHER}
        ${GENERATED_LEXER}
        ${PATCHED_LEXER}
        ${FLEX_DEBUG_FLAG}

    DEPENDS
        ${GENERATED_LEXER}
        ${FLEX_PATCHER}

    COMMENT "Patching generated Flex lexer"

    VERBATIM
)


set(GENERATED_PARSER      ${CMAKE_CURRENT_BINARY_DIR}/parser.cpp)
set(GENERATED_PARSER_HDR  ${CMAKE_CURRENT_BINARY_DIR}/parser.hpp)
set(PATCHED_PARSER        ${CMAKE_CURRENT_BINARY_DIR}/parser.patched.cpp)
set(PATCHED_PARSER_HDR    ${CMAKE_CURRENT_BINARY_DIR}/parser.patched.hpp)
set(BISON_PATCHER         ${CMAKE_CURRENT_SOURCE_DIR}/cmake/patch_bison_parser.py)

add_custom_command(
    OUTPUT ${PATCHED_PARSER} ${PATCHED_PARSER_HDR}

    COMMAND
        ${Python3_EXECUTABLE}
        ${BISON_PATCHER}
        ${GENERATED_PARSER}
        ${PATCHED_PARSER}
        ${GENERATED_PARSER_HDR}
        ${PATCHED_PARSER_HDR}
        ${FLEX_DEBUG_FLAG}

    DEPENDS
        ${GENERATED_PARSER}
        ${BISON_PATCHER}

    COMMENT "Patching generated Bison parser"

    VERBATIM
)

set(BUILTIN_GENERATOR ${CMAKE_CURRENT_SOURCE_DIR}/cmake/generate_builtins.py)
set(BUILTINS_HDR      ${CMAKE_CURRENT_BINARY_DIR}/builtins.hpp)
set(BUILTINS          ${CMAKE_CURRENT_BINARY_DIR}/builtins.cpp)

add_custom_command(
    OUTPUT ${BUILTINS_HDR} ${BUILTINS}

    COMMAND
        ${Python3_EXECUTABLE}
        ${BUILTIN_GENERATOR}
        ${BUILTINS_HDR}
        ${BUILTINS}

    DEPENDS
        ${BUILTIN_GENERATOR}

    COMMENT "Generating builtins.hpp and builtins.cpp"

    VERBATIM
)

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/include/cmake_version.hpp.in
    ${CMAKE_CURRENT_BINARY_DIR}/cmake_version.hpp
    @ONLY
)

if(CMAKE_BUILD_TYPE MATCHES Debug OR CMAKE_BUILD_TYPE MATCHES RelWithDebInfo)
  if(ENABLE_BISON_DEBUG_LOGGING)
    message(STATUS "Enabling bison debug logging")
    add_definitions(-DENABLE_BISON_DEBUG_LOGGING)
  endif()
endif()


# ---------------------------------------------------------------------------
# fastidious_common - everything both binaries are built from
#
# The tokenizer is a lexer dump that reuses the whole front end, so all but a
# handful of sources belong to both. Listing them twice was not just repetition:
# each generated file then had a rule in BOTH targets, and 'make -j' runs the two
# targets as parallel sub-makes, so bison, flex and the two patch scripts each ran
# twice at once - two processes writing one file that neither writes atomically.
# One library means one rule, and each source is compiled once rather than twice.
# ---------------------------------------------------------------------------

add_library(
    fastidious_common OBJECT
    src/driver.cpp
    src/c_library_names.cpp
    src/cpp_keywords.cpp
    src/format_spec.cpp
    src/known_names.cpp
    src/source_check.cpp
    src/cpp_node_visitor.cpp
    src/fastidious_node_visitor.cpp
    src/symbol.cpp
    src/symbol_table.cpp
    src/type_comment.cpp
    src/ast/argument_list_node.cpp
    src/ast/assert_statement.cpp
    src/ast/assign_statement_node.cpp
    src/ast/binary_expr.cpp
    src/ast/bool_expr.cpp
    src/ast/break_statement.cpp
    src/ast/call_expr.cpp
    src/ast/class_def.cpp
    src/ast/comment_node.cpp
    src/ast/conditional_expr.cpp
    src/ast/continue_statement.cpp
    src/ast/dict_entry.cpp
    src/ast/del_statement.cpp
    src/ast/dict_expr.cpp
    src/ast/expression_list.cpp
    src/ast/expression_node.cpp
    src/ast/expression_statement.cpp
    src/ast/fastidious_abstract_syntax_node.cpp
    src/ast/fast_module_node.cpp
    src/ast/for_statement_node.cpp
    src/ast/fstring_middle_list.cpp
    src/ast/fstring_middle_node.cpp
    src/ast/function_def_node.cpp
    src/ast/if_statement.cpp
    src/ast/import_statement.cpp
    src/ast/joined_string_expr.cpp
    src/ast/keyword_argument.cpp
    src/ast/lambda_expr.cpp
    src/ast/list_expr.cpp
    src/ast/member_access_expr.cpp
    src/ast/name_expr.cpp
    src/ast/none_expr.cpp
    src/ast/nonlocal_statement.cpp
    src/ast/number_expr.cpp
    src/ast/parameter_list.cpp
    src/ast/parameter_node.cpp
    src/ast/pass_statement.cpp
    src/ast/positional_argument.cpp
    src/ast/print_statement_node.cpp
    src/ast/return_statement.cpp
    src/ast/set_expr.cpp
    src/ast/statement_list.cpp
    src/ast/statement_node.cpp
    src/ast/string_expr.cpp
    src/ast/tuple_expr.cpp
    src/ast/slice_expr.cpp
    src/ast/subscript_expr.cpp
    src/ast/unary_expr.cpp
    src/ast/unpacking_assignment.cpp
    src/ast/generator_expr.cpp
    src/ast/try_statement.cpp
    src/ast/while_statement.cpp
    src/ast/with_statement.cpp
    ${PATCHED_PARSER}
    ${PATCHED_PARSER_HDR}
    ${PATCHED_LEXER}
    ${BUILTINS_HDR}
    ${BUILTINS}
)

# Which warnings the generated lexer draws is flex's to decide, not this project's.
# flex declares its own lengths and buffer counts as a signed int in its own release
# and as an unsigned yy_size_t on macOS, so each build warns about different lines of
# code nothing here wrote - and the set cannot be enumerated from any one machine. The
# warnings are still reported; they just do not fail the build for this one file, the
# way its includes are already left to flex. What this project writes into it takes
# the match length through MATCHED_LENGTH rather than assuming a width.
set_source_files_properties(
    ${PATCHED_LEXER}
    PROPERTIES COMPILE_OPTIONS -Wno-error
)

# PUBLIC throughout: this is not an installed library's usage requirements but the
# one description of how this project is built, and both executables want all of it.
target_include_directories(
    fastidious_common
    PUBLIC
    ${CMAKE_CURRENT_BINARY_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(fastidious_common PUBLIC cxx_std_26)

target_compile_options(fastidious_common PUBLIC
   -Werror -Wall -Wextra -Wpedantic -Wundef -Wnon-virtual-dtor
   $<$<CONFIG:Debug>:-Wconversion -Wshadow -g -O0>
)

# Check the compiler and set flags accordingly
#
# Apple's clang reports itself as AppleClang and numbers its releases on a scale of its
# own, not LLVM's: Apple clang 17, from Xcode 16.3 onwards, is built from LLVM 19. Held
# to the LLVM floor it would warn on every macOS build, so it gets a floor of its own.
if(CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
    if(CMAKE_CXX_COMPILER_VERSION VERSION_LESS 17)
        message(WARNING "Apple clang version is less than 17. Current version: ${CMAKE_CXX_COMPILER_VERSION}. This may not work. Please upgrade to Xcode 16.3 or later")
    endif()
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    if(CMAKE_CXX_COMPILER_VERSION VERSION_LESS 19)
        message(WARNING "Clang version is less than 19. Current version: ${CMAKE_CXX_COMPILER_VERSION}. This may not work. Please upgrade to clang 19 or later")
    endif()
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(fastidious_common PUBLIC -Wdocumentation -Wweak-vtables
        $<$<BOOL:${STOP_AT_FIRST_ERROR}>:-ferror-limit=1>)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
    target_compile_options(fastidious_common PUBLIC $<$<BOOL:${STOP_AT_FIRST_ERROR}>:-fmax-errors=1>)
endif()


add_executable(
    fastidious
    src/main.cpp
    src/code_generating_visitor.cpp
    src/lowering_pass.cpp
    src/semantic_validator.cpp
    src/type_inference_visitor.cpp
    src/ast/output_file.cpp
)

target_link_libraries(fastidious PRIVATE fastidious_common)

if(BUILD_TOKENIZER)
    add_subdirectory(tools)
endif()


# Coverage instrumentation, applied to every target that exists: the shared objects
# are compiled in the library, not in either executable, and the tokenizer is only
# there when BUILD_TOKENIZER is on. Validated near the option() above; by here the
# build is known to be Debug.
#
# The two compilers want different things, and they are not interchangeable:
#   GCC   --coverage, read back with gcov (.gcno beside the object, .gcda at run time)
#   Clang -fprofile-instr-generate -fcoverage-mapping, read back with llvm-profdata
#         merge + llvm-cov. Clang also understands --coverage, but the source-based
#         form is the accurate one and is what llvm-cov reports on.
# Both need the flag at link time as well as compile time, or the runtime that writes
# the data is never linked in.
if(ENABLE_COVERAGE)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
        set(FASTIDIOUS_COVERAGE_COMPILE_OPTIONS --coverage)
        set(FASTIDIOUS_COVERAGE_LINK_OPTIONS --coverage)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        set(FASTIDIOUS_COVERAGE_COMPILE_OPTIONS -fprofile-instr-generate -fcoverage-mapping)
        set(FASTIDIOUS_COVERAGE_LINK_OPTIONS -fprofile-instr-generate)
    else()
        message(FATAL_ERROR
            "ENABLE_COVERAGE does not know how to instrument "
            "'${CMAKE_CXX_COMPILER_ID}'. Only GNU and Clang are handled.")
    endif()
    set(FASTIDIOUS_COVERAGE_TARGETS fastidious_common fastidious)
    if(TARGET tokenizer)
        list(APPEND FASTIDIOUS_COVERAGE_TARGETS tokenizer)
    endif()
    foreach(coverage_target ${FASTIDIOUS_COVERAGE_TARGETS})
        target_compile_options(${coverage_target} PRIVATE ${FASTIDIOUS_COVERAGE_COMPILE_OPTIONS})
        target_link_options(${coverage_target} PRIVATE ${FASTIDIOUS_COVERAGE_LINK_OPTIONS})
    endforeach()
    # tools/coverage.sh has to know which of the two kinds of data to read back, and
    # CMAKE_CXX_COMPILER_ID is not written to CMakeCache.txt - so record it plainly
    # rather than leaving the script to guess from the artefacts lying around
    file(WRITE ${CMAKE_BINARY_DIR}/coverage_compiler_id.txt "${CMAKE_CXX_COMPILER_ID}\n")
    message(STATUS "Coverage instrumentation is on (${CMAKE_CXX_COMPILER_ID}); see tools/coverage.sh")
endif()

# Doxygen runs from the build only when all three of these hold: a Debug build, the
# doxygen program on PATH, and a Doxyfile in the source tree. **None of them is
# required.** The Doxyfile is deliberately not in git - it is thousands of lines of
# mostly defaults, and .gitignore lists it - so most checkouts will not have one, and
# a missing doxygen or Doxyfile says so and carries on rather than failing the build.
# It documents usr/include/fastidious, the runtime headers that end up inside a user's
# program, which is the part of this project worth a reference page.
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    find_program(FASTIDIOUS_DOXYGEN doxygen)
    if(NOT FASTIDIOUS_DOXYGEN)
        message(STATUS "doxygen is not installed, so no documentation will be generated")
    elseif(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/Doxyfile)
        message(STATUS
            "doxygen is installed but there is no Doxyfile in ${CMAKE_CURRENT_SOURCE_DIR}, "
            "so no documentation will be generated. 'doxygen -g' writes a default one.")
    else()
        # The Doxyfile is the author's own and knows nothing about where this project
        # builds, so rather than editing it the settings that belong to the build are
        # layered on top of it: doxygen's @INCLUDE pulls the original in, and the
        # assignments after it win. Editing the Doxyfile is then still picked up on the
        # next build, with no need to configure again.
        #
        #  - OUTPUT_DIRECTORY puts the generated pages in the build tree, so they are
        #    thrown away with it rather than accumulating somewhere outside the project
        #  - GENERATE_LATEX is off because nothing here reads it, and it is the bulk of
        #    the run
        #  - WARN_AS_ERROR makes "this is not documented" fail the build, which is the
        #    point of running it at all: usr/include/fastidious ends up inside the
        #    user's program and is the part of fastidious they actually read
        #
        # doxygen must produce SOME output format. With every GENERATE_* off it warns
        # that none is selected, and under FAIL_ON_WARNINGS that warning alone fails the
        # build even when every header is documented - measured, not assumed.
        set(FASTIDIOUS_DOXYFILE ${CMAKE_BINARY_DIR}/Doxyfile.generated)
        file(WRITE ${FASTIDIOUS_DOXYFILE}
            "@INCLUDE = ${CMAKE_CURRENT_SOURCE_DIR}/Doxyfile\n"
            "OUTPUT_DIRECTORY = ${CMAKE_BINARY_DIR}/doxygen\n"
            "GENERATE_LATEX = NO\n"
            "WARN_AS_ERROR = FAIL_ON_WARNINGS\n")
        # INPUT in the Doxyfile is a path relative to the project, so doxygen has to be
        # run from there rather than from the build directory
        add_custom_target(doxygen ALL
            COMMAND ${FASTIDIOUS_DOXYGEN} ${FASTIDIOUS_DOXYFILE}
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
            COMMENT "Checking that the runtime headers are documented"
            VERBATIM)
        message(STATUS
            "doxygen will run as part of this build, and an undocumented runtime header "
            "will fail it")
    endif()
endif()
