"""A part of a tuple given to a name that holds another type

**mypy rejects it**, with `Incompatible types in assignment (expression has type "int",
variable has type "str")`, and python would run it, `label` ending up an int. A c++
variable keeps the type it is declared with, so fastidious refuses it as it refuses
the same mismatch written as a plain assignment. The diagnostic is checked in beside
this file.
"""


def bounds(values: list[int]) -> tuple[int, int]:
    """The smallest and the largest value"""
    return (min(values), max(values))


def main() -> None:
    """Give a str name an int"""
    label = "lowest"
    high = 0
    print(label, high)
    label, high = bounds([4, 1, 7])
    print(label, high)


if __name__ == '__main__':
    main()
