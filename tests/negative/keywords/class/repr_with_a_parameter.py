"""Verify that __repr__ takes nothing but self

python calls it with nothing else, so a second parameter could never be given a
value; the operator<< it becomes is given the stream and the object, and nothing more.

The expected diagnostic is checked in beside this file.
"""


class Thing:
    """Something with a number"""

    def __init__(self) -> None:
        """Start at one"""
        self.number = 1

    def __repr__(self, _wide: bool) -> str:
        """The number"""
        return f"Thing({self.number})"


def main() -> None:
    """Make a thing"""
    thing = Thing()
    print(thing.number)


if __name__ == '__main__':
    main()
