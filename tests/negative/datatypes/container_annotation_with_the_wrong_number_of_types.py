"""Verify that a container annotation names as many types as the container has

A dict has a key and a value; a list, a set and an iterator have one element type.
mypy says so in the words borrowed here, and python itself raises TypeError for a
dict with three.

The expected diagnostic is checked in beside this file.
"""

from collections.abc import Iterator


def numbers() -> Iterator[int, str]:
    """Hand out one number"""
    yield 1


def main() -> None:
    """Declare containers with too few types and too many"""
    table: dict[str] = {}
    items: list[int, str] = []
    seen: set[int, int] = set()
    print(table, items, seen)
    for number in numbers():
        print(number)


if __name__ == '__main__':
    main()
