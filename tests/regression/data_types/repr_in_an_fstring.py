"""'!r' in an f-string placeholder, which writes what repr() gives

python's repr() and str() agree on a number and a container, so '!r' changes only a
str, which it quotes the way a str is quoted inside a list, and an object, which it
writes with __repr__ - a method of its own where the class has a __str__ as well,
and its operator<< where it has only the __repr__. Both go through to_repr() in the
runtime header, the function that writes an element of a container. A spec pads the
text repr() gave, as it pads any str.

How each placeholder is written is the subject, so the generated c++ is pinned
beside this file.
"""

GREETING = "hi"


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
        return f"Card({self.rank!r}, {self.suit!r})"


class Pip:
    """A dot on a die"""

    def __init__(self, at: int) -> None:
        """Place it"""
        self.at = at

    def __repr__(self) -> str:
        """As it is built"""
        return f"Pip({self.at!r})"


def main() -> None:
    """Show each kind through !r"""
    ace = Card("ace", "spades")
    name = "it's"
    print(f"{ace} is {ace!r}")
    print(f"{name!r} {GREETING!r}")
    count = 3
    ratio = 2.0
    names = [name, GREETING]
    print(f"{count!r} {ratio!r} {names!r}")
    print(f"[{name!r:>8}]")
    kept = f"{Pip(4)!r} and {ace!r}"
    print(kept)


if __name__ == '__main__':
    main()
