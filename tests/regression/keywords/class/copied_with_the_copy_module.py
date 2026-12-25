"""Objects and lists copied with the copy module

A c++ object is copied by naming it where a new one is made, and the copy holds
copies of everything the original does - which is python's copy.deepcopy, so that
is `auto other = board;`, and `copy.deepcopy(self)` in a method is `return *this;`
from a const one. Changing a copy leaves the original as it was, in both languages.

copy.copy is shallow: its copy shares the lists, dicts, sets and objects the
original holds, where the c++ copy would not. It is therefore taken only where there
is nothing of the kind to share - an object of ints and strs, or a list of numbers -
and there both copies are the same. Under either spelling, `import copy` or
`from copy import deepcopy`.
"""
import copy
import sys
from copy import deepcopy


class Board:
    """Squares that change as pieces are put down"""

    def __init__(self, size: int) -> None:
        """Empty squares"""
        self.squares = ['.'] * size

    def copied(self) -> Board:
        """A board that can change without changing this one"""
        return copy.deepcopy(self)

    def place(self, at: int, piece: str) -> None:
        """Put a piece down"""
        self.squares[at] = piece


class Point:
    """Two numbers, which nothing can change inside"""

    def __init__(self, x: int, y: int) -> None:
        """Set them"""
        self.x = x
        self.y = y


def main() -> None:
    """Copy, and change the copies"""
    count = len(sys.argv)
    board = Board(count + 3)
    after = board.copied()
    after.place(1, 'K')
    other = deepcopy(board)
    other.place(2, 'Q')
    print(board.squares, after.squares, other.squares)
    point = Point(count, count + 1)
    same = copy.copy(point)
    print(same.x, same.y)
    numbers = [count, count + 1]
    more = copy.copy(numbers)
    more.append(0)
    grid = [[count], [count + 1]]
    deeper = copy.deepcopy(grid)
    deeper[0].append(9)
    print(numbers, more, grid, deeper)


if __name__ == '__main__':
    main()
