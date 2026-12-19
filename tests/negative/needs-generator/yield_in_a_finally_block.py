"""Verify that a generator does not yield from a finally block

fastidious runs a finally block from a destructor, which cannot hand anything to the
caller.

The expected diagnostic is checked in beside this file.
"""
from collections.abc import Iterator


def numbers() -> Iterator[int]:
    """Some numbers"""
    try:
        yield 1
    finally:
        yield 2


def main() -> None:
    """Walk the generator"""
    for value in numbers():
        print(value)


if __name__ == '__main__':
    main()
