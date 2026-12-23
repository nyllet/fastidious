"""Writing into an element of what a call answered

python runs it, and changes a list nothing holds any more: the assignment is lost
the moment the line ends. The c++ would be the same statement about a temporary, so
it is refused rather than carried across.

The expected diagnostic is checked in beside this file.
"""
import sys


def rows() -> list[list[int]]:
    """A fresh grid"""
    return [[1, 2]]


def main() -> None:
    """Write into a grid nothing keeps"""
    rows()[0][0] = len(sys.argv)
    print(rows())


if __name__ == '__main__':
    main()
