"""A method called on a number or a bool

python raises AttributeError for a method an int, a float or a bool does not have, and
mypy refuses it: "int" has no attribute "split". One python does have, but that has no
c++ meaning here yet, is refused for that reason instead.
"""

import sys


def main() -> None:
    """Call methods a number does not have, and one it has"""
    count = len(sys.argv)
    print(count.split())
    flag = count == 1
    print(flag.upper())
    print(count.bit_length())


if __name__ == '__main__':
    main()
