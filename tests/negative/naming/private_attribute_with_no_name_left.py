"""Verify that a private attribute keeps a name once its underscores are dropped

`self.__9` is a private attribute to python. c++ says private with an access
specifier rather than with underscores, so they are dropped from the name - which
leaves '9', and that is a number, not a name.

The expected diagnostic is checked in beside this file.
"""


class Cat:
    """A cat and how many lives it has"""

    def __init__(self) -> None:
        """Give it its lives"""
        self.__9 = 9

    def lives(self) -> int:
        """How many lives it has"""
        return self.__9


def main() -> None:
    """Count a cat's lives"""
    print(Cat().lives())


if __name__ == '__main__':
    main()
