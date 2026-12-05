"""A module level name written twice

Module level is where fastidious has constants and no variables, and a constant is
generated as a definition at namespace scope - where c++ has declarations and no
statements at all. So the second line is not a new value, it is a second declaration,
and the generated code does not compile: *'LIMIT' does not name a type*.

`tests/negative/keywords/class/class_attribute_declared_twice.py` is the same rule in a
class body. A name assigned twice inside a function, or in the `if __name__` block
which becomes main()'s body, is an ordinary reassignment and stays legal.

**Neither spelling of this program is clean to both tools**, which is the argument for
refusing it rather than renaming it: pylint reads a name assigned twice as a *variable*
and asks for snake_case - it reports C0103 on both lines here - while fastidious reads
module level as constants and asks for UPPER_CASE. There is no spelling that satisfies
the two, so the second assignment is what has to go.

The expected diagnostic is checked in beside this file.
"""

LIMIT = 10
LIMIT = 20


def main() -> None:
    """Read it"""
    print(LIMIT)


if __name__ == '__main__':
    main()
