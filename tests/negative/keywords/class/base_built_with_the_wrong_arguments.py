"""Verify that a base is built with the arguments its constructor takes

python raises TypeError and mypy says 'Too many arguments for "__init__" of
"Animal"'. In c++ the call is the derived constructor's initializer list, and left
alone the compiler would be the one to say so.

The expected diagnostic is checked in beside this file.
"""


class Animal:
    """Something with a name"""

    def __init__(self, name: str) -> None:
        """Remember the name"""
        self.name = name

    def introduction(self) -> str:
        """Say who this is"""
        return f"This is {self.name}."


class Dog(Animal):
    """An animal of some breed"""

    def __init__(self, name: str, breed: str) -> None:
        """Hand the base the breed as well"""
        super().__init__(name, breed)

    def description(self) -> str:
        """Say who this is"""
        return f"{self.name} is a dog."


def main() -> None:
    """Build a dog"""
    print(Dog("Buddy", "Beagle").description())


if __name__ == '__main__':
    main()
