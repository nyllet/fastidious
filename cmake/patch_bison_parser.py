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

"""Make minor changes to the generated parser"""

from pathlib import Path
import sys

def replace_once(source: str, old: str, new: str, what: str, already: str = "") -> str:
    """Apply one patch to bison's output, failing loudly when neither form is there.

    What is checked is the result rather than the edit: bison may already write what a
    patch is trying to produce, as it does for the yydefgoto_ table type, whose entries
    it types from their own range - and then there is nothing for the patch to do. Pass
    'already' for what says the patch is not needed, which is not always the text it
    would have written: a table bison has typed wider than this widens it to is one
    such, and so is its own spelling where the two differ only in where the line
    breaks fall.

    The case this refuses to let pass quietly is neither form being present. A patch
    whose target has moved does nothing at all, and the build would carry on with a
    parser that was never patched. Some of these would still surface as a compile error
    under -Werror, but not all - and an assert that goes missing fails nothing at all.
    """
    if old in source:
        return source.replace(old, new)
    if (already or new) in source:
        return source
    raise RuntimeError(f"Could not locate the {what} patch point in bison's output")

def patch_source(input_file: Path, output_file: Path, debug_mode: bool) -> int:
    """Rewrite the parser bison generated, and write it to output_file."""
    source = input_file.read_text(encoding="utf-8")

    #<cassert> comes in with the includes, for the assert added further down. bison
    #writes no standard include of its own here
    source = replace_once(
        source,
        "#include \"parser.hpp\"",
        "#include \"parser.patched.hpp\"\n#include \"driver.hpp\"\n\n#include <cassert>",
        "parser include",
    )

    source = replace_once(
        source,
        "const signed char\n  parser::yydefgoto_[] =",
        "const unsigned char parser::yydefgoto_[] =",
        "yydefgoto_ table type",
        #bison types the table from the range of its own entries, so a grammar that has
        #grown gets something wider than this patch writes and wants no widening
        already="parser::yydefgoto_[] =",
    )

    #This is added to avoid issue with yynerrs_ mistakenly being reported as unused by some compilers
    source = replace_once(
        source,
        "yydefault:",
        "yydefault:\n"
        "    if (yynerrs_ > 0) {\n"
        "      std::cerr << \"We have seen \" << yynerrs_"
        " << \" errors so far. Anyways, continue as requested\\n\";\n"
        "    }\n",
        "yydefault label",
    )

    source = replace_once(
        source,
        "int yyn = yyctx.expected_tokens ",
        "const int yyn = yyctx.expected_tokens",
        "expected_tokens count",
    )

    source = replace_once(
        source,
        "std::string msg",
        "const std::string msg",
        "syntax error message",
    )

    source = replace_once(
        source,
        "state_type (yyn)",
        "static_cast<state_type>(yyn)",
        "state_type cast",
    )

    source = replace_once(
        source,
        "                                                 symbol_kind_type yyarg[], int yyargn) const",
        "                                      symbol_kind_type yyarg[], int yyargn)",
        "yy_syntax_error_arguments_ definition",
    )

    source = replace_once(
        source,
        "int yycount = yy_syntax_error_arguments_",
        "const int yycount = yy_syntax_error_arguments_",
        "yycount declaration",
    )

    source = replace_once(
        source,
        "enum { YYARGS_MAX = 5 };",
        "constexpr int YYARGS_MAX = 5;",
        "YYARGS_MAX enum",
    )

    #yy_lr_goto_state_ indexes yypgoto_ with 'yysym - YYNTOKENS', which is negative for
    #a token. Its one caller passes yyr1_[yyn] - the left hand side of the rule being
    #reduced - and that is always a nonterminal, so the subtraction is always in range.
    #The invariant lives in bison's tables rather than in its code, though, so a static
    #analyser reads the line as an out of bounds access; stating it here is what lets
    #clang-analyzer follow the same reasoning. NDEBUG removes it from a release build
    source = replace_once(
        source,
        "    int yyr = yypgoto_[yysym - YYNTOKENS] + yystate;",
        "    assert (YYNTOKENS <= yysym);\n"
        "    int yyr = yypgoto_[yysym - YYNTOKENS] + yystate;",
        "goto table lookup",
    )

    if debug_mode:
        source = replace_once(
            source,
            "int (i->state)",
            "static_cast<int>(i->state)",
            "debug state cast",
        )
        source = replace_once(
            source,
            "int yylno =",
            "const int yylno =",
            "debug rule line number",
        )
        source = replace_once(
            source,
            "int yynrhs = yyr2_[yyrule];",
            "const int yynrhs = yyr2_[yyrule];",
            "debug right hand side count",
        )

    output_file.write_text(source, encoding="utf-8")
    return 0

def patch_header(input_file: Path, output_file: Path) -> int:
    """Rewrite the header bison generated, and write it to output_file."""
    source = input_file.read_text(encoding="utf-8")

    source = replace_once(
        source,
        "parser.hpp",
        "parser.patched.hpp",
        "header name",
    )

    source = replace_once(
        source,
        "    int yy_syntax_error_arguments_ (const context& yyctx,\n"
        "                                    symbol_kind_type yyarg[], int yyargn) const;",
        "    static int yy_syntax_error_arguments_(const context& yyctx, symbol_kind_type yyarg[], int yyargn);",
        "yy_syntax_error_arguments_ declaration",
    )

    source = replace_once(
        source,
        "static const signed char yydefgoto_[];",
        "static const unsigned char yydefgoto_[];",
        "yydefgoto_ declaration",
        already="yydefgoto_[];",
    )

    output_file.write_text(source, encoding="utf-8")

    return 0


def main() -> int:
    """Patch the generated parser and create a new file to be used by cmake"""
    if len(sys.argv) not in [5, 6]:
        print(
            "usage: patch_bison_parser.py <input> <output> <input header> <output header> <debug_mode>",
            file=sys.stderr,
        )
        return 1

    debug_mode = False
    if "--debug" in sys.argv:
        debug_mode = True

    source_patching = patch_source(Path(sys.argv[1]), Path(sys.argv[2]), debug_mode)
    if source_patching != 0:
        return source_patching
    header_patching = patch_header(Path(sys.argv[3]), Path(sys.argv[4]))
    if header_patching != 0:
        return header_patching
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
