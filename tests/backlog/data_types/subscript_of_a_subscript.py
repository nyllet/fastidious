"""An element of an element, read with two subscripts

NOT SUPPORTED YET. fastidious rejects this with

    syntax error, unexpected LSQB

`grid[1][0]` is the second row's first element, and c++ writes it the same way. Giving
the first element a name of its own, `row = grid[1]` and then `row[0]`, works today.
"""


def main() -> None:
    """Read inside a list of lists and a list of tuples"""
    grid = [[1, 2], [3, 4]]
    print(grid[1][0])
    places = [(1, "first"), (2, "second")]
    print(places[1][1])


if __name__ == '__main__':
    main()
