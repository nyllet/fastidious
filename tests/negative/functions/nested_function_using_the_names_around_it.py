"""Verify that a nested function does not use the names of the function around it yet

A nested function is written as a lambda that captures nothing, so the enclosing
function's parameters, its variables, the functions nested beside it and, in a method,
'self' are all out of its reach. Assigning one is refused as well: python would make
it a new local of the nested function, where c++ would see the outer one.

Capturing them is the next step, and these become regression tests with it.

The expected diagnostic is checked in beside this file.
"""


def scaled(count: int, factor: int) -> int:
    """Read a parameter and a variable of the function around"""
    offset = 1

    def times(value: int) -> int:
        return value * factor + offset

    return times(count)


def renamed(count: int) -> int:
    """Assign a name the function around already has"""
    total = count

    def doubled(value: int) -> int:
        total = value * 2
        return total

    return doubled(count) + total


def counted(count: int) -> int:
    """Add to a name of the function around"""
    total = count

    def bump(value: int) -> int:
        total += value
        return value

    return bump(count) + total


def chained(count: int) -> int:
    """Call a function nested beside this one"""

    def twice(value: int) -> int:
        return value * 2

    def four_times(value: int) -> int:
        return twice(twice(value))

    return four_times(count)


class Box:
    """A box of a size"""

    def __init__(self, size: int) -> None:
        """Make it"""
        self.size = size

    def area(self) -> int:
        """Reach the object from a nested function"""

        def squared() -> int:
            return self.size * self.size

        return squared()


def main() -> None:
    """Call each"""
    print(scaled(2, 3), renamed(2), counted(2), chained(2), Box(2).area())


if __name__ == '__main__':
    main()
