"""A tuple of two unpacked into three names

**python rejects it** at runtime, with `ValueError: not enough values to unpack
(expected 3, got 2)`, and mypy while reading, in the words fastidious borrows: `Need
more than 2 values to unpack (3 expected)`. The diagnostic is checked in beside this
file.
"""


def bounds(values: list[int]) -> tuple[int, int]:
    """The smallest and the largest value"""
    return (min(values), max(values))


def main() -> None:
    """Try to unpack two parts into three names"""
    low, middle, high = bounds([4, 1, 7])
    print(low, middle, high)


if __name__ == '__main__':
    main()
