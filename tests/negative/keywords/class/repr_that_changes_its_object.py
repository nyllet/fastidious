"""Verify that __repr__ does not change the object it writes

The operator<< it becomes is given the object as a const reference, so a write to it
would not compile - and printing something should leave it as it was anyway.

The expected diagnostic is checked in beside this file.
"""


class Counter:
    """Counts how often it is shown"""

    def __init__(self) -> None:
        """Start at zero"""
        self.shown = 0

    def __repr__(self) -> str:
        """How often it was shown, counting this time"""
        self.shown += 1
        return f"Counter({self.shown})"


def main() -> None:
    """Print a counter twice"""
    counter = Counter()
    print(counter)
    print(counter)


if __name__ == '__main__':
    main()
