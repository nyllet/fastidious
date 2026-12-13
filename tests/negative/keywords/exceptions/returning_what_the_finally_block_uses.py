"""Verify that a try does not return a variable its finally block uses

python returns the list itself, and the finally block goes on to add to it, so the
caller sees both values. c++ makes the value to return before the guard's destructor
runs the finally block, and whether that value is the variable itself, a copy, or
what was moved out of it is up to the compiler: gcc returns both values, and gcc
with -fno-elide-constructors returns one.

The expected diagnostic is checked in beside this file.
"""


def counted() -> list[int]:
    """Return the list, and add to it afterwards"""
    values = [1]
    try:
        return values
    finally:
        values.append(2)


def main() -> None:
    """Print what came back"""
    print(counted())


if __name__ == '__main__':
    main()
