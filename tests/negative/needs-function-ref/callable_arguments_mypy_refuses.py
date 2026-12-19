"""Verify that what does not fit a Callable is refused, in mypy's words

A Callable is called with what it declares, and what is passed to one has to take and
answer what it declares: a function by its signature, a lambda by its parameters and by
what its body answers.

The expected diagnostic is checked in beside this file.
"""

from collections.abc import Callable


def apply(function: Callable[[int], int], value: int) -> int:
    """Call the function with the wrong arguments, then the right ones"""
    print(function(value, 2))
    print(function())
    print(function("x"))
    return function(value)


def text(value: int) -> str:
    """A number as text"""
    return str(value)


def main() -> None:
    """Pass what does not fit"""
    print(apply(text, 3))
    print(apply(lambda value: f"{value}", 3))
    print(apply(lambda: 3, 3))


if __name__ == '__main__':
    main()
