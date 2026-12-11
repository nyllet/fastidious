"""Verify that a class with __del__ is not derived from yet

A class that ends is moved rather than copied, by a move constructor fastidious
writes, and that constructor does not yet move a base along with the members. The
same goes for a context manager, whose __exit__ becomes the destructor.

The expected diagnostic is checked in beside this file.
"""


class Animal:
    """Something with a name, that says goodbye"""

    def __init__(self, name: str) -> None:
        """Remember the name"""
        self.name = name

    def __del__(self) -> None:
        """Say goodbye"""
        print(f"Goodbye, {self.name}.")


class Dog(Animal):
    """An animal of some breed"""

    def __init__(self, name: str, breed: str) -> None:
        """Let the base keep the name, and remember the breed"""
        super().__init__(name)
        self.breed = breed

    def description(self) -> str:
        """Say who this is"""
        return f"{self.name} is a {self.breed}."


def main() -> None:
    """Build a dog"""
    print(Dog("Buddy", "Beagle").description())


if __name__ == '__main__':
    main()
