"""Verify that a method called through its class with nothing to call it on is refused

`Counter.bumped()` names a method through the class and hands it no object at all, so
there is no 'self' for it to run on: python raises TypeError for the missing argument
and mypy says the same. tests/negative/keywords/class/method_called_on_the_class.py is
the shape that hands it something that is not one.

The expected diagnostic is checked in beside this file.
"""


class Counter:
    """A counter"""

    def __init__(self) -> None:
        """Start at zero"""
        self.total = 0

    def bumped(self) -> int:
        """Answer the total plus one"""
        return self.total + 1


def main() -> None:
    """Call the method through the class with no object"""
    print(Counter.bumped())


if __name__ == '__main__':
    main()
