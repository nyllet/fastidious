"""An __enter__ with a variable of its own

The constructor runs __enter__'s body after __init__'s. Here __init__ only sets
members, which the constructor initialises before its body, so `running` is a
local of the body and nothing else there could clash with it.
"""


class Counter:
    """Count something when the block is entered"""

    def __init__(self, values: list[int]) -> None:
        """Remember the values"""
        self.values = values
        self.total = 0

    def __enter__(self) -> Counter:
        """Add the values up"""
        running = sum(self.values)
        self.total = running * 2
        return self

    def __exit__(self, _kind: object, _value: object, _trace: object) -> None:
        """Say what was counted"""
        print('counted ' + str(self.total))


def main() -> None:
    """Count inside a block"""
    with Counter([1, 2, 3]) as counter:
        print('inside, total is ' + str(counter.total))


if __name__ == '__main__':
    main()
