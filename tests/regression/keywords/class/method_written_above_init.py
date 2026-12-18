"""A method written above __init__ that changes an attribute __init__ starts

python runs `__init__` before any other method can be called, whatever order the class
is written in, so `add` below reads `self.count` only once it has a value. Its type is
taken from `__init__` too, which is what lets `self.count += amount` be checked as an
int added to an int rather than as something not known yet.
"""


class Counter:
    """Counts what it is given"""

    def add(self, amount: int) -> None:
        """Count some more"""
        self.count += amount

    def __init__(self) -> None:
        """Start from nothing"""
        self.count = 0

    def doubled(self) -> int:
        """Answer twice the count"""
        return self.count * 2


def main() -> None:
    """Count twice and print the total"""
    counter = Counter()
    counter.add(2)
    counter.add(3)
    print(counter.count, counter.doubled())


if __name__ == '__main__':
    main()
