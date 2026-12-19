"""A tuple unpacked into names by an assignment

NOT SUPPORTED YET:

    syntax error, unexpected COMMA

`first, second = pair` gives each name one element, which c++ spells as a structured
binding: `auto [first, second] = pair;`. The tuple may be a name, the answer of a call
or a conditional expression choosing between two tuples. A for loop already unpacks
the same way, in `for key, value in pairs.items()`; an assignment does not parse.
"""


def bounds(values: list[int]) -> tuple[int, int]:
    """The smallest and the largest value"""
    return (min(values), max(values))


def main() -> None:
    """Unpack three tuples"""
    pair = (3, "three")
    number, name = pair
    print(f"{number} is {name}")
    low, high = bounds([4, 1, 7])
    print(high - low)
    wide = high > 5
    width, height = (16, 9) if wide else (4, 3)
    print(width * height)


if __name__ == '__main__':
    main()
