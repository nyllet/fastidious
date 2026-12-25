"""An object built in a method of another class

A class's methods are written in a source file of their own, and what one of them
builds has to have its class declared there. The class's header names the member's
class already, but that only reaches the source through the header; a source that
builds the object includes its class itself.
"""
import sys


class Piece:
    """A piece with a name"""

    def __init__(self, name: str) -> None:
        """Name the piece"""
        self.name = name


class Square:
    """A square with a piece on it"""

    def __init__(self, label: str) -> None:
        """Put a pawn on the square"""
        self.piece = Piece('pawn')
        self.label = label

    def promote(self) -> None:
        """Put a queen there instead"""
        self.piece = Piece('queen')


def main() -> None:
    """Build a square, and promote its piece"""
    square = Square('e' + str(len(sys.argv) + 6))
    print(square.label, square.piece.name)
    square.promote()
    print(square.label, square.piece.name)


if __name__ == '__main__':
    main()
