"""Dividing one number by another

python's '/' is true division and answers a float whatever it divides, so 7 / 2 is
3.5 and 6 / 3 is 2.0. Two ints are made a double before c++'s '/' sees them, which
would otherwise truncate.
"""

import sys


def halve(value: int) -> float:
    """Divide a number by two"""
    return value / 2


def main() -> None:
    """Divide numbers a run supplies, and some written out"""
    count = len(sys.argv) + 6
    ratio = count * 1.5
    print(halve(7))
    print(halve(6))
    print(count / 4)
    print(ratio / 2)
    print(count / ratio)
    print(7 / 2)
    print(6 / 3)
    print(-7 / 2)
    print(1 + count / 2)
    print((count + 1) / 2)
    print(count * 3 / 2)


if __name__ == '__main__':
    main()
