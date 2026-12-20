"""Brackets after a keyword that hold less than all of what follows it

pylint's C0325 superfluous-parens is about brackets round the whole of what a keyword
is followed by, and fastidious refuses those as pylint does, in
tests/negative/keywords/superfluous_parentheses_after_a_keyword.py. Everything here
brackets only part of it, or wraps a long line, and pylint scores it 10.00/10:

    if (counted) == 1:            the brackets end before the comparison
    if not (a or b) and c:        an 'and' follows the 'not'
    assert (counted < 9), "..."   a message follows the condition
    total += (counted)            pylint asks this of '=' alone
    total = (counted              brackets over more than one line wrap it
             + 1)

Nor does pylint ask it of brackets round an `and`, an `or` or a conditional expression,
which after a `not` are needed: `not (a or b)` is not `not a or b`.

The values come from the argument count so that no condition is one cppcheck can fold.
"""
import sys


def either(counted: int, big: bool) -> None:
    """Bracket an 'or', which pylint does not ask about"""
    if (big or counted == 1):
        print('big, or one argument')
    if not (big or counted < 4):
        print('small, and at least four arguments')


def main() -> None:
    """Bracket part of what follows each keyword"""
    counted = len(sys.argv)
    if (counted) == 1:
        print('one argument')
    big = counted > 5
    if not (big or counted == 2) and counted > 0:
        print('neither big nor two')
    assert (counted < 9), "too many arguments"
    total = (counted
             + 1)
    total += (counted)
    if (total > 2
            and not big):
        print(total)
    either(counted, big)


if __name__ == '__main__':
    main()
