"""Verify that two sets are not ordered

python's '<' between two sets asks whether the first is a proper subset of the
second. c++'s compares the two element by element, as it does two lists, and answers
a different question with no warning at all.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Ask whether one set is a subset of the other"""
    small = {1, 2}
    large = {1, 2, 3}
    if small < large:
        print("a subset")


if __name__ == '__main__':
    main()
