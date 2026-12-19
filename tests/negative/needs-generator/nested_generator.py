"""Verify that a nested function is not a generator yet

A generator is written as a coroutine, which is a function of its own, and a lambda
coroutine is not written yet. The generator belongs outside the function.

The expected diagnostic is checked in beside this file.
"""

from collections.abc import Iterator


def total(count: int) -> int:
    """Add up what a nested generator hands out"""

    def each(value: int) -> Iterator[int]:
        yield value
        yield value + 1

    found = 0
    for number in each(count):
        found += number
    return found


def main() -> None:
    """Add up two numbers"""
    print(total(3))


if __name__ == '__main__':
    main()
