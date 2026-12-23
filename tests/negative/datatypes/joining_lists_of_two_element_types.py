"""Joining a list of ints and a list of floats

python answers a list holding both kinds, which mypy types as `list[int | float]`, and
c++ has no element type that is either. `fastidious::concat` joins two lists of one
element type, so the two have to agree.

`+=` is not that question. python extends the list in place, so what it is given has to
be what the list holds - mypy refuses it, and so does fastidious, in mypy's words. A list
reached through a subscript is extended the same way.

The expected diagnostics are checked in beside this file.
"""


def main() -> None:
    """Join and extend lists of two element types"""
    counts = [1, 2]
    halves = [0.5]
    print(counts + halves)
    counts += halves
    print(counts)
    grid = [[1], [2]]
    grid[0] += halves
    print(grid)


if __name__ == '__main__':
    main()
