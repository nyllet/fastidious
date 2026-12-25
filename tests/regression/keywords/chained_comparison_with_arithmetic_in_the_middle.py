"""A chained comparison whose middle is worked out with arithmetic

python works out the middle of 'a == b == c' once. c++ has no chains, so the middle
is written in both of the comparisons it joins and worked out twice - which answers
the same both times where it calls nothing, as arithmetic on names, attributes,
elements and literals does: 'self.squares[king + 1] == self.squares[king + 2] == self.empty'.
A division by zero there raises the first time, before the second is reached.
"""
import sys


class Rank:
    """The squares of one rank"""

    def __init__(self, size: int) -> None:
        """An empty rank with a king on it"""
        self.empty = '.'
        self.size = size
        self.squares = [self.empty] * size
        self.squares[size // 2] = 'K'

    def castling(self, king: int) -> str:
        """Whether the two squares beside the king are empty"""
        if self.squares[king + 1] == self.squares[king + 2] == self.empty:
            return 'can castle'
        return 'cannot castle'

    def between(self, king: int, low: int, high: int) -> str:
        """Whether twice the king's square, less one, lies between two bounds"""
        if low < (king * 2 - 1) % self.size <= high:
            return 'between'
        return 'outside'


def main() -> None:
    """Ask a rank about castling and bounds, then divide by zero in a chain"""
    size = len(sys.argv) + 7
    rank = Rank(size)
    king = size // 2
    print(rank.castling(king), rank.castling(king - 3))
    print(rank.between(king, 0, 7), rank.between(king, 7, 8))
    try:
        zero = len(sys.argv) - 1
        if 0 < size // zero < 9:
            print('small')
    except ZeroDivisionError as error:
        print('raised', error)


if __name__ == '__main__':
    main()
