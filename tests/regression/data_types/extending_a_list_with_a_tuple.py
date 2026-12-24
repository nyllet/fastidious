"""Extend a list with the elements of a tuple

python's `values += (3, 4)` and `values.extend((3, 4))` append the elements of the tuple,
in place. A `std::tuple` is no range, so `append_range` cannot take one, but its width
is known while transpiling: the elements are listed in braces, and the list is
`values.insert(values.end(), {3, 4})`. A tuple held in a name or an attribute is
reached one element at a time, `{std::get<0>(pair), std::get<1>(pair)}`.

An int stands where a list of float holds a double, which braces refuse as narrowing
unless the value is written out, so one a run supplies is cast. A tuple of one element
or of none still picks the `initializer_list` overload of `insert`, which is what makes
`(5,)` and `()` exact.

The generated c++ is checked in beside this file.
"""
import sys


class Bag:
    """Names kept on an object"""

    def __init__(self) -> None:
        """Start with one"""
        self.names = ["a"]
        self.pair = ("x", "y")

    def fill(self) -> None:
        """Add a pair"""
        self.names += self.pair
        self.names.extend(("p", "q"))

    def size(self) -> int:
        """How many"""
        return len(self.names)


def grow(values: list[int], pair: tuple[int, int]) -> None:
    """Add to the caller's list"""
    values += pair


def main() -> None:
    """Extend with tuples"""
    n = len(sys.argv)
    xs = [1, 2]
    xs += (3, n)
    xs += (5,)
    xs += ()
    print(xs)
    pair = (n, 7)
    xs += pair
    xs.extend(pair)
    xs.extend((8, 9))
    print(xs)
    grow(xs, (10, 11))
    print(xs)
    fs = [0.5]
    fs += (1, n)
    fs += pair
    fs.extend((2, 2.5))
    print(fs)
    grid = [[1], [2]]
    grid[0] += (4, 5)
    print(grid)
    bag = Bag()
    bag.fill()
    print(bag.names, bag.size())


if __name__ == '__main__':
    main()
