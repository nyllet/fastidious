"""Classes for another module to import

A piece that reads one of this module's constants, a class that ends, and a function
that builds a piece - each something the importer below uses without declaring.
"""

KING = 'K'


class Piece:
    """A piece, known by its letter"""

    def __init__(self, letter: str) -> None:
        """Name the piece by its letter"""
        self.letter = letter

    def show(self) -> None:
        """Print the letter, and say so if it is the king's"""
        if self.letter == KING:
            print(self.letter, 'is the king')
        else:
            print(self.letter)


class Noisy:
    """A piece that says when it is gone"""

    def __init__(self, name: str) -> None:
        """Name it"""
        self.name = name

    def __del__(self) -> None:
        """Say which one is gone"""
        print('gone', self.name)


def king() -> Piece:
    """Build the king"""
    return Piece(KING)
