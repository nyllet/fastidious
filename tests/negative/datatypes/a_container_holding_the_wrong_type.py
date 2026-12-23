"""A container whose elements are not the type that was declared

A `std::vector<double>` is not a `std::vector<int>`, at any depth, so a list of floats
cannot stand where a list of ints was declared: not as an argument, a return value, or
the value of an annotated name or of one that already holds a container. mypy refuses
all four as well.

The expected diagnostics are checked in beside this file.
"""


def total(grid: list[list[int]]) -> int:
    """Add up every cell"""
    return sum(sum(row) for row in grid)


def halves() -> list[int]:
    """A list that is declared to hold ints"""
    values = [0.5, 1.5]
    return values


def main() -> None:
    """Hand floats to what expects ints"""
    grid = [[0.5, 2.0], [3.0, 4.0]]
    print(total(grid))
    print(halves())
    rows: list[list[int]] = grid
    print(rows)
    counts = {"a": 1}
    counts = {"a": 0.5}
    print(counts)


if __name__ == '__main__':
    main()
