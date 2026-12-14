"""Verify that len() of a generator is refused

python raises TypeError: a generator has no length until it has been walked.

The expected diagnostic is checked in beside this file.
"""
from collections.abc import Iterator


def numbers() -> Iterator[int]:
    """Some numbers"""
    yield 1


def count() -> int:
    """Count the generator"""
    return len(numbers())


def main() -> None:
    """Walk the generator"""
    for value in numbers():
        print(value)


if __name__ == '__main__':
    main()
