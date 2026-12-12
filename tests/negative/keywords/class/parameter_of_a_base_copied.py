"""Verify that a parameter of a class something derives from is not copied

'pet' is declared an Animal and may be handed a Dog, which reaches the function
whole, the parameter being a reference. Copying it keeps a value of the declared
class, so the copy is cut down to its Animal part and forgets the override - into a
local, into an attribute or as what a function returns alike. python keeps the
object itself in all three, and mypy and pylint accept them.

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


class Owner:
    """Someone who keeps an animal"""

    def __init__(self, pet: Animal) -> None:
        """Keep a copy of the animal"""
        self.pet = pet

    def call(self) -> str:
        """Call the animal"""
        return self.pet.speak()


def echo(pet: Animal) -> str:
    """Let a copy of the animal speak"""
    copy = pet
    return copy.speak()


def same(pet: Animal) -> Animal:
    """Answer the animal it was given"""
    return pet


def main() -> None:
    """Copy a dog three ways after handing it over as an animal"""
    buddy = Dog("Buddy")
    print(echo(buddy))
    print(same(buddy).speak())
    print(Owner(buddy).call())


if __name__ == '__main__':
    main()
