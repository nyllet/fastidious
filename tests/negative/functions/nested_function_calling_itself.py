"""Verify that a nested function does not call itself yet

A lambda cannot name itself: the local holding it is not declared until the lambda
is complete. c++23 can pass a lambda itself as its first parameter, which is how this
will be written when it is supported. Until then the function belongs outside.

The expected diagnostic is checked in beside this file.
"""


def counted_down(count: int) -> int:
    """Count down through a nested function"""

    def down(value: int) -> int:
        if value <= 0:
            return 0
        return down(value - 1)

    return down(count)


def main() -> None:
    """Count down from three"""
    print(counted_down(3))


if __name__ == '__main__':
    main()
