"""A class's name standing where a value is wanted

A class name becomes a type in the generated c++, which may stand in front of a call's
brackets or before the dot of a class attribute and nowhere else. The four shapes here
put it elsewhere, and without this rule each one reaches the c++ compiler instead.

pylint scores this file 10.00/10. mypy catches one of the four, `take(Point)` being a
`type[Point]` where an `int` is declared, and accepts the other three.

The expected diagnostics are checked in beside this file.
"""


class Point:
    """A point with a coordinate"""

    def __init__(self) -> None:
        """Start at one"""
        self.x = 1


def take(value: int) -> int:
    """Answer what it is given"""
    return value


def main() -> None:
    """Stand a class where a value belongs, four ways"""
    here = Point()
    print(here.x)
    alias = Point
    print(alias().x)
    print(Point)
    print(take(Point))
    things = [Point]
    print(len(things))


if __name__ == '__main__':
    main()
