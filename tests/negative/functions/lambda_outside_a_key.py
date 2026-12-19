"""Verify that a lambda anywhere but as the key of sorted() is refused

The key is the one place fastidious can say what the lambda's parameter is, from the
elements being sorted. pylint asks for a def where one is assigned to a name (C3001),
which a nested function now is.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Double a number through a lambda"""
    twice = lambda number: number * 2
    print(twice(2))


if __name__ == '__main__':
    main()
