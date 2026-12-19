"""A nested function handed to another function, which calls it

A nested function passed on is called while the function around it still runs, so the
lambda it becomes can keep capturing by reference. The parameter is a Callable, which is
a std::function_ref: linux only, until libc++ has one.
"""

from collections.abc import Callable


def print_applied(change: Callable[[int], int], numbers: list[int]) -> None:
    """Print each number, changed"""
    for number in numbers:
        print(change(number))


def print_scaled(numbers: list[int], factor: int) -> None:
    """Print each number times the factor"""

    def times(value: int) -> int:
        return value * factor

    print_applied(times, numbers)


def main() -> None:
    """Scale three numbers"""
    print_scaled([1, 2, 3], 4)


if __name__ == '__main__':
    main()
