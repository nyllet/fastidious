"""Verify that a number is not assigned into by position

python raises TypeError, "'int' object does not support item assignment".

The expected diagnostic is checked in beside this file.
"""
import sys


def main() -> None:
    """Assign into a count"""
    count = len(sys.argv)
    count[0] = 3
    print(count)


if __name__ == '__main__':
    main()
