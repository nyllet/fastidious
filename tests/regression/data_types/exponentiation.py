"""Raising a number to a power

An int raised to a written-out int that is not negative is an int; anything else is a
float, `** 0.5` being a square root. Written-out numbers are worked out while
transpiling, and `**` binds tighter than a minus on its left.
"""

import sys


def squared(value: int) -> int:
    """Multiply a number by itself, the long way round"""
    return value ** 2


def main() -> None:
    """Raise numbers a run supplies, and some written out"""
    count = len(sys.argv) + 2
    ratio = count * 1.5
    print(squared(count))
    print(count ** 0)
    print((count + 1) ** 3)
    print(ratio ** 0.5)
    print(count ** 0.5)
    print(ratio ** 2)
    print(count ** -1)
    print(2 ** 10)
    print(-2 ** 2)
    print(2 ** 3 ** 2)
    print(2 ** 40)
    print(2.0 ** 0.5)


if __name__ == '__main__':
    main()
