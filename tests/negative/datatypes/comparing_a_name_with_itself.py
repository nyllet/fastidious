"""Verify that a name is not compared with itself

It has the same answer every run: pylint says R0124 comparison-with-itself, and gcc
refuses it for a number (-Wtautological-compare).

The expected diagnostic is checked in beside this file.
"""
import sys


def main() -> None:
    """Compare a count with itself"""
    count = len(sys.argv)
    if count <= count:
        print(count)


if __name__ == '__main__':
    main()
