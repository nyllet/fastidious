"""A for loop carries len(sys.argv) out of its body up to main's signature

`len(sys.argv)` lowers to the bare name `argc`, and `main()` declares
`int argc, char** argv` only when something in its body asks. A loop has to answer
for the statements it holds and not only for what it walks, which is a second question
from the one `argv_in_a_counted_for.py` asks of the same loop.

**The one mention of `sys.argv` in this file is the one being asked about**, which is
the whole design of it: `main()` carries a single answer for its whole body, so any
second mention anywhere would declare `argc` for this one and the file would pass with
the override gone. That is why there is a file per position rather than one file
holding them all - see `argv_from_anywhere_in_main.py`, which collects them and cannot
fail for that reason.

The loop variable is `_` because a loop variable nothing reads is refused by a rule of
its own, and reading one here would be a second thing in the way. Run with no arguments
the count is 1, printed twice in both languages.
"""

import sys


def main() -> None:
    """Read the argument count from inside a loop body and nothing else"""
    for _ in range(2):
        print(len(sys.argv))


if __name__ == '__main__':
    main()
