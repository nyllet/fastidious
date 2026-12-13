"""Verify that a tuple is not asked for a method it does not have

python raises AttributeError, and mypy refuses it. std::tuple has no members to
call at all.

The expected diagnostic is checked in beside this file.
"""
import sys


def main() -> None:
    """Append to a pair"""
    pair = (len(sys.argv), "x")
    pair.append(3)
    print(pair)


if __name__ == '__main__':
    main()
