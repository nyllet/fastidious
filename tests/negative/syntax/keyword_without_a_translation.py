"""Verify that a python keyword fastidious has no translation for is named as such

lambda is ordinary python, so the diagnostic says what is missing rather than calling
the program wrong: there is no c++ written for the keyword yet.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Double a number through a lambda"""
    double = lambda number: number * 2
    print(double(2))


if __name__ == '__main__':
    main()
