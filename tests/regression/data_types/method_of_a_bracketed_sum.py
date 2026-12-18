"""A method called on two strs joined in brackets

A member binds tighter than any operator in c++ as in python, so the sum is kept in
its brackets for the method to be asked of all of it rather than of its last part.
"""

import sys


def main() -> None:
    """Ask whether the joined text starts as it should"""
    greeting = "ab"
    name = sys.argv[0]
    if (greeting + name).startswith("a"):
        print("starts with a")
    if not (name + greeting).endswith("a"):
        print("does not end with a")


if __name__ == '__main__':
    main()
