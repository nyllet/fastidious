"""Verify that len() is not asked of a number

python raises TypeError, "object of type 'int' has no len()", and mypy refuses it.

The expected diagnostic is checked in beside this file.
"""
import sys


def main() -> None:
    """Ask a count for its length"""
    count = len(sys.argv)
    print(len(count))


if __name__ == '__main__':
    main()
