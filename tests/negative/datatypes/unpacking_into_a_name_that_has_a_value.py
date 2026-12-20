"""A tuple unpacked into a name that already holds a value

**python runs it, and mypy and pylint accept it.** fastidious unpacks into new names
only, as a structured binding, `auto [low, high] = bounds();`. A name that already holds
a value would need `std::tie(low, high) = bounds();` instead, which is not written yet;
tests/backlog/data_types/swapping_two_names.py waits for it. The diagnostic is checked in
beside this file.
"""


def bounds(values: list[int]) -> tuple[int, int]:
    """The smallest and the largest value"""
    return (min(values), max(values))


def main() -> None:
    """Unpack twice into the same two names"""
    low, high = bounds([4, 1, 7])
    print(low, high)
    low, high = bounds([9, 3])
    print(low, high)


if __name__ == '__main__':
    main()
