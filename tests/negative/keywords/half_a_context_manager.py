"""A class declaring one of `__enter__` and `__exit__` and not the other

The pair is what python means by a context manager, and it is the pair this translation
rests on: `__enter__` is folded into the constructor and `__exit__` becomes the
destructor. c++ then runs them whenever an object is built and whenever one ends, where
**python calls them from a `with` and from nowhere else**. So a class holding one of them
alone is given a constructor or a destructor that runs where python ran nothing.

Both directions were measured before the rule was written, and each is a silent wrong
answer rather than a build failure - the program is accepted, compiles, runs, and says
one line more than python does:

    __exit__ alone    the destructor runs as the object ends
    __enter__ alone   the constructor runs it as the object is built

**python runs both programs, `mypy --strict` is clean and pylint scores them 10.00/10**,
so this is fastidious's own call. The two classes below are reported together because
one pass walks both.

The rule next door asks the same question of a *use* rather than of a declaration -
`with` over a class that is no manager at all,
tests/negative/keywords/with_a_class_that_is_not_a_manager.py. That one stands aside
here: a class holding half a pair has already been refused where it is written, and one
mistake draws one message.

**A class with both, built with no `with` anywhere, is still accepted** and still runs
what python does not - tests/backlog/negative/a_manager_built_outside_a_with.py carries
that, and it is a question about the object rather than about the class.

The expected diagnostics are checked in beside this file.
"""


class Opened:
    """Say something as it is built"""

    def __init__(self, name: str) -> None:
        self.name = name

    def __enter__(self) -> Opened:
        """Announce the start of the block"""
        print('entered ' + self.name)
        return self


class Closed:
    """Say something as it ends"""

    def __init__(self, name: str) -> None:
        self.name = name

    def __exit__(self, _kind: object, _value: object, _trace: object) -> None:
        """Announce the end of the block"""
        print('left ' + self.name)


def main() -> None:
    """Build one of each and read them"""
    opened = Opened('first')
    closed = Closed('second')
    print(opened.name + ' ' + closed.name)


if __name__ == '__main__':
    main()
