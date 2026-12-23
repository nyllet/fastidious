"""An element of an element, read with two subscripts

`grid[1][0]` is the second row's first element, and c++ writes it the same way,
`grid.at(1).at(0)`: at() raises for an index that is not there, as python does. A
tuple inside a list is read with `std::get` of the element the first subscript reads,
and an index written from the end goes through the runtime header at either level.
"""
import sys


def main() -> None:
    """Read inside a list of lists and a list of tuples"""
    count = len(sys.argv)
    grid = [[1, 2], [3, 4]]
    print(grid[1][0])
    print(grid[count][count])
    places = [(1, "first"), (2, "second")]
    print(places[1][1])
    print(places[-1][0])
    deep = [[[5, 6]]]
    print(deep[0][0][count])


if __name__ == '__main__':
    main()
