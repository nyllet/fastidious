"""Verify that two nested functions of one name are refused

python lets the second def replace the first, and mypy refuses it with the words
borrowed here. A lambda is a local, and c++ has no second local of the same name in a
block - nor two lambdas that one call could pick between.

The expected diagnostic is checked in beside this file.
"""


def doubled(count: int) -> int:
    """Declare twice, twice"""

    def twice(value: int) -> int:
        return value * 2

    def twice(value: int) -> int:
        return value + value

    return twice(count)


def main() -> None:
    """Double a number"""
    print(doubled(3))


if __name__ == '__main__':
    main()
