"""Objects of a class that ends, taken out of a list and moved about within it

python frees an object once nothing refers to it, so taking one out of a list runs
its __del__ there and then, and moving the others about runs none. In c++ the list
moves its elements along by assigning one over another, which the class allows: what
an assignment moves over ends there, and what it moved from is left with nothing to
end. So 'del', 'pop', 'insert', 'reverse' and 'sort' print as python's do, a class
holding another that ends included.

Each list is left with one object, because the order in which a list's objects end
when it goes is the standard library's to choose.
"""
import sys


class Piece:
    """A piece that says when it is gone"""

    def __init__(self, name: str) -> None:
        """Name the piece"""
        self.name = name

    def __del__(self) -> None:
        """Say which piece is gone"""
        print('gone', self.name)


class Square:
    """A square holding a piece, gone before its piece is"""

    def __init__(self, label: str) -> None:
        """Put a piece on the square"""
        self.piece = Piece(label.upper())
        self.label = label

    def __del__(self) -> None:
        """Say which square is gone"""
        print('square gone', self.label)


def take_out(first: int) -> None:
    """Delete and pop from the middle and from the front"""
    pieces = [Piece('a'), Piece('b'), Piece('c'), Piece('d'), Piece('e')]
    del pieces[first]
    print('deleted', len(pieces))
    taken = pieces.pop(first)
    print('popped', taken.name)
    front = pieces.pop(0)
    print('front', front.name)
    del pieces[first - 1:first]
    print('left', len(pieces))


def move_about(first: int) -> None:
    """Insert, reverse and sort, which end nothing"""
    pieces = [Piece('k'), Piece('q')]
    pieces.insert(first, Piece('r'))
    pieces.reverse()
    print('reversed', pieces[0].name)
    pieces.sort(key=lambda piece: piece.name)
    print('sorted', pieces[0].name, pieces[len(pieces) - 1].name)
    while len(pieces) > 1:
        pieces.pop()


def squares(first: int) -> None:
    """A square goes, and its piece with it"""
    board = [Square('e4'), Square('d5')]
    del board[first - 1]
    print('squares', len(board))


def main() -> None:
    """Take pieces out, move them about, and clear a square"""
    first = len(sys.argv)
    take_out(first)
    move_about(first)
    squares(first)


if __name__ == '__main__':
    main()
