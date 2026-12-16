"""Verify that a list is not printed when its elements' class has no __repr__

python writes each element of a container with __repr__, which a class with only a
__str__ does not have, so the list prints as '[<__main__.Thing object at 0x7f...>]':
an address that changes from run to run.

The expected diagnostic is checked in beside this file.
"""


class Thing:
    """Something with a number"""

    def __init__(self) -> None:
        """Start at one"""
        self.number = 1

    def __str__(self) -> str:
        """The number"""
        return f"{self.number}"


def main() -> None:
    """Print a thing on its own, and in a list"""
    thing = Thing()
    print(thing)
    print([thing])


if __name__ == '__main__':
    main()
