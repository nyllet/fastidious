"""Verify that __repr__ is not called by name

pylint says C2801 unnecessary-dunder-call, and in the c++ there is no method of that
name to call: __repr__ becomes the class's operator<<.

The expected diagnostic is checked in beside this file.
"""


class Thing:
    """Something with a number"""

    def __init__(self) -> None:
        """Start at one"""
        self.number = 1

    def __repr__(self) -> str:
        """The number"""
        return f"Thing({self.number})"


def main() -> None:
    """Call __repr__ by name"""
    print(Thing().__repr__())


if __name__ == '__main__':
    main()
