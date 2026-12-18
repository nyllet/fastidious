"""Verify that '==' is refused over a class that declares __eq__

python calls the class's __eq__. c++ would have to be given an operator== written from
it, which fastidious does not write yet - and comparing the objects any other way would
answer a different question than the one the class says '==' asks.

The expected diagnostic is checked in beside this file.
"""


class Point:
    """A point on a line"""

    def __init__(self, position: int) -> None:
        """Place it"""
        self.position = position

    def __eq__(self, other: Point) -> bool:
        """Whether the two are in the same place"""
        return self.position == other.position


def main() -> None:
    """Compare two points"""
    print(Point(1) == Point(1))


if __name__ == '__main__':
    main()
