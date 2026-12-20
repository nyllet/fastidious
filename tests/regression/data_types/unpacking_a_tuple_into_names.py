"""A tuple unpacked into names by an assignment

`first, second = pair` gives each name one element, which c++ spells as a structured
binding: `auto [first, second] = pair;`. The tuple may be a name, the answer of a call
or a conditional expression choosing between two tuples, and a name with a leading
underscore says that part is ignored.

Each name has to be a new one. Giving names that already hold a value a new one is
`std::tie` in c++, which is waiting in tests/backlog/data_types/swapping_two_names.py.
"""


def bounds(values: list[int]) -> tuple[int, int]:
    """The smallest and the largest value"""
    return (min(values), max(values))


def main() -> None:
    """Unpack four tuples"""
    pair = (3, "three")
    number, name = pair
    print(f"{number} is {name}")
    low, high = bounds([4, 1, 7])
    print(high - low)
    _, largest = bounds([2, 8])
    print(largest)
    wide = high > 5
    width, height = (16, 9) if wide else (4, 3)
    print(width * height)


if __name__ == '__main__':
    main()
