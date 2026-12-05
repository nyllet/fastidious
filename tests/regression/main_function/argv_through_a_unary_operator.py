"""An operator between len(sys.argv) and the statement carries argc up too

`len(sys.argv)` lowers to the bare name `argc`, and `main()` declares
`int argc, char** argv` only when something in its body asks. An operator holds an
operand that may be that call and is not a statement itself, so it is a link in the
chain like any other - without it the generated c++ reads `-argc` in a `main()` that
declares no `argc`, which is accepted python producing c++ that will not compile.

**The one mention of `sys.argv` in this file is the one inside the minus**, and that is
the whole design of it: `main()` carries a single answer for its whole body, so any
other mention anywhere in the file would declare `argc` for this one and the test would
pass with the override gone. See `argv_from_anywhere_in_main.py`, which collects the
positions and cannot fail for that reason.

A binary operator is covered there by `index + len(sys.argv)`, which is why it has the
override; a unary one appeared in no test at all.

`not len(sys.argv)` is deliberately not here. It would ask the same question of the
same node, and print `False` in python against `0` in c++ - see
`tests/extensions/bool_prints_the_cpp_way.py` - which would make this an extension
rather than a regression test for a reason having nothing to do with its subject.

Run with no arguments the count is 1 in both languages, so the answer is -1 in both.
"""

import sys


def main() -> None:
    """Negate the argument count, which is the only thing that asks for it"""
    negated: int = -len(sys.argv)
    print(negated)


if __name__ == '__main__':
    main()
