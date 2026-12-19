"""Verify that a Callable anywhere but what a function takes or returns is refused, for now

Kept in a container, what a function captured would have to be followed for as long as
the container lives, which nothing does yet.

The expected diagnostic is checked in beside this file.
"""

from collections.abc import Callable


def main() -> None:
    """Keep functions in a list"""
    handlers: list[Callable[[int], int]] = []
    print(len(handlers))


if __name__ == '__main__':
    main()
