"""Verify that None can be assigned to a variable if it is an optional

"""

import sys


def main() -> None:
    """Try to give a variable the value None"""
    a = None
    if len(sys.argv) == 2:
        a = 5
    elif len(sys.argv) != 99:
        a = 7
    if a is not None:
        print(a)


if __name__ == '__main__':
    main()
