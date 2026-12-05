"""A negated bool is a number, as it is in python

`-True` is `-1` in python, and its type is `int` rather than `bool` - bool being a
subclass of int there. So a negated bool is a number here too, and that is what decides
the element type when one stands in a container: told it held bools, the generated
`std::vector<bool>` would refuse to narrow a -1 into it and the c++ would not compile.

**Both sides of the AST have to agree about it.** The python-facing type is what the
rules read when they decide whether a container's elements go together; the `ir::` type
is what the code generator spells the container with. A fix to one and not the other
leaves a list that is checked as ints and written as bools.

Nothing here may be a constant: cppcheck runs over the generated c++ with
`--enable=all` and folds a deterministic condition away, so the bool is derived from
the argument count instead.
"""

import sys


def main() -> None:
    """Negate a bool on its own and inside a list"""
    flag = len(sys.argv) == 1
    print(-flag)
    values = [-flag, 2]
    print(values)
    print(values[1])


if __name__ == '__main__':
    main()
