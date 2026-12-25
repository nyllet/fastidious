"""Shapes for another module to reach through this module's name"""

SIDES = 4


class Square:
    """A square of some side"""

    def __init__(self, side: int) -> None:
        """Give it its side"""
        self.side = side

    def area(self) -> int:
        """The area it covers"""
        return self.side * self.side


def unit() -> Square:
    """The square of side one"""
    return Square(1)
