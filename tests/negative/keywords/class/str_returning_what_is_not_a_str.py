"""Verify that a __str__ answering something other than a str is refused

python calls `__str__` for the text of an object, and raises TypeError when it answers
anything else. mypy's sentence is the one borrowed.

The expected diagnostic is checked in beside this file.
"""


class Dog:
    """A dog with an age"""

    def __init__(self) -> None:
        """Start at three"""
        self.age = 3

    def __str__(self) -> int:
        """Answer the age, which is not text"""
        return self.age


def main() -> None:
    """Print a dog"""
    print(Dog())


if __name__ == '__main__':
    main()
