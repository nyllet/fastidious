"""Verify that a derived class's constructor builds its base

c++ builds a base before the constructor's body runs, from the arguments its
initializer list gives it, and a base whose constructor takes some cannot be built
without them. python runs the body without the base's __init__ and leaves 'name'
unset, which is pylint's W0231 super-init-not-called.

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

    def __init__(self, breed: str) -> None:
        """Remember the breed, and never the name"""
        self.breed = breed

    def description(self) -> str:
        """Say what breed this is"""
        return f"A {self.breed}."


def main() -> None:
    """Build a dog"""
    print(Dog("Beagle").description())


if __name__ == '__main__':
    main()
