"""Verify that a key lambda which only passes its parameter on is refused

pylint calls it unnecessary (W0108): the function it calls is a key by itself. A lambda
that calls a method of its parameter is not one of these, the method belonging to each
element, so the last sort is accepted, as pylint accepts it.

The expected diagnostic is checked in beside this file.
"""


def twice(value: int) -> int:
    """Double a number"""
    return value * 2


def main() -> None:
    """Sort through lambdas that pass their parameter on"""
    words = ["kiwi", "fig"]
    print(sorted(words, key=lambda word: len(word)))
    print(max([1, 2], key=lambda number: twice(number)))
    print(sorted(words, key=lambda word: word.upper()))


if __name__ == '__main__':
    main()
