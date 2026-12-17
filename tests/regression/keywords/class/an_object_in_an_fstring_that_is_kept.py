"""An object in an f-string that is kept in a name rather than printed

Printed, the placeholder streams the object through its operator<<. Kept, the
f-string is a std::string built by concatenation, which an object cannot be added to,
so the object is written to text first, by the same operator<<.
"""


class Point:
    """A point on a line"""

    def __init__(self, x: int) -> None:
        """Place it"""
        self.x = x

    def __repr__(self) -> str:
        """Written the way it is built"""
        return f"Point({self.x})"


def main() -> None:
    """Keep a label naming a point, and print it"""
    origin = Point(0)
    label = f"at {origin}"
    print(label)


if __name__ == '__main__':
    main()
