"""A list unpacked into two names

    for left, right in grid:

**python runs it**, since each list here happens to hold two numbers, and mypy accepts
it, a list's length being something it does not check. c++ unpacks with a structured
binding, which has to know while compiling how many parts there are, and a list's
length is known only when the program runs. A tuple of two says it in its type, and is
what fastidious unpacks. The diagnostic is checked in beside this file.
"""


def main() -> None:
    """Try to unpack lists of two into two names"""
    grid = [[1, 2], [3, 4]]
    for left, right in grid:
        print(left, right)


if __name__ == '__main__':
    main()
