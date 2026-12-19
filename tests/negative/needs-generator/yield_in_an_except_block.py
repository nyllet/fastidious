"""Verify that a generator does not yield from a handler

c++ cannot suspend a coroutine inside a catch block.

The expected diagnostic is checked in beside this file.
"""
from collections.abc import Iterator


def numbers() -> Iterator[int]:
    """Some numbers"""
    try:
        print("trying")
    except ValueError:
        yield 1


def main() -> None:
    """Walk the generator"""
    for value in numbers():
        print(value)


if __name__ == '__main__':
    main()
