"""A '# fastidious_type:' directive the value does not fit

The directive names the c++ type outright, which is the whole point of it: python's
`int` does not say which c++ integer is meant. What it cannot do is change the value.
`given + 5.0` is a float in python and stays one, so asking for an `unsigned long`
drops the fraction - python prints 6.0 where the generated program prints 6, and
nothing says so.

**python runs this, mypy --strict is clean and pylint scores it 10.00/10**, all three
seeing a comment and nothing more. So it is fastidious's own call, and it is the call
the annotation already makes: `value: int = 5.0` is refused for the same reason in
nearly the same words. A directive that contradicts its own value is that mistake
written in the other place.

**The other direction stays accepted.** A whole number asked for as a `double` is an
int to python as well, and prints the same text either way - which is why the question
is asked through the same predicate an annotation and a return use, rather than by a
rule of its own that could answer differently.

The expected diagnostic is checked in beside this file.
"""

import sys


def main() -> None:
    """Ask for an integer and assign a float"""
    given = len(sys.argv)
    value = given + 5.0  # fastidious_type: unsigned long
    print(value)


if __name__ == '__main__':
    main()
