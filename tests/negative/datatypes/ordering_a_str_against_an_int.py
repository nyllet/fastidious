"""Verify that a str is not ordered against an int

python raises TypeError, and mypy says 'Unsupported operand types for <'. c++ has no
operator< between a std::string and an int at all, and each of the four orderings is
refused in the words of its own operator.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Order a str against an int"""
    name = "ada"
    size = len(name)
    if name < size:
        print("smaller")
    if name <= size:
        print("no larger")
    if name > size:
        print("larger")
    if name >= size:
        print("no smaller")


if __name__ == '__main__':
    main()
