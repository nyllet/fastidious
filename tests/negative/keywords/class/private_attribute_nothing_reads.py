"""A private attribute nothing in the class reads

Valid python, and mypy --strict accepts it. pylint does not: W0238
unused-private-member. Neither does clang, which refuses the private field it
becomes (-Wunused-private-field) - only the class can read it, so a field the
class never reads is one nothing will. `__name` is read and is fine; `__age` is
only ever assigned. Assigning an element of one counts as reading it, as it
does in pylint and in c++, which is what `__scores` is here for.
"""


class Dog:
    """A dog defined as a class"""

    def __init__(self, name: str, age: int) -> None:
        """Remember the name and the age"""
        self.__name = name
        self.__age = age
        self.__scores = [0, 0]

    def bark(self) -> str:
        """Create and return a woof"""
        return f"{self.__name} says woof!"

    def score(self, points: int) -> None:
        """Keep the latest score"""
        self.__scores[0] = points


def main() -> None:
    """Create a dog and make it bark"""
    my_dog = Dog("Rex", 3)
    my_dog.score(2)
    print(my_dog.bark())


if __name__ == '__main__':
    main()
