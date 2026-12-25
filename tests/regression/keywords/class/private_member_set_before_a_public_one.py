"""A private member set before a public one

c++ builds the members in the order the class declares them, the public ones
first, whatever order the constructor's initialisers are written in. So a public
member set after a private one is initialised ahead of it, which nobody can tell
while neither value calls anything. Once one does, the order is the program's
to see: `label` is made after `code`, as python makes it, by being assigned in
the constructor's body instead.
"""
import sys


def noted(text: str) -> str:
    """Say what is being made"""
    print('making ' + text)
    return text


class Card:
    """A card with a private pin"""

    def __init__(self, owner: str, pin: int) -> None:
        """Set the pin first"""
        self.__pin = pin
        self.owner = owner
        self.__code = noted('code')
        self.label = noted('label')

    def describe(self) -> str:
        """Say what is on it"""
        return self.owner + ' ' + str(self.__pin) + ' ' + self.__code + ' ' + self.label

    def checks(self, pin: int) -> bool:
        """Whether this is the card's pin"""
        return pin == self.__pin


def main() -> None:
    """Make a card and describe it"""
    card = Card('ann', len(sys.argv))
    print(card.describe())
    if card.checks(1):
        print('that is the pin')


if __name__ == '__main__':
    main()
