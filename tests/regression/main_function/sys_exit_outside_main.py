"""sys.exit called from somewhere other than main

Inside main, `sys.exit(n)` is the same thing as returning n, and that is what it
becomes. From any other function there is nothing to return from, so it becomes a call
to `std::exit`, which ends the program wherever it is reached - as python's SystemExit
does.

The two roads differ in what the generated source has to name: `<cstdlib>` declares
std::exit and is asked for here, where main's version spells no such call and must not
carry the header. Both halves matter, the second because an include nothing uses is
reported over every generated project.

**Building this cannot catch a missing `<cstdlib>`**, and that is worth knowing before
trusting it: the program prints, so it includes `<iostream>`, and a standard library
that declares std::exit through that one compiles it either way. The include check is
what catches it, and a library that does not would catch it by failing to build - which
is the same thing from the other side.

What this does catch by running is a program that stops from a helper: the printing
before and after the call says the program really ended where it said it did, and the
exit code is compared as well as the output.
"""

import sys


def bail(code: int) -> None:
    """Stop the whole program, from a function that is not the entry point"""
    print("stopping")
    sys.exit(code)


def main() -> None:
    """Print, then stop from somewhere other than main"""
    print("starting")
    bail(3)
    print("never reached")


if __name__ == '__main__':
    main()
