"""Verify that a lambda or a function given to a method that takes no Callable is refused

Only a parameter declared a Callable says what a function passed to it is called with.
A list holds values, so append() is not one; which class a method belongs to is known
only once the receiver is typed, so these come later than the same refusal of a plain
function's argument.

The expected diagnostic is checked in beside this file.
"""


def twice(value: int) -> int:
    """Double a number"""
    return value * 2


def main() -> None:
    """Put functions in a list"""
    numbers = [1]
    numbers.append(lambda: 1)
    numbers.append(twice)
    print(numbers)


if __name__ == '__main__':
    main()
