"""Verify that an object of one class is not stored where another is held

A Rock is no Animal: neither derives from the other, so c++ has no conversion
between them at all. python stores it regardless and fails only when something
asks it for an Animal's attribute. mypy says 'Incompatible types in assignment
(expression has type "Rock", variable has type "Animal")', and pylint E1101
no-member of the call that follows.

The expected diagnostic is checked in beside this file.
"""


class Animal:
    """Something with a name"""

    def __init__(self, name: str) -> None:
        """Remember the name"""
        self.name = name

    def speak(self) -> str:
        """Make a sound"""
        return f"{self.name} makes a sound."


class Rock:
    """Something that only weighs"""

    def __init__(self) -> None:
        """Start at three"""
        self.weight = 3

    def weigh(self) -> int:
        """Say how heavy"""
        return self.weight


def main() -> None:
    """Keep a rock where an animal is held"""
    pet: Animal = Rock()
    print(pet.speak())


if __name__ == '__main__':
    main()
