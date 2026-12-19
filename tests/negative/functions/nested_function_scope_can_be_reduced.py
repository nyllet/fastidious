"""Verify that a nested function is declared in the smallest block that calls it

A nested function is a lambda held in a local, so it is asked what any local is asked:
one used only inside an if belongs there, beside its use. The words are cppcheck's, from
the variableScope check it makes of a c++ variable.

The expected diagnostic is checked in beside this file.
"""


def total(count: int) -> int:
    """Double a count that is large enough"""

    def twice(value: int) -> int:
        return value * 2

    if count > 2:
        return twice(count)
    return count


def main() -> None:
    """Print a total"""
    print(total(3))


if __name__ == '__main__':
    main()
