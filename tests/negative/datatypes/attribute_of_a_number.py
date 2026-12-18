"""Verify that an attribute python gives a number is refused as not supported yet

`count.real` is ordinary python - an int has `real`, `imag`, `numerator` and
`denominator`, a float the first two - and mypy and pylint are both content. A c++ int
has no members at all, so nothing can be written for one yet, and the diagnostic says
it is missing rather than calling the program wrong.

The expected diagnostics are checked in beside this file.
"""


def main() -> None:
    """Read the attributes python gives a number"""
    count = 3
    ratio = 0.5
    print(count.real, count.imag, count.numerator, count.denominator)
    print(ratio.real, ratio.imag)


if __name__ == '__main__':
    main()
