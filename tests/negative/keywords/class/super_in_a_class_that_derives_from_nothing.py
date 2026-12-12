"""Verify that 'super()' is refused in a class with no base

'Cat' derives from nothing fastidious knows, so there is no base for 'super()' to
name. python looks 'speak' up on object and raises AttributeError, and mypy says
'"speak" undefined in superclass'.

The expected diagnostic is checked in beside this file.
"""


class Cat:
    """A cat with a name"""

    def __init__(self, name: str) -> None:
        """Remember the name"""
        self.name = name

    def speak(self) -> str:
        """Ask a base that is not there to speak first"""
        return super().speak() + f" {self.name} purrs."


def main() -> None:
    """Make a cat speak"""
    print(Cat("Tom").speak())


if __name__ == '__main__':
    main()
