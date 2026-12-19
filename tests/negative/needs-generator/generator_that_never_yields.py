"""Verify that a function declared to answer an Iterator yields

Without a yield python's function is not a generator, and c++ only makes a coroutine
out of a function that co_yields.

The expected diagnostic is checked in beside this file.
"""
from collections.abc import Iterator


def numbers() -> Iterator[int]:
    """Some numbers"""
    print("nothing")


def main() -> None:
    """Walk the generator"""
    for value in numbers():
        print(value)


if __name__ == '__main__':
    main()
