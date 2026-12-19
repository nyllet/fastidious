"""abs() of a number

`abs` has an exact c++ spelling: `std::abs` answers 2 for -2 and 2.5 for -2.5, byte for
byte what python answers.

**The header is the half that is easy to miss.** `<cmath>` declares every overload; a
program that prints reaches `abs` through `<iostream>` without asking for it, so the
name would compile here and fail on a standard library that does not pass it along.
"""


def main() -> None:
    """Print the size of a few numbers, sign ignored"""
    below = -7
    print(abs(-2))
    print(abs(-2.5))
    print(abs(below))


if __name__ == '__main__':
    main()
