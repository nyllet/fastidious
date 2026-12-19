"""Verify what a returned function may not take with it

A returned function keeps a copy of each name it uses, taken where it is defined, and
python reads the name when the function is called. The two agree only about a name
nothing changes afterwards, whether by assigning it or by changing what it holds. self
would be copied rather than shared, and a Callable parameter only refers to what the
caller passed. What does not fit the declaration, or is not a function at all, is
refused in mypy's words.

The expected diagnostic is checked in beside this file.
"""

from collections.abc import Callable


class Box:
    """A box of a size"""

    def __init__(self) -> None:
        """Make it"""
        self.size = 1

    def measurer(self) -> Callable[[int], int]:
        """Measure by the box"""
        return lambda value: value * self.size


def changing(step: int) -> Callable[[int], int]:
    """Add a total that changes after the lambda"""
    total = step
    total += 1
    return lambda value: value + total


def growing() -> Callable[[], int]:
    """Count a list that grows after the def"""
    items = [1]

    def count() -> int:
        return len(items)

    items.append(2)
    return count


def wrapped(function: Callable[[int], int]) -> Callable[[int], int]:
    """Call the parameter later"""
    return lambda value: function(value) + 1


def wrong() -> Callable[[int], int]:
    """Answer text"""
    return lambda value: f"{value}"


def main() -> None:
    """Call them all"""
    print(Box().measurer()(2), changing(1)(1), growing()(), wrapped(wrong())(1))
    print(len("ab")(1))


if __name__ == '__main__':
    main()
