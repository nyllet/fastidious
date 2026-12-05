"""A module's function written where a value is wanted

`sys.exit` without brackets is the function itself, which python treats as an ordinary
value and prints as `<built-in function exit>`. Lowering rewrites it into what it means
in c++ - inside main, a `return` - so a value position is handed a statement and the
generated line reads `std::cout << return;`.

**mypy is content with it**, so this is fastidious's own call rather than the floor. The
argument is the generated c++: there is no spelling for a module's function as a value,
and passing it through would mean accepting python that cannot compile.

`sys.argv` is data, not a function, and may stand wherever a value may - which is why
the table of names fastidious knows records which of them are called.

The rule about a declared function's name says the same thing; a module's function takes
a different road to it, through a member access rather than a plain name.
"""

import sys


def main() -> None:
    """Write a function where a value belongs"""
    print(sys.exit)


if __name__ == '__main__':
    main()
