"""Verify that two objects of a class without __eq__ are not compared with ==

python's == falls back to asking whether the two are the same object, which 'is'
asks directly. A class here has no operator==, so the generated c++ would not
compile.

The expected diagnostic is checked in beside this file.
"""


class Box:
    """A box of a size"""

    def __init__(self, size: int) -> None:
        """Keep the size"""
        self.size = size


def main() -> None:
    """Compare two boxes"""
    small = Box(1)
    other = Box(1)
    if small == other:
        print(small.size)


if __name__ == '__main__':
    main()
