"""Entering a context manager that was built earlier

NOT SUPPORTED YET. fastidious rejects this with

    a with statement opens either a file - 'with open(name, encoding="utf-8") as f:' -
    or a context manager it builds on the spot, as in 'with Guard(x) as g:'. Entering
    something built earlier is not understood yet, because the object's construction is
    what becomes its __enter__ here

**Valid python, and mypy --strict and pylint are both content with it**, which is why
this is a backlog entry rather than a rule.

The difficulty is real, though. python runs `__init__` where the object is built and
`__enter__` where the block begins, and those are two different moments here; c++ has
one, the constructor. Supporting this means either keeping `__enter__` as a method and
calling it at the top of the block - which gives up the destructor-only translation and
needs an explicit call at the end too - or refusing to let the object escape the
statement that built it.

A manager built on the spot is tests/regression/keywords/custom_context_manager.py.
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
    """Build a guard, then enter it"""
    keeper = Guard('the block')
    with keeper as guard:
        print('inside ' + guard.name)


if __name__ == '__main__':
    main()
