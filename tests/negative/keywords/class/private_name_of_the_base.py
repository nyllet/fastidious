"""Verify that a derived class does not reach what its base keeps private

python spells '__age' after the class the line is written in, so in 'Dog' it is
'_Dog__age', which no Dog has: AttributeError when the method runs. The c++ member is
private to 'Animal', and the compiler would refuse it there. mypy and pylint both
accept the program.

The expected diagnostic is checked in beside this file.
"""


class Animal:
    """Something with a name and an age"""

    def __init__(self, name: str, age: int) -> None:
        """Remember both"""
        self.name = name
        self.__age = age

    def introduction(self) -> str:
        """Say who this is and how old"""
        return f"{self.name} is {self.__age}."


class Dog(Animal):
    """An animal that ages faster"""

    def __init__(self, name: str, age: int) -> None:
        """Let the base keep both"""
        super().__init__(name, age)

    def dog_years(self) -> int:
        """Reach for the base's private age"""
        return self.__age * 7


def main() -> None:
    """Build a dog"""
    print(Dog("Buddy", 3).dog_years())


if __name__ == '__main__':
    main()
