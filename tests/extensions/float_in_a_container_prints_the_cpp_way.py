"""A whole float inside a container prints the way c++ writes it, without the .0

python prints [0.5, 2.0], and the generated program prints [0.5, 2]. A float printed on
its own keeps python's 2.0. A list here holds one type for all of its elements, so by
the time one is printed nothing says whether it was written as an int or a float, and
writing it as c++ does is the idiomatic answer - see the README's list of deviations.

This is why the file lives in tests/extensions: python cannot produce the expected
output, because python would print 2.0. The expected output is checked in instead.
"""
import sys


def main() -> None:
    """Print floats that are whole and one that is not"""
    halves = [len(sys.argv) / 2, 2.0, 3 * 1.0]
    print(halves)
    print(halves[1])


if __name__ == '__main__':
    main()
