#!/usr/bin/env python3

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


"""Dump a python file's token stream, in the shape fastidious's tokenizer prints.

tools/pre-commit.sh diffs this against build/tokenizer's output, which is how the
flex lexer is checked against CPython's own tokenizer.
"""

import builtins
import keyword
import sys
import token
import tokenize

def is_builtin_function(name: str) -> bool:
    """Say whether the name is a callable attribute of builtins."""
    obj = getattr(builtins, name, None)
    return callable(obj)

def is_docstring(s: str) -> bool:
    """
    Check if the input string is a docstring.

    A docstring is defined as a string that starts with '"""' or and ends with '"""'.

    Args:
        s (str): The string to check.

    Returns:
        bool: True if the string is a docstring, False otherwise.
    """
    if not isinstance(s, str):
        return False

    stripped = s.strip()
    if not (stripped.startswith('"""') or stripped.startswith('r"""')):
        return False

    if not stripped.endswith('"""'):
        return False

    return True



def main() -> None:
    """Print the token stream of the file named on the command line."""
    if len(sys.argv) != 2:
        print(f"Usage: {sys.argv[0]} <python_file>")
        sys.exit(1)

    with open(sys.argv[1], "rb") as f:
        for tok in tokenize.tokenize(f.readline):
            if token.tok_name[tok.exact_type] == 'ENCODING':
                continue
            if token.tok_name[tok.exact_type] == 'ENDMARKER':
                break
            if token.tok_name[tok.exact_type] == 'STRING' and is_docstring(tok.string):
                token_name = 'DOCSTRING'
            else:
                token_name = token.tok_name[tok.exact_type]

            if tok.type == token.NAME and keyword.iskeyword(tok.string):
                token_name = tok.string.upper()
            output = f"{token_name:<22} value={tok.string!r:<20} start={tok.start} end={tok.end}"

            print(output)


if __name__ == "__main__":
    main()
