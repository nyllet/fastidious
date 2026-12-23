"""Writing into an element of an element

c++ writes it as python does, `grid.at(0).at(1) = value`: every subscript on the way
to the element is read with at(), which raises for an index or a key that is not
there, as python does. The last one is written:

- **a dict creates the entry**, as python's does, so the last subscript of
  `table["a"]["y"] = 2` keeps `[]` - and only the last, `table["a"]` having to be
  there already
- **a negative index counts from the end**, through the same runtime helper a read
  uses, which hands back the element to write into
- **a tuple on the way is fine** where it is not the thing written into:
  `pairs[0][1][0] = 8` changes the list the tuple holds
- an attribute and a parameter take the same road, and the parameter is passed by
  reference, since the function changes what it was given
"""
import sys


class Board:
    """A board of two rows"""

    def __init__(self) -> None:
        self.rows = [[0, 0], [0, 0]]

    def mark(self, value: int) -> None:
        """Mark the first square of the second row"""
        self.rows[1][0] = value

    def marked(self) -> int:
        """What the square was marked with"""
        return self.rows[1][0]


def fill(grid: list[list[int]], value: int) -> None:
    """Fill the first square"""
    grid[0][0] = value


def main() -> None:
    """Change one element of each kind of container"""
    count = len(sys.argv)
    grid = [[1, 2], [3, 4]]
    grid[0][1] = count
    grid[1][-1] = 7
    fill(grid, 9)
    print(grid)
    values = [1, 2]
    values[-1] = count
    print(values)
    table = {"a": {"x": 1}}
    table["a"]["y"] = 2
    table["a"]["x"] = 5
    print(table)
    pairs = [(1, [2, 3])]
    pairs[0][1][0] = 8
    print(pairs)
    board = Board()
    board.mark(count)
    print(board.marked())


if __name__ == '__main__':
    main()
