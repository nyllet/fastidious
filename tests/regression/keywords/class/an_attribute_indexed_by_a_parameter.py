"""An attribute's element reached at an index a parameter holds

`self.cells[column]` reads `column`, so a method whose parameter is used only as the
index of an attribute uses that parameter. Each method below reaches its parameter that
way and in no other, reading, writing and deleting.
"""
import sys


class Row:
    """A row of cells and the names given to some of them"""

    def __init__(self) -> None:
        """Start with every cell empty and nothing named"""
        self.cells = [0, 0, 0]
        self.names = {"first": 0}

    def mark(self, column: int) -> None:
        """Mark one cell"""
        self.cells[column] = 5

    def read(self, column: int) -> int:
        """What one cell holds"""
        return self.cells[column]

    def name(self, label: str) -> None:
        """Give the last cell a name"""
        self.names[label] = 2

    def forget(self, label: str) -> None:
        """Take a name away"""
        del self.names[label]

    def named(self) -> int:
        """How many cells have a name"""
        return len(self.names)


def main() -> None:
    """Mark a cell and name one"""
    row = Row()
    row.mark(len(sys.argv))
    print(row.read(len(sys.argv)))
    row.name("last")
    row.forget("first")
    print(row.named())


if __name__ == '__main__':
    main()
