"""Verify that a lambda assigned to a name is refused, in pylint's words

pylint asks for a def instead (C3001), which is a nested function here and is written
as a c++ lambda in any case.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Double a number through a lambda"""
    twice = lambda number: number * 2
    print(twice(2))


if __name__ == '__main__':
    main()
