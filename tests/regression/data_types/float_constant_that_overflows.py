"""A float constant whose value is too large for a double

python works `1e308 * 10` out as inf and carries on. A c++ constant expression may not
overflow, so a constant that does is declared `inline const` rather than `constexpr`,
and worked out as the program starts, where it is inf as well. One that fits stays
`constexpr`.

The generated c++ is checked in beside this file.
"""
import sys

OVERFLOWED = 1e308 * 10
NEGATIVE = -1e308 * 10 * 2
FITS = 1e300 * 10


def main() -> None:
    """Print each constant, and what an overflow does to a comparison"""
    print(OVERFLOWED, NEGATIVE, FITS)
    if OVERFLOWED > 1e308 * len(sys.argv):
        print("inf is larger than any double")


if __name__ == '__main__':
    main()
