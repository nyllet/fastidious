"""A division python refuses

A zero written out as the divisor raises ZeroDivisionError in python, where c++ would
answer inf. A str cannot be divided at all, and python's TypeError says so.
"""

import sys


def main() -> None:
    """Divide by a written-out zero, and divide a str"""
    count = len(sys.argv)
    print(count / 0)
    print("ab" / 2)


if __name__ == '__main__':
    main()
