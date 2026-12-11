"""Augmented assignment

`total += value` is written as it stands in c++, which has the same operators with the
same meaning for numbers and for a str. It is checked as `total = total + value`
would be.
"""


class Counter:
    """Count what it is given"""

    def __init__(self) -> None:
        """Start at nothing"""
        self.count = 0

    def bump(self, by: int) -> None:
        """Add to the count"""
        self.count += by


def total_of(values: list[int]) -> int:
    """Add the values up, saying how far it has got"""
    total = 0
    for value in values:
        total += value
        print(total)
    return total


def main() -> None:
    """Add and take away numbers, a str and an attribute"""
    running = total_of([1, 2, 3])
    print(running)
    running -= 1
    print(running)
    ratio = 1.5
    ratio += running * 2
    print(ratio)
    greeting = "hello"
    greeting += " world"
    print(greeting)
    counter = Counter()
    counter.bump(3)
    counter.bump(4)
    print(counter.count)


if __name__ == '__main__':
    main()
