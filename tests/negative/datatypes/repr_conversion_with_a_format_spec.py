"""Verify that '!r' with a format spec is refused for a number

python pads the text repr() gives, and pads text to the left: f"{3!r:>5}" is '    3'
but f"{3!r:5}" is '3    ', where the same spec without '!r' pads the number to the
right. fastidious would pad it as a number.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Pad a number written as python would read it back"""
    count = 3
    print(f"{count!r:5}")


if __name__ == '__main__':
    main()
