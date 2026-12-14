"""Verify that a generator does not change a parameter in place

A coroutine outlives the call that made it, so it holds copies of its arguments rather
than references that could dangle (C++ Core Guidelines CP.53). python prints [1] at
the end; a change to the copy would leave c++ printing [].

The expected diagnostic is checked in beside this file.
"""
from collections.abc import Iterator


def numbers(seen: list[int]) -> Iterator[int]:
    """Note each number as it is yielded"""
    seen.append(1)
    yield 1


def main() -> None:
    """Walk the generator, then look at the list"""
    seen: list[int] = []
    for value in numbers(seen):
        print(value)
    print(seen)


if __name__ == '__main__':
    main()
