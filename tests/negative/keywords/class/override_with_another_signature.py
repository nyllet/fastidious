"""Verify that an override takes and answers what the method it replaces does

'Dog.speak' takes an argument the base's 'speak' does not, and 'Dog.size' answers a
str where the base's answers an int. In c++ neither overrides anything: each is a
second function beside the base's, and a call through an Animal never reaches it.
mypy refuses both - 'Signature of "speak" incompatible with supertype "Animal"' and
'Return type "str" of "size" incompatible with return type "int"'.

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

    def size(self) -> int:
        """Say how long the name is"""
        return len(self.name)


class Dog(Animal):
    """An animal that barks, loudly if asked"""

    def speak(self, loud: bool) -> str:
        """Bark"""
        if loud:
            return f"{self.name} BARKS!"
        return f"{self.name} barks!"

    def size(self) -> str:
        """Say how big a dog this is"""
        return "large"


def main() -> None:
    """Make a dog speak"""
    print(Dog("Buddy").speak(True))
    print(Dog("Rex").size())


if __name__ == '__main__':
    main()
