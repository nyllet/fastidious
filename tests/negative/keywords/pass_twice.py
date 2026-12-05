"""Rejected: two passes in the same block

One pass stands in for an empty block; a second stands in for nothing. pylint reports
`W0107 unnecessary-pass` for both of them, and so does fastidious: every pass that is
not alone in its block is one that could be removed.

**The passes are in an `if` branch rather than a function body**, because a function
body already carries its docstring - which makes even a single pass unnecessary there,
a different complaint and the subject of `pass_in_a_documented_body.py`. An `if` branch
holds nothing else, so one pass in it is legitimate and only a second is wrong.

The condition reads the argument count rather than being written out, so that cppcheck
cannot fold it.
"""

import sys


def main() -> None:
    """Write two passes where one would do"""
    if len(sys.argv) == 99:
        pass
        pass


if __name__ == '__main__':
    main()
