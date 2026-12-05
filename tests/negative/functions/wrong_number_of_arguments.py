"""A call that passes a number of arguments the declaration cannot take

The same counting applies wherever a call meets a declaration, so all three shapes are
here: a plain function, a method reached through an object, and a parameter with a
default, which makes what a call may pass a range rather than a number.

`greet` declares one parameter and is given two. `speak` declares none besides the
`self` its object supplies, and is given one. `shout` has a default, so it takes one
argument or two, and three is still too many - the message says the range, because
saying "2 arguments" of a function that happily takes 1 would be a lie.

**mypy refuses all three** and pylint reports `E1121 too-many-function-args`, so this
is the floor.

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


def greet(name: str) -> None:
    """Greet one person"""
    print('hello ' + name)


def shout(name: str, loud: bool = False) -> None:
    """Greet one person, perhaps loudly"""
    print(name)
    print(loud)


def main() -> None:
    """Call all three wrongly"""
    greet('alpha', 'beta')
    shout('gamma', True, 3)
    dog = Dog('Rex')
    dog.speak('extra')


if __name__ == '__main__':
    main()
