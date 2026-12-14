"""Verify that a generator is not printed

python prints the object's address, which says nothing, and std::generator has no
way to be printed at all.

The expected diagnostic is checked in beside this file.
"""
from collections.abc import Iterator


def numbers() -> Iterator[int]:
    """Some numbers"""
    yield 1


def show() -> None:
    """Print the generator itself"""
    print(numbers())


def main() -> None:
    """Walk the generator"""
    for value in numbers():
        print(value)


if __name__ == '__main__':
    main()
