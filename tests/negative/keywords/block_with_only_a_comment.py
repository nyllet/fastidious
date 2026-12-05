"""A block holding nothing but a comment

**python refuses the file**: `IndentationError: expected an indented block after 'if'
statement`. A comment is not a statement to python - it is thrown away before anything
is counted - so a block holding only one is empty.

fastidious reads a comment as a statement, deliberately: it is carried into the
generated c++, indented with the block it belongs to, and may stand between statements.
That is what let these through, and it is narrowed here rather than reversed - a comment
still counts everywhere except in deciding whether a block is empty.

`pass` is what python wants in a block meant to do nothing, and the diagnostic says so.
A comment beside that pass is legitimate and is accepted, which
tests/regression/keywords/pass.py writes out: a comment does not make a block non-empty,
so it does not make the pass unnecessary either.

A function or a class is a different matter and is not refused here: its docstring is a
statement to python, so a body holding only that is already complete.

All four are reported at once, the rule living in one pass.
"""

import sys


def main() -> None:
    """Open four blocks and put nothing in any of them"""
    if len(sys.argv) == 9:
        # nothing to do here
    else:
        # nor here
    for _ in range(2):
        # nor here
    while len(sys.argv) == 9:
        # nor here
    print("after")


if __name__ == '__main__':
    main()
