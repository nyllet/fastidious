"""Verify that a nested function nothing calls is refused

A nested function is a lambda held in a local, and a local nothing reads is refused as
any other is. pylint says the same, as W0612 unused-variable, in the words borrowed
here.

The expected diagnostic is checked in beside this file.
"""


def total(count: int) -> int:
    """Add up nothing, and keep a helper that is never called"""

    def twice(value: int) -> int:
        return value * 2

    return count


def main() -> None:
    """Print a total"""
    print(total(3))


if __name__ == '__main__':
    main()
