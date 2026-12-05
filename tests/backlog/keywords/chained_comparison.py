"""A comparison chained across three operands

NOT SUPPORTED YET. fastidious rejects this with

    a comparison cannot be chained yet: compare two values at a time

mypy --strict is clean and pylint scores it 10.00/10.

`a == b == c` is `(a == b) && (b == c)`, which is exact for a name or a literal. A
middle operand that is a call needs a temporary: python evaluates it once where the
pair of comparisons evaluates it twice.

**It cannot land before the ast remembers parentheses.** python reads `(a == b) == c`
as comparing a bool to c - `(2 == 2) == 1` is True where `2 == 2 == 1` is False - and
the grammar hands back whatever the brackets held, so the two shapes cannot be told
apart here. tests/backlog/negative/superfluous_parentheses_after_a_keyword.py wants the
same thing for its own reason.

The values come from the argument count so that the condition is not one cppcheck can
fold, which it refuses in a generated project.
"""

import sys


def main() -> None:
    """Ask that every link of a chain holds"""
    given = len(sys.argv)
    middle = given
    right = 1
    if given == middle == right:
        print("all three are equal")
    else:
        print("they are not all equal")


if __name__ == '__main__':
    main()
