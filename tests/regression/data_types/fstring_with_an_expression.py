"""An f-string placeholder holding more than a name

A placeholder takes any expression, as python's does:

    f"{a + b}"           arithmetic
    f"{a * 2:>5}"        arithmetic with a format spec
    f"{values[0]}"       a subscript
    f"{-a}"              a unary minus
    f"{values[-1] ** 2}" the two together

Each becomes the same c++ it would be outside an f-string, converted to text where it
is not a str already.
"""
import sys


def describe(first: int, second: int) -> str:
    """Say what the two numbers add up to"""
    return f"{first} plus {second} is {first + second}"


def main() -> None:
    """Describe a sum, and a few values worked out in place"""
    count = len(sys.argv)
    values = [3, 4, 5]
    print(describe(2, 3))
    print(f"{values[count]} {-count} {count * 2:>5}|")
    print(f"{count / 2} {count // 2:03} {values[-1] ** 2}")


if __name__ == '__main__':
    main()
