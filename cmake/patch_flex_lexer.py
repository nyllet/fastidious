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

    if old not in source:
        print(f"old is {old}")
        raise RuntimeError("Could not locate yy_init_buffer patch point")

    source = source.replace(old, new)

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

    new = r""""""

    if old not in source:
        raise RuntimeError("Could not locate yy_init_buffer patch point")

    source = source.replace(old, new)

    old = r"""    static int yy_top_state ( void );"""

    new = r""""""

    if old not in source:
        raise RuntimeError("Could not locate yy_init_buffer patch point")

    source = source.replace(old, new)


    output_file.write_text(
        source,
        encoding="utf-8",
    )

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
