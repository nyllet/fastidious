"""Comprehensions and generator expressions inside another one

The inner one is an expression in the outer one's element, its if or what a later for
walks, and is lowered there as anywhere else: a lambda of the outer one holds the inner
one's lambdas, and each captures only the names it reads. A local that an inner lambda
reads is captured by every lambda round it, and a name bound from a dict's entry is
captured by reference, as c++20 allows a structured binding to be.
"""
import sys


def tables(rows: list[int], count: int) -> None:
    """Lists of lists, reading the outer name and a local from inside"""
    print([[r * c for c in range(3)] for r in rows])
    print([[c for c in range(5) if c != r] for r in rows])
    print([[c + count for c in range(r)] for r in rows])
    print([[[a + b + c for a in range(2)] for b in range(c)] for c in rows])
    print({r: [c for c in range(r) if c != 1] for r in rows})


def consumed(rows: list[int], grid: list[list[int]], count: int) -> None:
    """A generator expression handed to a builtin, inside another or in an if"""
    print([sum(c for c in range(r)) for r in rows])
    print(sum(max(cell for cell in row) for row in grid))
    print(sum(sum(1 for v in row if v > count) for row in grid))
    print([r for r in rows if any(c > r for c in rows)])
    print([x + 1 for x in [y * 2 for y in rows]])
    print([cell for row in grid for cell in [value * 2 for value in row]])


def unpacked(ages: dict[str, int], names: list[str]) -> None:
    """Names unpacked from a dict's items, read by the comprehension inside"""
    print([[name + str(i) for i in range(age)] for name, age in ages.items()])
    print({name: {i: name * i for i in range(age)} for name, age in ages.items()})
    print({name: [other for other in names if len(other) > len(name)] for name in names})


def main() -> None:
    """Nest comprehensions"""
    count = len(sys.argv)
    rows = [count, 2, 3]
    grid = [[count, 5, 2], [3, 4, 9]]
    tables(rows, count)
    consumed(rows, grid, count)
    unpacked({"ann": 2, "bob": 3}, ["ann", "bo"] * count)


if __name__ == '__main__':
    main()
