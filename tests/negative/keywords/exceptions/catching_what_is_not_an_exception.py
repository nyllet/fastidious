"""Verify that an except clause names a class derived from Exception

'Point' derives from nothing. python only finds out when an exception reaches the
handler, and raises TypeError then; mypy and pylint E0712 catching-non-exception
refuse it as it stands. c++ would catch a Point just as readily, which python
never throws.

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
    """Catch a point"""
    try:
        print(Point().moved(1))
    except Point as e:
        print(e.x)


if __name__ == '__main__':
    main()
