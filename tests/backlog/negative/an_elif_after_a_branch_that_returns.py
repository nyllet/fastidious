"""An elif following a branch that returns, which pylint asks to be written flat

    R1705: Unnecessary "elif" after "return", remove the leading "el" from "elif"
           (no-else-return)

The `return` in the `if` is what already separates the branches, so the `el` says
nothing. fastidious accepts every arrangement; pylint refuses two of the three:

    if returns, elif returns, else returns     R1705          accepted here
    if returns, elif returns, no else          R1705          accepted here
    if returns, elif falls through, else returns   R1705 and R1710   refused, for the
                                                                     missing return

The message fires on every arrangement where an `elif` follows a returning `if`, so this
is one rule rather than a family.

**It has a consequence worth knowing before the rule is written.** The walk that decides
whether a function returns on every path follows an if/elif chain into its `elif`, and
the first two rows are the only way to reach that arm with the answer *yes* - both of
which pylint refuses. So the accepting side of that arm can have no regression test, and
tests/negative/functions/no_return_from_an_elif_branch.py is the third row and the only
test that reaches the arm at all. Refusing this shape makes that permanent rather than
accidental.
"""
import sys


def ranked(score: int) -> str:
    """Answer from every branch"""
    if score == 3:
        return 'high'
    elif score == 2:
        return 'middle'
    else:
        return 'low'


def main() -> None:
    """Print one ranking"""
    print(ranked(len(sys.argv)))


if __name__ == '__main__':
    main()
