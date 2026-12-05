"""An int among floats is widened, so a number a run supplies stands beside one

A container literal holding an int beside a float is a list of float to python, and a
`std::vector<double>` here - so the int element stands where a double is asked for
exactly, and a braced literal refuses the narrowing:

    [count, 1.5]      std::vector<double>{an int}, a narrowing conversion

**Every int here is one a run supplies, and that is not arbitrary.** c++ allows a
narrowing conversion whose value it can see fits, so `[2, 1.5]` builds either way and
would demonstrate nothing - the number has to be a parameter, arithmetic over one, or
a count, which is what makes each line able to fail.

A list and a set are the two that reach it, their literals going through an
`initializer_list`, where a tuple takes a constructor and converts on the way in. So
those two are what this test puts a number inside.

python, mypy --strict and pylint accept every line, so what this catches is accepted
python generating c++ that will not compile.
"""

import sys


def mixed(count: int, words: list[str]) -> None:
    """Put a number only a run knows where the declared type is asked for exactly."""
    print([count, 1.5])
    print(sorted({count, 1.5}))
    print([count + 1, 1.5])
    print([len(words), 0.5])


def main() -> None:
    """Hand it numbers nothing can work out while it compiles."""
    mixed(len(sys.argv), ["alpha", "beta"])


if __name__ == '__main__':
    main()
