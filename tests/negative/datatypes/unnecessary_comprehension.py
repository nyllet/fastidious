"""A list or set comprehension that hands back what it walks, as it is

pylint says the same, R1721 unnecessary-comprehension, and points at list(), which has no
c++ meaning yet; a list's copy() is pointed at instead, where there is a list to copy.
For a set it points at set(), which has one.
"""
import sys


def main() -> None:
    """Copy the long way"""
    values: list[int] = [len(sys.argv), 2]
    print([value for value in values])
    print([index for index in range(len(sys.argv))])
    print(sorted({value for value in values}))


if __name__ == '__main__':
    main()
