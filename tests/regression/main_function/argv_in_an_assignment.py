"""An assignment carries len(sys.argv) up to main's signature

`len(sys.argv)` lowers to the bare name `argc`, and `main()` declares
`int argc, char** argv` only when something in its body asks, so an assignment has to
answer for the value it stores.

**The one mention of `sys.argv` in this file is the one being asked about**, which is
the whole design of it: `main()` carries a single answer for its whole body, so any
second mention anywhere would declare `argc` for this one and the file would pass with
the override gone. That is why there is a file per position rather than one file
holding them all - see `argv_from_anywhere_in_main.py`, which collects them and cannot
fail for that reason.

The name is read on the next line because a local nothing reads is refused by a rule of
its own. Run with no arguments the count is 1 in both languages.
"""

import sys


def main() -> None:
    """Store the argument count and nothing else"""
    counted: int = len(sys.argv)
    print(counted)


if __name__ == '__main__':
    main()
