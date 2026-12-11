"""Verify that a class derives only from a class declared above it

'Animal' is declared below 'Dog', which python answers with a NameError when the
module is loaded, and pylint with E0601 used-before-assignment. mypy accepts it. A
class from another module, or one of python's own, is not understood as a base yet
either.

The expected diagnostic is checked in beside this file.
"""


class Dog(Animal):
    """An animal of some breed"""

    def __init__(self, name: str) -> None:
        """Let the base keep the name"""
        super().__init__(name)

    def description(self) -> str:
        """Say who this is"""
        return f"{self.name} is a dog."


class Animal:
    """Something with a name"""

    def __init__(self, name: str) -> None:
        """Remember the name"""
        self.name = name

    def introduction(self) -> str:
        """Say who this is"""
        return f"This is {self.name}."


def main() -> None:
    """Build a dog"""
    print(Dog("Buddy").description())


if __name__ == '__main__':
    main()
