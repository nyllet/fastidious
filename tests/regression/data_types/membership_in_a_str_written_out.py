"""Membership asked of a str that is written out

`wanted in "/etc/passwd"` asks the literal, and a literal is a `const char[N]` with no
members at all - so the container is lowered to a `std::string_view` over the same
characters, which answers `contains()` and owns nothing. That is all a container which
is only read has to do.

**The view carries `<string_view>` with it**, through the runtime header a lowered name
is given: a literal asks for no header of its own, so nothing further down could work
out where the name came from.

**Nothing else in this file asks for that header**, which is the whole design of it. A
program that also printed a container, or held a str constant, pulls the header in by
another route, and would pass with the lowering gone.

The word looked for is derived from the argument count rather than written out: cppcheck
reads the generated c++ with --enable=all and folds a condition it can evaluate, and a
membership test between two literals is one.
"""

import sys


def main() -> None:
    """Look for a word in two paths written out"""
    wanted = "passwd"
    if len(sys.argv) == 99:
        wanted = "nothing like it"
    if wanted in "/etc/passwd":
        print("the first path mentions it")
    if wanted not in "/var/log/messages":
        print("the second path does not")


if __name__ == '__main__':
    main()
