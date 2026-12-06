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

"""Make minor changes to the generated lexer"""

from pathlib import Path
import sys


def replace_once(source: str, old: str, new: str, what: str, already: str | None = None) -> str:
    """Apply one patch to flex's output, failing loudly when neither form is there.

    What is checked is the result rather than the edit, so that a flex already writing
    what a patch is trying to produce is not an error. Pass 'already' where flex's own
    spelling is not character for character the one written here.

    A patch that DELETES has no result to look for, so it raises whenever its target is
    missing: there is no telling a line already gone from a line that moved.

    The case this refuses to let pass quietly is neither form being present: a patch
    whose target has moved does nothing at all, and the build carries on with a lexer
    that was never patched.
    """
    if old in source:
        return source.replace(old, new)
    settled = new if already is None else already
    if settled and settled in source:
        return source
    raise RuntimeError(f"Could not locate the {what} patch point in flex's output")


def main() -> int:
    """Patch the generated lexer and create a new file to be used by cmake"""
    if len(sys.argv) not in [3, 4]:
        print(
            "usage: patch_flex_lexer.py <input> <output> <debug_mode>",
            file=sys.stderr,
        )
        return 1

    input_file = Path(sys.argv[1])
    output_file = Path(sys.argv[2])
    debug_mode = False
    if "--debug" in sys.argv:
        debug_mode = True

    source = input_file.read_text(encoding="utf-8")

    #
    # Simple include modernizations
    #

    source = source.replace(
        "#include <errno.h>",
        "#include <cerrno>",
    )

    source = source.replace(
        "#include <inttypes.h>",
        "#include <cinttypes>",
    )

    source = source.replace(
        "#include <stdio.h>",
        "#include <cstdio>",
    )

    source = source.replace(
        "#include <stdlib.h>",
        "#include <cstdlib>",
    )

    source = source.replace(
        "#include <string.h>",
        "#include <cstring>",
    )

    source = source.replace(
        "char *source = (yytext_ptr);",
        "const char *source = (yytext_ptr);"
    )

    #
    # Add null guard to yy_init_buffer
    #
    if debug_mode:
        old = r"""static void yy_init_buffer  (YY_BUFFER_STATE  b, FILE * file )
/* %endif */
/* %if-c++-only */
/* %endif */

{
	int oerrno = errno;
"""
    else:
        old = r"""static void yy_init_buffer  (YY_BUFFER_STATE  b, FILE * file )

{
	int oerrno = errno;
"""

    new = r"""static void yy_init_buffer  (YY_BUFFER_STATE  b, FILE * file )

{
    if (b == nullptr) {
       YY_FATAL_ERROR("fatal lexer error: yy_init_buffer received null buffer");
    }

	int oerrno = errno;
"""

    source = replace_once(source, old, new, "yy_init_buffer null guard", already=new)

    if debug_mode:
        old = r"""    static int yy_top_state  (void)
/* %endif */
/* %if-c++-only */
/* %endif */
{
    	return (yy_start_stack)[(yy_start_stack_ptr) - 1];
}
"""
    else:
        old = r"""    static int yy_top_state  (void)
{
    	return (yy_start_stack)[(yy_start_stack_ptr) - 1];
}
"""

    source = replace_once(source, old, "", "yy_top_state definition")

    source = replace_once(
        source,
        r"""    static int yy_top_state ( void );""",
        "",
        "yy_top_state declaration",
    )

    #
    # Narrow to yyleng's own type rather than to int
    #
    # flex declares yyleng as a plain int on some installations and as an unsigned
    # yy_size_t on others, and narrows to int here either way - which -Wconversion
    # refuses wherever the two differ. decltype says the width without naming it.
    #
    source = replace_once(
        source,
        "\tyyleng = (int) (yy_cp - yy_bp); \\",
        "\tyyleng = static_cast<decltype(yyleng)>(yy_cp - yy_bp); \\",
        "YY_DO_BEFORE_ACTION length assignment",
    )

    source = replace_once(
        source,
        "int yyget_leng  (void)\n{\n        return yyleng;\n}",
        "int yyget_leng  (void)\n{\n        return static_cast<int>(yyleng);\n}",
        "yyget_leng narrowing",
    )


    output_file.write_text(
        source,
        encoding="utf-8",
    )

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
