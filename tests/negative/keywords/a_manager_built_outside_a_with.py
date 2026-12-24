"""A context manager built with no with

Its __enter__ and __exit__ become its constructor and destructor, so building one runs
both. python runs them only for a with, and prints neither line here.
"""


class Guard:
    """Announce the block it guards"""

    def __init__(self, name: str) -> None:
        """Remember what this guard is called"""
        self.name = name

    def __enter__(self) -> Guard:
        """Announce the start of the block"""
        print('entered ' + self.name)
        return self

    def __exit__(self, _kind: object, _value: object, _trace: object) -> None:
        """Announce the end of the block"""
        print('left ' + self.name)


def main() -> None:
    """Build a guard and never enter it"""
    guard = Guard('the block')
    print('inside ' + guard.name)


if __name__ == '__main__':
    main()
