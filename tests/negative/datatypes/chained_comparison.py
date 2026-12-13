"""Verify that a comparison is not chained

python reads '0 <= value < 10' as '0 <= value and value < 10', with value read once.
c++ reads it as '(0 <= value) < 10', comparing a bool with 10, which is always true.
Writing it out as two comparisons would read value twice, which is not what python
does when value is a call.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Ask whether a number is a digit"""
    value = len("abc")
    if 0 <= value < 10:
        print("a digit")


if __name__ == '__main__':
    main()
