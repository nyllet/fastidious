"""Constants of the module read by a class, in its methods and in its own attributes

A class's methods are written to a source of their own and its attributes to its
header, neither of which sees what the module's source defines. So where a class
reads one of the module's constants, the constants are defined in a header of the
module's, which the class's files and the module's source each include where they
read one - as an imported module's constants always are. A str constant is a view of
text the program holds, and an attribute given one keeps a std::string of its own.
"""
import sys

EMPTY = '.'
FILES = 8
SQUARES = FILES * FILES
PIECES = ('king', 'queen', 'rook')


class Rank:
    """One rank of a board"""

    WIDTH = FILES

    def __init__(self, king: int) -> None:
        """An empty rank with a king on it"""
        self.empty = EMPTY
        self.squares = [EMPTY] * FILES
        self.squares[king] = 'K'

    def show(self) -> None:
        """Print the rank and what stands on it"""
        print(''.join(self.squares), self.WIDTH, PIECES[1], self.empty)


def board_size() -> int:
    """Read a constant from a function"""
    return SQUARES


def main() -> None:
    """Show a rank, and the size of the board"""
    Rank(len(sys.argv) + 3).show()
    print(board_size(), EMPTY)


if __name__ == '__main__':
    main()
