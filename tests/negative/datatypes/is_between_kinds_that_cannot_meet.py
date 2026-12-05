"""'is' between two names whose kinds could never describe the same value.

'is' asks whether two names are the same object, which fastidious answers by comparing
their addresses. Two names of unrelated kinds never are, and their addresses are
pointers to unrelated types, which c++ refuses to compare at all - so this is accepted
python that generates c++ that does not build.

mypy refuses it too, calling it a non-overlapping identity check, so this sits at the
floor rather than being fastidious's own strictness. python answers False.

Both spellings are reported, 'is' and 'is not' asking the same thing.
"""

import sys


def main() -> None:
    """Compare a list against a number, twice."""
    held = sys.argv
    one = 4
    print(held is one)
    print(held is not one)
