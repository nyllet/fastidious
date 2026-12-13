"""Verify that a list of str is not compared with a list of int

No str is ever equal to a number, so the two lists can never be equal: mypy's strict
equality check says so, and c++ has no == between the two element types to compare
them with.

The expected diagnostic is checked in beside this file.
"""
import sys


def main() -> None:
    """Compare a list of words with a list of counts"""
    words = ["one", "two"]
    counts = [len(sys.argv), 2]
    if words == counts:
        print("equal")


if __name__ == '__main__':
    main()
