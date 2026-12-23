"""Join two lists with '+', and extend one with '+='

python's `left + right` makes a new list and leaves both alone. `std::vector` has no
`operator+`, so it becomes `fastidious::concat(left, right)`, a copy of the left with
the right appended - which is also why `values + values` reads what it appends from a
list nothing is writing into.

`values += more` is not that. python extends the list in place, as `values.extend(more)`
does, so a list a function was handed is the caller's list grown. It becomes
`values.append_range(more)`, the parameter is passed by reference, and a list extended
with itself is copied first, as `extend` is.

The generated c++ is checked in beside this file.
"""
import sys


class Kennel:
    """The names of the dogs kept, on an object"""

    def __init__(self) -> None:
        """Start with one"""
        self.names = ["rex"]

    def take(self, more: list[str]) -> None:
        """Take in more dogs"""
        self.names += more

    def size(self) -> int:
        """How many dogs are kept"""
        return len(self.names)


def joined(left: list[int], right: list[int]) -> list[int]:
    """Join two lists into a new one"""
    return left + right


def grow(values: list[int]) -> None:
    """Add to the caller's list"""
    values += [9]


def main() -> None:
    """Join and extend lists"""
    n = len(sys.argv)
    xs = [1, 2]
    ys = [n, 4]
    print(joined([1, 2], [3]))
    print(xs + ys + [5])
    print([0] + xs)
    print(xs + xs)
    print(["a"] + ["b", "c"])
    print([[1], [2]] + [[3]])
    print(len(xs + ys))
    for value in xs + ys:
        print(value)
    print(sorted(ys + xs))
    print([v * 2 for v in xs] + ys)
    xs = xs + [n]
    print(xs)
    grow(xs)
    print(xs)
    xs += xs
    print(xs)
    grid = [[1], [2]]
    grid[0] += [7]
    print(grid)
    kennel = Kennel()
    kennel.take(["fido", "spot"])
    print(kennel.names, kennel.size())


if __name__ == '__main__':
    main()
