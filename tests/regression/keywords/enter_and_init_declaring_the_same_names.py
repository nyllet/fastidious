"""__init__ and __enter__ declaring the same names

Python gives each method locals of its own, and the constructor that runs both
bodies keeps them apart by writing each as a block of its own. That is not quite
enough for `values`: __init__'s parameter of that name is in scope in both
blocks, so __enter__'s local gives way to it with one more underscore, on top of
the one both take to give way to the attribute.
"""
import sys


class Counter:
    """Count something when the block is entered"""

    def __init__(self, values: list[int]) -> None:
        """Remember the values"""
        running = len(values)
        self.values = values
        self.total = running

    def __enter__(self) -> Counter:
        """Add the values up"""
        values = self.values
        running = sum(values)
        if running > 3:
            extra = 1
            self.total = running + extra
        return self

    def __exit__(self, _kind: object, _value: object, _trace: object) -> None:
        """Say what was counted"""
        print('counted ' + str(self.total))


def main() -> None:
    """Count inside a block"""
    with Counter([len(sys.argv), 2, 3]) as counter:
        print('inside, total is ' + str(counter.total))


if __name__ == '__main__':
    main()
