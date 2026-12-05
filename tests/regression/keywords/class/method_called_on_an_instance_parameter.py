"""Calling a method on an instance a function was handed

A class instance is passed by const reference, and c++ lets a const reference call only
a **const** method - so without this a function given an instance could call none of its
methods, whatever they did: *passing 'const Dog' as 'this' argument discards qualifiers*.

The way out is the one c++ asks for, and it is decided from the python: a method that
writes nothing of its instance is written `const`. Every method here has to use `self`
or be refused, but **using it and writing to it are different questions**, and the
second is what decides. The other half of that rule already exists for a container,
where the body changing one is what makes the parameter a plain reference.

Writing to the instance is any of: replacing an attribute, changing what one holds, or
handing one to something that changes it. Changing a **local** is none of them, which
`counts_without_changing` is here to say.

**Reaching a sibling counts too**, and that is why the answer cannot be given method by
method: c++ refuses a const method that calls a non-const one, and binds no order on
which may call which, so `describe` below calls a method declared after it. The answer
is settled once the whole class has been walked.

`const` cannot be seen by running the program, so what fastidious wrote is checked in
beside this file. That pin is the test; the output only says the program still works.
"""


class Dog:
    """A dog with a name and a list of tricks"""

    def __init__(self, name: str) -> None:
        """Remember the name"""
        self.name = name
        self.tricks = [1, 2]

    def describe(self) -> None:
        """Read the instance, and reach a sibling declared below"""
        print(self.name)
        self.say_how_many()

    def say_how_many(self) -> None:
        """Read what an attribute holds"""
        print(len(self.tricks))

    def counts_without_changing(self) -> None:
        """Change a local, which is nothing of the instance"""
        spare = [1, 2]
        spare.append(3)
        print(len(spare))
        print(self.name)

    def learn(self, trick: int) -> None:
        """Write to what an attribute holds, so this one is not const"""
        self.tricks.append(trick)


def introduce(dog: Dog) -> None:
    """Ask an instance this function was handed to speak"""
    dog.describe()
    dog.counts_without_changing()


def main() -> None:
    """Build a dog, change it, then hand it over"""
    rex = Dog("rex")
    rex.learn(3)
    introduce(rex)


if __name__ == '__main__':
    main()
