"""Unary minus and not, in each position that asks something different

`not` on a str becomes `.empty()` rather than `!`: an empty string is falsy in python,
and a `std::string` has no `operator!` to borrow.

Neither the bool nor the strings are literals, and that is not stylistic: cppcheck runs
over the generated c++ with --enable=all and folds anything deterministic, so a value
written out here would be reported as a condition that is always true or always false
and would fail the gate. Each one is derived from the argument count instead.

**A minus in front of a minus needs brackets rather than a space.** `- -b` written
straight out is `--b`, which c++ reads as a decrement - of a literal, where there is
nothing to decrement, and of a name, where it would quietly change the value. The
operand of a unary operator is bracketed whenever it is itself an expression, which is
the same rule `-(b * 2)` relies on one line above.

`inverted: bool = not flag` is here because an annotated assignment is the only thing
that asks a unary expression for its own type; everywhere else it is the operand that
is asked. The note on it is a trailing comment rather than a standalone one on purpose:
a comment on a line of its own would make this file differ from CPython's token stream,
which would put it in tests/deviations.
"""

import sys


def pick(count: int) -> str:
    """Return text for one argument and nothing for more"""
    if count == 1:
        return "something"
    return ""


def main() -> None:
    """Negate and invert a few values"""
    a: int = -5
    b: int = 5
    print(a)
    print(-b)
    print(-b + 1)
    print(-(b * 2))
    print(- -b)
    print(- - -b)

    argument_count: int = len(sys.argv)
    flag: bool = argument_count == 1
    if not flag:
        print("more than one argument")
    else:
        print("exactly one argument")

    inverted: bool = not flag  # an annotated assignment is what asks a UnaryExpr its own type
    if inverted:
        print("inverted is set")
    else:
        print("inverted is clear")

    text: str = pick(argument_count)
    if not text:
        print("text is falsy")
    else:
        print("text is truthy")


if __name__ == '__main__':
    main()
