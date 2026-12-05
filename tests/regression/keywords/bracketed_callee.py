"""Brackets round the name of a function being called

`(helper)(count)` is the accepting side of the rule that refuses brackets after
something which is not a function. The grammar hands back what a bracketed expression
held, so by the time anything asks, the callee is the plain name `helper` and the call
is an ordinary one - which is why the refusing rule can ask its question of the node
shape without a bracketed name being caught by it.

**pylint is content with the spelling** and python runs it, so accepting it is not a
choice fastidious makes; refusing it would be.

The value comes from the command line so that the condition below is not one cppcheck
can fold: a deterministic condition is reported as always true over the generated
project, which fails the gate.
"""

import sys


def helper(value: int) -> int:
    """Answer twice the value it is given"""
    return value + value


def main() -> None:
    """Call a function with brackets round its name"""
    count = len(sys.argv)
    print((helper)(count))
    print(helper(count))


if __name__ == '__main__':
    main()
