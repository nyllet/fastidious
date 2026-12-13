"""Verify that len() of a tuple is asked of a name

A tuple's width is part of its type, so len() of one is written as the number. A
call that builds the tuple would be left out with it, and whatever else it does
with it.

The expected diagnostic is checked in beside this file.
"""
import sys


def pair(count: int) -> tuple[int, str]:
    """Build a pair, and say so"""
    print("built")
    return (count, "x")


def main() -> None:
    """Ask the width of a pair built on the spot"""
    print(len(pair(len(sys.argv))))


if __name__ == '__main__':
    main()
