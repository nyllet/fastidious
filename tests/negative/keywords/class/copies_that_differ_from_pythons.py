"""Copies that c++ would make otherwise than python

Valid python, and mypy --strict and pylint accept the first three. copy.copy is
shallow: the board's copy would share its list of squares, and the grid's copy its
inner lists, where a c++ copy copies those too - which is copy.deepcopy, and the
diagnostic says to use it. An object of a class that ends has one owner in c++ and
no copy to give at all. The last two are mypy's errors, in its words.
"""
import copy


class Board:
    """Squares, which a shallow copy would share"""

    def __init__(self, size: int) -> None:
        """Empty squares"""
        self.squares = ['.'] * size


class Noisy:
    """Say when it ends"""

    def __init__(self, label: str) -> None:
        """Name it"""
        self.label = label

    def __del__(self) -> None:
        """Say that it ends"""
        print('end ' + self.label)


def main() -> None:
    """Copy wrongly"""
    board = Board(4)
    grid = [[1], [2]]
    noisy = Noisy('a')
    shallow = copy.copy(board)
    inner = copy.copy(grid)
    twin = copy.deepcopy(noisy)
    nothing = copy.copy()
    two = copy.copy(board, grid)
    print(shallow.squares, inner, twin.label, nothing, two)


if __name__ == '__main__':
    main()
