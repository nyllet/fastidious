"""Verify that a Callable parameter cannot be returned

A parameter is a std::function_ref, which refers to what the caller passed; that may be a
lambda which ends with the call, so the reference cannot be handed back to outlive it.

The expected diagnostic is checked in beside this file.
"""

from collections.abc import Callable


def handed_back(function: Callable[[int], int]) -> Callable[[int], int]:
    """Return what was passed"""
    return function


def twice(value: int) -> int:
    """Double a number"""
    return value * 2


def main() -> None:
    """Get a function back"""
    print(handed_back(twice)(1))


if __name__ == '__main__':
    main()
