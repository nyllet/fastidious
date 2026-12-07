"""Verify that a decorator other than '@staticmethod' is refused

python builds a decorator by calling it with the function below it and binding the
name to whatever comes back, which has no translation here: the generated c++ holds a
member function, and there is nothing to call and nothing to rebind. What
'@staticmethod' says about a method is something c++ has a word of its own for, which
is why that one is read.

**python runs this, mypy --strict is clean and pylint scores it 10.00/10**, so the
refusal is fastidious's own.

'@classmethod' is what this file is written with because it is the decorator a python
author reaches for next, and `tests/backlog/decorators/classmethod.py` is the program
waiting for it. The day one lands, this test wants a decorator that is still refused,
or it quietly stops testing anything.
"""


class Pizza:
    """A pizza"""

    def __init__(self, ingredients: list[str]) -> None:
        """Start with what is on it"""
        self.ingredients = ingredients

    def describe(self) -> str:
        """Say how much is on it"""
        return f"This pizza has {len(self.ingredients)} ingredients"

    @classmethod
    def pepperoni(cls) -> Pizza:
        """Build the one everybody orders"""
        return cls(["tomato sauce", "mozzarella", "pepperoni"])


def main() -> None:
    """Build a pizza through the class method"""
    print(Pizza.pepperoni().describe())


if __name__ == '__main__':
    main()
