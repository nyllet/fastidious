"""Statements nothing can reach

**pylint says W0101 unreachable** for every one of these, so this is the floor rather
than fastidious being strict. Each of the four statements that leaves a block is
covered: a `return` leaves the function, a `sys.exit` leaves the program, and `break`
and `continue` leave the loop.

**Only the first statement after the one that left is reported.** `after_a_return`
holds two, and one message is what comes back: everything below the return is out of
reach for the one reason, and saying so twice would be two messages about one mistake.
All four functions are reported at once, sharing a pass.

A comment is deliberately not reported, which `after_a_continue` relies on: it is what
a reader rather than the program is meant to reach.

The expected diagnostic is checked in beside this file.
"""

import sys


def after_a_return() -> int:
    """Answer, and then say two things nothing reaches."""
    return 1
    print("never")
    print("nor this")


def after_an_exit(code: int) -> None:
    """Leave, and then say something nothing reaches."""
    sys.exit(code)
    print("never")


def after_a_break(values: list[int]) -> None:
    """Leave the loop, and then say something nothing reaches."""
    for value in values:
        print(value)
        break
        print(value)


def after_a_continue(values: list[int]) -> None:
    """Go round again, and then say something nothing reaches."""
    for value in values:
        print(value)
        continue
        # this comment is reached by a reader and nothing else
        print(value)


def main() -> None:
    """Call all four."""
    print(after_a_return())
    after_an_exit(len(sys.argv))
    after_a_break([1, 2])
    after_a_continue([1, 2])


if __name__ == '__main__':
    main()
