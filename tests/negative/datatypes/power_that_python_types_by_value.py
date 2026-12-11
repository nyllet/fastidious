"""Powers whose type c++ cannot settle before the program runs

An int raised to an int answers an int where the exponent is not negative and a float
where it is, so the exponent has to be written out. A str has no power at all, and
python's TypeError says so.
"""

import sys


def main() -> None:
    """Raise to an exponent only a run knows, and raise a str"""
    count = len(sys.argv) + 2
    print(count ** count)
    print("ab" ** 2)


if __name__ == '__main__':
    main()
