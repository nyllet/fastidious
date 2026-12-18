"""Verify that a nested function is only called, like any other function

A function as a value is refused everywhere, and a nested one is no exception: its
lambda could be copied, but what it would be stored in or handed to has no type
fastidious writes yet.

The expected diagnostic is checked in beside this file.
"""


def doubled(count: int) -> int:
    """Keep the nested function in a variable"""

    def twice(value: int) -> int:
        return value * 2

    doubler = twice
    return doubler(count)


def main() -> None:
    """Double a number"""
    print(doubled(3))


if __name__ == '__main__':
    main()
