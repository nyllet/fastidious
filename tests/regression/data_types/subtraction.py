"""Subtract one number from another, in each of the widths that reach it

A subtraction answers **the wider of its two operands**, which is the rule addition and
multiplication already follow - so `3 - 0.5` is a float here exactly as it is in python,
and a bool subtracts as the int python says it is.

The last line is the one worth keeping: it is the only shape in this file whose answer
the two languages could disagree about silently. `left - right` where one side is a
float and the other an int prints `2.5` in both, and would print `2` if a subtraction
answered its left operand instead.
"""


def difference(left: int, right: int) -> int:
    """Subtract one whole number from another"""
    return left - right


def gap(left: float, right: float) -> float:
    """Subtract one float from another"""
    return left - right


def narrowed(left: int, right: float) -> float:
    """Subtract a float from a whole number, which answers the float"""
    return left - right


def main() -> None:
    """Subtract some numbers"""
    print(difference(10, 3))
    print(difference(3, 10))
    print(gap(2.5, 1.25))
    print(narrowed(3, 0.5))


if __name__ == '__main__':
    main()
