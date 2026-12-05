"""Verify a context manager whose constructor is handed nothing

c++ builds an object by naming its type and its arguments, and a constructor that
takes none is given no parentheses either: `Guard guard;`. Written `Guard guard();`
it would declare a function returning a Guard, so nothing would be constructed and
nothing destroyed at the end of the block - and the name would not even be a Guard
when the body read it.

Printing from the destructor is what makes that observable: python prints entered /
inside / left, and so does the c++. A test that only constructed the object would
pass whichever way the line was written.
"""


class Guard:
    """Announce the block it guards"""

    def __init__(self) -> None:
        """Name this guard"""
        self.label = 'the block'

    def __enter__(self) -> Guard:
        """Announce the start of the block"""
        print('entered ' + self.label)
        return self

    def __exit__(self, _kind: object, _value: object, _trace: object) -> None:
        """Announce the end of the block"""
        print('left ' + self.label)


def main() -> None:
    """Run a block under a guard that was told nothing"""
    with Guard() as guard:
        print('inside ' + guard.label)


if __name__ == '__main__':
    main()
