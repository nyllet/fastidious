"""Classes imported from another module, built, passed on, held in a list and ended

`from pieces import Piece` names a class here that `pieces.py` declares. Its methods
and its attributes are found where they are declared, as an imported function's types
are, and what builds or names one includes the class's own header rather than the
module's: a module declaring only classes and constants has nothing else to include,
and no source of its own either.
"""
import sys

from pieces import Noisy
from pieces import Piece
from pieces import king


def promote(piece: Piece) -> Piece:
    """Take a piece, and answer the queen it becomes"""
    print('promoting', piece.letter)
    return Piece('Q')


def main() -> None:
    """Build pieces, pass one on, and let a noisy one go"""
    bishop = Piece('B')
    bishop.show()
    row = [Piece('R'), Piece('N')]
    for piece in row:
        piece.show()
    promote(row[len(sys.argv) - 1]).show()
    king().show()
    noisy = [Noisy('a'), Noisy('b')]
    del noisy[0]
    print(len(noisy))


if __name__ == '__main__':
    main()
