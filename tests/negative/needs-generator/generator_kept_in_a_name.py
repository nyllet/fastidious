"""Verify that a generator is walked where it is made

python finds a spent generator empty, and c++ may not walk a std::generator a second
time at all, so one kept in a name would need its uses tracked. A for loop walking the
call is the one place it is understood yet.

The expected diagnostic is checked in beside this file.
"""
from collections.abc import Iterator


def numbers() -> Iterator[int]:
    """Some numbers"""
    yield 1


def twice() -> None:
    """Walk one generator twice"""
    kept = numbers()
    for value in kept:
        print(value)
    for value in kept:
        print(value)


def main() -> None:
    """Walk the generator"""
    for value in numbers():
        print(value)


if __name__ == '__main__':
    main()
