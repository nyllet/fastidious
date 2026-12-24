"""An __exit__ that returns True to swallow the exception

**python accepts this**, and it is what `__exit__`'s return value is *for*: a truthy
answer suppresses the exception that was leaving the block.

fastidious refuses it: `__exit__` becomes the destructor, which runs the same way
however the block is left, so it has no answer to give about what ended it.

This is the second of the two shapes that would need a try/catch - see
exit_that_reads_the_exception.py for the first, and for why a destructor cannot do
either. It is also the one with the weakest case for being supported at all: the
idiomatic c++ for swallowing exceptions from a block is a try/catch written where the
block is, not a class that does it invisibly - so the message states the rule and
offers nothing, there being nothing here anyone should be told to wait for.
"""


class Forgiving:
    """Swallow whatever goes wrong inside the block"""

    def __init__(self, name: str) -> None:
        """Remember what this guard is called"""
        self.name = name

    def __enter__(self) -> Forgiving:
        """Announce the start of the block"""
        print('entered ' + self.name)
        return self

    def __exit__(self, _kind: object, _value: object, _trace: object) -> bool:
        """Swallow anything that went wrong"""
        print('left ' + self.name)
        return True


def main() -> None:
    """Run a block that forgives itself"""
    with Forgiving('the block') as guard:
        print('inside ' + guard.name)


if __name__ == '__main__':
    main()
