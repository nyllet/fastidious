"""Verify that only an exception can be raised

'Point' derives from nothing, so raising one is a TypeError in python - exceptions
must derive from BaseException - and mypy says the same. c++ would throw it all the
same, any type being throwable there, which is the difference the rule closes.

The expected diagnostic is checked in beside this file.
"""


class Point:
    """A point with a coordinate"""

    def __init__(self) -> None:
        """Start at one"""
        self.x = 1

    def moved(self, step: int) -> int:
        """Answer the coordinate a step away"""
        return self.x + step


def main() -> None:
    """Raise a point"""
    print(Point().moved(1))
    raise Point()


if __name__ == '__main__':
    main()
