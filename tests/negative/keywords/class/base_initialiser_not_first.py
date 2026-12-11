"""Verify that a derived class's constructor builds its base before anything else

c++ builds a base in the constructor's initializer list, which runs before the body,
so a 'super().__init__(...)' below another statement has nowhere to go. python runs
it where it stands, and mypy and pylint both accept that.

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
        """Remember the breed, and only then let the base keep the name"""
        self.breed = breed
        super().__init__(name)

    def description(self) -> str:
        """Say what breed this is"""
        return f"{self.name} is a {self.breed}."


def main() -> None:
    """Build a dog"""
    print(Dog("Buddy", "Beagle").description())


if __name__ == '__main__':
    main()
