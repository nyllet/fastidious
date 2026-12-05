"""A call argument carries len(sys.argv) up to main's signature

`len(sys.argv)` lowers to the bare name `argc`, and `main()` declares
`int argc, char** argv` only when something in its body asks. Three nodes stand
between the call and the signature here and each has to answer: the statement the call
is, the call itself, and the argument list it holds.

**The one mention of `sys.argv` in this file is the one being asked about**, which is
the whole design of it: `main()` carries a single answer for its whole body, so any
second mention anywhere would declare `argc` for this one and the file would pass with
the override gone. That is why there is a file per position rather than one file
holding them all - see `argv_from_anywhere_in_main.py`, which collects them and cannot
fail for that reason.

Run with no arguments the count is 1 in both languages.
"""

import sys


def take(count: int) -> None:
    """Print what it was given"""
    print(count)


def main() -> None:
    """Pass the argument count to a function and nothing else"""
    take(len(sys.argv))


if __name__ == '__main__':
    main()
