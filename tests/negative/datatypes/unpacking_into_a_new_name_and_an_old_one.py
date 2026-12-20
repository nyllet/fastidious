"""A tuple unpacked into a new name and one that already holds a value

**python runs it, and mypy and pylint accept it.** c++ declares names together with a
structured binding, `auto [low, high] = bounds();`, and gives names new values
together with `std::tie(low, high) = bounds();`, and has no statement that does both.
So the new name is declared first. The diagnostic is checked in beside this file.
"""


def bounds(values: list[int]) -> tuple[int, int]:
    """The smallest and the largest value"""
    return (min(values), max(values))


def main() -> None:
    """Unpack into one old name and one new"""
    low = 0
    print(low)
    low, high = bounds([4, 1, 7])
    print(low, high)


if __name__ == '__main__':
    main()
