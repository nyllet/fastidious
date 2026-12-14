"""Verify that a generator ends with a bare return

python hands a returned value to StopIteration, where a for loop never sees it, and
std::generator has nowhere to put one.

The expected diagnostic is checked in beside this file.
"""
from collections.abc import Iterator


def numbers() -> Iterator[int]:
    """Some numbers"""
    yield 1
    return 2


def main() -> None:
    """Walk the generator"""
    for value in numbers():
        print(value)


if __name__ == '__main__':
    main()
