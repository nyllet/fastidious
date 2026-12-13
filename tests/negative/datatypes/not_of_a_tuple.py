"""Verify that 'not' is not asked of a tuple

A tuple's width is part of its type, so whether it is empty is known before the
program runs, as it is where a tuple stands alone as a condition:
tests/negative/datatypes/a_tuple_as_a_condition.py.

The expected diagnostic is checked in beside this file.
"""
import sys


def main() -> None:
    """Ask whether a pair is empty"""
    pair = (len(sys.argv), "x")
    print(not pair)


if __name__ == '__main__':
    main()
