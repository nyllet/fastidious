"""Verify that a derived class does not replace how its base is printed

__str__ becomes an operator<<, which is a friend function and not virtual, so a
derived object reached through its base would still be written by the base's.

The expected diagnostic is checked in beside this file.
"""


class Animal:
    """Something alive"""

    def __init__(self, name: str) -> None:
        """Name it"""
        self.name = name

    def __str__(self) -> str:
        """Its name"""
        return self.name


class Dog(Animal):
    """An animal that barks"""

    def __init__(self, name: str) -> None:
        """Name the dog"""
        super().__init__(name)

    def __str__(self) -> str:
        """Its name, as a dog"""
        return "dog " + self.name


def main() -> None:
    """Print a dog"""
    print(Dog("Rex"))


if __name__ == '__main__':
    main()
