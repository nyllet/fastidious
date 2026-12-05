"""A binary operator carries len(sys.argv) up to main's signature

`len(sys.argv)` lowers to the bare name `argc`, and `main()` declares
`int argc, char** argv` only when something in its body asks. An operator holds an
operand that may be that call and is not a statement itself, so it is a link in the
chain like any other.

**The one mention of `sys.argv` in this file is the one being asked about**, which is
the whole design of it: `main()` carries a single answer for its whole body, so any
second mention anywhere would declare `argc` for this one and the file would pass with
the override gone. That is why there is a file per position rather than one file
holding them all - see `argv_from_anywhere_in_main.py`, which collects them and cannot
fail for that reason.

The unary operators are the other half of this and are
`argv_through_a_unary_operator.py`. A binary one was covered only by accident before,
inside a loop in the collecting file, which is why it had the override while a unary
one did not.

Run with no arguments the count is 1, so the answer is 2 in both languages.
"""

import sys


def main() -> None:
    """Add to the argument count and nothing else"""
    print(len(sys.argv) + 1)


if __name__ == '__main__':
    main()
