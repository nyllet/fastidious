"""Negating a value declared as an unsigned type

A `# fastidious_type:` asks for a c++ type python does not have, and c++ negates an
unsigned value by wrapping it around. An `unsigned short` is promoted to an `int`
first, and comes out below zero.
"""

import sys


def main() -> None:
    """Negate unsigned values of three widths"""
    given = len(sys.argv)
    small = given  # fastidious_type: unsigned short
    count = given  # fastidious_type: unsigned int
    widest = given  # fastidious_type: unsigned long long
    print(-small)
    print(-count)
    print(-widest)


if __name__ == '__main__':
    main()
