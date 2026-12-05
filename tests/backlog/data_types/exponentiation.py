"""Raising a number to a power

NOT SUPPORTED YET. `**` is not accepted by the grammar - the token DOUBLESTAR is
declared and no rule uses it:

    syntax error, unexpected DOUBLESTAR

`std::pow` is the obvious target and is not quite the same thing. python's `**` on two
ints answers an **int**, of arbitrary precision:

    2 ** 10          1024          an int
    2 ** 100         a 31-digit int, exactly
    2.0 ** 0.5       1.4142...     a float, as std::pow gives

`std::pow` returns a double, so `2 ** 10` through it is 1024.0 and prints as 1024.0
rather than 1024 - and beyond 2**53 it stops being exact. An int result wants
integer exponentiation instead, which c++ has no operator for.

fastidious already has fixed-width integers, so arbitrary precision is out of scope -
but the int/float distinction is not, and `print(2 ** 10)` must not say 1024.0.
"""


def squared(value: int) -> int:
    """Multiply a number by itself, the long way round"""
    return value ** 2


def main() -> None:
    """Raise a few numbers"""
    print(squared(4))
    print(squared(9))


if __name__ == '__main__':
    main()
