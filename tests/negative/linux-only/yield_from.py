"""Verify that yield from is refused for now

It hands on everything another iterable yields; until it is understood, a for loop
that yields each value says the same.

The expected diagnostic is checked in beside this file.
"""
from collections.abc import Iterator


def numbers() -> Iterator[int]:
    """Some numbers"""
    yield from [1, 2]


def main() -> None:
    """Walk the generator"""
    for value in numbers():
        print(value)


if __name__ == '__main__':
    main()
