"""int() of a float written out, which the integer it answers cannot hold

python's int has no limit. c++ leaves converting a float to an integer undefined when
the whole part does not fit the type, a negative one into an unsigned type included,
so a value worked out while transpiling is refused. The type is the one a
`# fastidious_type:` names, an `int` otherwise, and a later assignment to a name
declared that way converts to its type too.

A `long` is held to 32 bits and a `char` to 0 to 127, the widths every platform gives
them. A value only a run supplies cannot be checked, which README lists among the
differences fixed width numbers make.

The expected diagnostics are checked in beside this file.
"""


def main() -> None:
    """Convert floats that do not fit"""
    small = int(-2.5)  # fastidious_type: unsigned
    huge = int(1e20)
    halved = int(-7 / 2)  # fastidious_type: unsigned long long
    narrow = int(70000.5)  # fastidious_type: short
    wide = int(3e9)  # fastidious_type: long
    letter = int(200.0)  # fastidious_type: char
    small = int(-1.5)
    print(small, huge, halved, narrow, wide, letter)


if __name__ == '__main__':
    main()
