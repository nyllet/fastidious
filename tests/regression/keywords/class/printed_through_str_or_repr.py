"""An object printed through its __str__, or its __repr__ where it has no __str__

print() and an f-string placeholder write what str() gives, which is __str__, or
__repr__ for a class that has no __str__. Either becomes the class's operator<<, a
friend writing to the stream it is given: each 'return value' streams the value, so
a method with several returns still works. The element of a printed container is
written with __repr__, so a list of a class with __repr__ prints too.

A class that only inherits its __str__ prints through its base's operator<<, as python
calls the base's __str__.

How the two methods are written is the subject, so the generated c++ is pinned beside
this file.
"""


class Point:
    """A point on a grid"""

    def __init__(self, x: int, y: int) -> None:
        """Place it"""
        self.x = x
        self.y = y

    def __repr__(self) -> str:
        """Written the way it is built"""
        return f"Point({self.x}, {self.y})"


class Temperature:
    """A temperature in degrees"""

    def __init__(self, degrees: float) -> None:
        """Measure it"""
        self.degrees = degrees

    def is_freezing(self) -> bool:
        """Whether water freezes at it"""
        return self.degrees <= 0

    def __str__(self) -> str:
        """In words"""
        if self.is_freezing():
            return "freezing at " + f"{self.degrees}"
        return f"{self.degrees} degrees"


class Reading(Temperature):
    """A temperature somebody wrote down"""

    def __init__(self, degrees: float, place: str) -> None:
        """Note where"""
        super().__init__(degrees)
        self.place = place


def main() -> None:
    """Print each of them"""
    origin = Point(0, 0)
    print(origin)
    print(f"from {origin} to {Point(2, 3)}")
    print([origin, Point(1, -1)])
    print(Temperature(21.5))
    print(Temperature(-3.0))
    reading = Reading(4.0, "garden")
    print(reading, reading.place)


if __name__ == '__main__':
    main()
