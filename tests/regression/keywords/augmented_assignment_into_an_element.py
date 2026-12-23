"""Augmented assignment into an element

`xs[0] += 1` is written `xs.at(0) += 1`, one statement as in python. A dict's entry is
reached with `at()` as well, never `[]`: `counts["a"] += 1` reads the entry before it
writes it, and python raises where there is none rather than starting from zero.

`//=` and `%=` have no c++ operator that rounds the way python's do, so the element is
read again on the right. That is why an index has to be a name or a literal: those read
the same the second time, where a call would be made twice.

The generated c++ is checked in beside this file.
"""
import sys


class Tally:
    """Counts kept on an object"""

    def __init__(self) -> None:
        """Start every count at zero"""
        self.rows = [[0, 0], [0, 0]]
        self.seen = {"a": 0}

    def count(self, row: int) -> None:
        """Count one more in a row and under a key"""
        self.rows[row][1] += 5
        self.seen["a"] += 2

    def total(self) -> int:
        """Every count added up"""
        return sum(sum(row) for row in self.rows) + self.seen["a"]


def main() -> None:
    """Change elements of lists, dicts and an object in place"""
    n = len(sys.argv)
    xs = [1, 2, 3, 40]
    xs[0] += n
    xs[-1] *= 4
    xs[n] -= 1
    xs[1] //= 2
    xs[3] %= 7
    print(xs)
    counts = {"a": 1, "b": 2}
    counts["a"] += 1
    key = "b"
    counts[key] <<= 2
    print(counts)
    grid = [[1, 2], [3, 4]]
    grid[1][0] += 10
    grid[n][-1] |= 8
    print(grid)
    table = {"a": {"x": 1}}
    table["a"]["x"] += 3
    print(table)
    words = ["a", "b"]
    words[0] += "c"
    print(words)
    tally = Tally()
    tally.count(n)
    print(tally.total())
    pairs = [(1, [2, 3])]
    pairs[0][1][0] += 7
    print(pairs)


if __name__ == '__main__':
    main()
