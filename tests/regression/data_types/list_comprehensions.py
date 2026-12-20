"""List comprehensions, as std::ranges::to of a filter and a transform

`[f(x) for x in values if c(x)]` is the list c++26 builds with
`std::ranges::to<std::vector<T>>(values | std::views::filter(...) | std::views::transform(...))`,
the condition and the element being lambdas. The element type is named rather than left to
`std::ranges::to` to work out, since a str literal is a `const char*` to c++ where the list
holds `std::string`, and a declaration may name a wider element than the comprehension
makes.

A `range()` is walked as the runtime header's view of the numbers it counts.
`std::views::iota` is undefined when its bound comes before its start, where python's range
is empty, so the bound is never let fall below the start.
"""
import sys


class Shelf:
    """Books, by the number of pages each has"""

    def __init__(self, pages: list[int]) -> None:
        """Put the books on the shelf"""
        self.pages = pages
        self.least = len(pages)

    def long_ones(self) -> list[int]:
        """The books longer than the shelf is wide"""
        return [page for page in self.pages if page > self.least]

    def doubled(self) -> list[int]:
        """Every book twice as long"""
        return [page * 2 for page in self.pages]


def evens(count: int) -> list[int]:
    """The first even numbers"""
    return [index * 2 for index in range(count)]


def quartered(values: list[int]) -> list[float]:
    """A quarter of each, a quarter up"""
    return [value / 4 + 0.25 for value in values]


def main() -> None:
    """Build lists every way"""
    given = len(sys.argv)
    values: list[int] = [given, 4, 9, 16]
    limit = given + 5
    squares = [value * value for value in values]
    print(squares)
    small: list[int] = [value for value in values if value < limit]
    print(small)
    print(["w" + str(index) for index in range(given + 2)])
    print([index * 2 for index in range(given, given + 3)])
    print([index * index for index in range(given + 3, given)])
    print(len([value for value in values if value > limit]))
    print(quartered(values))
    names: list[str] = ["ann", "bob"]
    print([name.upper() for name in names if name != "bob"])
    print(["x" for _ in values])
    letters = {"a", "b"}
    print(sorted([letter.upper() for letter in letters]))
    shelf = Shelf(values)
    print(shelf.long_ones(), shelf.doubled(), evens(given + 2))
    print(sum(index for index in range(given + 3)))


if __name__ == '__main__':
    main()
