"""Building a class with arguments its __init__ cannot take

A class is built by running `__init__`, so what a construction may pass is what that
method declares - minus the `self` the object itself supplies. Three shapes are wrong
in three different ways, and without the rule all three reach the c++ compiler, which
answers in terms of initializers and overloads rather than in terms of the python.

`Dog` declares one parameter besides self: two arguments is one too many and none is
one too few. `Plain` declares no `__init__` at all, so it takes nothing, and that is
its own message - there is no parameter list to count against.

**mypy refuses every one** - *Too many arguments for "Dog"* - and pylint reports
`E1121` and `E1120`, so this is the floor rather than fastidious being strict.

The expected diagnostics are checked in beside this file.
"""


class Dog:
    """A dog with a name"""

    def __init__(self, name: str) -> None:
        """Remember the name"""
        self.name = name

    def speak(self) -> None:
        """Say it"""
        print(self.name)


class Plain:
    """A class that declares no __init__"""

    species = "canis"


def main() -> None:
    """Build both the wrong ways"""
    too_many = Dog("Rex", 2)
    too_many.speak()
    too_few = Dog()
    too_few.speak()
    plain = Plain("Rex")
    print(plain.species)


if __name__ == '__main__':
    main()
