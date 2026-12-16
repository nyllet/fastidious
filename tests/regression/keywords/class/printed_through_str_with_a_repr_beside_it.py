"""A class with both __str__ and __repr__, each printed where python prints it

print() and an f-string placeholder write __str__, and the element of a printed
container is written with __repr__. So __str__ is the class's operator<<, and __repr__
a method called repr() beside it, which is what the runtime header asks an element for
before trying its operator<<.

How the two methods are written is the subject, so the generated c++ is pinned beside
this file.
"""


class Card:
    """A playing card"""

    def __init__(self, rank: str, suit: str) -> None:
        """Deal it"""
        self.rank = rank
        self.suit = suit

    def __str__(self) -> str:
        """As a player says it"""
        return f"{self.rank} of {self.suit}"

    def __repr__(self) -> str:
        """As it is built"""
        return f"Card('{self.rank}', '{self.suit}')"


def main() -> None:
    """Print a hand"""
    ace = Card("ace", "spades")
    print(ace)
    print(f"drew the {ace}")
    print([ace, Card("two", "hearts")])


if __name__ == '__main__':
    main()
