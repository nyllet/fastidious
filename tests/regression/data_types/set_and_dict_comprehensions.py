"""Set and dict comprehensions, built from a filter and a transform

`{f(x) for x in values if c(x)}` is `std::ranges::to<std::unordered_set<T>>` of the
views a list comprehension walks. A dict is a range of its own entries, which
`std::ranges::to` would try to build one of each from, so a dict comprehension calls the
constructor c++23 gives a container for a range instead:
`fastidious::dict<K, V>(std::from_range, values | std::views::transform(...))`, each entry
a `std::pair` of the key and the value.

That constructor stores each entry the way a literal's are stored, so a key met twice
keeps the position it was first met in and the value it was last given, as python's dict
does: `by_length` maps 3 to the last name of three letters, in the place of the first.

A set is printed sorted, since python's order and std::unordered_set's are both arbitrary.
"""
import sys


def main() -> None:
    """Build sets and dicts every way"""
    given = len(sys.argv)
    values: list[int] = [given, 4, 9, 16, 4]
    limit = given + 5
    remainders = {value % 3 for value in values}
    print(sorted(remainders))
    print(sorted({value * 2 for value in values if value < limit}))
    names: list[str] = ["ann", "bob", "cy", "ann"]
    lengths = {name: len(name) for name in names}
    print(lengths)
    print({name: given for name in names if name != "bob"})
    by_length = {len(name): name for name in names}
    print(by_length)
    squares: dict[int, float] = {index: index * index for index in range(given + 2)}
    print(len(squares), squares[1] / 4)
    print({"k" + str(index): index for index in range(given)})
    print(len({name for name in names if len(name) > 2}))


if __name__ == '__main__':
    main()
