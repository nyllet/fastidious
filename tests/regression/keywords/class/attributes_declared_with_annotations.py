"""Attributes declared with an annotation, as in 'self.squares: list[str] = []'

An annotation says what an attribute holds where its value cannot: an empty list
or dict has no element type, and a None that a number will replace is an optional.
The c++ member is declared with the annotated type, and where it disagrees with the
value - 'list[float]' given whole numbers - the annotation wins, as it does for a
local. Declared in __init__ and filled in later by a method, which is how a class
that can be set up again is written.
"""
import sys


class Position:
    """A board, and the square a pawn last skipped over"""

    def __init__(self, size: int) -> None:
        """Declare everything, and set it up"""
        self.squares: list[str] = []
        self.skipped: int | None = None
        self.counts: dict[str, int] = {}
        self.weights: list[float] = [1, 2]
        self.turn: str = 'w'
        self.reset(size)

    def reset(self, size: int) -> None:
        """Set the position up from the start"""
        self.squares = ['.'] * size
        self.squares[0] = 'K'
        self.skipped = None
        self.counts['K'] = 1
        self.weights.append(0.5)

    def advance(self, at: int) -> None:
        """Move a pawn two squares, skipping one"""
        self.skipped = at + 1
        self.turn = 'b'


def main() -> None:
    """Set up, move, and print"""
    position = Position(len(sys.argv) + 3)
    position.advance(1)
    print(position.squares, position.weights, position.turn, len(position.counts))
    skipped = position.skipped
    if skipped is not None:
        print(skipped)


if __name__ == '__main__':
    main()
