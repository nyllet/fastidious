"""Verify that a derived object is not copied into a place declared for its base

python keeps the object itself wherever it goes, so 'pet.speak()' still barks. c++
keeps a value of the declared class, so a Dog stored where an Animal is held is cut
down to its Animal part and forgets its override: object slicing. The four shapes
here are each such a copy - a variable, an element of a list literal, an append and
a return. mypy and pylint accept all four, a Dog being an Animal.

A Dog handed to a function taking an Animal is not refused: the parameter is a
reference, which reaches the whole object.

The expected diagnostics are checked in beside this file.
"""


class Animal:
    """Something with a name that makes a sound"""

    def __init__(self, name: str) -> None:
        """Remember the name"""
        self.name = name

    def speak(self) -> str:
        """Make a sound"""
        return f"{self.name} makes a sound."


class Dog(Animal):
    """An animal that barks"""

    def speak(self) -> str:
        """Bark"""
        return f"{self.name} barks!"


def adopt() -> Animal:
    """Hand over a dog as an animal"""
    return Dog("Rex")


def main() -> None:
    """Keep dogs where animals are held, four ways"""
    pet: Animal = Dog("Buddy")
    print(pet.speak())
    pets: list[Animal] = [Dog("Max"), Animal("Felix")]
    pets.append(Dog("Bella"))
    print(len(pets))
    print(adopt().speak())


if __name__ == '__main__':
    main()
