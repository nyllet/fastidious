"""Verify that '+=' on an attribute __init__ has not given a value yet is refused

`self.ingredients += ingredients` reads `self.ingredients` before adding to it, and
nothing has set it: python raises AttributeError, mypy says the class has no such
attribute and pylint says E1101 no-member. Its sentence is the one borrowed. Inside a
block of __init__ it is just as unset, which Tally shows.

The expected diagnostic is checked in beside this file.
"""


class Pizza:
    """A pizza and what is on it"""

    def __init__(self, ingredients: list[str]) -> None:
        """Add the ingredients to a list that is never started"""
        self.ingredients += ingredients

    def describe(self) -> str:
        """Say how many ingredients there are"""
        return f"This pizza has {len(self.ingredients)} ingredients"


class Tally:
    """A count that may be started at one"""

    def __init__(self, started: bool) -> None:
        """Add to the count before it is set"""
        if started:
            self.count += 1
        self.count = 0


def main() -> None:
    """Describe a pizza"""
    print(Pizza(["cheese"]).describe())
    print(Tally(True).count)


if __name__ == '__main__':
    main()
