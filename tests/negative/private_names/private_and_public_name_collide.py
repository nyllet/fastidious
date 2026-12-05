"""Rejected: two members that would become one in c++

Python mangles '__pin' to '_Card__pin', so these are two distinct attributes
there. Dropping the underscores would collapse them into a single c++ member,
which is a silent wrong answer rather than a loud one.
"""
class Card:
    """A card with a pin"""

    def __init__(self, pin: int):
        self.pin = pin
        self.__pin = pin + 1

    def digits(self) -> int:
        """The public pin"""
        return self.pin

    def print_pin(self) -> None:
        """Avoid the unused private member warning"""
        print(self.__pin)
