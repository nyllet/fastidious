"""Verify that a method called through its class runs only on an object of that class

'Animal.speak(stone)' hands a Rock to a method that expects an Animal for 'self'. c++
has no such call: 'stone.Animal::speak()' names a function Rock does not have. mypy
says 'Argument 1 to "speak" of "Animal" has incompatible type "Rock"; expected
"Animal"', and python only fails once 'speak' reads an attribute the Rock lacks.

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
    """Ask a rock to speak the way an animal does"""
    stone = Rock()
    print(stone.weigh())
    print(Animal.speak(stone))


if __name__ == '__main__':
    main()
