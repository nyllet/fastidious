"""Verify that two objects of a class without an order are not ordered

python raises TypeError where the class has no __lt__, and fastidious does not
understand __lt__ yet: tests/backlog/data_types/ordering_a_class.py.

The expected diagnostic is checked in beside this file.
"""


class Box:
    """A box of a size"""

    def __init__(self, size: int) -> None:
        """Keep the size"""
        self.size = size


def main() -> None:
    """Order two boxes"""
    small = Box(1)
    large = Box(2)
    if small < large:
        print(small.size)


if __name__ == '__main__':
    main()
