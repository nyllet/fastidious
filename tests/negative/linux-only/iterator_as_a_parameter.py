"""Verify that an Iterator is only what a generator function answers

Passing one on would need it moved, and its uses tracked, which is not done yet.

The expected diagnostic is checked in beside this file.
"""
from collections.abc import Iterator


def numbers() -> Iterator[int]:
    """Some numbers"""
    yield 1


def total(values: Iterator[int]) -> int:
    """Add up what an iterator yields"""
    result = 0
    for value in values:
        result += value
    return result


def main() -> None:
    """Walk the generator"""
    for value in numbers():
        print(value)


if __name__ == '__main__':
    main()
