"""Verify that a float is refused in a container declared to hold ints

An int may stand for a float - `values: list[float] = [1, 2]` is clean to mypy - but
not the other way round: `std::vector<int>{0.5}` is a narrowing conversion, which c++
refuses to compile inside braces. mypy refuses each of these too, in the sentence
borrowed here.

A list, a set, a dict's keys and its values, a list inside a list and a list that may
be None are each checked, the nested one naming the float rather than the inner list
that holds it.

The expected diagnostics are checked in beside this file.
"""


def main() -> None:
    """Declare containers of ints and give each a float"""
    halves: list[int] = [3, 1 / 2]
    distinct: set[int] = {3, 0.5}
    keyed: dict[int, int] = {0.5: 1}
    named: dict[str, int] = {"half": 0.5}
    grid: list[list[int]] = [[1], [0.5]]
    maybe: list[int] | None = [0.5]
    print(halves, len(distinct), keyed, named, grid)
    if maybe is not None:
        print(maybe)


if __name__ == '__main__':
    main()
