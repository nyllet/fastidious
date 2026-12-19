"""A nested function handed to another function, which calls it

Unlike a returned one, a nested function passed on is called while the function around
it still runs, so the lambda can keep capturing by reference. The parameter is a
'Callable', which fastidious does not support yet, nor using a function as a value;
tests/negative/functions/nested_function_used_as_a_value.py is that refusal.
"""

from collections.abc import Callable


def applied(change: Callable[[int], int], numbers: list[int]) -> list[int]:
    """Each number, changed"""
    changed: list[int] = []
    for number in numbers:
        changed.append(change(number))
    return changed


def scaled(numbers: list[int], factor: int) -> list[int]:
    """Each number times the factor"""

    def times(value: int) -> int:
        return value * factor

    return applied(times, numbers)


def main() -> None:
    """Scale three numbers"""
    print(scaled([1, 2, 3], 4))


if __name__ == '__main__':
    main()
