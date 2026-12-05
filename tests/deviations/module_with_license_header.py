# fastidious - a transpiler from a subset of python to modern c++
# Copyright (C) 2026 Martin Nylin
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.

"""A module that opens with a licence header, as most real files do

Almost every source file in a real project starts with a licence or copyright
header, so a module has to be allowed to open with comments rather than with its
docstring. The header is carried into the generated c++ and written above the
includes, which is where such a notice belongs there too.

Note the bare '#' on the third line. fastidious rejects an empty comment standing on
its own, since that is usually a leftover, but one directly under another comment is
a paragraph break - which is how every licence header separates its paragraphs.

This file lives in tests/deviations rather than tests/regression because a licence
header is a block of standalone comments, and those are exactly what
standalone_comment.py documents: fastidious ends a comment-only line with NEWLINE
where CPython emits NL, since a comment is a statement here. The deviation was
already known; what this file shows is that it applies to the single most common
shape a real python file takes, not only to a contrived one.
"""

def main() -> None:
    """Say hello from a file that carries a licence"""
    print("hello from a licensed module")

if __name__ == '__main__':
    main()
