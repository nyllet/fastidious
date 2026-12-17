"""A comma after the last element, argument or parameter, which python allows anywhere

black writes one after the last item of everything it spreads over several lines, so a
formatted program has them in every literal, call and definition that grew too long
for one line. A tuple of one keeps the comma it needs, (1,) being a tuple and (1) a
number.
"""


def add(
    first: int,
    second: int,
) -> int:
    """The sum of two numbers"""
    return first + second


def main() -> None:
    """Print a literal of each kind, a call and a definition, each with a trailing comma"""
    numbers = [
        1,
        2,
    ]
    pair = (1, 2,)
    single = (3,)
    distinct = {4, 5,}
    names = {
        "one": 1,
        "two": 2,
    }
    print(numbers, pair, single, len(distinct), names)
    print(
        add(
            1,
            2,
        ),
    )


if __name__ == '__main__':
    main()
