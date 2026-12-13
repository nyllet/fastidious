"""Verify that two lists of objects of a class without __eq__ are not compared

Comparing the lists compares the objects in them with ==, which a class here does
not have, so the generated c++ would not compile.

The expected diagnostic is checked in beside this file.
"""


class Box:
    """A box of a size"""

    def __init__(self, size: int) -> None:
        """Keep the size"""
        self.size = size


def main() -> None:
    """Compare two lists of boxes"""
    first = [Box(1)]
    second = [Box(1)]
    if first == second:
        print(len(first))


if __name__ == '__main__':
    main()
