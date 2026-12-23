"""Writing into an element of an element where python raises

Each of these is a TypeError when python runs it, and mypy refuses every one:

- a str cannot be changed in place, and neither can a tuple
- a set has no positions to write at
- a list holds one kind of element, and is indexed by an int
- a dict is indexed by its keys' type

The checks are the ones `grid[0] = value` is given, asked of what `grid[0]` holds.

The expected diagnostics are checked in beside this file.
"""
import sys


def main() -> None:
    """Write into elements that cannot take it"""
    count = len(sys.argv)
    words = ["ab", "cd"]
    words[0][1] = "x"
    pairs = [(1, 2)]
    pairs[0][1] = count
    sets = [{1}]
    sets[0][0] = count
    grid = [[1, 2], [3, 4]]
    grid[0][1] = "text"
    grid[0]["a"] = count
    table = {"a": {"x": 1}}
    table["a"][1] = 2
    print(words, pairs, sets, grid, table)


if __name__ == '__main__':
    main()
