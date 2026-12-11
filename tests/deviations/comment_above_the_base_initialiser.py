"""A comment above 'super().__init__' moves with it into the initializer list

The call is not a statement of the constructor's body in the generated c++, so the
comment written above it, and one beside it, go where the base is built rather than
staying at the top of a body that no longer holds the call.

It is a deviation only because a comment on a line of its own is a statement here,
which tests/deviations/standalone_comment.py explains.
"""


class Animal:
    """Something with a name"""

    def __init__(self, name: str) -> None:
        """Remember the name"""
        self.name = name

    def introduction(self) -> str:
        """Say who this is"""
        return f"This is {self.name}."

    def greeting(self, other: str) -> str:
        """Greet someone by name"""
        return f"{self.name} greets {other}."


class Dog(Animal):
    """An animal of some breed"""

    def __init__(self, name: str, breed: str) -> None:
        """Let the base keep the name, and remember the breed"""
        # the base is built first
        super().__init__(name)  # with only the name
        self.breed = breed

    def description(self) -> str:
        """Say who this is"""
        return f"{self.name} is a {self.breed}."


def main() -> None:
    """Build a dog"""
    my_dog = Dog("Buddy", "Beagle")
    print(my_dog.introduction())
    print(my_dog.description())
    print(my_dog.greeting("Rex"))


if __name__ == '__main__':
    main()
