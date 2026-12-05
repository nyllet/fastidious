"""An __exit__ that looks at the exception leaving the block

**python accepts this** - the three parameters are exactly what `__exit__` is handed,
and reading them is the whole reason they exist.

fastidious refuses it, and the reason is a shape rather than an oversight.

`__exit__` becomes the **destructor** of the class, which is what makes a `with` need
no try/catch at all - the destructor already runs on every path out of the block. But
a destructor cannot see the exception that is unwinding past it, and `__exit__` runs
exactly once, so it cannot be a destructor *and* be called from a catch. Supporting
this shape means giving up the destructor and generating a try/catch around the block
instead, which is a different translation rather than an extra case.

The three parameters are still required, and still annotated - they are simply dropped,
the destructor taking none. Using one is what this file does.

The `str(kind)` on that line is refused as well, a builtin fastidious has no c++
meaning for, so this file reports two things rather than one. Both are checked in
beside it: what makes a negative test worth reading is that every diagnostic it
produces is pinned, not that it produces only one.

The supported shape is tests/regression/keywords/custom_context_manager.py.
"""


class Guard:
    """Announce the block it guards, and what went wrong"""

    def __init__(self, name: str) -> None:
        """Remember what this guard is called"""
        self.name = name

    def __enter__(self) -> Guard:
        """Announce the start of the block"""
        print('entered ' + self.name)
        return self

    def __exit__(self, kind: object, value: object, trace: object) -> None:
        """Announce the end of the block, and say what ended it"""
        print('left ' + self.name + ' because of ' + str(kind))


def main() -> None:
    """Run a block under a guard"""
    with Guard('the block') as guard:
        print('inside ' + guard.name)


if __name__ == '__main__':
    main()
