"""Verify that a Callable anywhere but as a parameter's type is refused, for now

A parameter is a std::function_ref, which refers to what it was given while the caller
waits. Returned or kept, what it refers to would have to outlive it, which wants an
owning type and copied captures instead. Not yet.

The expected diagnostic is checked in beside this file.
"""

from collections.abc import Callable


def doubler() -> Callable[[int], int]:
    """A function that doubles"""

    def double_it(value: int) -> int:
        return value * 2

    return double_it


def main() -> None:
    """Keep functions in a list"""
    handlers: list[Callable[[int], int]] = []
    print(len(handlers))
    print(doubler()(2))


if __name__ == '__main__':
    main()
