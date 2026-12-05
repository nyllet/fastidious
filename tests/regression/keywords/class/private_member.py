"""Show that a name with two leading underscores becomes a private c++ member"""


class Card:
    """A card that keeps its pin to itself"""
    __SECRET = "shh"

    def __init__(self, owner: str, pin: int):
        self.owner = owner
        self.__pin = pin

    def describe(self) -> str:
        """Describe the card without giving the pin away"""
        return f"{self.owner} has a pin worth {self.__doubled()} twice over"

    def whisper(self) -> str:
        """Repeat the class secret"""
        return self.__SECRET

    def __doubled(self) -> str:
        twice = self.__pin * 2
        return f"{twice}"


def main() -> None:
    """make a card and let it talk about itself"""
    card = Card("Rex", 1234)
    print(card.describe())
    print(card.whisper())


if __name__ == '__main__':
    main()
