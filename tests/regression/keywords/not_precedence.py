"""not binds looser than every comparison and every arithmetic operator

`not a - b` means `not (a - b)` in python: `not` is the loosest of the operators here,
below `==`, `is`, `in` and the arithmetic. c++ is the other way round - `!` binds tighter
than `-` - so the same characters mean different things in the two languages, and the
translation has to say which one it meant.

**Getting it wrong is silent**, which is why it is worth a test of its own. If `not`
sat with the unary minus in the grammar, one level above a primary, `not a - b` would
parse as `(not a) - b`; and writing the operand of `!` without brackets would do the
same damage again. Either way the generated program compiles and answers a different
question, which is the worst way for a transpiler to be wrong.

    not a - b         a - b == 0, a number's truth being whether it is zero
    not (a or b)      !(a || b)
    -(a + b)          the same bracketing, for the unary minus

`not a == b` is the same question, and is refused for having an opposite of its own:
tests/negative/datatypes/negating_a_comparison.py.

Nothing here prints a bool: c++ writes one as 1 or 0 on purpose, which would make this
an extension rather than a regression test - see
tests/extensions/bool_prints_the_cpp_way.py. The comparison is asked through a function
for the other house reason: cppcheck folds a condition whose operands it can relate, and
reports `knownConditionTrueFalse`, which fails the suite.

`a is not b` rests on the same placement: with `not` anywhere else, the grammar cannot
tell it from `a is (not b)`. The two are one question, and python's own precedence is
the answer to both.
"""

import sys


def report(left: int, right: int) -> str:
    """Say whether the two differ, asked the way python binds it"""
    if not left - right:
        return "they are the same"
    return "they differ"


def neither(left: bool, right: bool) -> str:
    """Say whether neither is true, which '!left || right' would answer differently"""
    if not (left or right):
        return "neither"
    return "at least one"


def main() -> None:
    """Ask a question that the two bindings answer differently"""
    given = len(sys.argv)   # 1, but not a constant cppcheck can fold away
    print(report(given, given + 1))
    print(report(given, given))
    print(neither(given == 2, given == 1))
    print(neither(given == 2, given == 3))


if __name__ == '__main__':
    main()
