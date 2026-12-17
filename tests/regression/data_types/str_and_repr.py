"""str() and repr() of each kind of value fastidious can write as text

python defines str(x) and repr(x) as what f"{x}" and f"{x!r}" write, and that is how
each is lowered: as the one placeholder of an f-string. A number goes through
std::to_string, or the runtime header for a float, a container through the runtime
header, an exception through its what(), and an object through its operator<< - or,
for repr(), its __repr__, which is a method of its own beside a __str__.
"""

GREETING = "hi"


class Card:
    """A playing card"""

    def __init__(self, rank: str) -> None:
        """Deal it"""
        self.rank = rank

    def __str__(self) -> str:
        """As a player says it"""
        return "the " + self.rank

    def __repr__(self) -> str:
        """As it is built"""
        return "Card(" + repr(self.rank) + ")"


def main() -> None:
    """Turn each kind into text"""
    count = 3
    ratio = 2.0
    word = "it's"
    names = [word, GREETING]
    ace = Card("ace")
    line = str(count) + " " + str(ratio) + " " + str(names) + " " + str(ace)
    print(line)
    shown = repr(count) + " " + repr(word) + " " + repr(GREETING) + " " + repr(ace)
    print(shown)
    try:
        raise ValueError("bad")
    except ValueError as error:
        message = str(error)
        print(message)
    print(len(str(count * 100)))


if __name__ == '__main__':
    main()
