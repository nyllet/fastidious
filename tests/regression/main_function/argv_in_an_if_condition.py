"""An if condition carries len(sys.argv) up to main's signature

`len(sys.argv)` lowers to the bare name `argc`, and `main()` declares
`int argc, char** argv` only when something in its body asks, so an if has to answer
for its condition.

**The one mention of `sys.argv` in this file is the one being asked about**, which is
the whole design of it: `main()` carries a single answer for its whole body, so any
second mention anywhere would declare `argc` for this one and the file would pass with
the override gone. That is why there is a file per position rather than one file
holding them all - see `argv_from_anywhere_in_main.py`, which collects them and cannot
fail for that reason.

The comparison means the `==` has to carry it too, there being no way to write a
condition without one: an int on its own is not a truth value here. That overlap is why
`argv_through_a_binary_operator.py` exists as well, where the operator is the only
thing in the way.

Run with no arguments the count is 1, so the branch is taken in both languages.
"""

import sys


def main() -> None:
    """Ask about the argument count in a condition and nothing else"""
    if len(sys.argv) == 1:
        print("one argument")


if __name__ == '__main__':
    main()
