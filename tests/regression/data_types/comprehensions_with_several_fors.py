"""Comprehensions and generator expressions with more than one for

Each `for` but the last becomes a lambda returning the view the next one walks, and
`std::views::join` flattens those views into one:
`grid | std::views::transform([](const auto& row) { return row | ...; }) | std::views::join`.
A later `for` walking the very name, with no `if` and nothing more to compute, needs no
lambda at all: `[cell for row in grid for cell in row]` is `grid | std::views::join`, and
three of them are two joins.

The view a lambda returns outlives the call that handed it its parameter, so a lambda
inside it copies an earlier name when that is an int, and refers to a list, which still
lives in what is walked.

A flattened view can be read only once, which `fastidious::min` and `max` allow for. A
counting `sum(1 for ...)` is a sum of ones here, since a later `if` may read an earlier
name, and any() and all() are handed a view of each element's truth.
"""
import sys


def flattened(grid: list[list[int]], size: int) -> None:
    """Lists, sets and dicts of several fors"""
    print([cell for row in grid for cell in row])
    print([cell * 2 for row in grid for cell in row if cell % 2 == 1])
    print([i * 10 + j for i in range(size) for j in range(i)])
    squares = {cell * cell for row in grid for cell in row}
    print(sorted(squares))
    print({cell: i for i in range(len(grid)) for cell in grid[i]})
    names = ["x", "y"]
    print([name for _ in range(2) for name in names])
    cube = [[[1, 2], [3]], [[4]]]
    print([value for plane in cube for line in plane for value in line])
    print([cell + i for i in range(size)
           for row in grid if len(row) > i
           for cell in row if cell > i])


def consumed(grid: list[list[int]], size: int) -> None:
    """What the builtins make of several fors"""
    print(sum(cell for row in grid for cell in row))
    print(sum(1 for row in grid if len(row) > 1 for cell in row if cell > 2))
    print(max(cell * size for row in grid for cell in row))
    print(min(len(row) + cell for row in grid for cell in row))
    if any(cell > 5 for row in grid for cell in row):
        print("some cell is over five")
    if not all(cell > 1 for row in grid for cell in row):
        print("not every cell is over one")
    words = [["a", "b"], ["c"]]
    print("-".join(word for group in words for word in group))


def main() -> None:
    """Flatten, pair and count over several fors"""
    size = len(sys.argv) + 2
    grid = [[1, 2, 3], [4, 5], [6]]
    flattened(grid, size)
    consumed(grid, size)


if __name__ == "__main__":
    main()
